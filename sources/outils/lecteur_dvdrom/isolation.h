// isolation.h — isolation de Shockwave et QuickTime (lecteurs propriétaires 32 bits) SANS rien installer dans Windows.
// Commun au banc d'essai (banc_shockwave.cpp) et au lecteur InterActual (lecteur_interactual.cpp).
//  - registre : toute clé Adobe/Macromedia Shockwave ou Apple QuickTime (HKLM, HKCU, AppDataLow, WOW6432Node) est
//    VIRTUELLE, en mémoire : lue, créée, écrite ici, JAMAIS dans le vrai registre ;
//  - fichiers : System32\Adobe, System32\QuickTime* et les dossiers AppData des éditeurs sont redirigés vers nos dossiers ;
//  - COM : les classes de SwDir.dll sont servies directement par SwDir.dll (rien d'enregistré dans Windows) ;
//  - les modules chargés depuis nos dossiers sont détournés par leur table d'importation (IAT), avant leur DllMain.
#pragma once
#include <winsock2.h>          // avant windows.h
#include <windows.h>
#include <commdlg.h>
#include <intrin.h>
#include <shlobj.h>
#include <atlbase.h>
#include <atlhost.h>
#include <ocidl.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdio>
#include <functional>
#include <shlobj.h>
#include <winternl.h>
#include <urlmon.h>
#include <shlwapi.h>
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "shlwapi.lib")
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "ws2_32.lib")

static FILE *g_log = nullptr;
// ------------------------------------------------------------------ fils d'exécution
// Shockwave et surtout QuickTime ont des fils parallèles qui lisent le registre virtuel et chargent des modules pendant
// que le fil principal les modifie : les tables sont protégées. Deux verrous distincts, jamais tenus pendant un appel qui
// prend le verrou du chargeur de Windows (sinon interblocage avec la notification de chargement des DLL).
struct Section { CRITICAL_SECTION cs; Section() { InitializeCriticalSection(&cs); } };
static Section g_verrou_reg, g_verrou_mod, g_verrou_journal;
struct Verrou { CRITICAL_SECTION *c; Verrou(Section &s) : c(&s.cs) { EnterCriticalSection(c); } ~Verrou() { LeaveCriticalSection(c); } };
// Journal : l'essentiel par défaut ; le détail des fichiers, du registre virtuel et des chargements seulement avec
// LECTEUR_JOURNAL=detail (écrire des milliers de lignes ralentit nettement QuickTime au démarrage : mesuré)
static void journal(const wchar_t *fmt, ...) {
    if (!g_log) return;
    static int bavard = -1, tampon = 0;            // LECTEUR_JOURNAL=tampon : détail, mais écrit sans vidage immédiat (mesure)
    if (bavard < 0) { wchar_t v[16] = L""; GetEnvironmentVariableW(L"LECTEUR_JOURNAL", v, 16); tampon = !_wcsicmp(v, L"tampon"); bavard = !_wcsicmp(v, L"detail") || tampon; }
    if (!bavard) for (auto p : { L"[fichier]", L"[reg virtuel] lit", L"[reg virtuel] ouvre", L"[reg virtuel] crée", L"[reg virtuel] infos", L"[reg virtuel] énumère",
                                  L"[reg virtuel] valeur absente", L"[charge]", L"[notification]", L"[détours]", L"[GetProcAddress]", L"[sac]", L"   (converti" })
        if (!wcsncmp(fmt, p, wcslen(p))) return;
    Verrou vj(g_verrou_journal);
    static DWORD t0 = GetTickCount(); fwprintf(g_log, L"%7.2f ", (GetTickCount() - t0) / 1000.0);   // secondes depuis le début
    va_list a; va_start(a, fmt); vfwprintf(g_log, fmt, a); va_end(a); fputwc(L'\n', g_log); if (!tampon) fflush(g_log);
}
static std::wstring minus(std::wstring s) { for (auto &c : s) c = towlower(c); return s; }
static std::wstring large(const char *s) { if (!s) return L""; wchar_t w[2048]; MultiByteToWideChar(CP_ACP, 0, s, -1, w, 2048); return w; }
static std::wstring g_racine;                       // dossier du lecteur Shockwave extrait (modules à détourner)
static std::wstring g_qt;                           // dossier de QuickTime extrait (facultatif)
static std::wstring g_aas;                          // dossier d'Apple Application Support extrait (facultatif)
static bool dans_moteur(const std::wstring &p);
static bool sous_racine(const std::wstring &chemin) { std::wstring m = minus(chemin); return m.rfind(minus(g_racine), 0) == 0 || dans_moteur(chemin) || (!g_qt.empty() && m.rfind(minus(g_qt), 0) == 0) || (!g_aas.empty() && m.rfind(minus(g_aas), 0) == 0); }

// ================================================================== registre virtuel
struct Valeur { DWORD type; std::vector<BYTE> octets; };
static std::map<std::wstring, std::map<std::wstring, Valeur>> g_reg;      // clé normalisée -> valeurs
static std::map<ULONG_PTR, std::wstring> g_poignees;                       // fausses poignées -> clé
static ULONG_PTR g_prochaine = 0x7EAD0000;

static void poser(const std::wstring &cle, const std::wstring &nom, const std::wstring &v) { Verrou vr(g_verrou_reg);
    Valeur x; x.type = REG_SZ; x.octets.resize((v.size() + 1) * 2); memcpy(x.octets.data(), v.c_str(), x.octets.size());
    g_reg[cle][minus(nom)] = x;
}
static void poser_dword(const std::wstring &cle, const std::wstring &nom, DWORD v) { Verrou vr(g_verrou_reg);
    Valeur x; x.type = REG_DWORD; x.octets.resize(4); memcpy(x.octets.data(), &v, 4); g_reg[cle][minus(nom)] = x;
}
static std::wstring racine(HKEY h) {
    if (h == HKEY_LOCAL_MACHINE) return L"hklm"; if (h == HKEY_CURRENT_USER) return L"hkcu";
    if (h == HKEY_CLASSES_ROOT) return L"hkcr"; if (h == HKEY_USERS) return L"hku"; return L"";
}
static std::wstring normaliser(std::wstring p) {
    p = minus(p);
    for (size_t i; (i = p.find(L"\\wow6432node")) != std::wstring::npos;) p.erase(i, 12);
    for (size_t i; (i = p.find(L"\\appdatalow\\software")) != std::wstring::npos;) p.erase(i, 20);
    while (!p.empty() && p.back() == L'\\') p.pop_back();
    for (size_t i; (i = p.find(L"\\\\")) != std::wstring::npos;) p.erase(i, 1);
    return p;
}
static bool virtuelle(const std::wstring &p) {
    static const wchar_t *motifs[] = { L"\\adobe\\shockwave", L"\\macromedia\\shockwave", L"\\macromedia\\common",
        L"\\apple computer, inc.\\quicktime", L"\\apple inc.\\" };
    for (auto m : motifs) if (p.find(m) != std::wstring::npos) return true;
    // la clé de l'éditeur elle-même (sinon une création « …\Software\Adobe » passerait dans le vrai registre)
    static const wchar_t *racines[] = { L"\\software\\adobe", L"\\software\\macromedia", L"\\software\\apple computer, inc.", L"\\software\\apple inc." };
    for (auto m : racines) {                         // la clé elle-même et TOUT ce qui est dessous
        size_t n = wcslen(m), k = p.find(m);
        if (k != std::wstring::npos && (k + n == p.size() || p[k + n] == L'\\')) return true;
    }
    return false;
}
// chemin réel d'une poignée de clé ouverte ailleurs (ex. la clé « AppDataLow » donnée par Windows au mode protégé d'IE) :
// demandé au noyau (NtQueryKey, KeyNameInformation), puis ramené à hkcu/hklm/hkcr
static std::wstring chemin_noyau(HKEY h) {
    typedef LONG (NTAPI *NQK)(HANDLE, int, PVOID, ULONG, PULONG);
    static NQK nqk = (NQK)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryKey");
    if (!nqk || !h) return L"";
    BYTE b[2048]; ULONG n = 0; if (nqk(h, 3 /*KeyNameInformation*/, b, sizeof(b) - 2, &n) != 0) return L"";
    ULONG lg = *(ULONG *)b; std::wstring s((wchar_t *)(b + 4), lg / 2); s = minus(s);
    const std::wstring mach = L"\\registry\\machine", user = L"\\registry\\user\\";
    if (s.rfind(mach, 0) == 0) return L"hklm" + s.substr(mach.size());
    if (s.rfind(user, 0) == 0) {
        std::wstring reste = s.substr(user.size()); size_t k = reste.find(L'\\');
        std::wstring sid = reste.substr(0, k), suite = k == std::wstring::npos ? L"" : reste.substr(k);
        if (sid.size() > 8 && sid.compare(sid.size() - 8, 8, L"_classes") == 0) return L"hkcr" + suite;
        return L"hkcu" + suite;
    }
    return L"";
}
static std::wstring chemin(HKEY parent, const std::wstring &sous) { Verrou vr(g_verrou_reg);     // "" si on ne sait pas
    auto it = g_poignees.find((ULONG_PTR)parent);
    if (it != g_poignees.end()) return normaliser(it->second + L"\\" + sous);
    std::wstring r = racine(parent);
    if (r.empty()) r = chemin_noyau(parent);
    return r.empty() ? L"" : normaliser(r + L"\\" + sous);
}
// fausses poignées multiples de 4, comme les vraies : une poignée au bit 0 levé est prise par Windows pour une clé de
// registre DISTANT (appel RPC) si jamais elle lui parvient
static HKEY fausse(const std::wstring &p) { Verrou vr(g_verrou_reg); ULONG_PTR h = g_prochaine; g_prochaine += 4; g_poignees[h] = p; return (HKEY)h; }
static const std::wstring *de_fausse(HKEY h) { Verrou vr(g_verrou_reg); auto it = g_poignees.find((ULONG_PTR)h); return it == g_poignees.end() ? nullptr : &it->second; }
static bool existe(const std::wstring &p) { Verrou vr(g_verrou_reg);
    if (g_reg.count(p)) return true;
    for (auto &k : g_reg) if (k.first.size() > p.size() && k.first.compare(0, p.size(), p) == 0 && k.first[p.size()] == L'\\') return true;
    return false;
}

// vrais points d'entrée
#define VRAI(dll, f) static decltype(&f) v_##f = (decltype(&f))GetProcAddress(LoadLibraryA(dll), #f)
VRAI("advapi32.dll", RegOpenKeyExW); VRAI("advapi32.dll", RegOpenKeyExA); VRAI("advapi32.dll", RegCreateKeyExW); VRAI("advapi32.dll", RegCreateKeyExA);
VRAI("advapi32.dll", RegOpenKeyW); VRAI("advapi32.dll", RegOpenKeyA); VRAI("advapi32.dll", RegCreateKeyW); VRAI("advapi32.dll", RegCreateKeyA);
VRAI("advapi32.dll", RegQueryValueExW); VRAI("advapi32.dll", RegQueryValueExA); VRAI("advapi32.dll", RegSetValueExW); VRAI("advapi32.dll", RegSetValueExA);
VRAI("advapi32.dll", RegCloseKey); VRAI("advapi32.dll", RegEnumKeyExW); VRAI("advapi32.dll", RegEnumKeyExA); VRAI("advapi32.dll", RegEnumValueW);
VRAI("advapi32.dll", RegEnumValueA); VRAI("advapi32.dll", RegDeleteValueW); VRAI("advapi32.dll", RegDeleteValueA); VRAI("advapi32.dll", RegFlushKey);
VRAI("advapi32.dll", RegDeleteKeyW); VRAI("advapi32.dll", RegDeleteKeyA);
VRAI("advapi32.dll", RegQueryInfoKeyW); VRAI("advapi32.dll", RegQueryInfoKeyA); VRAI("advapi32.dll", RegSetValueW); VRAI("advapi32.dll", RegSetValueA);
VRAI("advapi32.dll", RegQueryValueW); VRAI("advapi32.dll", RegQueryValueA);
VRAI("advapi32.dll", RegEnumKeyW); VRAI("advapi32.dll", RegEnumKeyA); VRAI("advapi32.dll", RegNotifyChangeKeyValue);
VRAI("ole32.dll", CoCreateInstance); VRAI("ole32.dll", CoGetClassObject); VRAI("ole32.dll", CoCreateInstanceEx);
VRAI("ole32.dll", CLSIDFromProgID); VRAI("ole32.dll", CLSIDFromProgIDEx);
VRAI("oleaut32.dll", LoadRegTypeLib);
VRAI("kernel32.dll", LoadLibraryW); VRAI("kernel32.dll", LoadLibraryA); VRAI("kernel32.dll", LoadLibraryExW); VRAI("kernel32.dll", LoadLibraryExA);
VRAI("kernel32.dll", GetProcAddress);
VRAI("kernel32.dll", CreateFileW); VRAI("kernel32.dll", CreateFileA); VRAI("kernel32.dll", GetFileAttributesW); VRAI("kernel32.dll", GetFileAttributesA);
VRAI("kernel32.dll", FindNextFileW); VRAI("kernel32.dll", FindNextFileA); VRAI("kernel32.dll", FindClose); VRAI("kernel32.dll", GetLongPathNameW); VRAI("kernel32.dll", GetShortPathNameW);
VRAI("kernel32.dll", FindFirstFileW); VRAI("kernel32.dll", FindFirstFileA); VRAI("kernel32.dll", GetSystemDirectoryW); VRAI("kernel32.dll", GetSystemDirectoryA);
VRAI("kernel32.dll", GetFileAttributesExW); VRAI("kernel32.dll", GetFileAttributesExA); VRAI("kernel32.dll", OpenFile);
VRAI("shell32.dll", SHCreateDirectoryExW); VRAI("shell32.dll", SHCreateDirectoryExA); VRAI("shell32.dll", SHGetFolderPathW); VRAI("shell32.dll", SHGetFolderPathA);
VRAI("version.dll", GetFileVersionInfoSizeW); VRAI("version.dll", GetFileVersionInfoW); VRAI("version.dll", GetFileVersionInfoSizeA); VRAI("version.dll", GetFileVersionInfoA);

static bool interessante(const std::wstring &p) {
    return p.find(L"adobe") != std::wstring::npos || p.find(L"macromedia") != std::wstring::npos || p.find(L"quicktime") != std::wstring::npos
        || p.find(L"apple") != std::wstring::npos || p.find(L"shockwave") != std::wstring::npos || p.find(L"director") != std::wstring::npos;
}
static LONG ouvrir(HKEY h, const std::wstring &sous, PHKEY r, bool creer, const wchar_t *qui, std::function<LONG()> vrai) { Verrou vr(g_verrou_reg);
    std::wstring p = chemin(h, sous);
    if (!p.empty() && virtuelle(p)) {
        if (!creer && !existe(p)) { journal(L"[reg virtuel] %s ABSENTE %s", qui, p.c_str()); return ERROR_FILE_NOT_FOUND; }
        if (creer) g_reg[p];
        *r = fausse(p); journal(L"[reg virtuel] %s %s", qui, p.c_str()); return ERROR_SUCCESS;
    }
    // le VRAI registre est en lecture seule pour les lecteurs isolés : une « création » ne fait qu'ouvrir une clé existante
    if (creer) {
        LONG e = v_RegOpenKeyExW(h, sous.c_str(), 0, KEY_READ, r);
        journal(L"[reg réel] création %s %s : %s", e == ERROR_SUCCESS ? L"d'une clé existante, ouverte en lecture" : L"REFUSÉE", p.empty() ? sous.c_str() : p.c_str(), e == ERROR_SUCCESS ? L"" : L"(lecture seule)");
        return e == ERROR_SUCCESS ? e : ERROR_ACCESS_DENIED;
    }
    LONG e = vrai();
    if (interessante(minus(sous))) journal(L"[reg réel] %s %s -> %ld", qui, p.empty() ? sous.c_str() : p.c_str(), e);
    return e;
}
static LONG WINAPI d_RegOpenKeyExW(HKEY h, LPCWSTR s, DWORD o, REGSAM m, PHKEY r) { return ouvrir(h, s ? s : L"", r, false, L"ouvre", [&] { return v_RegOpenKeyExW(h, s, o, m, r); }); }
static LONG WINAPI d_RegOpenKeyExA(HKEY h, LPCSTR s, DWORD o, REGSAM m, PHKEY r) { return ouvrir(h, large(s), r, false, L"ouvre", [&] { return v_RegOpenKeyExA(h, s, o, m, r); }); }
static LONG WINAPI d_RegOpenKeyW(HKEY h, LPCWSTR s, PHKEY r) { return ouvrir(h, s ? s : L"", r, false, L"ouvre", [&] { return v_RegOpenKeyW(h, s, r); }); }
static LONG WINAPI d_RegOpenKeyA(HKEY h, LPCSTR s, PHKEY r) { return ouvrir(h, large(s), r, false, L"ouvre", [&] { return v_RegOpenKeyA(h, s, r); }); }
static LONG WINAPI d_RegCreateKeyExW(HKEY h, LPCWSTR s, DWORD a, LPWSTR c, DWORD o, REGSAM m, const LPSECURITY_ATTRIBUTES sa, PHKEY r, LPDWORD d) {
    if (d) *d = REG_OPENED_EXISTING_KEY; return ouvrir(h, s ? s : L"", r, true, L"crée", [&] { return v_RegCreateKeyExW(h, s, a, c, o, m, sa, r, d); }); }
static LONG WINAPI d_RegCreateKeyExA(HKEY h, LPCSTR s, DWORD a, LPSTR c, DWORD o, REGSAM m, const LPSECURITY_ATTRIBUTES sa, PHKEY r, LPDWORD d) {
    if (d) *d = REG_OPENED_EXISTING_KEY; return ouvrir(h, large(s), r, true, L"crée", [&] { return v_RegCreateKeyExA(h, s, a, c, o, m, sa, r, d); }); }
static LONG WINAPI d_RegCreateKeyW(HKEY h, LPCWSTR s, PHKEY r) { return ouvrir(h, s ? s : L"", r, true, L"crée", [&] { return v_RegCreateKeyW(h, s, r); }); }
static LONG WINAPI d_RegCreateKeyA(HKEY h, LPCSTR s, PHKEY r) { return ouvrir(h, large(s), r, true, L"crée", [&] { return v_RegCreateKeyA(h, s, r); }); }

static LONG lire(const std::wstring &cle, const std::wstring &nom, LPDWORD type, LPBYTE data, LPDWORD cb, bool ansi) { Verrou vr(g_verrou_reg);
    auto k = g_reg.find(cle); std::wstring n = minus(nom);
    if (k == g_reg.end() || !k->second.count(n)) { journal(L"[reg virtuel] valeur absente %s : %s", cle.c_str(), nom.c_str()); return ERROR_FILE_NOT_FOUND; }
    Valeur v = k->second[n];
    if (ansi && (v.type == REG_SZ || v.type == REG_EXPAND_SZ)) {
        std::string a(v.octets.size(), '\0'); int m = WideCharToMultiByte(CP_ACP, 0, (wchar_t *)v.octets.data(), -1, &a[0], (int)a.size(), 0, 0);
        v.octets.assign(a.begin(), a.begin() + m);
    }
    journal(L"[reg virtuel] lit %s : %s", cle.c_str(), nom.c_str());
    if (type) *type = v.type;
    DWORD t = (DWORD)v.octets.size();
    if (data) { if (!cb || *cb < t) { if (cb) *cb = t; return ERROR_MORE_DATA; } memcpy(data, v.octets.data(), t); }
    if (cb) *cb = t; return ERROR_SUCCESS;
}
static LONG WINAPI d_RegQueryValueExW(HKEY h, LPCWSTR n, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD cb) {
    if (auto c = de_fausse(h)) return lire(*c, n ? n : L"", t, d, cb, false); return v_RegQueryValueExW(h, n, r, t, d, cb); }
static LONG WINAPI d_RegQueryValueExA(HKEY h, LPCSTR n, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD cb) {
    if (auto c = de_fausse(h)) return lire(*c, large(n), t, d, cb, true); return v_RegQueryValueExA(h, n, r, t, d, cb); }
static LONG ecrire(const std::wstring &cle, const std::wstring &nom, DWORD type, const BYTE *d, DWORD cb, bool ansi) { Verrou vr(g_verrou_reg);
    Valeur v; v.type = type;
    if (ansi && (type == REG_SZ || type == REG_EXPAND_SZ)) { std::wstring w = large((const char *)d); v.octets.resize((w.size() + 1) * 2); memcpy(v.octets.data(), w.c_str(), v.octets.size()); }
    else v.octets.assign(d, d + cb);
    g_reg[cle][minus(nom)] = v;
    std::wstring x;                                   // contenu, pour mesurer (chaîne lisible ou octets)
    if ((type == REG_SZ || type == REG_EXPAND_SZ) && v.octets.size() >= 2) x = L"\"" + std::wstring((wchar_t *)v.octets.data()) + L"\"";
    else if (type == REG_DWORD && v.octets.size() >= 4) x = L"dword " + std::to_wstring(*(DWORD *)v.octets.data());
    else for (size_t k = 0; k < v.octets.size() && k < 32; k++) { wchar_t h[4]; swprintf(h, 4, L"%02X", v.octets[k]); x += h; }
    journal(L"[reg virtuel] écrit %s : %s = %s (type %lu, gardé en mémoire)", cle.c_str(), nom.c_str(), x.c_str(), type); return ERROR_SUCCESS;
}
static LONG WINAPI d_RegSetValueExW(HKEY h, LPCWSTR n, DWORD r, DWORD t, const BYTE *d, DWORD cb) {
    if (auto c = de_fausse(h)) return ecrire(*c, n ? n : L"", t, d, cb, false); { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegSetValueExA(HKEY h, LPCSTR n, DWORD r, DWORD t, const BYTE *d, DWORD cb) {
    if (auto c = de_fausse(h)) return ecrire(*c, large(n), t, d, cb, true); { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegCloseKey(HKEY h) { if (de_fausse(h)) return ERROR_SUCCESS; return v_RegCloseKey(h); }
static LONG WINAPI d_RegFlushKey(HKEY h) { if (de_fausse(h)) return ERROR_SUCCESS; return v_RegFlushKey(h); }
static LONG WINAPI d_RegDeleteValueW(HKEY h, LPCWSTR n) { Verrou vr(g_verrou_reg); if (auto c = de_fausse(h)) { g_reg[*c].erase(minus(n ? n : L"")); return ERROR_SUCCESS; } { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegDeleteValueA(HKEY h, LPCSTR n) { Verrou vr(g_verrou_reg); if (auto c = de_fausse(h)) { g_reg[*c].erase(minus(large(n))); return ERROR_SUCCESS; } { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegDeleteKeyW(HKEY h, LPCWSTR s) { Verrou vr(g_verrou_reg); std::wstring p = chemin(h, s ? s : L""); if (!p.empty() && virtuelle(p)) { g_reg.erase(p); return ERROR_SUCCESS; } { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegDeleteKeyA(HKEY h, LPCSTR s) { Verrou vr(g_verrou_reg); std::wstring p = chemin(h, large(s)); if (!p.empty() && virtuelle(p)) { g_reg.erase(p); return ERROR_SUCCESS; } { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static std::vector<std::wstring> sous_cles(const std::wstring &p) { Verrou vr(g_verrou_reg);
    std::set<std::wstring> r;
    for (auto &k : g_reg) if (k.first.size() > p.size() + 1 && k.first.compare(0, p.size(), p) == 0 && k.first[p.size()] == L'\\') {
        std::wstring reste = k.first.substr(p.size() + 1); r.insert(reste.substr(0, reste.find(L'\\'))); }
    return std::vector<std::wstring>(r.begin(), r.end());
}
template <class C> static LONG copier_nom(const std::wstring &n, C *dst, LPDWORD cch) {
    if (!cch) return ERROR_INVALID_PARAMETER;
    if (*cch <= n.size()) { *cch = (DWORD)n.size() + 1; return ERROR_MORE_DATA; }
    if (sizeof(C) == 2) memcpy(dst, n.c_str(), (n.size() + 1) * 2);
    else WideCharToMultiByte(CP_ACP, 0, n.c_str(), -1, (char *)dst, *cch, 0, 0);
    *cch = (DWORD)n.size(); return ERROR_SUCCESS;
}
template <class C> static LONG enum_cle(HKEY h, DWORD i, C *n, LPDWORD cn) { Verrou vr(g_verrou_reg);
    auto v = sous_cles(*de_fausse(h)); if (i >= v.size()) return ERROR_NO_MORE_ITEMS;
    journal(L"[reg virtuel] énumère %s [%lu] = %s", de_fausse(h)->c_str(), i, v[i].c_str()); return copier_nom(v[i], n, cn);
}
template <class C> static LONG enum_val(HKEY h, DWORD i, C *n, LPDWORD cn, LPDWORD t, LPBYTE d, LPDWORD cb) { Verrou vr(g_verrou_reg);
    auto &vals = g_reg[*de_fausse(h)]; if (i >= vals.size()) return ERROR_NO_MORE_ITEMS;
    auto it = vals.begin(); std::advance(it, i);
    LONG e = copier_nom(it->first, n, cn); if (e) return e;
    return lire(*de_fausse(h), it->first, t, d, cb, sizeof(C) == 1);
}
static LONG WINAPI d_RegEnumKeyExW(HKEY h, DWORD i, LPWSTR n, LPDWORD cn, LPDWORD r, LPWSTR c, LPDWORD cc, PFILETIME f) {
    if (de_fausse(h)) return enum_cle(h, i, n, cn); return v_RegEnumKeyExW(h, i, n, cn, r, c, cc, f); }
static LONG WINAPI d_RegEnumKeyExA(HKEY h, DWORD i, LPSTR n, LPDWORD cn, LPDWORD r, LPSTR c, LPDWORD cc, PFILETIME f) {
    if (de_fausse(h)) return enum_cle(h, i, n, cn); return v_RegEnumKeyExA(h, i, n, cn, r, c, cc, f); }
static LONG WINAPI d_RegEnumValueW(HKEY h, DWORD i, LPWSTR n, LPDWORD cn, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD cb) {
    if (de_fausse(h)) return enum_val(h, i, n, cn, t, d, cb); return v_RegEnumValueW(h, i, n, cn, r, t, d, cb); }
static LONG WINAPI d_RegEnumValueA(HKEY h, DWORD i, LPSTR n, LPDWORD cn, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD cb) {
    if (de_fausse(h)) return enum_val(h, i, n, cn, t, d, cb); return v_RegEnumValueA(h, i, n, cn, r, t, d, cb); }
// anciennes énumérations (sans « Ex ») et surveillance de clé : une fausse poignée ne doit jamais atteindre Windows
static LONG WINAPI d_RegEnumKeyW(HKEY h, DWORD i, LPWSTR n, DWORD cn) { if (de_fausse(h)) { DWORD c = cn; return enum_cle(h, i, n, &c); } return v_RegEnumKeyW(h, i, n, cn); }
static LONG WINAPI d_RegEnumKeyA(HKEY h, DWORD i, LPSTR n, DWORD cn) { if (de_fausse(h)) { DWORD c = cn; return enum_cle(h, i, n, &c); } return v_RegEnumKeyA(h, i, n, cn); }
static LONG WINAPI d_RegNotifyChangeKeyValue(HKEY h, BOOL s, DWORD f, HANDLE e, BOOL a) {
    if (de_fausse(h)) { journal(L"[reg virtuel] surveillance de %s (rien ne changera)", de_fausse(h)->c_str()); return ERROR_SUCCESS; }
    return v_RegNotifyChangeKeyValue(h, s, f, e, a); }
static LONG info_cle(HKEY h, LPDWORD sc, LPDWORD msl, LPDWORD v, LPDWORD mvn, LPDWORD mvl, PFILETIME f) { Verrou vr(g_verrou_reg);
    const std::wstring &p = *de_fausse(h); auto sk = sous_cles(p); auto &vals = g_reg[p];
    DWORD a = 0, b = 0, c = 0; for (auto &x : sk) a = max(a, (DWORD)x.size());
    for (auto &x : vals) { b = max(b, (DWORD)x.first.size()); c = max(c, (DWORD)x.second.octets.size()); }
    if (sc) *sc = (DWORD)sk.size(); if (msl) *msl = a; if (v) *v = (DWORD)vals.size(); if (mvn) *mvn = b; if (mvl) *mvl = c;
    if (f) GetSystemTimeAsFileTime(f);
    journal(L"[reg virtuel] infos %s : %u sous-clés, %u valeurs", p.c_str(), (unsigned)sk.size(), (unsigned)vals.size()); return ERROR_SUCCESS;
}
static LONG WINAPI d_RegQueryInfoKeyW(HKEY h, LPWSTR cl, LPDWORD ccl, LPDWORD r, LPDWORD sc, LPDWORD msl, LPDWORD mcl, LPDWORD v, LPDWORD mvn, LPDWORD mvl, LPDWORD sd, PFILETIME f) {
    if (de_fausse(h)) { if (ccl) *ccl = 0; if (mcl) *mcl = 0; if (sd) *sd = 0; return info_cle(h, sc, msl, v, mvn, mvl, f); }
    return v_RegQueryInfoKeyW(h, cl, ccl, r, sc, msl, mcl, v, mvn, mvl, sd, f); }
static LONG WINAPI d_RegQueryInfoKeyA(HKEY h, LPSTR cl, LPDWORD ccl, LPDWORD r, LPDWORD sc, LPDWORD msl, LPDWORD mcl, LPDWORD v, LPDWORD mvn, LPDWORD mvl, LPDWORD sd, PFILETIME f) {
    if (de_fausse(h)) { if (ccl) *ccl = 0; if (mcl) *mcl = 0; if (sd) *sd = 0; return info_cle(h, sc, msl, v, mvn, mvl, f); }
    return v_RegQueryInfoKeyA(h, cl, ccl, r, sc, msl, mcl, v, mvn, mvl, sd, f); }
// anciennes API « valeur par défaut d'une sous-clé »
static LONG WINAPI d_RegSetValueW(HKEY h, LPCWSTR s, DWORD t, LPCWSTR d, DWORD cb) {
    std::wstring p = chemin(h, s ? s : L""); if (!p.empty() && virtuelle(p)) return ecrire(p, L"", REG_SZ, (const BYTE *)d, (DWORD)(wcslen(d) + 1) * 2, false);
    { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegSetValueA(HKEY h, LPCSTR s, DWORD t, LPCSTR d, DWORD cb) {
    std::wstring p = chemin(h, large(s)); if (!p.empty() && virtuelle(p)) return ecrire(p, L"", REG_SZ, (const BYTE *)d, (DWORD)strlen(d) + 1, true);
    { journal(L"[reg réel] ÉCRITURE REFUSÉE (lecture seule)"); return ERROR_ACCESS_DENIED; } }
static LONG WINAPI d_RegQueryValueW(HKEY h, LPCWSTR s, LPWSTR d, PLONG cb) {
    std::wstring p = chemin(h, s ? s : L""); if (!p.empty() && virtuelle(p)) { DWORD c = cb ? *cb : 0; LONG e = lire(p, L"", 0, (LPBYTE)d, d ? &c : &c, false); if (cb) *cb = c; return e; }
    return v_RegQueryValueW(h, s, d, cb); }
static LONG WINAPI d_RegQueryValueA(HKEY h, LPCSTR s, LPSTR d, PLONG cb) {
    std::wstring p = chemin(h, large(s)); if (!p.empty() && virtuelle(p)) { DWORD c = cb ? *cb : 0; LONG e = lire(p, L"", 0, (LPBYTE)d, &c, true); if (cb) *cb = c; return e; }
    return v_RegQueryValueA(h, s, d, cb); }

// ================================================================== fichiers : redirection System32\Adobe\… → notre dossier
// profil isolé de Shockwave/QuickTime (AppData, ProgramData) : dans les DONNÉES inscriptibles du lecteur (--donnees=, posé par
// le lecteur avant l'isolation) ; à défaut, à côté de l'exécutable (essais)
static std::wstring g_dossier_profil;
// PRÉFÉRENCES DES JEUX DES DISQUES (setPref de Director/Shockwave : scores, progression), rangées par Shockwave dans un
// dossier « Prefs » (MESURÉ : chaîne « Prefs\ » de dirapi.dll, Control.dll, Proj.dll) : --preferences=<dossier> (launcher :
// Documents\Enhanced Collection Saves\DVD\Préférences Shockwave, HPEC 2026-12-08) ; vide = comportement d'avant
static std::wstring g_dossier_prefs;
static std::wstring profil_base() {
    if (!g_dossier_profil.empty()) return g_dossier_profil;
    wchar_t e[MAX_PATH]; GetModuleFileNameW(0, e, MAX_PATH); std::wstring p = e; return p.substr(0, p.find_last_of(L'\\') + 1) + L"profil_shockwave\\";
}
static std::wstring rediriger(const std::wstring &f) {
    static std::wstring sys; if (sys.empty()) { wchar_t b[MAX_PATH]; v_GetSystemDirectoryW(b, MAX_PATH); sys = minus(b) + L"\\adobe\\"; }
    if (f.rfind(L"\\\\?\\", 0) == 0) { std::wstring r = rediriger(f.substr(4)); return r == f.substr(4) ? f : L"\\\\?\\" + r; }
    std::wstring m = minus(f);
    if (!g_dossier_prefs.empty()) {                              // le dossier « Prefs » (où qu'il soit) → sauvegardes du joueur
        size_t k = m.find(L"\\prefs\\");
        if (k != std::wstring::npos) { std::wstring r = g_dossier_prefs + f.substr(k + 7); journal(L"[fichier] préférence %s -> %s", f.c_str(), r.c_str()); return r; }
        if (m.size() > 6 && !m.compare(m.size() - 6, 6, L"\\prefs")) return g_dossier_prefs.substr(0, g_dossier_prefs.size() - 1);
    }
    static std::wstring appdata, profil;
    if (appdata.empty()) { wchar_t b[MAX_PATH]; GetEnvironmentVariableW(L"USERPROFILE", b, MAX_PATH); appdata = minus(b) + L"\\appdata\\";
        profil = profil_base(); }
    if (m.rfind(appdata, 0) == 0) {
        std::wstring reste = m.substr(appdata.size());          // locallow\adobe\..., roaming\macromedia\...
        size_t s1 = reste.find(L'\\'); std::wstring editeur = s1 == std::wstring::npos ? L"" : reste.substr(s1 + 1, reste.find(L'\\', s1 + 1) - s1 - 1);
        if (editeur == L"adobe" || editeur == L"macromedia" || editeur == L"apple computer" || editeur == L"apple") { std::wstring r = profil + f.substr(appdata.size()); journal(L"[fichier] profil redirigé %s -> %s", f.c_str(), r.c_str()); return r; }
    }
    if (!g_qt.empty()) {                                          // System32\QuickTime*.q* et System32\QuickTime\…
        std::wstring s32 = sys.substr(0, sys.size() - 6);          // « …\system32\ »
        if (m.rfind(s32 + L"quicktime\\", 0) == 0) { std::wstring r = g_qt + L"Program Files\\QuickTime\\QTSystem\\" + f.substr(s32.size() + 10); journal(L"[fichier] redirigé %s -> %s", f.c_str(), r.c_str()); return r; }
        // le dossier lui-même (QuickTime le cherche pour remettre ses chemins en noms longs ; absent, il recommence sans fin)
        if (m == s32 + L"quicktime") { std::wstring r = g_qt + L"Program Files\\QuickTime\\QTSystem"; journal(L"[fichier] redirigé %s -> %s", f.c_str(), r.c_str()); return r; }
        if (m == s32 + L"quicktime.qts" || m == s32 + L"quicktimevr.qtx") { std::wstring r = g_qt + L"SYSTEM32\\" + f.substr(s32.size()); journal(L"[fichier] redirigé %s -> %s", f.c_str(), r.c_str()); return r; }
    }
    if (m.rfind(sys, 0) == 0) { std::wstring r = g_racine + f.substr(sys.size()); journal(L"[fichier] redirigé %s -> %s", f.c_str(), r.c_str()); return r; }
    return f;
}
static std::string rediriger(const char *f) {
    std::wstring w = rediriger(large(f)); char b[2048]; WideCharToMultiByte(CP_ACP, 0, w.c_str(), -1, b, 2048, 0, 0); return b;
}
// ================================================================== MÉMOIRE DES RECHERCHES DE FICHIERS (2026-12-19, HPEC :
// « le passage au côté DVD-ROM met beaucoup de temps »). Mesuré sur HP4 : 9 341 FindFirstFile pour ouvrir UN menu (3,6 s sur
// 7,3), dont 808 fois chacun des dix dossiers du chemin de QuickTime : il remet ses chemins courts en noms longs, morceau par
// morceau, à chaque composant. Nos composants ne changent jamais pendant une session : une recherche SANS joker qui a réussi
// sur eux (ou sur un dossier qui y mène) est retenue, et les suivantes sont servies de mémoire. Rien d'autre n'est retenu
// (ni les échecs, ni le profil, ni les fichiers des disques, ni les sauvegardes).
static Section g_verrou_fichiers;
static std::map<std::wstring, WIN32_FIND_DATAW> g_trouves_w; static std::map<std::wstring, WIN32_FIND_DATAA> g_trouves_a;
static std::map<std::wstring, DWORD> g_attributs; static std::map<std::wstring, std::wstring> g_noms_longs, g_noms_courts;
static std::set<HANDLE> g_recherches_servies; static ULONG_PTR g_prochaine_recherche = 0x7EB10000;
static bool composant_fixe(const std::wstring &m) {             // m en minuscules, sans joker ; à appeler sous g_verrou_fichiers
    static std::vector<std::wstring> racines; static size_t vues = 0;
    if (vues != g_racine.size() + g_qt.size() + g_aas.size()) {
        vues = g_racine.size() + g_qt.size() + g_aas.size(); racines.clear();
        for (auto *r : { &g_racine, &g_qt, &g_aas }) if (!r->empty()) {
            std::wstring l = *r; while (!l.empty() && l.back() == L'\\') l.pop_back(); wchar_t c[1024] = L"";
            racines.push_back(minus(l)); if (v_GetShortPathNameW(l.c_str(), c, 1024)) racines.push_back(minus(c));
        }
    }
    if (m.empty() || m.back() == L'\\' || m.find_first_of(L"*?") != std::wstring::npos) return false;
    for (auto &r : racines) if (m == r || (m.size() > r.size() && m[r.size()] == L'\\' && !m.compare(0, r.size(), r)) || (r.size() > m.size() && r[m.size()] == L'\\' && !r.compare(0, m.size(), m))) return true;
    return false;
}
static HANDLE recherche_servie() { HANDLE h = (HANDLE)(g_prochaine_recherche += 4); g_recherches_servies.insert(h); return h; }   // fausse poignée : une seule réponse, refermée par d_FindClose
static BOOL WINAPI d_FindClose(HANDLE h) { { Verrou v(g_verrou_fichiers); if (g_recherches_servies.erase(h)) return TRUE; } return v_FindClose(h); }
static bool servie(HANDLE h) { Verrou v(g_verrou_fichiers); return g_recherches_servies.count(h) > 0; }
static BOOL WINAPI d_FindNextFileW(HANDLE h, LPWIN32_FIND_DATAW d) { if (servie(h)) { SetLastError(ERROR_NO_MORE_FILES); return FALSE; } return v_FindNextFileW(h, d); }
static BOOL WINAPI d_FindNextFileA(HANDLE h, LPWIN32_FIND_DATAA d) { if (servie(h)) { SetLastError(ERROR_NO_MORE_FILES); return FALSE; } return v_FindNextFileA(h, d); }
static DWORD attributs_de(const std::wstring &f) {
    std::wstring m = minus(f); { Verrou v(g_verrou_fichiers); auto i = g_attributs.find(m); if (i != g_attributs.end()) return i->second; }
    DWORD r = v_GetFileAttributesW(f.c_str());
    if (r != INVALID_FILE_ATTRIBUTES) { Verrou v(g_verrou_fichiers); if (composant_fixe(m)) g_attributs[m] = r; }
    return r;
}
// noms courts ↔ longs : mêmes chemins, mêmes réponses (n = place, comme Windows : taille nécessaire si elle manque)
static DWORD rendre_nom(const std::wstring &r, LPWSTR b, DWORD n) { if (n < r.size() + 1) return (DWORD)r.size() + 1; wcscpy_s(b, n, r.c_str()); return (DWORD)r.size(); }
static DWORD WINAPI d_GetLongPathNameW(LPCWSTR f, LPWSTR b, DWORD n) {
    std::wstring m = minus(f ? f : L""); { Verrou v(g_verrou_fichiers); auto i = g_noms_longs.find(m); if (i != g_noms_longs.end() && b) return rendre_nom(i->second, b, n); }
    DWORD r = v_GetLongPathNameW(f, b, n); if (r && b && r < n) { Verrou v(g_verrou_fichiers); if (composant_fixe(m)) g_noms_longs[m] = b; } return r;
}
static DWORD WINAPI d_GetShortPathNameW(LPCWSTR f, LPWSTR b, DWORD n) {
    std::wstring m = minus(f ? f : L""); { Verrou v(g_verrou_fichiers); auto i = g_noms_courts.find(m); if (i != g_noms_courts.end() && b) return rendre_nom(i->second, b, n); }
    DWORD r = v_GetShortPathNameW(f, b, n); if (r && b && r < n) { Verrou v(g_verrou_fichiers); if (composant_fixe(m)) g_noms_courts[m] = b; } return r;
}
static DWORD nom_ansi(DWORD(WINAPI *f)(LPCWSTR, LPWSTR, DWORD), LPCSTR e, LPSTR b, DWORD n) {
    if (!e) return f(0, 0, 0); wchar_t w[2048]; DWORD r = f(large(e).c_str(), w, 2048); if (!r || r >= 2048) return r;
    int t = WideCharToMultiByte(CP_ACP, 0, w, -1, 0, 0, 0, 0); if (!b || (int)n < t) return t; WideCharToMultiByte(CP_ACP, 0, w, -1, b, n, 0, 0); return t - 1;
}
static DWORD WINAPI d_GetLongPathNameA(LPCSTR f, LPSTR b, DWORD n) { return nom_ansi(d_GetLongPathNameW, f, b, n); }
static DWORD WINAPI d_GetShortPathNameA(LPCSTR f, LPSTR b, DWORD n) { return nom_ansi(d_GetShortPathNameW, f, b, n); }
// ================================================================== fichiers : journal seulement (on veut savoir où il cherche)
static bool appel_xtra_dvd(void *retour);
static std::string chemin_xtra(const std::string &f, bool ecrire, bool &refus);
static HANDLE WINAPI d_CreateFileW(LPCWSTR f, DWORD a, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD fl, HANDLE t) {
    std::wstring g = rediriger(f ? f : L""); f = g.c_str(); HANDLE h = v_CreateFileW(f, a, sh, sa, c, fl, t); journal(L"[fichier] ouvre %s -> %s", f, h == INVALID_HANDLE_VALUE ? L"ÉCHEC" : L"ok"); return h; }
static HANDLE WINAPI d_CreateFileA(LPCSTR f, DWORD a, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD fl, HANDLE t) {
    std::string g = rediriger(f);
    if (appel_xtra_dvd(_ReturnAddress())) {
        bool refus; g = chemin_xtra(g, (a & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA | DELETE)) || c == CREATE_ALWAYS || c == CREATE_NEW || c == TRUNCATE_EXISTING, refus);
        if (refus) { SetLastError(ERROR_ACCESS_DENIED); return INVALID_HANDLE_VALUE; }
    }
    f = g.c_str(); HANDLE h = v_CreateFileA(f, a, sh, sa, c, fl, t); journal(L"[fichier] ouvre %S -> %s", f, h == INVALID_HANDLE_VALUE ? L"ÉCHEC" : L"ok"); return h; }
static DWORD WINAPI d_GetFileAttributesW(LPCWSTR f) { std::wstring g = rediriger(f ? f : L""); f = g.c_str(); DWORD r = attributs_de(g); journal(L"[fichier] attributs %s -> %s", f, r == INVALID_FILE_ATTRIBUTES ? L"absent" : L"présent"); return r; }
static DWORD WINAPI d_GetFileAttributesA(LPCSTR f) { std::string g = rediriger(f); if (appel_xtra_dvd(_ReturnAddress())) { bool r; g = chemin_xtra(g, false, r); } f = g.c_str(); DWORD r = attributs_de(large(f)); journal(L"[fichier] attributs %S -> %s", f, r == INVALID_FILE_ATTRIBUTES ? L"absent" : L"présent"); return r; }
static BOOL WINAPI d_GetFileAttributesExW(LPCWSTR f, GET_FILEEX_INFO_LEVELS l, LPVOID i) { std::wstring g = rediriger(f ? f : L""); f = g.c_str(); BOOL r = v_GetFileAttributesExW(f, l, i); journal(L"[fichier] attributsEx %s -> %d", f, r); return r; }
static BOOL WINAPI d_GetFileAttributesExA(LPCSTR f, GET_FILEEX_INFO_LEVELS l, LPVOID i) { std::string g = rediriger(f); f = g.c_str(); BOOL r = v_GetFileAttributesExA(f, l, i); journal(L"[fichier] attributsEx %S -> %d", f, r); return r; }
// OpenFile : ancienne fonction (16 bits) encore employée par le testeur de QuickTime pour vérifier ses fichiers
// ================================================================== Xtras DES DISQUES (Shockwave\Xtras\DVD\)
// Les projecteurs des DVD embarquaient leurs Xtras (FileIO du Rappeltout de HP1…). Shockwave ne laisse un film utiliser
// une Xtra que si elle se déclare « safeForShockwave » ; une Xtra de 2002 ne le fait pas. Celles que NOUS avons rangées
// dans Xtras\DVD\ (sorties du disque par nos outils) sont adoptées : à leur enregistrement, on ajoute la déclaration,
// comme les Xtras de Shockwave le font (mesuré dans Netlingo : entrée->Put(6 = booléen, &1, 1, "safeForShockwave")) —
// et elles restent ISOLÉES : leurs fichiers passent par une surcouche de sauvegarde (rien n'est écrit sur le disque
// d'origine ni hors du dossier de sauvegarde), et aucune boîte de dialogue de fichiers.
static std::set<HMODULE> g_xtras_dvd;                       // modules chargés depuis Xtras\DVD (dossier)
static std::wstring g_dossier_film, g_sauvegardes;
// PROJECTEUR Director hébergé (--projecteur=) : son moteur (Proj.dll, DIRAPI, IML32, extrait par extraire_moteur.py) relit
// le projecteur COMME DONNÉES (films et Xtras embarqués) ; il demande pour cela le nom de « son » exécutable, qu'on lui
// donne ; ses Xtras sont décompressées dans NOTRE dossier temporaire (dans le moteur) ; tout ce qu'il écrit ailleurs passe
// par la surcouche de sauvegarde (comme les Xtras des disques)
static std::string g_projecteur; static std::wstring g_moteur, g_temp_isole;
// moteur Director hébergé : son dossier, et son dossier temporaire (où Proj.dll décompresse les Xtras du projecteur ; dans les
// données inscriptibles, hors du moteur quand celui-ci est sous Program Files, en lecture seule)
static bool dans_moteur(const std::wstring &p) { std::wstring m = minus(p); return (!g_moteur.empty() && m.rfind(minus(g_moteur), 0) == 0) || (!g_temp_isole.empty() && m.rfind(minus(g_temp_isole), 0) == 0); }
static bool appel_xtra_dvd(void *retour) {
    HMODULE m = 0; if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)retour, &m)) return false;
    Verrou v(g_verrou_mod); return g_xtras_dvd.count(m) > 0;
}
// chemin vu par une Xtra de disque -> chemin réel : écriture dans la sauvegarde ; lecture : sauvegarde si elle existe
static std::string surcouche(const std::string &f, bool ecrire, bool &refus) {
    refus = false;
    if (g_dossier_film.empty() || g_sauvegardes.empty()) { refus = ecrire; return f; }
    char plein[MAX_PATH * 2]; if (!GetFullPathNameA(f.c_str(), sizeof plein, plein, 0)) { refus = ecrire; return f; }
    std::wstring w = large(plein), base = minus(g_dossier_film);
    if (!g_temp_isole.empty() && minus(w).rfind(minus(g_temp_isole), 0) == 0) return plein;   // notre dossier temporaire : libre
    if (minus(w).rfind(base, 0) != 0) { refus = ecrire; return plein; }          // hors du dossier du film : lecture seule
    std::wstring rel = w.substr(base.size()), s = g_sauvegardes + rel;
    if (ecrire) {
        size_t k = s.find_last_of(L'\\'); if (k != std::wstring::npos) SHCreateDirectoryExW(0, s.substr(0, k).c_str(), 0);
        // copie sur écriture : un fichier existant ouvert en écriture (lecture-écriture, ajout…) est d'abord recopié dans
        // la sauvegarde, où se font toutes les modifications ; l'original n'est jamais touché
        if (GetFileAttributesW(s.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(w.c_str()) != INVALID_FILE_ATTRIBUTES)
            journal(L"[Xtra du disque] copie sur écriture %s -> %d", rel.c_str(), CopyFileW(w.c_str(), s.c_str(), TRUE));
    }
    else if (GetFileAttributesW(s.c_str()) == INVALID_FILE_ATTRIBUTES) return plein;
    int n = WideCharToMultiByte(CP_ACP, 0, s.c_str(), -1, 0, 0, 0, 0); std::string r(n, 0); WideCharToMultiByte(CP_ACP, 0, s.c_str(), -1, &r[0], n, 0, 0); r.resize(n - 1);
    return r;
}
// chemin vu par une Xtra de disque -> chemin réel. Dans le projecteur d'origine, « the moviePath » valait le dossier du
// film ; sous Shockwave il est vide (mesuré : FileIO demande « /data/remember.txt ») : un chemin sans lecteur est donc
// rapporté au dossier du film (adresse « file: » convertie), puis passe par la surcouche de sauvegarde.
static std::string chemin_xtra(const std::string &f, bool ecrire, bool &refus) {
    std::string q = f;
    if (_strnicmp(q.c_str(), "file:", 5) == 0) { char c[MAX_PATH * 2]; DWORD n = sizeof c; if (SUCCEEDED(PathCreateFromUrlA(q.c_str(), c, &n, 0))) q = c; }
    bool absolu = (q.size() > 1 && q[1] == ':') || q.rfind("\\\\", 0) == 0;
    if (!absolu && !g_dossier_film.empty()) {
        size_t k = q.find_first_not_of("/\\"); q = k == std::string::npos ? "" : q.substr(k);
        int n = WideCharToMultiByte(CP_ACP, 0, g_dossier_film.c_str(), -1, 0, 0, 0, 0); std::string d(n, 0); WideCharToMultiByte(CP_ACP, 0, g_dossier_film.c_str(), -1, &d[0], n, 0, 0); d.resize(n - 1);
        q = d + q;
    }
    for (auto &c : q) if (c == '/') c = '\\';
    std::string r = surcouche(q, ecrire, refus);
    journal(L"[Xtra du disque] %s « %S » -> %S%s", ecrire ? L"écrit" : L"lit", f.c_str(), r.c_str(), refus ? L" (REFUSÉ : hors du dossier du film)" : L"");
    return r;
}
static HFILE WINAPI d_OpenFile(LPCSTR f, LPOFSTRUCT o, UINT s) {
    std::string g = rediriger(f);
    bool ecrire = (s & (OF_CREATE | OF_WRITE | OF_READWRITE | OF_DELETE)) != 0;
    if (appel_xtra_dvd(_ReturnAddress())) {
        bool refus; std::string h = chemin_xtra(g, ecrire, refus);
        if (refus) { journal(L"[Xtra du disque] écriture REFUSÉE hors du dossier du film : %S", g.c_str()); if (o) { memset(o, 0, sizeof(*o)); o->cBytes = sizeof(*o); o->nErrCode = ERROR_ACCESS_DENIED; } SetLastError(ERROR_ACCESS_DENIED); return HFILE_ERROR; }
        g = h;
    }
    // OpenFile n'accepte que 128 caractères (OFS_MAXPATHNAME) : nos dossiers sont plus profonds que l'installation
    // d'origine ; au-delà, on fait ce que fait OpenFile (Win32 : le HFILE est un handle de fichier) avec CreateFile
    if (g.size() >= OFS_MAXPATHNAME) {
        HFILE r = HFILE_ERROR; DWORD err = 0;
        if (s & OF_EXIST) { DWORD a = GetFileAttributesA(g.c_str()); r = (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : HFILE_ERROR; if (r == HFILE_ERROR) err = ERROR_FILE_NOT_FOUND; }
        else if (s & OF_DELETE) { r = DeleteFileA(g.c_str()) ? 1 : HFILE_ERROR; if (r == HFILE_ERROR) err = GetLastError(); }
        else {
            DWORD acces = (s & OF_READWRITE) ? GENERIC_READ | GENERIC_WRITE : (s & OF_WRITE) ? GENERIC_WRITE : GENERIC_READ;
            DWORD partage = (s & OF_SHARE_EXCLUSIVE) ? 0 : (s & OF_SHARE_DENY_WRITE) ? FILE_SHARE_READ : (s & OF_SHARE_DENY_READ) ? FILE_SHARE_WRITE : FILE_SHARE_READ | FILE_SHARE_WRITE;
            HANDLE h = CreateFileA(g.c_str(), acces, partage, 0, (s & OF_CREATE) ? CREATE_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
            if (h == INVALID_HANDLE_VALUE) err = GetLastError(); else r = (HFILE)(INT_PTR)h;
        }
        if (o) { memset(o, 0, sizeof(*o)); o->cBytes = sizeof(*o); o->fFixedDisk = 1; strncpy_s(o->szPathName, f ? f : "", _TRUNCATE); o->nErrCode = (WORD)err; }
        if (err) SetLastError(err);
        journal(L"[fichier] OpenFile (chemin long) %S (0x%X) -> %d", g.c_str(), s, r); return r;
    }
    HFILE r = v_OpenFile(g.c_str(), o, s); journal(L"[fichier] OpenFile %S (0x%X) -> %d", g.c_str(), s, r); return r;
}
// le projecteur hébergé : « quel est mon exécutable ? » -> le projecteur (relu comme données) ; dossier temporaire = le nôtre
static DWORD WINAPI d_GetModuleFileNameA(HMODULE h, LPSTR b, DWORD n) {
    if ((!h || h == GetModuleHandleW(0)) && !g_projecteur.empty() && b && n) { strncpy_s(b, n, g_projecteur.c_str(), _TRUNCATE); DWORD l = (DWORD)strlen(b); journal(L"[projecteur] son exécutable -> %S", b); return l; }
    return GetModuleFileNameA(h, b, n);
}
static DWORD WINAPI d_GetModuleFileNameW(HMODULE h, LPWSTR b, DWORD n) {
    if ((!h || h == GetModuleHandleW(0)) && !g_projecteur.empty() && b && n) { std::wstring w = large(g_projecteur.c_str()); wcsncpy_s(b, n, w.c_str(), _TRUNCATE); return (DWORD)wcslen(b); }
    return GetModuleFileNameW(h, b, n);
}
static DWORD WINAPI d_GetTempPathA(DWORD n, LPSTR b) {
    if (g_temp_isole.empty()) return GetTempPathA(n, b);
    int l = WideCharToMultiByte(CP_ACP, 0, g_temp_isole.c_str(), -1, 0, 0, 0, 0);
    if (!b || n < (DWORD)l) return l;
    WideCharToMultiByte(CP_ACP, 0, g_temp_isole.c_str(), -1, b, n, 0, 0); return l - 1;
}
static DWORD WINAPI d_GetTempPathW(DWORD n, LPWSTR b) {
    if (g_temp_isole.empty()) return GetTempPathW(n, b);
    if (!b || n <= g_temp_isole.size()) return (DWORD)g_temp_isole.size() + 1;
    wcscpy_s(b, n, g_temp_isole.c_str()); return (DWORD)g_temp_isole.size();
}
// boîtes « Ouvrir / Enregistrer sous » : jamais (pas de fenêtre modale, pas de choix de fichier hors de la sauvegarde)
static BOOL WINAPI d_GetOpenFileNameA(LPOPENFILENAMEA) { journal(L"[boîte NON affichée] Ouvrir un fichier"); return FALSE; }
static BOOL WINAPI d_GetSaveFileNameA(LPOPENFILENAMEA) { journal(L"[boîte NON affichée] Enregistrer sous"); return FALSE; }
static BOOL WINAPI d_GetOpenFileNameW(LPOPENFILENAMEW) { journal(L"[boîte NON affichée] Ouvrir un fichier"); return FALSE; }
static BOOL WINAPI d_GetSaveFileNameW(LPOPENFILENAMEW) { journal(L"[boîte NON affichée] Enregistrer sous"); return FALSE; }
// enregistrement MOA : DllGetInterface(pObj, pClassID, pIID, ppInterface) de l'Xtra ; si l'interface rendue est
// IMoaRegister (QueryInterface, AddRef, Release, Register), sa méthode Register est enveloppée ; pendant l'appel, la méthode
// AddRegistryEntry du cache (+0x1C) l'est aussi, et l'entrée créée reçoit Put(6, &1, 1, "safeForShockwave") (+0x18).
static const GUID IID_IMoaRegister_ = { 0xAC3E7803, 0x0002, 0x8FE5, { 0x00, 0x00, 0x08, 0x00, 0x07, 0x16, 0x0D, 0xC3 } };
typedef long (__stdcall *AJOUT)(void *cache, void *dict, const void *clsid, const void *iid, void **entree);
typedef long (__stdcall *REGISTER)(void *moi, void *cache, void *dict);
typedef long (__stdcall *PUT)(void *entree, long type, const void *donnees, long taille, const char *cle);
static AJOUT g_ajout_vrai = nullptr;
static long __stdcall ajout_sur(void *cache, void *dict, const void *clsid, const void *iid, void **entree) {
    long r = g_ajout_vrai(cache, dict, clsid, iid, entree);
    if (r == 0 && entree && *entree) {
        unsigned char un = 1; long r2 = ((PUT)(*(void ***)*entree)[6])(*entree, 6, &un, 1, "safeForShockwave");
        journal(L"[Xtra du disque] déclarée sûre pour Shockwave -> 0x%08lX", r2);
    }
    return r;
}
static std::map<void **, REGISTER> g_register_vrais;      // table de méthodes -> Register d'origine
static long __stdcall register_sur(void *moi, void *cache, void *dict) {
    REGISTER vrai; { Verrou v(g_verrou_mod); vrai = g_register_vrais[*(void ***)moi]; }
    void **vt = *(void ***)cache; DWORD a; VirtualProtect(&vt[7], sizeof(void *), PAGE_READWRITE, &a);
    g_ajout_vrai = (AJOUT)vt[7]; vt[7] = (void *)ajout_sur;
    long r = vrai(moi, cache, dict);
    vt[7] = (void *)g_ajout_vrai; VirtualProtect(&vt[7], sizeof(void *), a, &a);
    journal(L"[Xtra du disque] Register -> 0x%08lX", r); return r;
}
typedef long (__stdcall *DGI)(void *, const void *, const GUID *, void **);
static DGI g_dgi_vrais[8];
template <int N> static long __stdcall dgi_sur(void *obj, const void *clsid, const GUID *iid, void **pp) {
    long r = g_dgi_vrais[N](obj, clsid, iid, pp);
    if (r == 0 && iid && *iid == IID_IMoaRegister_ && pp && *pp) {
        void **vt = *(void ***)*pp; Verrou v(g_verrou_mod);
        if (!g_register_vrais.count(vt) && vt[3] != (void *)register_sur) {
            g_register_vrais[vt] = (REGISTER)vt[3]; DWORD a; VirtualProtect(&vt[3], sizeof(void *), PAGE_READWRITE, &a); vt[3] = (void *)register_sur; VirtualProtect(&vt[3], sizeof(void *), a, &a);
            journal(L"[Xtra du disque] IMoaRegister enveloppé");
        }
    }
    return r;
}
static void *dgi_pour(void *vrai) {
    static void *enveloppes[8] = { (void *)dgi_sur<0>, (void *)dgi_sur<1>, (void *)dgi_sur<2>, (void *)dgi_sur<3>, (void *)dgi_sur<4>, (void *)dgi_sur<5>, (void *)dgi_sur<6>, (void *)dgi_sur<7> };
    Verrou v(g_verrou_mod);
    for (int i = 0; i < 8; i++) if (g_dgi_vrais[i] == (DGI)vrai) return enveloppes[i];
    for (int i = 0; i < 8; i++) if (!g_dgi_vrais[i]) { g_dgi_vrais[i] = (DGI)vrai; return enveloppes[i]; }
    return vrai;
}
static std::wstring guid(REFCLSID c);
static HRESULT servir(REFCLSID c, REFIID i, void **p, bool imitations = true);
// ================================================================== RIEN NE SORT : réseau refusé aux lecteurs isolés
// (en plus du mode hors ligne de WinInet posé pour tout le processus, et du gestionnaire de sécurité du lecteur)
static bool adresse_reseau(const std::wstring &u) {
    std::wstring m = minus(u); return m.rfind(L"http:", 0) == 0 || m.rfind(L"https:", 0) == 0 || m.rfind(L"ftp:", 0) == 0 || m.rfind(L"//", 0) == 0 || m.rfind(L"mms:", 0) == 0 || m.rfind(L"rtsp:", 0) == 0;
}
static HINTERNET WINAPI d_InternetConnectW(HINTERNET, LPCWSTR h, INTERNET_PORT, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD_PTR) { journal(L"[RÉSEAU REFUSÉ] InternetConnect %s", h ? h : L""); SetLastError(ERROR_INTERNET_DISCONNECTED); return 0; }
static HINTERNET WINAPI d_InternetConnectA(HINTERNET, LPCSTR h, INTERNET_PORT, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR) { journal(L"[RÉSEAU REFUSÉ] InternetConnect %S", h ? h : ""); SetLastError(ERROR_INTERNET_DISCONNECTED); return 0; }
VRAI("wininet.dll", InternetOpenUrlW); VRAI("wininet.dll", InternetOpenUrlA);
static HINTERNET WINAPI d_InternetOpenUrlW(HINTERNET i, LPCWSTR u, LPCWSTR hd, DWORD l, DWORD f, DWORD_PTR c) {
    if (u && adresse_reseau(u)) { journal(L"[RÉSEAU REFUSÉ] InternetOpenUrl %s", u); SetLastError(ERROR_INTERNET_DISCONNECTED); return 0; }
    return v_InternetOpenUrlW(i, u, hd, l, f, c); }
static HINTERNET WINAPI d_InternetOpenUrlA(HINTERNET i, LPCSTR u, LPCSTR hd, DWORD l, DWORD f, DWORD_PTR c) {
    if (u && adresse_reseau(large(u))) { journal(L"[RÉSEAU REFUSÉ] InternetOpenUrl %S", u); SetLastError(ERROR_INTERNET_DISCONNECTED); return 0; }
    return v_InternetOpenUrlA(i, u, hd, l, f, c); }
VRAI("urlmon.dll", URLDownloadToFileW); VRAI("urlmon.dll", URLDownloadToFileA); VRAI("urlmon.dll", URLOpenStreamW); VRAI("urlmon.dll", URLOpenStreamA);
VRAI("urlmon.dll", URLOpenBlockingStreamW); VRAI("urlmon.dll", URLOpenBlockingStreamA); VRAI("urlmon.dll", URLDownloadToCacheFileW); VRAI("urlmon.dll", URLDownloadToCacheFileA);
#define REFUS_URL_W(f, appel) if (u && adresse_reseau(u)) { journal(L"[RÉSEAU REFUSÉ] " L#f L" %s", u); return INET_E_CONNECTION_TIMEOUT; } return appel;
#define REFUS_URL_A(f, appel) if (u && adresse_reseau(large(u))) { journal(L"[RÉSEAU REFUSÉ] " L#f L" %S", u); return INET_E_CONNECTION_TIMEOUT; } return appel;
static HRESULT WINAPI d_URLDownloadToFileW(LPUNKNOWN c, LPCWSTR u, LPCWSTR f, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_W(URLDownloadToFile, v_URLDownloadToFileW(c, u, f, r, b)) }
static HRESULT WINAPI d_URLDownloadToFileA(LPUNKNOWN c, LPCSTR u, LPCSTR f, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_A(URLDownloadToFile, v_URLDownloadToFileA(c, u, f, r, b)) }
static HRESULT WINAPI d_URLOpenStreamW(LPUNKNOWN c, LPCWSTR u, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_W(URLOpenStream, v_URLOpenStreamW(c, u, r, b)) }
static HRESULT WINAPI d_URLOpenStreamA(LPUNKNOWN c, LPCSTR u, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_A(URLOpenStream, v_URLOpenStreamA(c, u, r, b)) }
static HRESULT WINAPI d_URLOpenBlockingStreamW(LPUNKNOWN c, LPCWSTR u, LPSTREAM *s, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_W(URLOpenBlockingStream, v_URLOpenBlockingStreamW(c, u, s, r, b)) }
static HRESULT WINAPI d_URLOpenBlockingStreamA(LPUNKNOWN c, LPCSTR u, LPSTREAM *s, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_A(URLOpenBlockingStream, v_URLOpenBlockingStreamA(c, u, s, r, b)) }
static HRESULT WINAPI d_URLDownloadToCacheFileW(LPUNKNOWN c, LPCWSTR u, LPWSTR f, DWORD n, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_W(URLDownloadToCacheFile, v_URLDownloadToCacheFileW(c, u, f, n, r, b)) }
static HRESULT WINAPI d_URLDownloadToCacheFileA(LPUNKNOWN c, LPCSTR u, LPSTR f, DWORD n, DWORD r, LPBINDSTATUSCALLBACK b) { REFUS_URL_A(URLDownloadToCacheFile, v_URLDownloadToCacheFileA(c, u, f, n, r, b)) }
// AUCUN programme lancé par Shockwave ou QuickTime (assistants, mises à jour, réglages : SwInit, SwHelper, SWDNLD…) :
// un programme lancé ne serait plus isolé (registre, réseau)
static BOOL WINAPI d_CreateProcessW(LPCWSTR a, LPWSTR l, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION) {
    journal(L"[lancement REFUSÉ] CreateProcess %s %s", a ? a : L"", l ? l : L""); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI d_CreateProcessA(LPCSTR a, LPSTR l, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR, LPSTARTUPINFOA, LPPROCESS_INFORMATION) {
    journal(L"[lancement REFUSÉ] CreateProcess %S %S", a ? a : "", l ? l : ""); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static UINT WINAPI d_WinExec(LPCSTR l, UINT) { journal(L"[lancement REFUSÉ] WinExec %S", l ? l : ""); return ERROR_FILE_NOT_FOUND; }
static BOOL WINAPI d_ShellExecuteExW(SHELLEXECUTEINFOW *i) { journal(L"[lancement REFUSÉ] ShellExecuteEx %s", i && i->lpFile ? i->lpFile : L""); if (i) i->hInstApp = (HINSTANCE)SE_ERR_ACCESSDENIED; SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI d_ShellExecuteExA(SHELLEXECUTEINFOA *i) { journal(L"[lancement REFUSÉ] ShellExecuteEx %S", i && i->lpFile ? i->lpFile : ""); if (i) i->hInstApp = (HINSTANCE)SE_ERR_ACCESSDENIED; SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static HINSTANCE WINAPI d_ShellExecuteW(HWND, LPCWSTR o, LPCWSTR f, LPCWSTR, LPCWSTR, INT) { journal(L"[lancement REFUSÉ] ShellExecute %s %s", o ? o : L"", f ? f : L""); return (HINSTANCE)SE_ERR_ACCESSDENIED; }
static HINSTANCE WINAPI d_ShellExecuteA(HWND, LPCSTR o, LPCSTR f, LPCSTR, LPCSTR, INT) { journal(L"[lancement REFUSÉ] ShellExecute %S %S", o ? o : "", f ? f : ""); return (HINSTANCE)SE_ERR_ACCESSDENIED; }
// AUCUNE boîte de dialogue de Shockwave ou de QuickTime (règle : pas de fenêtre modale) : le message est consigné et la
// réponse est celle du bouton par défaut (OK / Oui)
static int reponse_boite(UINT t) { UINT b = t & MB_TYPEMASK; return b == MB_YESNO || b == MB_YESNOCANCEL ? IDYES : b == MB_RETRYCANCEL ? IDCANCEL : b == MB_ABORTRETRYIGNORE ? IDIGNORE : IDOK; }
static int WINAPI d_MessageBoxW(HWND, LPCWSTR m, LPCWSTR t, UINT u) { journal(L"[boîte NON affichée] %s : %s", t ? t : L"", m ? m : L""); return reponse_boite(u); }
static int WINAPI d_MessageBoxA(HWND, LPCSTR m, LPCSTR t, UINT u) { journal(L"[boîte NON affichée] %S : %S", t ? t : "", m ? m : ""); return reponse_boite(u); }
static int WINAPI d_MessageBoxExW(HWND h, LPCWSTR m, LPCWSTR t, UINT u, WORD) { return d_MessageBoxW(h, m, t, u); }
static int WINAPI d_MessageBoxExA(HWND h, LPCSTR m, LPCSTR t, UINT u, WORD) { return d_MessageBoxA(h, m, t, u); }
static int WINAPI d_MessageBoxIndirectW(const MSGBOXPARAMSW *p) { return d_MessageBoxW(0, p ? p->lpszText : 0, p ? p->lpszCaption : 0, p ? p->dwStyle : 0); }
static int WINAPI d_MessageBoxIndirectA(const MSGBOXPARAMSA *p) { return d_MessageBoxA(0, p ? p->lpszText : 0, p ? p->lpszCaption : 0, p ? p->dwStyle : 0); }
// sockets : aucune connexion sortante depuis les lecteurs isolés
static int WSAAPI d_connect(SOCKET s, const sockaddr *a, int l) { journal(L"[RÉSEAU REFUSÉ] connect"); WSASetLastError(WSAENETUNREACH); return SOCKET_ERROR; }
static int WSAAPI d_WSAConnect(SOCKET s, const sockaddr *a, int l, LPWSABUF, LPWSABUF, LPQOS, LPQOS) { journal(L"[RÉSEAU REFUSÉ] WSAConnect"); WSASetLastError(WSAENETUNREACH); return SOCKET_ERROR; }
// contrôles ActiveX des pages : servis par nos tables, JAMAIS téléchargés (l'attribut CODEBASE des pages pointe vers les
// sites des éditeurs ; Internet Explorer y téléchargeait et installait le contrôle manquant)
VRAI("urlmon.dll", CoGetClassObjectFromURL);
// élévation : JAMAIS (les « moniker » Elevation:Administrator! lancent un serveur COM en administrateur, c'est ce que fait
// l'installateur de contrôles ActiveX d'Internet Explorer)
VRAI("ole32.dll", CoGetObject);
static HRESULT WINAPI d_CoGetObject(LPCWSTR n, BIND_OPTS *b, REFIID i, void **p) {
    if (n && minus(n).find(L"elevation:") != std::wstring::npos) { *p = 0; journal(L"[ÉLÉVATION REFUSÉE] %s", n); return E_ACCESSDENIED; }
    return v_CoGetObject(n, b, i, p);
}
static HRESULT WINAPI d_CoGetClassObjectFromURL(REFCLSID c, LPCWSTR code, DWORD v1, DWORD v2, LPCWSTR type, LPBINDCTX bc, DWORD ctx, LPVOID res, REFIID i, LPVOID *p) {
    HRESULT h = servir(c, i, p);
    if (SUCCEEDED(h)) { journal(L"[COM] contrôle %s : servi (adresse de téléchargement ignorée : %s)", guid(c).c_str(), code ? code : L""); return h; }
    h = v_CoGetClassObject(c, ctx & (CLSCTX_INPROC_SERVER | CLSCTX_INPROC_HANDLER), 0, i, p);   // déjà présent dans Windows ? sinon : absent, sans téléchargement
    journal(L"[COM] contrôle %s %s (téléchargement REFUSÉ : %s)", guid(c).c_str(), SUCCEEDED(h) ? L"trouvé dans Windows" : L"ABSENT", code ? code : L"");
    return h;
}
static HANDLE WINAPI d_FindFirstFileW(LPCWSTR f, LPWIN32_FIND_DATAW d) { std::wstring g = rediriger(f ? f : L""); f = g.c_str(); std::wstring m = minus(g);
    { Verrou v(g_verrou_fichiers); auto i = g_trouves_w.find(m); if (i != g_trouves_w.end() && d) { *d = i->second; return recherche_servie(); } }
    HANDLE h = v_FindFirstFileW(f, d); if (h != INVALID_HANDLE_VALUE) { Verrou v(g_verrou_fichiers); if (composant_fixe(m)) g_trouves_w[m] = *d; } journal(L"[fichier] cherche %s -> %s", f, h == INVALID_HANDLE_VALUE ? L"rien" : L"trouvé"); return h; }
static HANDLE WINAPI d_FindFirstFileA(LPCSTR f, LPWIN32_FIND_DATAA d) { std::string g = rediriger(f); if (appel_xtra_dvd(_ReturnAddress())) { bool r; g = chemin_xtra(g, false, r); } f = g.c_str(); std::wstring m = minus(large(f));
    { Verrou v(g_verrou_fichiers); auto i = g_trouves_a.find(m); if (i != g_trouves_a.end() && d) { *d = i->second; return recherche_servie(); } }
    HANDLE h = v_FindFirstFileA(f, d); if (h != INVALID_HANDLE_VALUE) { Verrou v(g_verrou_fichiers); if (composant_fixe(m)) g_trouves_a[m] = *d; } journal(L"[fichier] cherche %S -> %s", f, h == INVALID_HANDLE_VALUE ? L"rien" : L"trouvé"); return h; }
static DWORD WINAPI d_GetFileVersionInfoSizeW(LPCWSTR f, LPDWORD h) { std::wstring g = rediriger(f ? f : L""); DWORD r = v_GetFileVersionInfoSizeW(g.c_str(), h); journal(L"[fichier] version (taille) %s -> %lu", g.c_str(), r); return r; }
static BOOL WINAPI d_GetFileVersionInfoW(LPCWSTR f, DWORD h, DWORD l, LPVOID d) { std::wstring g = rediriger(f ? f : L""); BOOL r = v_GetFileVersionInfoW(g.c_str(), h, l, d); journal(L"[fichier] version %s -> %d", g.c_str(), r); return r; }
static DWORD WINAPI d_GetFileVersionInfoSizeA(LPCSTR f, LPDWORD h) { std::string g = rediriger(f); return v_GetFileVersionInfoSizeA(g.c_str(), h); }
static BOOL WINAPI d_GetFileVersionInfoA(LPCSTR f, DWORD h, DWORD l, LPVOID d) { std::string g = rediriger(f); return v_GetFileVersionInfoA(g.c_str(), h, l, d); }
static BOOL WINAPI d_CreateDirectoryW(LPCWSTR f, LPSECURITY_ATTRIBUTES a) { std::wstring g = rediriger(f ? f : L""); SHCreateDirectoryExW(0, g.c_str(), 0); BOOL r = GetFileAttributesW(g.c_str()) != INVALID_FILE_ATTRIBUTES; journal(L"[fichier] crée dossier %s", g.c_str()); return r; }
static BOOL WINAPI d_CreateDirectoryA(LPCSTR f, LPSECURITY_ATTRIBUTES a) { return d_CreateDirectoryW(large(f).c_str(), a); }
static BOOL WINAPI d_SetCurrentDirectoryW(LPCWSTR f) { std::wstring g = rediriger(f ? f : L""); BOOL r = SetCurrentDirectoryW(g.c_str()); journal(L"[fichier] dossier courant %s -> %d", g.c_str(), r); return r; }
static BOOL WINAPI d_SetCurrentDirectoryA(LPCSTR f) { return d_SetCurrentDirectoryW(large(f).c_str()); }
// dossiers spéciaux : AppData (itinérant et local) et ProgramData → notre dossier « profil » (rien dans le vrai profil)
static std::wstring dossier_special(int csidl) {
    switch (csidl & 0xFF) { case 0x1A: return profil_base() + L"Roaming"; case 0x1C: return profil_base() + L"Local"; case 0x23: return profil_base() + L"ProgramData"; }
    return L"";
}
static HRESULT WINAPI d_SHGetFolderPathW(HWND h, int c, HANDLE t, DWORD f, LPWSTR p) {
    std::wstring d = dossier_special(c); if (d.empty()) return v_SHGetFolderPathW(h, c, t, f, p);
    SHCreateDirectoryExW(0, d.c_str(), 0); wcscpy_s(p, MAX_PATH, d.c_str()); journal(L"[fichier] dossier spécial 0x%X -> %s", c, p); return S_OK;
}
static HRESULT WINAPI d_SHGetFolderPathA(HWND h, int c, HANDLE t, DWORD f, LPSTR p) {
    std::wstring d = dossier_special(c); if (d.empty()) return v_SHGetFolderPathA(h, c, t, f, p);
    SHCreateDirectoryExW(0, d.c_str(), 0); WideCharToMultiByte(CP_ACP, 0, d.c_str(), -1, p, MAX_PATH, 0, 0); journal(L"[fichier] dossier spécial 0x%X (A) -> %s", c, d.c_str()); return S_OK;
}
static int WINAPI d_SHCreateDirectoryExW(HWND h, LPCWSTR f, const SECURITY_ATTRIBUTES *a) { std::wstring g = rediriger(f ? f : L""); journal(L"[fichier] crée dossier (shell) %s", g.c_str()); return v_SHCreateDirectoryExW(h, g.c_str(), a); }
static int WINAPI d_SHCreateDirectoryExA(HWND h, LPCSTR f, const SECURITY_ATTRIBUTES *a) { std::wstring g = rediriger(large(f)); journal(L"[fichier] crée dossier (shell, A) %s", g.c_str()); return v_SHCreateDirectoryExW(h, g.c_str(), a); }
static UINT WINAPI d_GetSystemDirectoryW(LPWSTR b, UINT n) { UINT r = v_GetSystemDirectoryW(b, n); journal(L"[fichier] demande le dossier système"); return r; }
static UINT WINAPI d_GetSystemDirectoryA(LPSTR b, UINT n) { UINT r = v_GetSystemDirectoryA(b, n); journal(L"[fichier] demande le dossier système (A)"); return r; }

static std::wstring guid(REFCLSID c);
static void detourner_nouveaux();
#include "courtier.h"
// ================================================================== COM : les classes de SwDir.dll, sans enregistrement
static HMODULE g_swdir = nullptr;
static std::wstring guid(REFCLSID c) { wchar_t b[64]; StringFromGUID2(c, b, 64); return b; }
// classes « installées » EN MÉMOIRE : relevées dans les installateurs officiels par classes_com.ps1 (classes_com.txt du
// dossier extrait), et nos imitations des composants disparus (fabriques internes)
static std::map<std::wstring, std::wstring> g_progid;       // nom de programme (minuscules) -> {CLSID}
static std::map<std::wstring, std::wstring> g_serveur;      // {CLSID} -> fichier du serveur
static std::map<std::wstring, HMODULE> g_serveurs_charges;
static std::map<std::wstring, std::wstring> g_typelib;      // {LIBID} -> fichier qui la contient
class FabriqueInterne : public IClassFactory {
public:
    std::function<IUnknown *()> creer; LONG n = 1;
    STDMETHOD(QueryInterface)(REFIID r, void **p) { if (r == IID_IUnknown || r == IID_IClassFactory) { *p = this; AddRef(); return S_OK; } *p = 0; return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&n); } STDMETHOD_(ULONG, Release)() { return InterlockedDecrement(&n); }   // vit tout le processus
    STDMETHOD(CreateInstance)(IUnknown *o, REFIID r, void **p) { *p = 0; if (o) return CLASS_E_NOAGGREGATION; IUnknown *u = creer(); HRESULT h = u->QueryInterface(r, p); u->Release(); return h; }
    STDMETHOD(LockServer)(BOOL) { return S_OK; }
};
static std::map<std::wstring, FabriqueInterne *> g_internes;  // {CLSID} -> imitation
static void classe_interne(const wchar_t *clsid, std::function<IUnknown *()> f) { auto *x = new FabriqueInterne; x->creer = f; g_internes[clsid] = x; }
static void charger_classes(const std::wstring &dossier) {
    FILE *f; if (_wfopen_s(&f, (dossier + L"classes_com.txt").c_str(), L"r, ccs=UTF-8")) { journal(L"[COM] pas de classes_com.txt dans %s", dossier.c_str()); return; }
    wchar_t l[2048]; int n = 0;
    while (fgetws(l, 2048, f)) {
        std::wstring s = l; while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r')) s.pop_back();
        if (s.empty() || s[0] == L'#') continue;
        size_t t1 = s.find(L'\t'), t2 = s.find(L'\t', t1 + 1); if (t1 == std::wstring::npos || t2 == std::wstring::npos) continue;
        std::wstring genre = s.substr(0, t1), a = s.substr(t1 + 1, t2 - t1 - 1), b = s.substr(t2 + 1);
        if (genre == L"progid") g_progid[minus(a)] = b; else if (genre == L"serveur") g_serveur[a] = dossier + b;
        else if (genre == L"typelib") g_typelib[a] = dossier + b; n++;
    }
    fclose(f); journal(L"[COM] %d entrées lues dans %sclasses_com.txt", n, dossier.c_str());
}
static HRESULT servir(REFCLSID c, REFIID i, void **p, bool imitations) {
    std::wstring g = guid(c);
    auto in = g_internes.find(g); if (imitations && in != g_internes.end()) return in->second->QueryInterface(i, p);
    typedef HRESULT (STDAPICALLTYPE *DGCO)(REFCLSID, REFIID, LPVOID *);
    auto sv = g_serveur.find(g);
    if (sv != g_serveur.end()) {
        HMODULE m = 0; { Verrou v(g_verrou_mod); auto it = g_serveurs_charges.find(g); if (it != g_serveurs_charges.end()) m = it->second; }
        if (!m) {                                     // chargement HORS verrou (verrou du chargeur)
            m = v_LoadLibraryExW(sv->second.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH); journal(L"[COM] serveur %s chargé : %s -> %p", g.c_str(), sv->second.c_str(), m);
            { Verrou v(g_verrou_mod); g_serveurs_charges[g] = m; } detourner_nouveaux(); }
        if (m) { DGCO f = (DGCO)v_GetProcAddress(m, "DllGetClassObject"); if (f) return f(c, i, p); }
    }
    if (!g_swdir) return REGDB_E_CLASSNOTREG;
    return ((DGCO)v_GetProcAddress(g_swdir, "DllGetClassObject"))(c, i, p);
}
// noms de programme (CreateObject("SWCtl.SWCtl.8.5")…) : notre table d'abord
static HRESULT WINAPI d_CLSIDFromProgID(LPCOLESTR n, LPCLSID c) {
    auto it = g_progid.find(minus(n ? n : L""));
    if (it != g_progid.end()) { journal(L"[COM] nom de programme %s -> %s (table)", n, it->second.c_str()); return CLSIDFromString(it->second.c_str(), c); }
    HRESULT h = v_CLSIDFromProgID(n, c); journal(L"[COM] nom de programme %s -> 0x%08X (Windows)", n ? n : L"", h); return h;
}
static HRESULT WINAPI d_CLSIDFromProgIDEx(LPCOLESTR n, LPCLSID c) {
    auto it = g_progid.find(minus(n ? n : L""));
    if (it != g_progid.end()) { journal(L"[COM] nom de programme %s -> %s (table)", n, it->second.c_str()); return CLSIDFromString(it->second.c_str(), c); }
    return v_CLSIDFromProgIDEx(n, c);
}
// bibliothèques de types : normalement trouvées par le registre ; ici cherchées dans les modules de notre dossier, d'après
// leur identifiant (LIBID) relu dans chaque fichier
static HRESULT WINAPI d_LoadRegTypeLib(REFGUID lib, WORD maj, WORD min, LCID lc, ITypeLib **t) {
    HRESULT h = v_LoadRegTypeLib(lib, maj, min, lc, t);
    if (SUCCEEDED(h)) return h;
    static std::map<std::wstring, std::wstring> cache;           // LIBID -> fichier
    if (cache.empty()) {
        for (auto f : { L"Director\\SwDir.dll", L"Shockwave 12\\Control.dll", L"Shockwave 12\\SwHelper_1235205.exe", L"Shockwave 12\\dirapi.dll" }) {
            CComPtr<ITypeLib> tl; if (FAILED(LoadTypeLibEx((g_racine + f).c_str(), REGKIND_NONE, &tl))) continue;
            TLIBATTR *a; if (SUCCEEDED(tl->GetLibAttr(&a))) { cache[guid(a->guid)] = g_racine + f; journal(L"[COM] bibliothèque %s dans %s", guid(a->guid).c_str(), f); tl->ReleaseTLibAttr(a); }
        }
    }
    for (auto &tl : g_typelib) cache.insert(tl);                   // relevées dans les installateurs (classes_com.txt)
    auto it = cache.find(guid(lib));
    if (it != cache.end()) { h = LoadTypeLibEx(it->second.c_str(), REGKIND_NONE, t); journal(L"[COM] LoadRegTypeLib %s : lue dans %s -> 0x%08X", guid(lib).c_str(), it->second.c_str(), h); }
    else journal(L"[COM] LoadRegTypeLib %s %u.%u : introuvable", guid(lib).c_str(), maj, min);
    return h;
}
static HRESULT WINAPI d_CoCreateInstanceEx(REFCLSID c, IUnknown *o, DWORD ctx, COSERVERINFO *si, DWORD n, MULTI_QI *r) {
    CComPtr<IClassFactory> f;
    if (SUCCEEDED(servir(c, IID_IClassFactory, (void **)&f))) {
        CComPtr<IUnknown> u; HRESULT h = f->CreateInstance(o, IID_IUnknown, (void **)&u); journal(L"[COM] CoCreateInstanceEx %s : servi -> 0x%08X", guid(c).c_str(), h);
        bool un = false; for (DWORD k = 0; k < n; k++) { r[k].pItf = 0; r[k].hr = u ? u->QueryInterface(*r[k].pIID, (void **)&r[k].pItf) : h; un |= SUCCEEDED(r[k].hr); }
        return FAILED(h) ? h : un ? S_OK : E_NOINTERFACE;
    }
    return v_CoCreateInstanceEx(c, o, ctx, si, n, r);
}
static HRESULT WINAPI d_CoGetClassObject(REFCLSID c, DWORD ctx, COSERVERINFO *si, REFIID i, LPVOID *p) {
    HRESULT h = servir(c, i, p);
    if (SUCCEEDED(h)) { journal(L"[COM] CoGetClassObject %s : servi sans enregistrement", guid(c).c_str()); return h; }
    h = v_CoGetClassObject(c, ctx, si, i, p); journal(L"[COM] CoGetClassObject %s ctx %lu -> 0x%08X (Windows)", guid(c).c_str(), ctx, h); return h;
}
static HRESULT WINAPI d_CoCreateInstance(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *p) {
    if (c == CLSID_SwHelperAttributes) { FauxAttributs *a = new FauxAttributs; HRESULT h = a->QueryInterface(i, p); a->Release(); journal(L"[COM] CoCreateInstance SwHelperAttributes : imité -> 0x%08X", h); return h; }
    if (c == CLSID_SwHelper) { *p = courtier_pour(i); journal(L"[COM] CoCreateInstance SwHelper : courtier imité -> %s", *p ? L"ok" : L"interface refusée"); return *p ? S_OK : E_NOINTERFACE; }
    CComPtr<IClassFactory> f;
    if (SUCCEEDED(servir(c, IID_IClassFactory, (void **)&f))) { HRESULT h = f->CreateInstance(o, i, p); journal(L"[COM] CoCreateInstance %s : SwDir.dll -> 0x%08X", guid(c).c_str(), h); return h; }
    HRESULT h = v_CoCreateInstance(c, o, ctx, i, p); journal(L"[COM] CoCreateInstance %s ctx %lu -> 0x%08X (Windows)", guid(c).c_str(), ctx, h); return h;
}

// enregistrement de bibliothèques de types : JAMAIS (il écrirait dans le registre de Windows)
static HRESULT WINAPI d_RegisterTypeLib(ITypeLib *, LPCOLESTR f, LPCOLESTR) { journal(L"[COM] RegisterTypeLib(%s) : neutralisé", f ? f : L""); return S_OK; }
static HRESULT WINAPI d_UnRegisterTypeLib(REFGUID, WORD, WORD, LCID, SYSKIND) { journal(L"[COM] UnRegisterTypeLib : neutralisé"); return S_OK; }
// ================================================================== mise à l'échelle des pages (plein écran)
// Les pages des DVD sont faites pour une fenêtre de 800 × 600 : en plein écran, tout est agrandi du MÊME facteur
// (zoom du moteur HTML, films Shockwave étirés en conséquence), centré. g_zoom_pages en pour cent.
static int g_zoom_pages = 100; static double g_facteur_pages = 1.0;
// films agrandis (hote_shockwave.h) : Shockwave dessine à sa taille NATIVE dans une « scène » hors écran, affichée agrandie
// dans la page ; ce qu'il lit de la souris et des fenêtres est traduit entre la page et la scène
static bool (*g_carte_souris)(POINT &) = nullptr;        // point écran sur un film agrandi -> point écran dans sa scène
static HWND (*g_carte_fenetre)(HWND, bool) = nullptr;   // fenêtre du film dans la page <-> fenêtre de dessin de la scène
// ================================================================== souris d'ESSAI (scénarios seulement)
// Director lit la souris lui-même (position du curseur, état du bouton) au lieu des messages : un scénario d'essai lui
// présente une souris virtuelle, sans toucher à la vraie. Hors scénario, ces détours rendent la vraie valeur.
static bool g_souris_essai = false, g_souris_bouton = false, g_souris_droit = false; static POINT g_souris_pos = {};
static BOOL WINAPI d_GetCursorPos(LPPOINT p) {
    if (!p) return FALSE; if (g_souris_essai) *p = g_souris_pos; else if (!GetCursorPos(p)) return FALSE;
    if (g_carte_souris) g_carte_souris(*p); return TRUE;
}
static DWORD WINAPI d_GetMessagePos() {
    DWORD m = GetMessagePos(); POINT p = g_souris_essai ? g_souris_pos : POINT{ (short)LOWORD(m), (short)HIWORD(m) };
    if (g_carte_souris) g_carte_souris(p); return MAKELONG(p.x, p.y);
}
static HWND WINAPI d_GetFocus() { HWND h = GetFocus(); return g_carte_fenetre ? g_carte_fenetre(h, true) : h; }
static HWND WINAPI d_GetActiveWindow() { HWND h = GetActiveWindow(); return g_carte_fenetre ? g_carte_fenetre(h, true) : h; }
static HWND WINAPI d_GetCapture() { HWND h = GetCapture(); return g_carte_fenetre ? g_carte_fenetre(h, true) : h; }
static HWND WINAPI d_SetCapture(HWND h) { HWND a = SetCapture(g_carte_fenetre ? g_carte_fenetre(h, false) : h); return g_carte_fenetre ? g_carte_fenetre(a, true) : a; }
static SHORT WINAPI d_GetAsyncKeyState(int k) { if (g_souris_essai && (k == VK_LBUTTON || k == VK_RBUTTON)) return (k == VK_LBUTTON ? g_souris_bouton : g_souris_droit) ? (SHORT)0x8000 : 0; return GetAsyncKeyState(k); }
static SHORT WINAPI d_GetKeyState(int k) { if (g_souris_essai && (k == VK_LBUTTON || k == VK_RBUTTON)) return (k == VK_LBUTTON ? g_souris_bouton : g_souris_droit) ? (SHORT)0x8000 : 0; return GetKeyState(k); }
// ================================================================== détournement par l'IAT
struct Detour { const char *nom; void *fn; };
static Detour g_detours[] = {
#define D(f) { #f, (void *)d_##f }
    D(RegOpenKeyExW), D(RegOpenKeyExA), D(RegOpenKeyW), D(RegOpenKeyA), D(RegCreateKeyExW), D(RegCreateKeyExA), D(RegCreateKeyW), D(RegCreateKeyA),
    D(RegQueryValueExW), D(RegQueryValueExA), D(RegSetValueExW), D(RegSetValueExA), D(RegCloseKey), D(RegFlushKey),
    D(RegDeleteValueW), D(RegDeleteValueA), D(RegDeleteKeyW), D(RegDeleteKeyA), D(RegEnumKeyExW), D(RegEnumKeyExA), D(RegEnumValueW), D(RegEnumValueA),
    D(RegQueryInfoKeyW), D(RegQueryInfoKeyA), D(RegSetValueW), D(RegSetValueA), D(RegQueryValueW), D(RegQueryValueA), D(RegEnumKeyW), D(RegEnumKeyA), D(RegNotifyChangeKeyValue),
    D(CoGetClassObject), D(CoCreateInstance), D(CoCreateInstanceEx), D(CLSIDFromProgID), D(CLSIDFromProgIDEx), D(LoadRegTypeLib), D(CoGetClassObjectFromURL), D(CoGetObject),
    D(InternetConnectW), D(InternetConnectA), D(InternetOpenUrlW), D(InternetOpenUrlA), D(URLDownloadToFileW), D(URLDownloadToFileA), D(URLOpenStreamW), D(URLOpenStreamA),
    D(URLOpenBlockingStreamW), D(URLOpenBlockingStreamA), D(URLDownloadToCacheFileW), D(URLDownloadToCacheFileA), D(connect), D(WSAConnect),
    D(CreateFileW), D(CreateFileA), D(OpenFile), D(GetFileAttributesW), D(GetFileAttributesA), D(GetFileAttributesExW), D(GetFileAttributesExA), D(FindFirstFileW), D(FindFirstFileA), D(FindNextFileW), D(FindNextFileA), D(FindClose), D(GetLongPathNameW), D(GetLongPathNameA), D(GetShortPathNameW), D(GetShortPathNameA), D(GetSystemDirectoryW), D(GetSystemDirectoryA), D(CreateDirectoryW), D(CreateDirectoryA), D(SHCreateDirectoryExW), D(SHCreateDirectoryExA), D(SHGetFolderPathW), D(SHGetFolderPathA), D(SetCurrentDirectoryW), D(SetCurrentDirectoryA), D(GetFileVersionInfoSizeW), D(GetFileVersionInfoW), D(GetFileVersionInfoSizeA), D(GetFileVersionInfoA),
    D(GetCursorPos), D(GetMessagePos), D(GetAsyncKeyState), D(GetKeyState), D(GetFocus), D(GetActiveWindow), D(GetCapture), D(SetCapture),
    D(GetOpenFileNameA), D(GetSaveFileNameA), D(GetOpenFileNameW), D(GetSaveFileNameW),
    D(GetModuleFileNameA), D(GetModuleFileNameW), D(GetTempPathA), D(GetTempPathW),
    D(MessageBoxW), D(MessageBoxA), D(MessageBoxExW), D(MessageBoxExA), D(MessageBoxIndirectW), D(MessageBoxIndirectA),
    D(CreateProcessW), D(CreateProcessA), D(WinExec), D(ShellExecuteExW), D(ShellExecuteExA), D(ShellExecuteW), D(ShellExecuteA),
    { "LoadLibraryW", nullptr }, { "LoadLibraryA", nullptr }, { "LoadLibraryExW", nullptr }, { "LoadLibraryExA", nullptr }, { "GetProcAddress", nullptr },
#undef D
};
static std::set<HMODULE> g_faits;
static bool deja_fait(HMODULE m) { Verrou v(g_verrou_mod); return g_faits.count(m) > 0; }
static bool marquer(HMODULE m) { Verrou v(g_verrou_mod); return g_faits.insert(m).second; }   // vrai si c'est la première fois
// modules de Windows dont on ne détourne QUE le COM (le moteur HTML d'Internet Explorer et ses moteurs de script, qui
// instancient les contrôles ActiveX des pages) : noms de fichier en minuscules
static std::set<std::wstring> g_systeme;
static bool com_seulement(const std::wstring &chemin) { std::wstring b = minus(chemin.substr(chemin.find_last_of(L'\\') + 1)); return g_systeme.count(b) > 0; }
static void detourner_module(HMODULE m, bool com = false);
static void detourner_nouveaux() {                 // tous les modules chargés depuis notre dossier
    HMODULE mods[1024]; DWORD n = 0;
    typedef BOOL (WINAPI *EPM)(HANDLE, HMODULE *, DWORD, LPDWORD);
    static EPM epm = (EPM)GetProcAddress(LoadLibraryA("kernel32.dll"), "K32EnumProcessModules");
    if (!epm(GetCurrentProcess(), mods, sizeof(mods), &n)) return;
    for (DWORD i = 0; i < n / sizeof(HMODULE); i++) {
        if (deja_fait(mods[i])) continue;
        wchar_t p[MAX_PATH]; GetModuleFileNameW(mods[i], p, MAX_PATH);
        if (sous_racine(p)) detourner_module(mods[i]); else if (com_seulement(p)) detourner_module(mods[i], true);
    }
}
typedef struct { ULONG Flags; const UNICODE_STRING *FullDllName; const UNICODE_STRING *BaseDllName; PVOID DllBase; ULONG SizeOfImage; } NOTIF_DLL;
typedef VOID (CALLBACK *PNOTIF)(ULONG raison, const NOTIF_DLL *d, PVOID ctx);
static VOID CALLBACK dll_chargee(ULONG raison, const NOTIF_DLL *d, PVOID) {
    if (raison != 1 || !d || !d->FullDllName) return;                       // 1 = chargée (avant son initialisation)
    std::wstring n(d->FullDllName->Buffer, d->FullDllName->Length / 2);
    if (deja_fait((HMODULE)d->DllBase)) return;
    if (sous_racine(n)) { journal(L"[notification] %s : détours avant DllMain", n.c_str()); detourner_module((HMODULE)d->DllBase); }
    else if (com_seulement(n)) { journal(L"[notification] %s : COM détourné", n.c_str()); detourner_module((HMODULE)d->DllBase, true); }
}
static void ecouter_chargements() {
    typedef LONG (NTAPI *LRDN)(ULONG, PNOTIF, PVOID, PVOID *);
    LRDN f = (LRDN)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrRegisterDllNotification");
    PVOID cookie; LONG st = f ? f(0, dll_chargee, 0, &cookie) : -1; journal(L"LdrRegisterDllNotification -> 0x%08lX", st);
}
static HMODULE charger(const std::wstring &f, HANDLE h, DWORD fl) {
    DWORD opt = fl;
    if (!(fl & ~LOAD_WITH_ALTERED_SEARCH_PATH) && f.size() > 2 && f[1] == L':' && sous_racine(f)) opt |= LOAD_WITH_ALTERED_SEARCH_PATH;
    HMODULE m = v_LoadLibraryExW(f.c_str(), h, opt); DWORD er = GetLastError();
    journal(L"[charge] %s (options 0x%lX) -> %p%s", f.c_str(), opt, m, m ? L"" : (L" ERREUR " + std::to_wstring(er)).c_str());
    SetLastError(er); detourner_nouveaux(); return m;
}
static HMODULE WINAPI d_LoadLibraryW(LPCWSTR f) { return charger(rediriger(f ? f : L""), 0, 0); }
static HMODULE WINAPI d_LoadLibraryA(LPCSTR f) { return charger(rediriger(large(f)), 0, 0); }
static HMODULE WINAPI d_LoadLibraryExW(LPCWSTR f, HANDLE h, DWORD fl) { return charger(rediriger(f ? f : L""), h, fl); }
static HMODULE WINAPI d_LoadLibraryExA(LPCSTR f, HANDLE h, DWORD fl) { return charger(rediriger(large(f)), h, fl); }
static FARPROC WINAPI d_GetProcAddress(HMODULE m, LPCSTR n) {
    if ((ULONG_PTR)n > 0xFFFF && !strcmp(n, "DllGetInterface")) { bool dvd; { Verrou v(g_verrou_mod); dvd = g_xtras_dvd.count(m) > 0; }
        if (dvd) { FARPROC vrai = v_GetProcAddress(m, n); journal(L"[Xtra du disque] DllGetInterface enveloppé"); return vrai ? (FARPROC)dgi_pour((void *)vrai) : vrai; } }
    if ((ULONG_PTR)n > 0xFFFF) for (auto &d : g_detours) if (d.fn && !strcmp(d.nom, n)) { journal(L"[GetProcAddress] %S détourné", n); return (FARPROC)d.fn; }
    return v_GetProcAddress(m, n);
}
static bool detour_com(const char *nom) {
    static const char *com[] = { "CoGetClassObject", "CoCreateInstance", "CoCreateInstanceEx", "CLSIDFromProgID", "CLSIDFromProgIDEx", "CoGetClassObjectFromURL", "CoGetObject",
        "URLDownloadToFileW", "URLDownloadToFileA", "URLOpenStreamW", "URLOpenStreamA", "URLOpenBlockingStreamW", "URLOpenBlockingStreamA", "URLDownloadToCacheFileW", "URLDownloadToCacheFileA" };
    for (auto c : com) if (!strcmp(c, nom)) return true; return false;
}
// nom d'une fonction exportée d'après son numéro (« ordinal ») ; la DLL doit être déjà chargée (sinon : inconnu)
static std::string nom_par_numero(const char *dll, WORD o) {
    HMODULE m = GetModuleHandleA(dll); if (!m) return "";
    BYTE *b = (BYTE *)m; auto nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    auto &de = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT]; if (!de.VirtualAddress) return "";
    auto ex = (IMAGE_EXPORT_DIRECTORY *)(b + de.VirtualAddress);
    DWORD *noms = (DWORD *)(b + ex->AddressOfNames); WORD *ords = (WORD *)(b + ex->AddressOfNameOrdinals);
    for (DWORD i = 0; i < ex->NumberOfNames; i++) if (ords[i] + ex->Base == o) return (const char *)(b + noms[i]);
    return "";
}
static void detourner_module(HMODULE m, bool com) {
    if (!marquer(m)) return;                          // un seul fil le fait
    wchar_t p[MAX_PATH]; GetModuleFileNameW(m, p, MAX_PATH);
    if (minus(p).find(L"\\xtras\\dvd\\") != std::wstring::npos || dans_moteur(p)) { Verrou v(g_verrou_mod); g_xtras_dvd.insert(m); journal(L"[Xtra du disque] adoptée : %s", p); }
    BYTE *base = (BYTE *)m; auto dos = (IMAGE_DOS_HEADER *)base; auto nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    int poses = 0;
    // une table (nom de la DLL, noms importés, adresses) : ordinaire ou à chargement différé (le moteur HTML de Windows
    // importe le COM en différé : la case pointe vers un talon de résolution tant que la fonction n'a pas servi ; on y
    // écrit notre détour, le talon n'est alors jamais appelé)
    auto table = [&](const char *dll, IMAGE_THUNK_DATA *noms, IMAGE_THUNK_DATA *iat, std::function<BYTE *(ULONG_PTR)> adr) {
        for (; noms->u1.AddressOfData; noms++, iat++) {
            void *fn = nullptr;
            if (IMAGE_SNAP_BY_ORDINAL(noms->u1.Ordinal)) {
                WORD o = (WORD)IMAGE_ORDINAL(noms->u1.Ordinal);
                if (!_stricmp(dll, "oleaut32.dll")) {                    // OLEAUT32 par numéro : 162 LoadRegTypeLib, 163 RegisterTypeLib, 186 UnRegisterTypeLib
                    if (com) continue;
                    if (o == 162) fn = (void *)d_LoadRegTypeLib; else if (o == 163) fn = (void *)d_RegisterTypeLib; else if (o == 186) fn = (void *)d_UnRegisterTypeLib;
                } else {                                                 // autre import par numéro : son nom, lu dans la table d'exportation de la DLL
                    std::string nom = nom_par_numero(dll, o);
                    if (!nom.empty()) for (auto &dt : g_detours) if (dt.fn && nom == dt.nom && (!com || detour_com(dt.nom))) fn = dt.fn;
                }
            } else {
                const char *nom = (const char *)((IMAGE_IMPORT_BY_NAME *)adr(noms->u1.AddressOfData))->Name;
                for (auto &dt : g_detours) if (dt.fn && !strcmp(dt.nom, nom) && (!com || detour_com(nom))) fn = dt.fn;
            }
            if (fn) { DWORD a; VirtualProtect(&iat->u1.Function, sizeof(void *), PAGE_READWRITE, &a); iat->u1.Function = (ULONG_PTR)fn; VirtualProtect(&iat->u1.Function, sizeof(void *), a, &a); poses++; }
        }
    };
    auto rva = [&](ULONG_PTR x) { return base + x; };
    auto &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress)
        for (auto imp = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir.VirtualAddress); imp->Name; imp++)
            if (imp->OriginalFirstThunk) table((const char *)(base + imp->Name), (IMAGE_THUNK_DATA *)(base + imp->OriginalFirstThunk), (IMAGE_THUNK_DATA *)(base + imp->FirstThunk), rva);
    auto &dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
    if (dd.VirtualAddress)
        for (auto di = (IMAGE_DELAYLOAD_DESCRIPTOR *)(base + dd.VirtualAddress); di->DllNameRVA; di++) {
            bool en_rva = di->Attributes.RvaBased;           // sinon : adresses absolues (anciens éditeurs de liens)
            auto cv = [&](ULONG_PTR x) { return en_rva ? base + x : (BYTE *)x; };
            table((const char *)cv(di->DllNameRVA), (IMAGE_THUNK_DATA *)cv(di->ImportNameTableRVA), (IMAGE_THUNK_DATA *)cv(di->ImportAddressTableRVA), cv);
        }
    journal(L"[détours] %s : %d importations détournées", p, poses);
}

// ================================================================== préparation commune (avant tout chargement de Shockwave)
// g_racine = dossier de Shockwave extrait ; options --quicktime=<dossier QuickTime extrait> --aas=<Apple Application Support>
static void preparer_isolation(int argc, wchar_t **argv) {
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--quicktime=", 12)) { g_qt = argv[i] + 12; if (g_qt.back() != L'\\') g_qt += L'\\'; }
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--aas=", 6)) { g_aas = argv[i] + 6; if (g_aas.back() != L'\\') g_aas += L'\\'; }
    if (!g_aas.empty()) {                                          // Apple Application Support 2.3.6 (table Registry de son MSI)
        std::wstring a = L"hklm\\software\\apple inc.\\apple application support";
        poser(a, L"InstallDir", g_aas); poser(a, L"UserVisibleVersion", L"2.3.6"); poser(a, L"Version", L"2.3.6");
        poser(L"hklm\\software\\apple inc.\\coreadi", L"LibraryPath", g_aas + L"CoreADI.dll");
        journal(L"Apple Application Support : %s", g_aas.c_str());
    }
    if (!g_qt.empty()) {                                           // ce que l'installateur de QuickTime 7.7.9 écrit (table Registry du MSI)
        std::wstring q = L"hklm\\software\\apple computer, inc.\\quicktime", sysq = g_qt + L"Program Files\\QuickTime\\QTSystem\\";
        poser(q, L"InstallDir", g_qt + L"Program Files\\QuickTime\\"); poser(q, L"QTSysDir", sysq); poser(q, L"QTExtDir", sysq);
        poser(q, L"QTComponentsDir", g_qt + L"Program Files\\QuickTime\\QTComponents\\"); poser(q, L"QuickTime.qts folder", sysq);
        poser_dword(q, L"Version", 0x07798000); poser_dword(q, L"WinVersion", 0x07798000); poser_dword(q, L"InstallState", 0);
        for (auto v : { L"QTPlayerInstalled", L"PictureViewerInstalled", L"QTPluginsInstalled", L"QTEssentialsInstalled" }) poser_dword(q, v, 1);
        poser_dword(q, L"QTJavaInstalled", 0);
        poser(q + L"\\Installed MIME Types", L"video/quicktime", L"mov,qt");
        journal(L"QuickTime : %s", g_qt.c_str());
    }

    // registre virtuel de départ : là où Shockwave 12 se cherche, et ses réglages « hors ligne »
    std::wstring sw = L"hklm\\software\\adobe\\shockwave 12";
    poser(sw + L"\\location", L"coreplayer", g_racine + L"Shockwave 12\\");
    poser(sw + L"\\location", L"coreplayerxtras", g_racine + L"Shockwave 12\\Xtras\\");
    poser(sw + L"\\location", L"common", g_racine + L"common\\");
    for (auto v : { L"autoupdate", L"collectstats" }) poser(sw, v, L"n");
    poser(sw, L"installstate", L"fullinstall"); poser(sw, L"installtype", L"LicensedMSI"); poser(sw, L"fpng", L"y"); poser(sw, L"allowfallback", L"y");

    for (auto &d : g_detours) {                        // les détours de chargement, définis après la table
        if (!strcmp(d.nom, "LoadLibraryW")) d.fn = (void *)d_LoadLibraryW; else if (!strcmp(d.nom, "LoadLibraryA")) d.fn = (void *)d_LoadLibraryA;
        else if (!strcmp(d.nom, "LoadLibraryExW")) d.fn = (void *)d_LoadLibraryExW; else if (!strcmp(d.nom, "LoadLibraryExA")) d.fn = (void *)d_LoadLibraryExA;
        else if (!strcmp(d.nom, "GetProcAddress")) d.fn = (void *)d_GetProcAddress;
    }
    OleInitialize(0);
    SetDllDirectoryW((g_racine + L"Shockwave 12").c_str());
    for (auto d : { L"msvcr100.dll", L"msvcp100.dll" }) journal(L"préchargé %s -> %p", d, v_LoadLibraryW((g_racine + L"Shockwave 12\\" + d).c_str()));   // Shockwave réinitialise la recherche des DLL
    ecouter_chargements();
    charger_classes(g_racine);
    if (!g_qt.empty()) charger_classes(g_qt);
}
