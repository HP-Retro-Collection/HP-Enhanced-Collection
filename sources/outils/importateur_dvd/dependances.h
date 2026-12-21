// dependances.h — les dépendances du lecteur des DVD-ROM (Shockwave 12, QuickTime 7, Apple Application Support, VC++ 2010,
// Xtra QuickTime 3), préparées SANS RIEN INSTALLER à partir des installateurs officiels (téléchargés avec l'accord de
// l'utilisateur, empreinte SHA-256 vérifiée) :
//  - un installateur .exe qui transporte une archive CAB (QuickTime, VC++ 2010) : l'archive est déballée (FDI) ;
//  - un .msi : son contenu est extrait selon la disposition « image administrative » de Windows Installer (dossiers de la
//    table Directory, partie SOURCE de DefaultDir, noms longs ; TARGETDIR à la racine), en lisant la base avec msi.dll
//    (lecture seule) et ses archives (internes « #nom » dans _Streams, ou voisines) avec FDI ;
//  - classes_com.txt : les classes COM que l'installateur enregistrerait (tables Registry, Class, ProgId), que le lecteur
//    sert EN MÉMOIRE (port de lecteur_dvdrom\classes_com.ps1, mais les fichiers sont résolus exactement, par leur clé).
#pragma once
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <functional>
#include "extracteurs.h"
#include "inflate.h"
#pragma comment(lib, "msi.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")

namespace deps {
using Ligne = std::vector<std::wstring>;
struct Msi {
    MSIHANDLE db = 0;
    explicit Msi(const std::wstring &f) { if (MsiOpenDatabaseW(f.c_str(), MSIDBOPEN_READONLY, &db) != ERROR_SUCCESS) db = 0; }
    ~Msi() { if (db) MsiCloseHandle(db); }
    std::vector<Ligne> requete(const wchar_t *sql, int colonnes) {
        std::vector<Ligne> r; MSIHANDLE v = 0, enr = 0;
        if (MsiDatabaseOpenViewW(db, sql, &v) != ERROR_SUCCESS) return r;
        if (MsiViewExecute(v, 0) == ERROR_SUCCESS) while (MsiViewFetch(v, &enr) == ERROR_SUCCESS) {
            Ligne l; for (int i = 1; i <= colonnes; i++) { DWORD n = 0; wchar_t vide[1] = L""; MsiRecordGetStringW(enr, i, vide, &n); std::wstring s(n + 1, 0); n++; MsiRecordGetStringW(enr, i, &s[0], &n); s.resize(n); l.push_back(s); }
            r.push_back(l); MsiCloseHandle(enr);
        }
        MsiCloseHandle(v); return r;
    }
    bool flux(const std::wstring &nom, const std::wstring &dest) {      // un flux de _Streams (archive interne) vers un fichier
        MSIHANDLE v = 0, enr = 0; std::wstring sql = L"SELECT `Data` FROM `_Streams` WHERE `Name`='" + nom + L"'";
        if (MsiDatabaseOpenViewW(db, sql.c_str(), &v) != ERROR_SUCCESS) return false;
        bool ok = false;
        if (MsiViewExecute(v, 0) == ERROR_SUCCESS && MsiViewFetch(v, &enr) == ERROR_SUCCESS) {
            HANDLE h = CreateFileW(dest.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
            if (h != INVALID_HANDLE_VALUE) { char b[65536]; DWORD n; ok = true;
                for (;;) { n = sizeof(b); if (MsiRecordReadStream(enr, 1, b, &n) != ERROR_SUCCESS) { ok = false; break; } if (!n) break; DWORD e; WriteFile(h, b, n, &e, 0); }
                CloseHandle(h); }
            MsiCloseHandle(enr);
        }
        MsiCloseHandle(v); return ok;
    }
};
static std::wstring nom_long(const std::wstring &s) { size_t p = s.find(L'|'); return p == std::wstring::npos ? s : s.substr(p + 1); }

// Contenu d'un MSI → <dest> (disposition d'image administrative). rendu : clé de fichier → chemin relatif écrit.
struct Extraction { std::map<std::wstring, std::wstring> fichiers, dossiers, bruts; std::wstring racine; size_t n = 0; std::wstring erreur; };
// racine : seul ce sous-dossier de l'image est gardé, et il devient la racine (Shockwave : « System32\Adobe », sans la copie de
// compatibilité « Macromed\Shockwave 10 » que le lecteur n'utilise pas) ; vide = tout
static std::wstring long_chemin(const std::wstring &p) { return p.size() >= 240 && p.rfind(L"\\\\?\\", 0) != 0 ? L"\\\\?\\" + p : p; }   // au-delà de MAX_PATH
static Extraction extraire_msi(const std::wstring &msi, const std::wstring &dest, const std::wstring &temp, std::function<void(const std::wstring &)> etat = nullptr, const std::wstring &racine = L"") {
    Extraction x; Msi m(msi); if (!m.db) { x.erreur = L"base MSI illisible : " + msi; return x; }
    // dossiers : parent + partie source de DefaultDir (nom long ; « . » = même dossier) ; TARGETDIR = racine
    std::map<std::wstring, std::pair<std::wstring, std::wstring>> dirs;
    for (auto &l : m.requete(L"SELECT `Directory`,`Directory_Parent`,`DefaultDir` FROM `Directory`", 3)) {
        std::wstring dd = l[2]; size_t c = dd.find(L':'); std::wstring nom = nom_long(c == std::wstring::npos ? dd : dd.substr(c + 1));
        dirs[l[0]] = { l[1], nom };
    }
    std::function<std::wstring(const std::wstring &, int)> chemin = [&](const std::wstring &d, int prof) -> std::wstring {
        auto it = dirs.find(d); if (it == dirs.end() || prof > 64) return L"";
        if (it->second.first.empty() || it->second.first == d) return L"";              // racine (TARGETDIR : SourceDir)
        std::wstring p = chemin(it->second.first, prof + 1), n = it->second.second;
        if (n.empty() || n == L".") return p;
        return p.empty() ? n : p + L"\\" + n;
    };
    auto &bruts = x.bruts; x.racine = racine;                   // chemins dans l'image complète (avant la racine)
    for (auto &d : dirs) { std::wstring c = chemin(d.first, 0); bruts[d.first] = c;
        if (!racine.empty()) { if (!_wcsicmp(c.c_str(), racine.c_str())) c.clear(); else if (!_wcsnicmp(c.c_str(), (racine + L"\\").c_str(), racine.size() + 1)) c = c.substr(racine.size() + 1); else c = L"?\\" + c; }
        x.dossiers[d.first] = c; }
    std::map<std::wstring, std::wstring> comp_dir; for (auto &l : m.requete(L"SELECT `Component`,`Directory_` FROM `Component`", 2)) comp_dir[l[0]] = l[1];
    std::map<std::wstring, std::wstring> cible;               // clé de fichier → chemin relatif
    for (auto &l : m.requete(L"SELECT `File`,`Component_`,`FileName` FROM `File`", 3)) {
        std::wstring d = bruts[comp_dir[l[1]]], c = (d.empty() ? L"" : d + L"\\") + nom_long(l[2]);
        if (!racine.empty()) { if (_wcsnicmp(c.c_str(), (racine + L"\\").c_str(), racine.size() + 1)) continue; c = c.substr(racine.size() + 1); }
        cible[l[0]] = c;
    }
    // archives : internes (« #nom » : flux de la base) ou voisines du .msi
    std::wstring dossier_msi = msi.substr(0, msi.find_last_of(L'\\'));
    for (auto &l : m.requete(L"SELECT `Cabinet` FROM `Media`", 1)) {
        if (l[0].empty()) continue; std::wstring cab;
        if (l[0][0] == L'#') { cab = temp + L"\\" + l[0].substr(1); if (!m.flux(l[0].substr(1), cab)) { x.erreur = L"archive interne illisible : " + l[0]; return x; } }
        else cab = dossier_msi + L"\\" + l[0];
        if (etat) etat(L"Déballage de " + l[0]);
        std::vector<std::wstring> sortis; std::wstring tcab = temp + L"\\cab";
        extr::creer_dossiers(tcab);
        if (!extr::cab::deballer(cab, tcab, sortis)) { x.erreur = L"archive illisible : " + l[0]; return x; }
        for (auto &cle : sortis) {                                 // dans les archives MSI, les fichiers portent leur CLÉ
            auto it = cible.find(cle); std::wstring src = tcab + L"\\" + cle;
            if (it == cible.end()) { extr::effacer(src, 2000); continue; }
            std::wstring d = dest + L"\\" + it->second; extr::creer_dossiers(long_chemin(d.substr(0, d.find_last_of(L'\\'))));
            extr::effacer(long_chemin(d)); if (extr::deplacer(src, long_chemin(d))) { x.fichiers[cle] = it->second; x.n++; }
            else if (x.erreur.empty()) x.erreur = L"écriture impossible (" + std::to_wstring(GetLastError()) + L") : " + it->second;
        }
        if (l[0][0] == L'#') DeleteFileW(cab.c_str());
    }
    return x;
}

// classes COM de l'installateur (tables Registry racine 0 = HKCR, Class, ProgId) → <dest>\classes_com.txt
static std::wstring resoudre(const std::wstring &v, const Extraction &x) {
    if (v.size() > 3 && v[0] == L'[' && v[1] == L'#' && v.back() == L']') { auto it = x.fichiers.find(v.substr(2, v.size() - 3)); return it == x.fichiers.end() ? L"" : it->second; }
    if (v.size() > 2 && v[0] == L'[' && v[1] == L'!') { auto it = x.fichiers.find(v.substr(2, v.find(L']') - 2)); return it == x.fichiers.end() ? L"" : it->second; }
    if (!v.empty() && v[0] == L'[') { size_t f = v.find(L']'); if (f == std::wstring::npos) return L""; auto it = x.bruts.find(v.substr(1, f - 1)); if (it == x.bruts.end()) return L"";
        std::wstring r = v.substr(f + 1); while (!r.empty() && r[0] == L'\\') r.erase(0, 1); std::wstring p = it->second.empty() ? r : it->second + L"\\" + r;
        if (!x.racine.empty()) { if (_wcsnicmp(p.c_str(), (x.racine + L"\\").c_str(), x.racine.size() + 1)) return L""; p = p.substr(x.racine.size() + 1); }
        for (auto &e : x.fichiers) if (!_wcsicmp(e.second.c_str(), p.c_str())) return e.second; }
    return L"";
}
static bool commence_par(const std::wstring &s, const wchar_t *p) { return !_wcsnicmp(s.c_str(), p, wcslen(p)); }
static bool finit_par(const std::wstring &s, const wchar_t *p) { size_t n = wcslen(p); return s.size() >= n && !_wcsicmp(s.c_str() + s.size() - n, p); }
static std::wstring majuscules(std::wstring s) { for (auto &c : s) c = towupper(c); return s; }
static void classes_com(const std::wstring &msi, const std::wstring &dest, const Extraction &x) {
    Msi m(msi); if (!m.db) return;
    std::wstring nom = msi.substr(msi.find_last_of(L'\\') + 1), t = L"# classes COM relevées dans " + nom + L" (importateur_dvd.exe dependances) — chemins relatifs à ce dossier\n";
    auto guid = [](const std::wstring &s) { return s.size() == 38 && s[0] == L'{' && s[37] == L'}'; };
    for (auto &l : m.requete(L"SELECT `Key`,`Name`,`Value` FROM `Registry` WHERE `Root` = 0", 3)) {
        const std::wstring &cle = l[0], &val = l[2]; if (!l[1].empty()) continue;
        size_t p = cle.find(L'\\');
        if (p != std::wstring::npos && !_wcsicmp(cle.c_str() + p, L"\\CLSID") && cle.find(L'\\', p + 1) == std::wstring::npos && guid(val)) {
            std::wstring prog = cle.substr(0, p); if (!_wcsicmp(prog.c_str(), L"CLSID") || !_wcsicmp(prog.c_str(), L"Interface") || !_wcsicmp(prog.c_str(), L"TypeLib") || !_wcsicmp(prog.c_str(), L"AppID")) continue;
            t += L"progid\t" + prog + L"\t" + majuscules(val) + L"\n";
        } else if (commence_par(cle, L"TypeLib\\") && cle.size() > 8 + 38 && finit_par(cle, L"\\win32")) {
            std::wstring c = majuscules(cle.substr(8, 38)), r = resoudre(val, x);
            t += r.empty() ? L"# bibliothèque de types introuvable dans le dossier extrait : " + c + L" " + val + L"\n" : L"typelib\t" + c + L"\t" + r + L"\n";
        } else if (commence_par(cle, L"CLSID\\") && cle.size() == 6 + 38 + 15 && finit_par(cle, L"\\InprocServer32")) {
            std::wstring c = majuscules(cle.substr(6, 38)), r = resoudre(val, x);
            t += r.empty() ? L"# serveur introuvable dans le dossier extrait : " + c + L" " + val + L"\n" : L"serveur\t" + c + L"\t" + r + L"\n";
        }
    }
    std::map<std::wstring, std::wstring> cles; for (auto &l : m.requete(L"SELECT `Component`,`KeyPath` FROM `Component`", 2)) cles[l[0]] = l[1];
    for (auto &l : m.requete(L"SELECT `CLSID`,`Context`,`Component_` FROM `Class`", 3)) {
        if (l[1] != L"InprocServer32") continue; std::wstring id = majuscules(l[0]), k = cles[l[2]], r = k.empty() ? L"" : resoudre(L"[#" + k + L"]", x);
        t += r.empty() ? L"# serveur introuvable dans le dossier extrait : " + id + L" (composant " + l[2] + L")\n" : L"serveur\t" + id + L"\t" + r + L"\n";
    }
    auto progs = m.requete(L"SELECT `ProgId`,`ProgId_Parent`,`Class_` FROM `ProgId`", 3);
    std::map<std::wstring, std::wstring> classe_de; for (auto &p : progs) if (!p[2].empty()) classe_de[p[0]] = majuscules(p[2]);
    for (auto &p : progs) { std::wstring id = !p[2].empty() ? majuscules(p[2]) : !p[1].empty() ? classe_de[p[1]] : L""; if (!id.empty()) t += L"progid\t" + p[0] + L"\t" + id + L"\n"; }
    std::string u = "\xEF\xBB\xBF"; int n = WideCharToMultiByte(CP_UTF8, 0, t.c_str(), (int)t.size(), 0, 0, 0, 0); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, t.c_str(), (int)t.size(), &s[0], n, 0, 0); u += s;
    extr::ecrire_fichier(dest + L"\\classes_com.txt", (const uint8_t *)u.data(), u.size());
}

// archives CAB transportées par un installateur .exe (signature MSCF + taille d'en-tête cohérente) → déballées dans <dest>
static int deballer_exe(const std::wstring &exe, const std::wstring &dest, const std::wstring &temp) {
    std::vector<uint8_t> d; if (!extr::lire_fichier(exe, d)) return -1; int n = 0;
    for (size_t i = 0; i + 36 < d.size(); i++) {
        if (d[i] != 'M' || memcmp(&d[i], "MSCF\0\0\0\0", 8)) continue;
        uint32_t taille = extr::u32(&d[i + 8]); if (taille < 64 || i + taille > d.size() || d[i + 24] != 3 || d[i + 25] != 1) continue;   // version 1.3
        std::wstring cab = temp + L"\\paquet_" + std::to_wstring(n) + L".cab"; extr::ecrire_fichier(cab, &d[i], taille);
        std::vector<std::wstring> sortis; if (extr::cab::deballer(cab, dest, sortis)) n++;
        DeleteFileW(cab.c_str()); i += taille - 1;
    }
    return n;
}

// ---------------------------------------------------------------- paquets d'Xtras de Shockwave (« .w32 »)
// RIFF « PCK2 » (tailles GROS-boutistes) : INFO, FLST (nombre d'entrées ; par entrée 4 octets, nom, version), SIGN/CERT
// (signature de l'éditeur ; l'empreinte du paquet est contrôlée au téléchargement), FILE (en-tête : sa taille, l'index de
// l'entrée en +4, taille décompressée en +12 ; puis le fichier compressé zlib) — relevé sur QuickTime3Asset.w32 (Adobe)
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static bool deballer_pck2(const std::wstring &paquet, const std::wstring &dest, std::vector<std::wstring> &sortis) {
    std::vector<uint8_t> d; if (!extr::lire_fichier(paquet, d) || d.size() < 12 || memcmp(&d[0], "RIFF", 4) || memcmp(&d[8], "PCK2", 4)) return false;
    std::vector<std::wstring> noms; size_t p = 12;
    while (p + 8 <= d.size()) {
        uint32_t n = be32(&d[p + 4]); if (p + 8 + n > d.size()) return false; const uint8_t *c = &d[p + 8];
        if (!memcmp(&d[p], "FLST", 4) && n >= 8) {
            uint32_t q = be32(c), nb = be32(c + 4);
            for (uint32_t i = 0; i < nb && q + 4 < n; i++) { q += 4; std::string nom((const char *)c + q, strnlen((const char *)c + q, n - q)); q += (uint32_t)nom.size() + 1;
                std::string ver((const char *)c + q, strnlen((const char *)c + q, n - q)); q += (uint32_t)ver.size() + 1; noms.push_back(std::wstring(nom.begin(), nom.end())); }
        } else if (!memcmp(&d[p], "FILE", 4) && n >= 0x1C) {
            uint32_t hs = be32(c), idx = be32(c + 4), taille = be32(c + 12);
            if (idx >= noms.size() || hs > n || noms[idx].find_first_of(L"\\/:") != std::wstring::npos) return false;
            std::vector<uint8_t> f; f.reserve(taille);
            if (!inflate_ec::zlib(c + hs, n - hs, f) || f.size() != taille) return false;
            extr::creer_dossiers(dest);
            if (!extr::ecrire_fichier(dest + L"\\" + noms[idx], f.data(), f.size())) return false;
            sortis.push_back(noms[idx]);
        }
        p += 8 + n + (n & 1);
    }
    return !sortis.empty();
}

// ---------------------------------------------------------------- empreinte et téléchargement
static std::wstring sha256(const std::wstring &f) {
    BCRYPT_ALG_HANDLE a = 0; BCRYPT_HASH_HANDLE h = 0; uint8_t r[32]; std::wstring s;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, 0, 0)) return s;
    BCryptCreateHash(a, &h, 0, 0, 0, 0, 0);
    HANDLE fh = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
    if (fh != INVALID_HANDLE_VALUE) { std::vector<uint8_t> b(1 << 20); DWORD n; while (ReadFile(fh, b.data(), (DWORD)b.size(), &n, 0) && n) BCryptHashData(h, b.data(), n, 0); CloseHandle(fh);
        BCryptFinishHash(h, r, 32, 0); wchar_t x[3]; for (auto c : r) { swprintf_s(x, L"%02x", c); s += x; } }
    BCryptDestroyHash(h); BCryptCloseAlgorithmProvider(a, 0); return s;
}
// téléchargement HTTP(S) (WinHTTP de Windows) ; avance(octets reçus, total)
static bool telecharger(const std::wstring &url, const std::wstring &dest, std::function<void(uint64_t, uint64_t)> avance, std::wstring &err) {
    URL_COMPONENTS u = { sizeof(u) }; wchar_t hote[256], chemin[2048]; u.lpszHostName = hote; u.dwHostNameLength = 256; u.lpszUrlPath = chemin; u.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u)) { err = L"adresse invalide"; return false; }
    HINTERNET s = WinHttpOpen(L"Enhanced Collection", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0); if (!s) { err = L"WinHTTP indisponible"; return false; }
    HINTERNET c = WinHttpConnect(s, hote, u.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", chemin, 0, 0, 0, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : 0;
    bool ok = r && WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(r, 0);
    DWORD code = 0, l = sizeof(code); if (ok) WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &code, &l, 0);
    if (!ok || code != 200) { err = ok ? L"réponse " + std::to_wstring(code) : L"connexion impossible (" + std::to_wstring(GetLastError()) + L")"; if (r) WinHttpCloseHandle(r); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s); return false; }
    wchar_t lg[32] = L""; l = sizeof(lg); uint64_t total = 0; if (WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH, 0, lg, &l, 0)) total = _wcstoui64(lg, 0, 10);
    std::wstring part = dest + L".partiel"; HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); uint64_t recu = 0;
    std::vector<char> b(1 << 16); DWORD n = 0;
    while (h != INVALID_HANDLE_VALUE && WinHttpReadData(r, b.data(), (DWORD)b.size(), &n) && n) { DWORD e; WriteFile(h, b.data(), n, &e, 0); recu += n; if (avance) avance(recu, total); }
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    WinHttpCloseHandle(r); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    if (!recu || (total && recu != total)) { DeleteFileW(part.c_str()); err = L"téléchargement incomplet"; return false; }
    extr::effacer(dest); return extr::deplacer(part, dest);
}
}
