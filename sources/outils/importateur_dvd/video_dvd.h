// video_dvd.h — sauvegarde DÉCHIFFRÉE du DVD-Vidéo d'un DVD bonus (décision de HPEC du 2026-11-13 : sauvegarde du support
// que l'utilisateur possède ; garde-fou : SEULEMENT depuis le DVD original, jamais une image ni une copie). Port C++ de
// outils_dvd\sauver_dvd.py : image .iso complète (même structure, mêmes menus, même navigation) dont les secteurs vidéo ne
// sont plus brouillés → VLC la lit sans le disque.
//  - le système de fichiers UDF (secteurs non brouillés) dit où commence chaque VOB : c'est là que libdvdcss cherche la clé
//    de titre (lecture « clé » au premier secteur de chaque VOB) ;
//  - paquets de 512 secteurs, sans franchir un début de VOB ; un paquet illisible est relu secteur par secteur (un secteur
//    non chiffré est repris brut ; un secteur illisible est remplacé par des zéros et compté) ;
//  - ancres UDF de fin reconstruites si le lecteur n'a pas pu lire les derniers secteurs (ECMA-167 3/8.4.2) ;
//  - contrôle final : aucun secteur ne reste brouillé ; empreinte SHA-256 écrite à côté de l'image.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>

namespace video {
static const uint32_t SECT = 2048, PAQUET = 512;
struct Lecteur {                                         // ce que la source sait faire (lecteur local ou agent DVD)
    std::function<bool(uint32_t, uint32_t, uint8_t *)> brut;             // secteurs tels quels
    std::function<bool()> css_ouvrir;
    std::function<bool(uint32_t, uint32_t, bool, uint8_t *)> css;        // secteurs déchiffrés (cle : relire la clé de titre ici)
    std::function<void()> css_fermer;
};
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static uint64_t u64(const uint8_t *p) { uint64_t v; memcpy(&v, p, 8); return v; }

// ---------------------------------------------------------------- UDF 1.02 (DVD-Vidéo)
struct Udf {
    Lecteur &l; uint32_t part = 0, racine = 0; bool ok = false;
    struct Ext { uint32_t lba; uint32_t lg; };
    struct Entree { bool dossier; uint64_t taille; std::vector<Ext> ext; std::vector<uint8_t> integre; };
    explicit Udf(Lecteur &x) : l(x) {
        std::vector<uint8_t> b(SECT); if (!l.brut(256, 1, b.data()) || u16(&b[0]) != 2) return;
        uint32_t long_vds = u32(&b[16]), pos_vds = u32(&b[20]); bool fsd_vu = false; uint32_t fsd = 0, p = 0; bool p_vu = false;
        for (uint32_t i = 0; i < long_vds / SECT; i++) {
            if (!l.brut(pos_vds + i, 1, b.data())) return; uint16_t tag = u16(&b[0]);
            if (tag == 5) { part = u32(&b[188]); p_vu = true; } else if (tag == 6) { fsd = u32(&b[248 + 4]); fsd_vu = true; } else if (tag == 8) break;
        }
        if (!p_vu || !fsd_vu || !l.brut(part + fsd, 1, b.data()) || u16(&b[0]) != 256) return;
        racine = u32(&b[400 + 4]); ok = true; (void)p;
    }
    bool entree(uint32_t lbn, Entree &e) {
        std::vector<uint8_t> d(SECT); if (!l.brut(part + lbn, 1, d.data())) return false;
        uint16_t tag = u16(&d[0]); uint32_t l_ea, l_ad, base;
        if (tag == 261) { l_ea = u32(&d[168]); l_ad = u32(&d[172]); base = 176; } else if (tag == 266) { l_ea = u32(&d[208]); l_ad = u32(&d[212]); base = 216; } else return false;
        e.dossier = d[16 + 11] == 4; e.taille = u64(&d[56]); int typ = u16(&d[16 + 18]) & 7;
        uint32_t p = base + l_ea, fin = std::min<uint32_t>(base + l_ea + l_ad, SECT);
        while (p < fin) {
            uint32_t lg, pos;
            if (typ == 0) { lg = u32(&d[p]); pos = u32(&d[p + 4]); p += 8; }
            else if (typ == 1) { lg = u32(&d[p]); pos = u32(&d[p + 4]); p += 16; }
            else if (typ == 3) { e.integre.assign(d.begin() + p, d.begin() + fin); return true; }
            else return false;
            if (lg & 0x3FFFFFFF) e.ext.push_back({ part + pos, lg & 0x3FFFFFFF });
        }
        return true;
    }
    // tous les fichiers : (chemin, taille, premier secteur ou 0)
    struct Fichier { std::wstring chemin; uint64_t taille; uint32_t lba; std::vector<Ext> ext; };
    void fichiers(uint32_t lbn, const std::wstring &chemin, std::vector<Fichier> &out, int prof = 0) {
        Entree e; if (prof > 16 || !entree(lbn, e)) return;
        std::vector<uint8_t> d = e.integre;
        for (auto &x : e.ext) { size_t o = d.size(); uint32_t n = (x.lg + SECT - 1) / SECT; d.resize(o + (size_t)n * SECT); if (!l.brut(x.lba, n, &d[o])) return; d.resize(o + x.lg); }
        size_t p = 0;
        while (p + 38 <= d.size()) {
            if (u16(&d[p]) != 257) break;
            uint8_t carac = d[p + 18], l_fi = d[p + 19]; uint32_t icb = u32(&d[p + 20 + 4]); uint16_t l_iu = u16(&d[p + 36]);
            const uint8_t *nb = &d[p + 38 + l_iu]; size_t suivant = (38 + l_iu + l_fi + 3) & ~3u;
            if (!(carac & 8) && l_fi > 0) {
                std::wstring nom;
                if (nb[0] == 8) for (int i = 1; i < l_fi; i++) nom += (wchar_t)nb[i];
                else for (int i = 1; i + 1 < l_fi; i += 2) nom += (wchar_t)(nb[i] << 8 | nb[i + 1]);
                std::wstring rel = chemin.empty() ? nom : chemin + L"\\" + nom; Entree f;
                if (entree(icb, f)) { if (f.dossier) fichiers(icb, rel, out, prof + 1); else out.push_back({ rel, f.taille, f.ext.empty() ? 0 : f.ext[0].lba, f.ext }); }
            }
            p += suivant;
        }
    }
};
static bool brouille(const uint8_t *s) { return s[0] == 0 && s[1] == 0 && s[2] == 1 && s[3] == 0xBA && (s[0x14] & 0x30) != 0; }

struct Resultat { bool ok = false; std::wstring erreur, sha256; uint32_t secteurs = 0, illisibles = 0, encore_brouilles = 0; };
// avance(fraction, détail)
static Resultat sauver(Lecteur &l, const std::wstring &sortie, std::function<void(double, const std::wstring &)> avance, std::function<bool()> annule) {
    Resultat r; std::vector<uint8_t> b(SECT * PAQUET);
    if (!l.brut(16, 1, b.data()) || memcmp(&b[1], "CD001", 5)) { r.erreur = L"descripteur de volume illisible"; return r; }
    uint32_t total = u32(&b[80]);
    Udf u(l); if (!u.ok) { r.erreur = L"système de fichiers UDF illisible"; return r; }
    std::vector<Udf::Fichier> fs; u.fichiers(u.racine, L"", fs);
    // Seuls les secteurs des VOB passent par libdvdcss. libdvdcss « déchiffre » tout secteur dont l'octet 0x14 a les bits
    // 0x30, sans vérifier que c'est un paquet MPEG : un secteur d'IFO/BUP (ou d'UDF) qui a ces bits par hasard serait
    // détruit (octets 0x80-0x7FF) avec la clé du dernier VOB lu — relevé sur les IFO des DVD bonus HP2 et HP3 (PGC de
    // menus français illisibles). Le reste du disque est copié brut.
    std::vector<uint32_t> debuts; std::vector<std::pair<uint32_t, uint32_t>> vobs;            // [début, fin[
    for (auto &f : fs) if (f.taille && f.lba && f.chemin.size() > 4 && !_wcsicmp(f.chemin.c_str() + f.chemin.size() - 4, L".VOB")) {
        debuts.push_back(f.lba); vobs.push_back({ f.lba, f.lba + (uint32_t)((f.taille + SECT - 1) / SECT) }); }
    std::sort(debuts.begin(), debuts.end()); debuts.erase(std::unique(debuts.begin(), debuts.end()), debuts.end());
    std::vector<uint32_t> coupures = debuts; for (auto &v : vobs) coupures.push_back(v.second);
    std::sort(coupures.begin(), coupures.end()); coupures.erase(std::unique(coupures.begin(), coupures.end()), coupures.end());
    auto dans_vob = [&](uint32_t s) { for (auto &v : vobs) if (s >= v.first && s < v.second) return true; return false; };
    if (!l.css_ouvrir()) { r.erreur = L"déchiffrement CSS impossible (libdvdcss)"; return r; }
    HANDLE h = CreateFileW(sortie.c_str(), GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if (h == INVALID_HANDLE_VALUE) { l.css_fermer(); r.erreur = L"écriture impossible : " + sortie; return r; }
    uint32_t lba = 0; bool cle_due = true; DWORD dernier = 0;
    while (lba < total) {
        if (annule && annule()) { CloseHandle(h); l.css_fermer(); DeleteFileW(sortie.c_str()); r.erreur = L"annulé"; return r; }
        auto prochaine = std::upper_bound(coupures.begin(), coupures.end(), lba);
        uint32_t n = std::min<uint32_t>({ PAQUET, total - lba, prochaine == coupures.end() ? total - lba : *prochaine - lba });
        if (!dans_vob(lba)) {                                 // hors VOB : copie brute, jamais de déchiffrement
            if (!l.brut(lba, n, b.data()))
                for (uint32_t k = 0; k < n; k++) { uint8_t *s = &b[(size_t)k * SECT]; if (!l.brut(lba + k, 1, s)) { memset(s, 0, SECT); r.illisibles++; } }
            DWORD e; if (!WriteFile(h, b.data(), n * SECT, &e, 0) || e != n * SECT) { CloseHandle(h); l.css_fermer(); r.erreur = L"écriture de l'image impossible (disque plein ?)"; return r; }
            lba += n; cle_due = true; continue;
        }
        bool est_debut = std::binary_search(debuts.begin(), debuts.end(), lba), cle = false;
        if (est_debut) cle = true;
        else if (cle_due) {                                   // reprise au milieu d'un VOB : la clé de son début
            auto av = std::upper_bound(debuts.begin(), debuts.end(), lba); if (av != debuts.begin()) { std::vector<uint8_t> t(SECT); l.css(*(av - 1), 1, true, t.data()); }
        }
        cle_due = false;
        if (!l.css(lba, n, cle, b.data())) {                 // paquet illisible : secteur par secteur
            for (uint32_t k = 0; k < n; k++) {
                uint8_t *s = &b[(size_t)k * SECT];
                if (l.css(lba + k, 1, false, s)) continue;
                if (l.brut(lba + k, 1, s) && !brouille(s)) continue;
                memset(s, 0, SECT); r.illisibles++;
            }
        }
        DWORD e; if (!WriteFile(h, b.data(), n * SECT, &e, 0) || e != n * SECT) { CloseHandle(h); l.css_fermer(); r.erreur = L"écriture de l'image impossible (disque plein ?)"; return r; }
        lba += n;
        if (avance && GetTickCount() - dernier > 300) { dernier = GetTickCount(); wchar_t t[64]; swprintf_s(t, L"%.0f Mo sur %.0f", lba * (double)SECT / 1e6, total * (double)SECT / 1e6); avance((double)lba / total, t); }
    }
    l.css_fermer(); r.secteurs = total;
    // ancres UDF de fin : copie de celle du secteur 256, avec SA position et la somme de contrôle de l'étiquette recalculée
    std::vector<uint8_t> ancre(SECT), lu(SECT); LARGE_INTEGER o; DWORD e;
    o.QuadPart = 256LL * SECT; SetFilePointerEx(h, o, 0, FILE_BEGIN); ReadFile(h, ancre.data(), SECT, &e, 0);
    if (u16(&ancre[0]) == 2) for (uint32_t pos : { total - 256, total - 1 }) {
        o.QuadPart = (LONGLONG)pos * SECT; SetFilePointerEx(h, o, 0, FILE_BEGIN); ReadFile(h, lu.data(), SECT, &e, 0);
        if (std::any_of(lu.begin(), lu.end(), [](uint8_t c) { return c != 0; })) continue;
        std::vector<uint8_t> c = ancre; memcpy(&c[12], &pos, 4); uint8_t s = 0; for (int i = 0; i < 16; i++) if (i != 4) s += c[i]; c[4] = s;
        SetFilePointerEx(h, o, 0, FILE_BEGIN); WriteFile(h, c.data(), SECT, &e, 0);
    }
    // contrôle : plus aucun secteur brouillé
    o.QuadPart = 0; SetFilePointerEx(h, o, 0, FILE_BEGIN);
    for (uint32_t i = 0; i < total; i += PAQUET) { uint32_t n = std::min(PAQUET, total - i); if (!ReadFile(h, b.data(), n * SECT, &e, 0)) break;
        for (uint32_t k = 0; k < n; k++) if (brouille(&b[(size_t)k * SECT])) r.encore_brouilles++; }
    CloseHandle(h);
    r.ok = r.encore_brouilles == 0; if (!r.ok) r.erreur = std::to_wstring(r.encore_brouilles) + L" secteurs encore brouillés";
    return r;
}

// Sauvegarde LIMITÉE AUX JEUX (décision de HPEC du 2026-11-23 : seulement les jeux des menus vidéo dans le launcher) :
// dans <dossier>\VIDEO_TS\, tous les IFO/BUP (bruts — jamais par libdvdcss, voir plus haut) et SEULEMENT les VOB des VTS
// dont les jeux lisent la vidéo (déchiffrés, clé de titre relue au début de chaque VOB). Contrôle : aucun secteur brouillé.
static Resultat sauver_jeux(Lecteur &l, const std::wstring &dossier, const std::vector<int> &vts, std::function<void(double, const std::wstring &)> avance, std::function<bool()> annule) {
    Resultat r; Udf u(l); if (!u.ok) { r.erreur = L"système de fichiers UDF illisible"; return r; }
    std::vector<Udf::Fichier> fs, choisis; u.fichiers(u.racine, L"", fs);
    // VTS 0 = VIDEO_TS.VOB (menus du VMGM : un jeu « disque entier » peut y naviguer)
    auto vob_du_jeu = [&](const std::wstring &n) {
        if (!_wcsicmp(n.c_str(), L"VIDEO_TS.VOB")) return std::find(vts.begin(), vts.end(), 0) != vts.end();
        if (n.size() != 12 || _wcsnicmp(n.c_str(), L"VTS_", 4)) return false; int v = _wtoi(n.substr(4, 2).c_str());
        return std::find(vts.begin(), vts.end(), v) != vts.end(); };
    uint64_t total = 0;
    for (auto &f : fs) {
        if (_wcsnicmp(f.chemin.c_str(), L"VIDEO_TS\\", 9) || f.ext.empty()) continue;
        std::wstring n = f.chemin.substr(9), ext = n.size() > 4 ? n.substr(n.size() - 4) : L"";
        if (!_wcsicmp(ext.c_str(), L".IFO") || !_wcsicmp(ext.c_str(), L".BUP") || (!_wcsicmp(ext.c_str(), L".VOB") && vob_du_jeu(n))) { choisis.push_back(f); total += f.taille; }
    }
    std::wstring dest = dossier + L"\\VIDEO_TS"; CreateDirectoryW(dossier.c_str(), 0); CreateDirectoryW(dest.c_str(), 0);
    if (!l.css_ouvrir()) { r.erreur = L"déchiffrement CSS impossible (libdvdcss)"; return r; }
    std::vector<uint8_t> b((size_t)SECT * PAQUET); uint64_t fait = 0; DWORD dernier = 0;
    for (auto &f : choisis) {
        std::wstring n = f.chemin.substr(9); bool vob = !_wcsicmp(n.c_str() + n.size() - 4, L".VOB");
        HANDLE h = CreateFileW((dest + L"\\" + n).c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
        if (h == INVALID_HANDLE_VALUE) { l.css_fermer(); r.erreur = L"écriture impossible : " + n; return r; }
        bool premier = true;
        for (auto &e : f.ext) {
            uint32_t lba = e.lba, reste = (e.lg + SECT - 1) / SECT, octets = e.lg;
            while (reste) {
                if (annule && annule()) { CloseHandle(h); l.css_fermer(); r.erreur = L"annulé"; return r; }
                uint32_t n_s = std::min(PAQUET, reste); bool ok;
                if (!vob) ok = l.brut(lba, n_s, b.data());
                else { ok = l.css(lba, n_s, premier, b.data());
                    if (!ok) for (uint32_t k = 0; k < n_s; k++) { uint8_t *s = &b[(size_t)k * SECT];
                        if (l.css(lba + k, 1, premier && k == 0, s)) continue; if (l.brut(lba + k, 1, s) && !brouille(s)) continue; memset(s, 0, SECT); r.illisibles++; }
                    for (uint32_t k = 0; k < n_s; k++) if (brouille(&b[(size_t)k * SECT])) r.encore_brouilles++; }
                if (!ok && !vob) for (uint32_t k = 0; k < n_s; k++) { uint8_t *s = &b[(size_t)k * SECT]; if (!l.brut(lba + k, 1, s)) { memset(s, 0, SECT); r.illisibles++; } }
                premier = false;
                DWORD w, a_ecrire = (DWORD)std::min<uint64_t>((uint64_t)n_s * SECT, octets);
                if (!WriteFile(h, b.data(), a_ecrire, &w, 0) || w != a_ecrire) { CloseHandle(h); l.css_fermer(); r.erreur = L"écriture de la vidéo impossible (disque plein ?)"; return r; }
                lba += n_s; reste -= n_s; octets -= a_ecrire; fait += a_ecrire; r.secteurs += n_s;
                if (avance && GetTickCount() - dernier > 300) { dernier = GetTickCount(); wchar_t t[96]; swprintf_s(t, L"%s — %.0f Mo sur %.0f", n.c_str(), fait / 1e6, total / 1e6); avance(total ? (double)fait / total : 1, t); }
            }
        }
        CloseHandle(h);
    }
    l.css_fermer();
    r.ok = r.encore_brouilles == 0; if (!r.ok) r.erreur = std::to_wstring(r.encore_brouilles) + L" secteurs encore brouillés";
    return r;
}
}
