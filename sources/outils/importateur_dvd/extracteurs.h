// extracteurs.h — extraction, SANS jamais exécuter un programme du disque, de ce que les DVD-ROM lançaient (ports C++ des
// outils de lecteur_dvdrom\ : extraire_economiseur.py, extraire_moteur.py, extraire_swf.py) et déballage des archives CAB
// (FDI de Windows, cabinet.dll). Tout se lit comme des données.
#pragma once
#include <windows.h>
#include <fdi.h>
#include <io.h>
#include <fcntl.h>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#pragma comment(lib, "cabinet.lib")

namespace extr {
using std::min; using std::max;
// PATIENCE (2026-12-20) : un antivirus ouvre chaque fichier neuf pour l'analyser ; pendant ce temps, Windows refuse de le déplacer, de
// le remplacer ou de l'effacer (erreurs 5, 32, 33, 145). Shockwave, QuickTime et VLC échouaient ainsi ensemble au premier lancement,
// et passaient au second. On insiste, une demi-minute au plus.
template <class F> static bool insister(F f, DWORD limite = 30000) {
    DWORD t0 = GetTickCount();
    for (DWORD pause = 50;; pause = min<DWORD>(pause * 2, 500)) {
        if (f()) return true;
        DWORD e = GetLastError(); if ((e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION && e != ERROR_DIR_NOT_EMPTY) || GetTickCount() - t0 > limite) { SetLastError(e); return false; }
        Sleep(pause);
    }
}
static bool deplacer(const std::wstring &a, const std::wstring &b, DWORD mode = 0) { return insister([&] { return MoveFileExW(a.c_str(), b.c_str(), mode) != FALSE; }); }
static bool copier(const std::wstring &a, const std::wstring &b) { return insister([&] { return CopyFileW(a.c_str(), b.c_str(), FALSE) != FALSE; }); }
static bool effacer(const std::wstring &a, DWORD limite = 30000) { return insister([&] { return DeleteFileW(a.c_str()) != FALSE; }, limite); }
static bool lire_fichier(const std::wstring &f, std::vector<uint8_t> &d) {
    HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER t; GetFileSizeEx(h, &t); d.resize((size_t)t.QuadPart); DWORD lu = 0; size_t p = 0; bool ok = true;
    while (p < d.size()) { DWORD n = (DWORD)min<size_t>(d.size() - p, 1 << 26); if (!ReadFile(h, d.data() + p, n, &lu, 0) || !lu) { ok = false; break; } p += lu; }
    CloseHandle(h); return ok;
}
static bool ecrire_fichier(const std::wstring &f, const uint8_t *p, size_t n) {
    HANDLE h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    size_t o = 0; bool ok = true; while (o < n) { DWORD e = 0, k = (DWORD)min<size_t>(n - o, 1 << 26); if (!WriteFile(h, p + o, k, &e, 0)) { ok = false; break; } o += e; }
    CloseHandle(h); return ok;
}
static void creer_dossiers(const std::wstring &d) { if (d.empty()) return; size_t p = d.find_last_of(L'\\'); if (p != std::wstring::npos && p > 2) creer_dossiers(d.substr(0, p)); CreateDirectoryW(d.c_str(), 0); }
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static bool cherche(const std::vector<uint8_t> &d, const char *m, size_t lm, size_t depuis, size_t &pos) {
    for (size_t i = depuis; i + lm <= d.size(); i++) if (d[i] == (uint8_t)m[0] && !memcmp(&d[i], m, lm)) { pos = i; return true; }
    return false;
}

// ---------------------------------------------------------------- signatures
// projecteur Director 7-8.5 : table « XFIR <taille> LPPA » (RIFX inversé de type APPL) dans un exécutable
static bool est_projecteur_director(const std::vector<uint8_t> &d) {
    if (d.size() < 64 || d[0] != 'M' || d[1] != 'Z') return false;
    for (size_t i = 0; i + 12 <= d.size(); i++) if (d[i] == 'X' && !memcmp(&d[i], "XFIR", 4) && !memcmp(&d[i + 8], "LPPA", 4)) return true;
    return false;
}
// économiseur « CineMac Screen Saver Factory » : fin de fichier 0x50 octets commençant par « FpoW »
static bool est_cinemac(const std::vector<uint8_t> &d) { return d.size() > 0x60 && !memcmp(&d[d.size() - 0x50], "FpoW", 4); }
// premier SWF valide embarqué (« FWS »/« CWS », version 3 à 10, taille déclarée qui tient dans le fichier)
static bool trouver_swf(const std::vector<uint8_t> &d, size_t &o, size_t &n) {
    for (size_t i = 0; i + 8 <= d.size(); i++) {
        if ((d[i] != 'F' && d[i] != 'C') || d[i + 1] != 'W' || d[i + 2] != 'S' || d[i + 3] < 3 || d[i + 3] > 10) continue;
        uint32_t t = u32(&d[i + 4]); if (t < 100 || i + t > d.size()) continue;
        o = i; n = t; return true;
    }
    return false;
}

// ---------------------------------------------------------------- CineMac : le projecteur Director transporté
// fin du fichier : « FpoW » puis des mots de 32 bits dont des couples (position, taille) ; on reconnaît le projecteur à
// son contenu (MZ + table Director), le nom de l'économiseur à son texte (mesuré sur HP2 fr, en, nl)
static bool cinemac_projecteur(const std::vector<uint8_t> &d, size_t &o, size_t &t, std::string &nom) {
    if (!est_cinemac(d)) return false;
    const uint8_t *fin = &d[d.size() - 0x50]; size_t limite = d.size() - 0x50; bool trouve = false;
    for (int i = 1; i < 19; i++) {
        size_t po = u32(fin + 4 * i), pt = u32(fin + 4 * i + 4);
        if (!po || !pt || po + pt > limite) continue;
        if (d[po] == 'M' && d[po + 1] == 'Z') {
            bool dir = false;
            for (size_t k = po; k + 12 <= po + pt && !dir; k++) if (d[k] == 'X' && !memcmp(&d[k], "XFIR", 4) && !memcmp(&d[k + 8], "LPPA", 4)) dir = true;
            if (dir && (!trouve || pt > t)) { o = po; t = pt; trouve = true; }
        } else if (pt < 256 && d[po + pt - 1] == 0 && d[po] != 'B') {
            bool texte = true; for (size_t k = po; k < po + pt - 1; k++) if (d[k] < 0x20) texte = false;
            if (texte) nom.assign((const char *)&d[po], pt - 1);
        }
    }
    return trouve;
}

// ---------------------------------------------------------------- moteur Director (Proj.dll, DIRAPI.dll, IML32.dll)
// modules PE rangés tels quels dans le projecteur, nommés par leur table d'exportation (MSVCRT : celle de Windows)
static int extraire_moteur(const std::vector<uint8_t> &d, const std::wstring &dossier) {
    creer_dossiers(dossier); int n = 0;
    for (size_t o = 1; o + 0x40 < d.size(); o++) {
        if (d[o] != 'M' || d[o + 1] != 'Z') continue;
        uint32_t e = u32(&d[o + 0x3C]); if (e > 0x1000 || o + e + 0x200 > d.size() || memcmp(&d[o + e], "PE\0\0", 4)) continue;
        uint16_t nsec = u16(&d[o + e + 6]), topt = u16(&d[o + e + 20]); size_t sect = o + e + 24 + topt, fin = 0;
        if (sect + 40 * (size_t)nsec > d.size()) continue;
        for (int i = 0; i < nsec; i++) { size_t s = sect + 40 * i; fin = max<size_t>(fin, (size_t)u32(&d[s + 20]) + u32(&d[s + 16])); }
        if (!fin || o + fin > d.size()) continue;
        uint32_t rva_exp = (topt >= 104) ? u32(&d[o + e + 24 + 96]) : 0; std::string nom;
        for (int i = 0; i < nsec && rva_exp; i++) {
            size_t s = sect + 40 * i; uint32_t va = u32(&d[s + 12]), vs = u32(&d[s + 8]), brut = u32(&d[s + 20]);
            if (va <= rva_exp && rva_exp < va + max<uint32_t>(vs, 1)) {
                size_t off = o + rva_exp - va + brut; if (off + 16 > d.size()) break;
                size_t noff = o + u32(&d[off + 12]) - va + brut; if (noff >= d.size()) break;
                nom = (const char *)&d[noff];
            }
        }
        std::string b = nom; for (auto &c : b) c = (char)tolower((unsigned char)c);
        if (b != "proj.dll" && b != "dirapi.dll" && b != "iml32.dll") continue;
        std::wstring w(nom.begin(), nom.end());
        if (ecrire_fichier(dossier + L"\\" + w, &d[o], fin)) n++;
        o += fin - 1;
    }
    return n;
}

// ---------------------------------------------------------------- CAB (FDI de Windows)
namespace cab {
static std::wstring large(const char *s) { int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0); std::wstring w(n ? n - 1 : 0, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n); return w; }
static FNALLOC(alloc) { return malloc(cb); }
static FNFREE(libere) { free(pv); }
static FNOPEN(ouvrir) { HANDLE h = CreateFileW(large(pszFile).c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); return h == INVALID_HANDLE_VALUE ? -1 : (INT_PTR)h; }
static FNREAD(lire) { DWORD n = 0; return ReadFile((HANDLE)hf, pv, cb, &n, 0) ? n : (UINT)-1; }
static FNWRITE(ecrire) { DWORD n = 0; return WriteFile((HANDLE)hf, pv, cb, &n, 0) ? n : (UINT)-1; }
static FNCLOSE(fermer) { return CloseHandle((HANDLE)hf) ? 0 : -1; }
static FNSEEK(chercher) { return SetFilePointer((HANDLE)hf, dist, 0, seektype); }
struct Contexte { std::wstring dest; std::function<bool(const std::wstring &)> garder; std::vector<std::wstring> sortis; };
static FNFDINOTIFY(notifier) {
    auto *c = (Contexte *)pfdin->pv;
    if (fdint == fdintCOPY_FILE) {
        std::wstring nom = (pfdin->attribs & _A_NAME_IS_UTF) ? large(pfdin->psz1) : [&] { int n = MultiByteToWideChar(CP_ACP, 0, pfdin->psz1, -1, 0, 0); std::wstring w(n - 1, 0); MultiByteToWideChar(CP_ACP, 0, pfdin->psz1, -1, &w[0], n); return w; }();
        for (auto &ch : nom) if (ch == L'/') ch = L'\\';
        // composants « . » retirés : un chemin « \\?\ » ne les résout pas (MESURÉ le 2026-12-02 : l'installateur VC++ 2010 range
        // « .\.\.\DHtmlHeader.html » → CreateFile, erreur 3, avec une destination en chemin long)
        { std::wstring n2, part; for (size_t i = 0; i <= nom.size(); i++) { if (i == nom.size() || nom[i] == L'\\') { if (!part.empty() && part != L".") n2 += (n2.empty() ? L"" : L"\\") + part; part.clear(); } else part += nom[i]; }
          if (!n2.empty()) nom = n2; }
        if (nom.find(L"..") != std::wstring::npos || (nom.size() > 1 && nom[1] == L':') || nom[0] == L'\\') return -1;   // jamais hors du dossier
        if (c->garder && !c->garder(nom)) return 0;
        std::wstring cible = c->dest + L"\\" + nom; size_t p = cible.find_last_of(L'\\'); creer_dossiers(cible.substr(0, p));
        HANDLE h = CreateFileW(cible.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return -1;
        c->sortis.push_back(nom); return (INT_PTR)h;
    }
    if (fdint == fdintCLOSE_FILE_INFO) {
        FILETIME lt, ft; if (DosDateTimeToFileTime(pfdin->date, pfdin->time, &lt) && LocalFileTimeToFileTime(&lt, &ft)) SetFileTime((HANDLE)pfdin->hf, &ft, 0, &ft);
        CloseHandle((HANDLE)pfdin->hf); return TRUE;
    }
    return 0;
}
static std::string utf8(const std::wstring &w) { int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, 0, 0, 0, 0); std::string s(n - 1, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, 0, 0); return s; }
// liste ou déballe une archive ; garder(nom) choisit les fichiers (tous si vide)
static bool deballer(const std::wstring &archive, const std::wstring &dest, std::vector<std::wstring> &sortis, std::function<bool(const std::wstring &)> garder = nullptr) {
    ERF erf = {}; HFDI h = FDICreate(alloc, libere, ouvrir, lire, ecrire, fermer, chercher, cpuUNKNOWN, &erf); if (!h) return false;
    // FDI (cabinet.dll) ne connaît que les chemins classiques : le préfixe « \\?\ » des chemins longs (ajouté à tous les
    // chemins de l'importateur après le 2026-11-26) le fait échouer — MESURÉ le 2026-12-02 (VC++ 2010 : « archive
    // introuvable ») ; retiré pour FDI seule quand le chemin tient dans MAX_PATH
    std::wstring a = archive;
    if (a.rfind(L"\\\\?\\UNC\\", 0) == 0 && a.size() - 6 < MAX_PATH) a = L"\\" + a.substr(7);
    else if (a.rfind(L"\\\\?\\", 0) == 0 && a.size() - 4 < MAX_PATH) a = a.substr(4);
    size_t p = a.find_last_of(L'\\'); std::string nom = utf8(a.substr(p + 1)), chemin = utf8(a.substr(0, p + 1));
    Contexte c; c.dest = dest; c.garder = garder;
    BOOL ok = FDICopy(h, &nom[0], &chemin[0], 0, notifier, 0, &c); FDIDestroy(h);
    sortis = c.sortis; return ok != FALSE;
}
// noms des fichiers d'une archive, sans rien écrire
static bool lister(const std::wstring &archive, std::vector<std::wstring> &noms) {
    std::vector<std::wstring> rien; noms.clear();
    return deballer(archive, L"", rien, [&](const std::wstring &n) { noms.push_back(n); return false; });
}
}
}
