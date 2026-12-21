// importateur_dvd.exe — l'importateur des DVD bonus de la collection (Accio, branche DVD). Natif, autonome : ni Python, ni
// ffmpeg, ni outil tiers ; tout ce qu'il utilise est dans Windows (Media Foundation, FDI/cabinet.dll) ou dans son propre
// code (DES d'iPIX, extracteurs Director/CineMac/SWF). Les programmes du disque ne sont JAMAIS exécutés : ils sont relus
// comme des données. Le disque n'est jamais modifié.
//
// Ce qu'il fait d'un DVD bonus InterActual (HP1 à HP5, et tout disque du même modèle, HP4 compris) :
//  1. reconnaissance : fichier disc.id (identifiant InterActual + nom) ;
//  2. copie de la partie PC (tout sauf VIDEO_TS/AUDIO_TS) dans <destination>\<DVD>\pc\ ;
//  3. découverte GÉNÉRIQUE de ce que les pages lançaient (InterActual.Launch), en rejouant la routine du disque :
//     - IPLaunch.exe + config.ini (section = argument) : programme « installé » (InstalledAppFilename) cherché dans les
//       archives CAB du dossier, contenu à ouvrir (InstalledAppParameters « PATH:\… ») ; sinon c'est un installateur ;
//     - tout autre exécutable reconnu par sa signature : économiseur CineMac, projecteur Director, animation Flash ;
//     et extraction de leur contenu dans <DVD>\pc_extraits\ (même arborescence que le disque) ;
//  4. visites IPIX (.360) : déchiffrées puis converties en MP4 (H.264/AAC, Media Foundation) — SEULEMENT si la source est
//     le DVD ORIGINAL (garde-fou voulu par HPEC, comme le CSS) ;
//  5. <DVD>\remplacements.json (programme d'origine + argument → ce que le launcher montre à la place) et
//     <DVD>\import.json (rapport). Tout est préparé dans <DVD>.import\ puis mis en place d'un coup (annuler = rien).
//
// Usage : importateur_dvd.exe detecter
//         importateur_dvd.exe identifier --source=<X:|dossier|image.iso|agent:hôte:X>
//         importateur_dvd.exe importer   --source=<…> --destination=<dossier des DVD> [--sans-video]
//                                       [--iso=<image à écrire, ou dossier des images, quand la source est le DVD original>]
//         [--sans-verrou-original] : TEMPORAIRE (essais) — une image .iso ou un dossier compte comme l original
// Sortie : une ligne JSON par événement (UTF-8) : disque, etape, avance, note, programme, fin, erreur.
// Chemins longs (2026-11-26) : tous les chemins reçus passent en « \\?\ » (voir chemin_long) — vérifié : destination à
// 173 caractères de profondeur, 680 fichiers jusqu'à 314 caractères (l'ancienne version échouait au premier fichier).
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shlwapi.h>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <mutex>
#include <memory>
#include <algorithm>
#include <functional>
// ================================================================== CHEMINS LONGS (2026-11-26)
// Le dossier d'un DVD porte son titre complet (« DVD Harry Potter et la Chambre des secrets (DVD bonus collector) ») : dans
// une collection rangée profondément, des chemins dépassent MAX_PATH (260 ; 248 pour un dossier) et les appels classiques
// échouent (mesuré : échec dès la création du dossier, collection d'essai à 107 caractères de profondeur). Tous les chemins
// reçus sont donc rendus ABSOLUS et préfixés « \\?\ » (« \\?\UNC\ » pour un partage réseau) : les fonctions « W » de
// Windows acceptent alors jusqu'à ~32 000 caractères, sans réglage système (LongPathsEnabled n'est pas activé par défaut).
// chemin_court() retire le préfixe pour ce qui ne le comprend pas : la sortie JSON lue par le launcher, le dossier de
// travail de CreateProcess, Media Foundation.
static std::wstring chemin_long(std::wstring p) {
    if (p.empty() || p.rfind(L"\\\\?\\", 0) == 0) return p;
    for (auto &c : p) if (c == L'/') c = L'\\';
    wchar_t t[4096]; DWORD n = GetFullPathNameW(p.c_str(), 4096, t, nullptr);
    if (n && n < 4096) p = t;
    if (p.rfind(L"\\\\", 0) == 0) return L"\\\\?\\UNC\\" + p.substr(2);
    if (p.size() >= 2 && p[1] == L':') return L"\\\\?\\" + p;
    return p;
}
static std::wstring chemin_court(const std::wstring &p) {
    if (p.rfind(L"\\\\?\\UNC\\", 0) == 0) return L"\\\\" + p.substr(8);
    if (p.rfind(L"\\\\?\\", 0) == 0) return p.substr(4);
    return p;
}
#include "des_ipix.h"
#include "extracteurs.h"
#include "conversion_mf.h"
#include "dependances.h"
#include "video_dvd.h"
#include "jeux_dvd.h"
extern "C" {
#include "dvdcss/dvdcss.h"              // libdvdcss 1.4.3 (GPL v2), compilée dedans comme dans l'agent DVD
}
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "ole32.lib")

// ================================================================== sortie JSON (une ligne par événement)
static std::string utf8(const std::wstring &w) { if (w.empty()) return {}; int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), 0, 0, 0, 0); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, 0, 0); return s; }
static std::wstring large(const std::string &s) { if (s.empty()) return {}; int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n); return w; }
static std::wstring depuis_ansi(const std::string &s) { int n = MultiByteToWideChar(1252, 0, s.c_str(), (int)s.size(), 0, 0); std::wstring w(n, 0); MultiByteToWideChar(1252, 0, s.c_str(), (int)s.size(), &w[0], n); return w; }
static std::string js(const std::wstring &w) {
    std::string s = utf8(chemin_court(w)), o = "\"";             // jamais de « \\?\ » vers le launcher ni dans les .json écrits
    for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c < 0x20) { char b[8]; sprintf_s(b, "\\u%04x", c); o += b; } else o += (char)c; }
    return o + "\"";
}
struct Obj {                                       // petit constructeur d'objet JSON
    std::string s;
    Obj &t(const char *k, const std::wstring &v) { s += (s.empty() ? "" : ",") + std::string("\"") + k + "\":" + js(v); return *this; }
    Obj &n(const char *k, double v) { char b[64]; sprintf_s(b, "%.15g", v); s += (s.empty() ? "" : ",") + std::string("\"") + k + "\":" + b; return *this; }
    Obj &b(const char *k, bool v) { s += (s.empty() ? "" : ",") + std::string("\"") + k + "\":" + (v ? "true" : "false"); return *this; }
    Obj &brut(const char *k, const std::string &v) { s += (s.empty() ? "" : ",") + std::string("\"") + k + "\":" + v; return *this; }
    std::string str() const { return "{" + s + "}"; }
};
static std::mutex g_sortie;
static HANDLE g_journal = INVALID_HANDLE_VALUE;     // --journal=<fichier> : copie des événements (importateur lancé avec l'autorisation
                                                     // de Windows pour écrire sous Program Files : sa sortie n'est pas partageable)
static void emettre(const Obj &o) {
    std::lock_guard<std::mutex> l(g_sortie); std::string s = o.str() + "\n"; fwrite(s.data(), 1, s.size(), stdout); fflush(stdout);
    if (g_journal != INVALID_HANDLE_VALUE) { DWORD e; WriteFile(g_journal, s.data(), (DWORD)s.size(), &e, 0); FlushFileBuffers(g_journal); }
}
static void note(const std::wstring &t) { emettre(Obj().t("evenement", L"note").t("texte", t)); }
static int erreur(const std::wstring &t) { emettre(Obj().t("evenement", L"erreur").t("texte", t)); return 1; }

static std::wstring minus(std::wstring s) { for (auto &c : s) c = towlower(c); return s; }
static std::wstring barres(std::wstring s) { for (auto &c : s) if (c == L'\\') c = L'/'; return s; }
static bool commence(const std::wstring &s, const std::wstring &p) { return s.size() >= p.size() && !_wcsnicmp(s.c_str(), p.c_str(), p.size()); }
static bool finit(const std::wstring &s, const std::wstring &p) { return s.size() >= p.size() && !_wcsicmp(s.c_str() + s.size() - p.size(), p.c_str()); }
static bool existe(const std::wstring &f) { return GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES; }
static void supprimer_arbre(const std::wstring &d) {
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { do { std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue; std::wstring p = d + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) supprimer_arbre(p); else { SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL); extr::effacer(p, 5000); } } while (FindNextFileW(h, &fd)); FindClose(h); }
    extr::insister([&] { return RemoveDirectoryW(d.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND; }, 3000);
}

// ================================================================== sources : dossier, image .iso, lecteur local, agent DVD
// VERROU « disque original » (vidéo CSS, IPIX) : levé temporairement par --sans-verrou-original (voir SourceImage)
static bool g_verrou_leve = false;
struct Fichier { std::wstring rel; uint64_t taille; };
struct Source {
    virtual ~Source() {}
    virtual bool ouvrir(std::wstring &err) = 0;
    virtual std::vector<Fichier> lister() = 0;                        // tout le disque (chemins relatifs, « \ »)
    virtual bool copier(const Fichier &f, const std::wstring &dest, std::function<void(uint64_t)> avance, std::wstring &err) = 0;
    virtual bool original() = 0;                                        // le DVD original est-il physiquement là ?
    virtual std::wstring description() = 0;
    virtual std::wstring image() { return L""; }                         // chemin de l'image .iso si la source en est une
    virtual bool lecteur_video(video::Lecteur &) { return false; }       // secteurs du disque (DVD-Vidéo) : lecteur local ou agent
};
// un dossier : copie d'un disque (essais, édition personnelle de HPEC) ; jamais « original »
struct SourceDossier : Source {
    std::wstring racine; explicit SourceDossier(std::wstring r) : racine(r) { while (!racine.empty() && racine.back() == L'\\') racine.pop_back(); }
    bool ouvrir(std::wstring &err) override { if (!existe(racine + L"\\disc.id")) { err = L"aucun fichier disc.id dans " + racine + L" : pas un DVD InterActual"; return false; } return true; }
    void parcourir(const std::wstring &rel, std::vector<Fichier> &v) {
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((racine + L"\\" + rel + L"*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
        do { std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) parcourir(rel + n + L"\\", v);
            else v.push_back({ rel + n, ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow }); } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::vector<Fichier> lister() override { std::vector<Fichier> v; parcourir(L"", v); return v; }
    struct Rappel { std::function<void(uint64_t)> f; };
    static DWORD CALLBACK progression(LARGE_INTEGER, LARGE_INTEGER fait, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD, HANDLE, HANDLE, LPVOID c) { auto *r = (Rappel *)c; if (r->f) r->f((uint64_t)fait.QuadPart); return PROGRESS_CONTINUE; }
    bool copier(const Fichier &f, const std::wstring &dest, std::function<void(uint64_t)> avance, std::wstring &err) override {
        Rappel r{ avance }; if (CopyFileExW((racine + L"\\" + f.rel).c_str(), dest.c_str(), progression, &r, 0, 0)) { SetFileAttributesW(dest.c_str(), FILE_ATTRIBUTE_NORMAL); return true; }
        err = L"copie impossible (" + std::to_wstring(GetLastError()) + L") : " + f.rel; return false;
    }
    bool original() override { return g_verrou_leve; }
    std::wstring description() override { return L"dossier " + racine; }
};
// le lecteur de DVD de ce PC (X:) : original si Windows le donne pour un lecteur optique et qu'un DVD-Vidéo y est
struct SourceLecteur : SourceDossier {
    wchar_t x; explicit SourceLecteur(wchar_t l) : SourceDossier(std::wstring(1, l) + L":"), x(l) {}
    bool original() override { std::wstring r = std::wstring(1, x) + L":\\"; return GetDriveTypeW(r.c_str()) == DRIVE_CDROM && existe(r + L"VIDEO_TS"); }
    std::wstring description() override { return std::wstring(L"lecteur ") + x + L":"; }
    // secteurs bruts (\\.\X:, lecture non tamponnée : tampon aligné) ; CSS : libdvdcss (cache coupé : rien n'est écrit)
    HANDLE brut_h = INVALID_HANDLE_VALUE; uint8_t *aligne = nullptr; dvdcss_t css = nullptr;
    ~SourceLecteur() { if (brut_h != INVALID_HANDLE_VALUE) CloseHandle(brut_h); if (aligne) VirtualFree(aligne, 0, MEM_RELEASE); if (css) dvdcss_close(css); }
    bool lecteur_video(video::Lecteur &l) override {
        if (!original()) return false;
        std::wstring dev = std::wstring(L"\\\\.\\") + x + L":";
        brut_h = CreateFileW(dev.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, 0);
        if (brut_h == INVALID_HANDLE_VALUE) return false;
        aligne = (uint8_t *)VirtualAlloc(0, video::SECT * video::PAQUET, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        l.brut = [this](uint32_t lba, uint32_t n, uint8_t *b) { LARGE_INTEGER o; o.QuadPart = (LONGLONG)lba * video::SECT; DWORD lu = 0;
            if (!SetFilePointerEx(brut_h, o, 0, FILE_BEGIN) || !ReadFile(brut_h, aligne, n * video::SECT, &lu, 0) || lu != n * video::SECT) return false; memcpy(b, aligne, lu); return true; };
        l.css_ouvrir = [this]() { _putenv("DVDCSS_CACHE=off"); _putenv("DVDCSS_VERBOSE=0"); char c[3] = { (char)x, ':', 0 }; css = dvdcss_open(c); return css != nullptr; };
        l.css = [this](uint32_t lba, uint32_t n, bool cle, uint8_t *b) { if (dvdcss_seek(css, (int)lba, cle ? DVDCSS_SEEK_KEY : DVDCSS_SEEK_MPEG) != (int)lba) return false;
            return dvdcss_read(css, b, (int)n, DVDCSS_READ_DECRYPT) == (int)n; };
        l.css_fermer = [this]() { if (css) dvdcss_close(css); css = nullptr; };
        return true;
    }
};
// l'agent DVD (outils_dvd\agent_win7\agent_dvd.exe) : le lecteur d'un autre PC du réseau local, lu à distance ; le disque y
// est physiquement présent, donc « original »
struct SourceAgent : Source {
    std::string hote; wchar_t x; SOCKET s = INVALID_SOCKET; std::string tampon;
    SourceAgent(std::string h, wchar_t l) : hote(h), x(l) {}
    ~SourceAgent() { if (s != INVALID_SOCKET) { envoyer("BYE"); closesocket(s); } }
    void envoyer(const std::string &l) { std::string m = l + "\n"; send(s, m.data(), (int)m.size(), 0); }
    bool octets(char *p, size_t n) { while (n) { if (!tampon.empty()) { size_t k = std::min(n, tampon.size()); memcpy(p, tampon.data(), k); tampon.erase(0, k); p += k; n -= k; continue; }
        char b[65536]; int r = recv(s, b, sizeof(b), 0); if (r <= 0) return false; tampon.append(b, r); } return true; }
    bool ligne(std::string &l) { l.clear(); for (;;) { size_t p = tampon.find('\n'); if (p != std::string::npos) { l = tampon.substr(0, p); tampon.erase(0, p + 1); if (!l.empty() && l.back() == '\r') l.pop_back(); return true; }
        char b[65536]; int r = recv(s, b, sizeof(b), 0); if (r <= 0) return false; tampon.append(b, r); } }
    bool lignes(const std::string &ordre, std::vector<std::string> &v) { envoyer(ordre); v.clear(); std::string l; while (ligne(l)) { if (l == ".") return true; if (v.empty() && !l.compare(0, 3, "ERR")) return false; v.push_back(l); } return false; }
    bool ouvrir(std::wstring &err) override {
        WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); addrinfo *ai = 0, h = {}; h.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(hote.c_str(), "4322", &h, &ai) || !ai) { err = L"agent DVD introuvable : " + large(hote); return false; }
        s = socket(ai->ai_family, SOCK_STREAM, 0); if (connect(s, ai->ai_addr, (int)ai->ai_addrlen)) { freeaddrinfo(ai); err = L"agent DVD injoignable : " + large(hote); return false; }
        freeaddrinfo(ai); DWORD delai = 120000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&delai, sizeof(delai));
        envoyer("PING"); std::string l; if (!ligne(l) || l.compare(0, 2, "OK")) { err = L"agent DVD : réponse inattendue"; return false; }
        { size_t p = l.find_last_of(' '); double v = p == std::string::npos ? 0 : atof(l.c_str() + p + 1); continu = v >= 2.09; }
        std::vector<std::string> v; if (!lignes(std::string("INFO ") + (char)x, v)) { err = L"agent DVD : aucun disque en " + std::wstring(1, x) + L":"; return false; }
        return true;
    }
    std::vector<Fichier> lister() override {
        std::vector<Fichier> r; std::vector<std::string> v; lignes(std::string("TREE ") + (char)x + ":\\", v);
        for (auto &l : v) { if (l.size() < 3 || l[0] != 'F') continue; size_t a = l.find(' ', 2); if (a == std::string::npos) continue;
            std::wstring rel = large(l.substr(a + 1)); r.push_back({ rel, _strtoui64(l.c_str() + 2, 0, 10) }); }
        return r;
    }
    bool copier(const Fichier &f, const std::wstring &dest, std::function<void(uint64_t)> avance, std::wstring &err) override {
        envoyer("GET " + std::string(1, (char)x) + ":\\" + utf8(f.rel)); std::string l;
        if (!ligne(l) || l.compare(0, 3, "OK ")) { err = L"agent DVD : " + large(l) + L" (" + f.rel + L")"; return false; }
        uint64_t n = _strtoui64(l.c_str() + 3, 0, 10), recu = 0; HANDLE h = CreateFileW(dest.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
        std::vector<char> b(1 << 20); bool ok = h != INVALID_HANDLE_VALUE;
        while (recu < n) { size_t k = (size_t)std::min<uint64_t>(b.size(), n - recu); if (!octets(b.data(), k)) { err = L"agent DVD : flux coupé"; ok = false; break; }
            DWORD e; if (ok) WriteFile(h, b.data(), (DWORD)k, &e, 0); recu += k; if (avance) avance(recu); }
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h); return ok;
    }
    bool original() override { return true; }
    std::wstring description() override { return L"agent DVD " + large(hote) + L", lecteur " + std::wstring(1, x) + L":"; }
    bool binaire(const std::string &ordre, uint8_t *b, size_t attendu) {
        envoyer(ordre); std::string l; if (!ligne(l) || l.compare(0, 3, "OK ")) return false;
        size_t n = (size_t)_strtoui64(l.c_str() + 3, 0, 10); if (n != attendu) { std::vector<char> poubelle(n); octets(poubelle.data(), n); return false; }
        return octets((char *)b, n);
    }
    // ---- LECTURE CONTINUE (agent 2.1, 2026-11-26) : mesuré avec l'agent 2.0, le lecteur et le réseau travaillaient chacun à
    // leur tour (lecture normale 2,6 Mo/s, CSS 1,5 Mo/s, réseau seul 5,3 Mo/s) ; l'ordre LIRE fait lire le disque EN AVANCE
    // pendant que le bloc précédent voyage. Fenêtres de 4 Mo ; une petite lecture (n < 32 : UDF, IFO, reprises secteur par
    // secteur) reste une commande directe, après avoir vidé le flux en cours.
    bool continu = false;
    struct { bool actif = false; std::string mode; uint32_t pos = 0; std::string dispo; } fx;
    static const uint32_t FENETRE = 2048;
    void vider_flux() {
        std::string l;
        while (fx.actif && ligne(l)) {
            if (l == ".") break;
            if (l[0] == 'B') { size_t n = (size_t)_strtoui64(l.c_str() + l.find_last_of(' ') + 1, 0, 10); std::vector<char> p(n); octets(p.data(), n); }
            else if (l[0] != 'E') break;
        }
        fx.actif = false; fx.dispo.clear();
    }
    void lancer(const std::string &mode, uint32_t lba, bool cle) {     // fx.pos = lba du premier octet de fx.dispo
        char o[96]; sprintf_s(o, "LIRE %s %c %u %u %d", mode.c_str(), (char)x, lba, FENETRE, cle ? 1 : 0); envoyer(o); fx.actif = true; fx.mode = mode;
    }
    void demarrer(const std::string &mode, uint32_t lba, bool cle) { vider_flux(); fx.pos = lba; lancer(mode, lba, cle); }
    bool prendre(const std::string &mode, uint32_t lba, uint32_t n, bool cle, uint8_t *b) {
        size_t voulu = (size_t)n * video::SECT;
        if (cle || !fx.actif || fx.mode != mode || lba != fx.pos) demarrer(mode, lba, cle);
        while (fx.dispo.size() < voulu) {
            std::string l; if (!ligne(l)) { fx.actif = false; return false; }
            if (l == ".") { lancer(mode, fx.pos + (uint32_t)(fx.dispo.size() / video::SECT), false); continue; }   // fenêtre épuisée : la suivante (le reçu est gardé)
            if (l[0] == 'B') { size_t k = (size_t)_strtoui64(l.c_str() + l.find_last_of(' ') + 1, 0, 10); size_t o = fx.dispo.size(); fx.dispo.resize(o + k);
                               if (!octets(&fx.dispo[o], k)) { fx.actif = false; return false; } continue; }
            vider_flux(); return false;                       // « E » : bloc illisible → le demandeur reprend secteur par secteur
        }
        memcpy(b, fx.dispo.data(), voulu); fx.dispo.erase(0, voulu); fx.pos += n; return true;
    }
    bool lecteur_video(video::Lecteur &l) override {
        l.brut = [this](uint32_t lba, uint32_t n, uint8_t *b) {
            if (continu && n >= 32) return prendre("SECT", lba, n, false, b);
            vider_flux(); char o[64]; sprintf_s(o, "SECT %c %u %u", (char)x, lba, n); return binaire(o, b, (size_t)n * video::SECT); };
        l.css_ouvrir = [this]() { vider_flux(); envoyer(std::string("CSSOPEN ") + (char)x); std::string r; return ligne(r) && !r.compare(0, 2, "OK"); };
        l.css = [this](uint32_t lba, uint32_t n, bool cle, uint8_t *b) {
            if (continu && n >= 32) return prendre("CSS", lba, n, cle, b);
            vider_flux(); char o[64]; sprintf_s(o, "CSSSECT %u %u %d", lba, n, cle ? 1 : 0); return binaire(o, b, (size_t)n * video::SECT); };
        l.css_fermer = [this]() { vider_flux(); envoyer("CSSCLOSE"); std::string r; ligne(r); };
        return true;
    }
};
// VERROU « disque original » LEVÉ TEMPORAIREMENT (HPEC, 2026-11-23 : essais et branchements de la partie DVD à partir
// des images .iso que j'ai faites moi-même depuis ses originaux) : --sans-verrou-original. À RETIRER avant la livraison.
// une image .iso d'un DVD (UDF lu ici) : jamais « original », sauf verrou levé ; la vidéo y est déjà déchiffrée
struct SourceImage : Source {
    std::wstring chemin; HANDLE h = INVALID_HANDLE_VALUE; video::Lecteur l; std::vector<video::Udf::Fichier> fs;
    explicit SourceImage(std::wstring c) : chemin(c) {}
    ~SourceImage() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    bool lire(uint32_t lba, uint32_t n, uint8_t *b) { LARGE_INTEGER o; o.QuadPart = (LONGLONG)lba * video::SECT; DWORD lu = 0;
        return SetFilePointerEx(h, o, 0, FILE_BEGIN) && ReadFile(h, b, n * video::SECT, &lu, 0) && lu == n * video::SECT; }
    bool ouvrir(std::wstring &err) override {
        h = CreateFileW(chemin.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
        if (h == INVALID_HANDLE_VALUE) { err = L"image illisible : " + chemin; return false; }
        l.brut = [this](uint32_t lba, uint32_t n, uint8_t *b) { return lire(lba, n, b); };
        video::Udf u(l); if (!u.ok) { err = L"système de fichiers UDF illisible : " + chemin; return false; }
        u.fichiers(u.racine, L"", fs); return true;
    }
    std::vector<Fichier> lister() override { std::vector<Fichier> v; for (auto &f : fs) v.push_back({ f.chemin, f.taille }); return v; }
    bool copier(const Fichier &f, const std::wstring &dest, std::function<void(uint64_t)> avance, std::wstring &err) override {
        const video::Udf::Fichier *x = nullptr; for (auto &g : fs) if (!_wcsicmp(g.chemin.c_str(), f.rel.c_str())) x = &g;
        if (!x) { err = L"absent de l'image : " + f.rel; return false; }
        HANDLE o = CreateFileW(dest.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (o == INVALID_HANDLE_VALUE) { err = L"écriture impossible : " + dest; return false; }
        std::vector<uint8_t> b((size_t)video::SECT * video::PAQUET); uint64_t fait = 0; bool ok = true;
        for (auto &e : x->ext) {
            uint32_t reste = e.lg, lba = e.lba;
            while (reste && ok) { uint32_t n = std::min<uint32_t>(reste, video::SECT * video::PAQUET), s = (n + video::SECT - 1) / video::SECT;
                DWORD w; ok = lire(lba, s, b.data()) && WriteFile(o, b.data(), n, &w, 0) && w == n; lba += s; reste -= n; fait += n; if (avance) avance(fait); }
        }
        CloseHandle(o); if (!ok) err = L"copie impossible depuis l'image : " + f.rel; return ok;
    }
    bool original() override { return g_verrou_leve; }
    std::wstring description() override { return L"image " + chemin; }
    std::wstring image() override { return chemin; }
    bool lecteur_video(video::Lecteur &v) override {
        if (!original()) return false;
        v.brut = l.brut; v.css_ouvrir = []() { return true; }; v.css_fermer = []() {};
        v.css = [this](uint32_t lba, uint32_t n, bool, uint8_t *b) { return lire(lba, n, b); };   // image déjà déchiffrée
        return true;
    }
};
static std::unique_ptr<Source> source_de(const std::wstring &s) {
    if (s.size() > 4 && !_wcsicmp(s.c_str() + s.size() - 4, L".iso")) return std::make_unique<SourceImage>(chemin_long(s));
    if (commence(s, L"agent:")) { std::wstring r = s.substr(6); size_t p = r.find_last_of(L':'); if (p == std::wstring::npos || p + 1 >= r.size()) return nullptr; return std::make_unique<SourceAgent>(utf8(r.substr(0, p)), towupper(r[p + 1])); }
    if (s.size() <= 3 && s.size() >= 2 && s[1] == L':') return std::make_unique<SourceLecteur>(towupper(s[0]));
    return std::make_unique<SourceDossier>(chemin_long(s));
}

// ================================================================== reconnaissance (disc.id)
struct Disque { std::wstring id, nom, dvd; };
// identifiants InterActual relevés sur les disques de HPEC ; un disque inconnu (HP4…) est reconnu par son nom
static const struct { const wchar_t *id, *dvd; } CONNUS[] = {
    { L"10000020000015000074", L"HP1" }, { L"10000020000015000152", L"HP2" }, { L"10000000000015000258", L"HP3" }, { L"10000000000015000342", L"HP4" },
      { L"10000000000015000369", L"HP5" } };
static std::wstring annee_du_nom(const std::wstring &n) {
    std::wstring m = minus(n);
    const struct { const wchar_t *mot, *dvd; } mots[] = { { L"philosopher", L"HP1" }, { L"philisopher", L"HP1" }, { L"sorcerer", L"HP1" }, { L"sorcier", L"HP1" }, { L"chamber", L"HP2" }, { L"chambre", L"HP2" },
        { L"azkaban", L"HP3" }, { L"goblet", L"HP4" }, { L"coupe de feu", L"HP4" }, { L"phoenix", L"HP5" }, { L"phénix", L"HP5" }, { L"half-blood", L"HP6" }, { L"half blood", L"HP6" }, { L"deathly", L"HP7" } };
    for (auto &x : mots) if (m.find(x.mot) != std::wstring::npos) return x.dvd;
    return L"";
}
static bool lire_disc_id(const std::wstring &fichier, Disque &d) {
    std::vector<uint8_t> b; if (!extr::lire_fichier(fichier, b)) return false;
    std::wstring t = depuis_ansi(std::string(b.begin(), b.end())); size_t p = 0;
    while (p < t.size()) { size_t f = t.find(L'\n', p); std::wstring l = t.substr(p, f == std::wstring::npos ? std::wstring::npos : f - p); p = f == std::wstring::npos ? t.size() : f + 1;
        while (!l.empty() && (l.back() == L'\r' || l.back() == L' ')) l.pop_back();
        if (commence(l, L"id=")) d.id = l.substr(3); else if (commence(l, L"name=")) d.nom = l.substr(5); }
    for (auto &c : CONNUS) if (d.id == c.id) d.dvd = c.dvd;
    if (d.dvd.empty()) d.dvd = annee_du_nom(d.nom);
    return !d.id.empty();
}
static bool reconnaitre(Source &src, const std::wstring &temp, Disque &d, std::wstring &err) {
    std::vector<Fichier> v = src.lister(); const Fichier *id = nullptr;
    for (auto &f : v) if (!_wcsicmp(f.rel.c_str(), L"disc.id")) id = &f;
    if (!id) { err = L"pas de fichier disc.id : ce n'est pas un DVD bonus InterActual"; return false; }
    extr::creer_dossiers(temp); std::wstring local = temp + L"\\disc.id";
    if (!src.copier(*id, local, nullptr, err) || !lire_disc_id(local, d)) { if (err.empty()) err = L"disc.id illisible"; return false; }
    if (d.dvd.empty()) { err = L"DVD InterActual non reconnu : « " + d.nom + L" »"; return false; }
    return true;
}

// ================================================================== découverte et extraction
struct Entree { std::wstring motif, args, type, titre; std::map<std::string, std::wstring> champs; };
struct Rapport { std::vector<Entree> entrees; std::vector<std::wstring> non_classes, avertissements; };
static std::wstring rel_dossier(const std::wstring &rel) { size_t p = rel.find_last_of(L'\\'); return p == std::wstring::npos ? L"" : rel.substr(0, p); }
static std::wstring nom_seul(const std::wstring &rel) { size_t p = rel.find_last_of(L'\\'); return p == std::wstring::npos ? rel : rel.substr(p + 1); }
static std::wstring sans_ext(const std::wstring &n) { size_t p = n.find_last_of(L'.'); return p == std::wstring::npos ? n : n.substr(0, p); }
static std::wstring ini(const std::wstring &f, const std::wstring &sec, const wchar_t *cle) { wchar_t b[1024] = L""; GetPrivateProfileStringW(sec.c_str(), cle, L"", b, 1024, f.c_str()); std::wstring s = b; while (!s.empty() && s.back() == L' ') s.pop_back(); return s; }

struct Importation {
    Source &src; Disque disque; std::wstring dvd_dir, pc, ext;   // <DVD>.import, …\pc, …\pc_extraits
    Rapport rapport; bool original = false;
    std::vector<Fichier> fichiers;                              // partie PC copiée (chemins relatifs)
    Importation(Source &s) : src(s) {}

    // --- projecteur Director : moteur sorti du projecteur, projecteur lu sur place
    bool projecteur(const std::wstring &chemin_projecteur, const std::wstring &dossier_sortie, const std::vector<uint8_t> &d, Entree &e) {
        int n = extr::extraire_moteur(d, dossier_sortie + L"\\moteur");
        if (n < 3) { rapport.avertissements.push_back(L"moteur Director incomplet dans " + chemin_projecteur); return false; }
        e.type = L"projecteur";
        e.champs["projecteur"] = barres(chemin_projecteur.substr(dvd_dir.size() + 1));
        e.champs["moteur"] = barres(dossier_sortie.substr(dvd_dir.size() + 1) + L"\\moteur");
        return true;
    }
    // --- un exécutable du disque lancé directement : classé par sa signature
    void classer_executable(const Fichier &f) {
        std::wstring chemin = pc + L"\\" + f.rel; std::vector<uint8_t> d; if (!extr::lire_fichier(chemin, d)) return;
        std::wstring sortie = ext + L"\\" + rel_dossier(f.rel) + (rel_dossier(f.rel).empty() ? L"" : L"\\") + sans_ext(nom_seul(f.rel));
        Entree e; e.motif = minus(barres(f.rel));
        size_t o, t; std::string nom;
        if (extr::cinemac_projecteur(d, o, t, nom)) {            // économiseur CineMac : le projecteur qu'il transporte
            extr::creer_dossiers(sortie); std::wstring proj = sortie + L"\\" + sans_ext(nom_seul(f.rel)) + L"_projecteur.exe";
            std::vector<uint8_t> p(d.begin() + o, d.begin() + o + t);
            if (!extr::ecrire_fichier(proj, p.data(), p.size()) || !projecteur(proj, sortie, p, e)) return;
            e.champs["options"] = L"--economiseur"; e.titre = L"Économiseur d'écran" + (nom.empty() ? L"" : L" : " + depuis_ansi(nom));
        } else if (extr::est_projecteur_director(d)) {           // projecteur Director (démo, jeu…)
            if (!projecteur(chemin, sortie, d, e)) return;
            e.titre = sans_ext(nom_seul(f.rel));
        } else if (extr::trouver_swf(d, o, t)) {                 // animation Flash (économiseur « ScreenTime »…) : jouée par Ruffle
            extr::creer_dossiers(sortie.substr(0, sortie.find_last_of(L'\\')));
            std::wstring swf = sortie + L".swf"; if (!extr::ecrire_fichier(swf, &d[o], t)) return;
            e.type = L"swf"; e.champs["fichier"] = barres(swf.substr(dvd_dir.size() + 1)); e.titre = sans_ext(nom_seul(f.rel));
        } else { rapport.non_classes.push_back(f.rel); return; }
        emettre(Obj().t("evenement", L"programme").t("motif", e.motif).t("type", e.type).t("titre", e.titre));
        rapport.entrees.push_back(e);
    }
    // --- IPLaunch.exe + config.ini : la routine d'InterActual, rejouée sans rien installer
    void classer_iplaunch(const Fichier &f, std::function<void(const std::wstring &)> etat) {
        std::wstring dos = rel_dossier(f.rel), cfg = pc + L"\\" + dos + L"\\config.ini"; if (!existe(cfg)) return;
        wchar_t secs[8192] = L""; GetPrivateProfileSectionNamesW(secs, 8192, cfg.c_str());
        for (const wchar_t *s = secs; *s; s += wcslen(s) + 1) {
            std::wstring sec = s; Entree e; e.motif = minus(barres(f.rel)); e.args = sec; e.titre = sec;
            std::wstring inst = ini(cfg, sec, L"InstallFilename"), app = ini(cfg, sec, L"InstalledAppFilename"), par = ini(cfg, sec, L"InstalledAppParameters");
            // seules comptent les sections dont l'installateur est DANS ce dossier (les config.ini sont recopiés d'un dossier à l'autre)
            bool ici = !inst.empty() && inst.find(L':') == std::wstring::npos && existe(pc + L"\\" + dos + L"\\" + inst);
            if (!ici) continue;
            std::wstring sortie = ext + L"\\" + dos + L"\\" + sec;
            if (commence(par, L"PATH:\\")) {                      // contenu à ouvrir dans l'application installée
                std::wstring contenu = par.substr(6), chemin = pc + L"\\" + dos + L"\\" + contenu;
                if (finit(contenu, L".360") && existe(chemin)) {       // visite IPIX
                    if (!original) { e.type = L"aucun"; e.champs["raison"] = L"visite IPIX : déchiffrée seulement depuis le DVD original"; rapport.avertissements.push_back(L"visite IPIX non déchiffrée (DVD original requis) : " + dos + L"\\" + contenu); }
                    else {
                        etat(L"Visite IPIX : " + contenu);
                        std::vector<uint8_t> d; std::wstring err; std::string titre;
                        if (!extr::lire_fichier(chemin, d)) { rapport.avertissements.push_back(L"lecture impossible : " + contenu); continue; }
                        auto avi = ipix::dechiffrer(d, err, &titre); d.clear(); d.shrink_to_fit();
                        if (avi.empty()) { rapport.avertissements.push_back(L"IPIX " + contenu + L" : " + err); continue; }
                        extr::creer_dossiers(ext + L"\\" + dos); std::wstring tmp = ext + L"\\" + dos + L"\\" + sans_ext(contenu) + L".avi", mp4 = ext + L"\\" + dos + L"\\" + sans_ext(contenu) + L".mp4";
                        extr::ecrire_fichier(tmp, avi.data(), avi.size()); avi.clear(); avi.shrink_to_fit();
                        auto r = convertir_en_mp4(tmp, mp4, 8000000, [&](double fr) { emettre(Obj().t("evenement", L"avance_detail").n("fraction", fr).t("detail", contenu)); });
                        DeleteFileW(tmp.c_str());
                        if (FAILED(r.hr)) { wchar_t b[64]; swprintf_s(b, L"0x%08X", (unsigned)r.hr); rapport.avertissements.push_back(L"IPIX " + contenu + L" : conversion impossible (" + r.etape + L", " + b + L")"); continue; }
                        e.type = L"ipix"; e.champs["fichier"] = barres(mp4.substr(dvd_dir.size() + 1));
                        e.titre = L"Visite à 360° (" + sans_ext(contenu) + L")";
                    }
                } else { e.type = L"aucun"; e.champs["raison"] = L"contenu non pris en charge : " + contenu; }
            } else if (!app.empty()) {                            // programme « installé » : cherché dans les archives du dossier
                std::wstring trouve_cab; std::vector<std::wstring> noms;
                for (auto &g : fichiers) if (commence(g.rel, dos + L"\\") && finit(g.rel, L".cab")) {
                    if (extr::cab::lister(pc + L"\\" + g.rel, noms)) for (auto &n : noms) if (!_wcsicmp(nom_seul(n).c_str(), app.c_str())) { trouve_cab = g.rel; break; }
                    if (!trouve_cab.empty()) break;
                }
                if (trouve_cab.empty()) { e.type = L"aucun"; e.champs["raison"] = L"installateur (" + inst + L")"; }
                else {
                    etat(L"Déballage de " + nom_seul(trouve_cab));
                    std::vector<std::wstring> sortis; extr::creer_dossiers(sortie);
                    if (!extr::cab::deballer(pc + L"\\" + trouve_cab, sortie, sortis)) { rapport.avertissements.push_back(L"archive illisible : " + trouve_cab); continue; }
                    std::wstring chemin_app; for (auto &n : sortis) if (!_wcsicmp(nom_seul(n).c_str(), app.c_str())) chemin_app = sortie + L"\\" + n;
                    std::vector<uint8_t> d; extr::lire_fichier(chemin_app, d);
                    if (extr::est_projecteur_director(d) && projecteur(chemin_app, sortie, d, e)) e.titre = sec;
                    else { e.type = L"aucun"; e.champs["raison"] = L"programme installé non pris en charge : " + app; }
                }
            } else { e.type = L"aucun"; e.champs["raison"] = L"installateur (" + inst + L")"; }
            emettre(Obj().t("evenement", L"programme").t("motif", e.motif).t("args", e.args).t("type", e.type).t("titre", e.titre));
            rapport.entrees.push_back(e);
        }
    }
};

// ================================================================== écriture des tables
static std::string entree_json(const Entree &e) {
    Obj o; o.t("motif", e.motif); if (!e.args.empty()) o.t("args", e.args); o.t("type", e.type); if (!e.titre.empty()) o.t("titre", e.titre);
    for (auto &c : e.champs) o.t(c.first.c_str(), c.second);
    return o.str();
}
static std::string liste_json(const std::vector<std::wstring> &v) { std::string s = "["; for (size_t i = 0; i < v.size(); i++) s += (i ? "," : "") + js(v[i]); return s + "]"; }
static bool ecrire_texte(const std::wstring &f, const std::string &t) { return extr::ecrire_fichier(f, (const uint8_t *)t.data(), t.size()); }

// ================================================================== commandes
static std::wstring arg(int argc, wchar_t **argv, const wchar_t *nom) { size_t l = wcslen(nom); for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], nom, l)) return argv[i] + l; return L""; }
static bool drapeau(int argc, wchar_t **argv, const wchar_t *nom) { for (int i = 1; i < argc; i++) if (!wcscmp(argv[i], nom)) return true; return false; }
static std::wstring dossier_temp() { wchar_t t[MAX_PATH]; GetTempPathW(MAX_PATH, t); std::wstring d = std::wstring(t) + L"importateur_dvd_" + std::to_wstring(GetCurrentProcessId()); return chemin_long(d); }

static int cmd_identifier(Source &src) {
    std::wstring err; if (!src.ouvrir(err)) return erreur(err);
    Disque d; std::wstring tmp = dossier_temp(); bool ok = reconnaitre(src, tmp, d, err); supprimer_arbre(tmp); if (!ok) return erreur(err);
    uint64_t pc = 0, video = 0; for (auto &f : src.lister()) { std::wstring u = minus(f.rel); if (commence(u, L"video_ts\\") || commence(u, L"audio_ts\\")) video += f.taille; else pc += f.taille; }
    emettre(Obj().t("evenement", L"disque").t("dvd", d.dvd).t("id", d.id).t("nom", d.nom).b("original", src.original()).t("source", src.description()).n("octets_pc", (double)pc).n("octets_video", (double)video));
    return 0;
}
static int cmd_detecter() {
    DWORD m = GetLogicalDrives(); int n = 0;
    for (int i = 0; i < 26; i++) if (m & (1 << i)) {
        std::wstring r = std::wstring(1, (wchar_t)(L'A' + i)) + L":\\"; if (GetDriveTypeW(r.c_str()) != DRIVE_CDROM) continue;
        Disque d; bool lu = existe(r + L"disc.id") && lire_disc_id(r + L"disc.id", d);
        emettre(Obj().t("evenement", L"lecteur").t("lettre", r.substr(0, 2)).b("disque", existe(r + L"VIDEO_TS") || existe(r + L"disc.id")).t("dvd", lu ? d.dvd : L"").t("nom", lu ? d.nom : L"").t("id", lu ? d.id : L"")); n++;
    }
    emettre(Obj().t("evenement", L"fin").b("ok", true).n("lecteurs", n));
    return 0;
}
// nom d'un DVD dans la collection (HPEC, 2026-11-26 : tout dans X:\Enhanced Collection\Bonus\DVD-Vidéo) : l'image
// « DVD <titre> (DVD bonus collector).iso » et, à côté, le dossier du même nom (partie PC, correctifs, tables)
static std::wstring nom_dvd(const std::wstring &code) {
    static const std::pair<const wchar_t *, const wchar_t *> TITRES[] = { { L"HP1", L"Harry Potter à l'école des sorciers" },
        { L"HP2", L"Harry Potter et la Chambre des secrets" }, { L"HP3", L"Harry Potter et le prisonnier d'Azkaban" },
        { L"HP4", L"Harry Potter et la Coupe de feu" }, { L"HP5", L"Harry Potter et l'Ordre du Phénix" },
        { L"HP6", L"Harry Potter et le Prince de sang-mêlé" }, { L"HP7", L"Harry Potter et les Reliques de la Mort" } };
    for (auto &x : TITRES) if (code == x.first) return std::wstring(L"DVD ") + x.second + L" (DVD bonus collector)";
    return L"DVD " + code;
}
static int cmd_importer(Source &src, const std::wstring &destination, bool sans_video, std::wstring iso_sortie) {
    std::wstring err; if (!src.ouvrir(err)) return erreur(err);
    Importation im(src); im.original = src.original();
    std::wstring tmp = dossier_temp();
    if (!reconnaitre(src, tmp, im.disque, err)) { supprimer_arbre(tmp); return erreur(err); }
    supprimer_arbre(tmp);
    std::wstring final = destination + L"\\" + nom_dvd(im.disque.dvd); im.dvd_dir = final + L".import";
    supprimer_arbre(im.dvd_dir);                                   // reste d'une importation interrompue
    im.pc = im.dvd_dir + L"\\pc"; im.ext = im.dvd_dir + L"\\pc_extraits"; extr::creer_dossiers(im.pc);
    emettre(Obj().t("evenement", L"disque").t("dvd", im.disque.dvd).t("id", im.disque.id).t("nom", im.disque.nom).b("original", im.original).t("source", src.description()));
    if (!im.original) note(L"Source autre que le DVD original : les contenus protégés (visites IPIX, vidéo CSS) ne seront pas extraits.");

    // ---- étape 1 : partie PC
    const int ETAPES = 3; int etape = 1;
    emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Copie de la partie PC du DVD"));
    std::vector<Fichier> tous = src.lister(); uint64_t total = 0, fait = 0; DWORD dernier = 0;
    for (auto &f : tous) { std::wstring u = minus(f.rel); if (commence(u, L"video_ts\\") || commence(u, L"audio_ts\\")) continue; im.fichiers.push_back(f); total += f.taille; }
    for (auto &f : im.fichiers) {
        std::wstring dest = im.pc + L"\\" + f.rel; extr::creer_dossiers(dest.substr(0, dest.find_last_of(L'\\')));
        uint64_t base = fait;
        if (!src.copier(f, dest, [&](uint64_t n) { if (GetTickCount() - dernier > 250) { dernier = GetTickCount(); emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", total ? (double)(base + n) / total : 1).t("detail", f.rel)); } }, err))
            { supprimer_arbre(im.dvd_dir); return erreur(err); }
        fait += f.taille;
    }
    emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", 1.0).t("detail", L""));

    // ---- étape 2 : ce que les pages lançaient
    etape = 2; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Préparation des programmes du DVD"));
    std::vector<const Fichier *> progs;
    for (auto &f : im.fichiers) if (finit(f.rel, L".exe") || finit(f.rel, L".scr")) progs.push_back(&f);
    std::set<std::wstring> dossiers_iplaunch;
    for (auto *f : progs) if (!_wcsicmp(nom_seul(f->rel).c_str(), L"iplaunch.exe")) dossiers_iplaunch.insert(minus(rel_dossier(f->rel)));
    size_t k = 0;
    for (auto *f : progs) {
        emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", (double)k++ / progs.size()).t("detail", f->rel));
        auto etat = [&](const std::wstring &t) { emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", (double)(k - 1) / progs.size()).t("detail", t)); };
        if (!_wcsicmp(nom_seul(f->rel).c_str(), L"iplaunch.exe")) { im.classer_iplaunch(*f, etat); continue; }
        // les installateurs d'un dossier IPLaunch sont décrits par son config.ini, pas lancés directement
        std::wstring d = minus(rel_dossier(f->rel)); bool sous_iplaunch = false;
        for (auto &x : dossiers_iplaunch) if (d == x || commence(d, x + L"\\")) sous_iplaunch = true;
        if (sous_iplaunch) continue;
        im.classer_executable(*f);
    }
    emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", 1.0).t("detail", L""));

    // ---- étape 3 (v7, HPEC 2026-11-26) : la VIDÉO = l'IMAGE ISO CERTIFIÉE rangée dans la collection, lue TELLE QUELLE
    // par VLC (notre module DVD v7 applique EN MÉMOIRE les correctifs d'IFO de la langue du launcher) : plus aucune copie
    // de la vidéo (les copies des DVD HP1-HP3 occupaient 55 Go). Source = image .iso → elle-même ; source = DVD original
    // (lecteur du PC ou agent) → image déchiffrée écrite dans --iso=<chemin> (dossier des DVD de la collection) + .sha256.
    // Pour chaque jeu et chaque langue : <DVD>\jeux\<id>\<langue>.correctifs, une ligne « position ancien nouveau » par
    // correctif (position ABSOLUE dans l'image, IFO et BUP ; anciens octets contrôlés dans l'image).
    etape = 3; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Vidéo du DVD"));
    std::string jeux_json = "[";
    bool video_ok = false; std::wstring video_note, iso = src.image();
    std::vector<const jeux::Jeu *> mes_jeux;
    for (int i = 0; i < jeux::NJEUX; i++) if (im.disque.dvd == jeux::JEUX[i].dvd) mes_jeux.push_back(&jeux::JEUX[i]);
    video::Lecteur lv;
    // 2026-11-28 (HPEC : « HP5 doit être importé par Accio en intégralité, comme ses 4 prédécesseurs ») : l'image est
    // sauvegardée pour TOUT DVD, jeux interactifs ou non — les pages du DVD-ROM jouent elles-mêmes le DVD-Vidéo dans leur
    // fenêtre (video_dvd.exe). Avant : rien sans jeu connu (HP5 importé sans sa vidéo).
    if (sans_video) video_note = L"Vidéo : non demandée.";
    else if (!im.original) video_note = L"Vidéo : seulement depuis le DVD original (ou son image certifiée).";
    else if (iso.empty() && iso_sortie.empty()) video_note = L"Vidéo : --iso=<chemin de l'image à écrire> manquant.";
    else if (iso.empty() && !src.lecteur_video(lv)) video_note = L"Vidéo : lecture des secteurs du disque impossible.";
    else {
        if (iso.empty() && GetFileAttributesW(iso_sortie.c_str()) != INVALID_FILE_ATTRIBUTES && (GetFileAttributesW(iso_sortie.c_str()) & FILE_ATTRIBUTE_DIRECTORY)) {
            // --iso=<dossier> : l'image prend le nom des autres images de la collection (« DVD <titre> (DVD bonus collector).iso »)
            while (!iso_sortie.empty() && iso_sortie.back() == L'\\') iso_sortie.pop_back();
            iso_sortie += L"\\" + nom_dvd(im.disque.dvd) + L".iso";
        }
        if (iso.empty()) {                                  // DVD original → image déchiffrée dans la collection
            auto r = video::sauver(lv, iso_sortie + L".partiel", [&](double f, const std::wstring &d) { emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", f * 0.9).t("detail", d)); }, nullptr);
            if (!r.ok) { DeleteFileW((iso_sortie + L".partiel").c_str()); video_note = L"Vidéo : " + r.erreur; im.rapport.avertissements.push_back(video_note); }
            else if (!extr::deplacer(iso_sortie + L".partiel", iso_sortie, MOVEFILE_REPLACE_EXISTING)) { video_note = L"Vidéo : image impossible à mettre en place : " + iso_sortie; im.rapport.avertissements.push_back(video_note); }
            else { iso = iso_sortie; std::wstring h = deps::sha256(iso); size_t b = iso.find_last_of(L'\\');
                ecrire_texte(iso + L".sha256", utf8(h + L" *" + iso.substr(b + 1)) + "\n");
                if (r.illisibles) im.rapport.avertissements.push_back(L"Image : " + std::to_wstring(r.illisibles) + L" secteurs illisibles remplacés par des zéros"); }
        }
        if (!iso.empty()) {
            HANDLE hi = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
            video::Lecteur li; li.brut = [hi](uint32_t lba, uint32_t n, uint8_t *b) { LARGE_INTEGER o; o.QuadPart = (LONGLONG)lba * video::SECT; DWORD lu = 0;
                return SetFilePointerEx(hi, o, 0, FILE_BEGIN) && ReadFile(hi, b, n * video::SECT, &lu, 0) && lu == n * video::SECT; };
            std::vector<video::Udf::Fichier> fs;
            if (hi != INVALID_HANDLE_VALUE) { video::Udf u(li); if (u.ok) u.fichiers(u.racine, L"", fs); }
            if (fs.empty()) video_note = L"Vidéo : image illisible : " + iso;
            else { video_ok = true; video_note = L"Vidéo : lue directement dans l'image " + iso; }
            auto place = [&](const std::wstring &nom) -> int64_t { for (auto &f : fs) if (!_wcsicmp(f.chemin.c_str(), (L"VIDEO_TS\\" + nom).c_str()) && !f.ext.empty()) return (int64_t)f.ext[0].lba * video::SECT; return -1; };
            for (auto *j : (video_ok ? mes_jeux : std::vector<const jeux::Jeu *>())) {
                std::wstring pb, langues; extr::creer_dossiers(im.dvd_dir + L"\\jeux\\" + j->id);
                for (int iv = 0; iv < j->nvar && pb.empty(); iv++) {
                    const jeux::Variante &var = j->var[iv]; std::string lignes;
                    for (int k = 0; k < var.ncorr && pb.empty(); k++) { auto &c = var.corr[k]; std::wstring ifo = c.fichier;
                        for (const std::wstring &n : { ifo, ifo.substr(0, ifo.size() - 4) + L".BUP" }) {
                            int64_t base = place(n); if (base < 0) { pb = L"absent de l'image : " + n; break; }
                            std::string a = c.ancien; size_t la = a.size() / 2; std::vector<uint8_t> lu(la ? la : 1);
                            LARGE_INTEGER o; o.QuadPart = base + c.decalage; DWORD e = 0;
                            if (!SetFilePointerEx(hi, o, 0, FILE_BEGIN) || !ReadFile(hi, lu.data(), (DWORD)la, &e, 0) || e != la) { pb = L"lecture impossible dans " + n; break; }
                            for (size_t i = 0; i < la; i++) if (lu[i] != (uint8_t)strtoul(a.substr(2 * i, 2).c_str(), 0, 16)) { pb = L"contenu inattendu dans " + n + L" (ce n'est pas le disque analysé)"; break; }
                            if (!pb.empty()) break;
                            lignes += std::to_string(base + c.decalage) + " " + a + " " + c.nouveau + "\n";
                        } }
                    if (pb.empty()) { ecrire_texte(im.dvd_dir + L"\\jeux\\" + j->id + L"\\" + var.langue + L".correctifs", lignes);
                        langues += std::wstring(langues.empty() ? L"" : L",") + var.langue; }
                }
                if (!pb.empty()) { supprimer_arbre(im.dvd_dir + L"\\jeux\\" + j->id); im.rapport.avertissements.push_back(std::wstring(L"« ") + j->nom_fr + L" » : " + pb); continue; }
                jeux_json += std::string(jeux_json.size() > 1 ? "," : "") + "\n  {" + Obj().t("id", j->id).t("nom", j->nom_fr).t("nom_en", j->nom_en).t("dossier", std::wstring(L"jeux/") + j->id).t("langues", langues).s + "}";
                note(std::wstring(L"Prêt : ") + j->nom_fr + L" (" + langues + L")");
            }
            if (hi != INVALID_HANDLE_VALUE) CloseHandle(hi);
        }
    }
    note(video_note);
    jeux_json += "\n]";
    emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", 1.0).t("detail", L""));

    // ---- comment jouer ce DVD : moteur de ses pages (Shockwave → lecteur InterActual natif ; Flash seul → pages dans le
    // moteur web du launcher avec Ruffle) et page de départ (common\win\index.htm, sinon celle que donne disc.id)
    size_t dcr = 0, swf = 0; for (auto &f : im.fichiers) { if (finit(f.rel, L".dcr")) dcr++; else if (finit(f.rel, L".swf")) swf++; }
    std::wstring moteur_pages = dcr ? L"shockwave" : swf ? L"flash" : L"html", depart;
    if (existe(im.pc + L"\\common\\win\\index.htm")) depart = L"pc/common/win/index.htm";
    else { std::vector<uint8_t> b; extr::lire_fichier(im.pc + L"\\disc.id", b); std::wstring t = depuis_ansi(std::string(b.begin(), b.end())); size_t p = minus(t).find(L"index=http://iti_cd_path\\");
        if (p != std::wstring::npos) { depart = t.substr(p + 25); depart = depart.substr(0, depart.find_first_of(L"\r\n")); depart = L"pc/" + barres(depart); } }
    note(L"Pages du DVD : " + moteur_pages + L", départ " + depart);

    // ---- tables et mise en place
    std::string ent = "["; for (size_t i = 0; i < im.rapport.entrees.size(); i++) ent += (i ? ",\n  " : "\n  ") + entree_json(im.rapport.entrees[i]); ent += "\n]";
    SYSTEMTIME st; GetLocalTime(&st); wchar_t date[32]; swprintf_s(date, L"%04d-%02d-%02dT%02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    std::string tete = Obj().t("dvd", im.disque.dvd).t("id", im.disque.id).t("nom", im.disque.nom).s;
    ecrire_texte(im.dvd_dir + L"\\remplacements.json", "{" + tete + ",\n\"_\":" + js(L"Programmes que les pages du DVD lançaient (InterActual.Launch(chemin, argument)) et ce que le launcher montre à la place ; écrit par importateur_dvd.exe. Chemins relatifs au dossier du DVD. Types : projecteur (lecteur_interactual.exe --projecteur, moteur Director extrait), swf (Ruffle), ipix (visionneuse 360°), aucun (raison).") + ",\n\"entrees\":" + ent + "}\n");
    ecrire_texte(im.dvd_dir + L"\\import.json", "{" + tete + Obj().t("date", date).t("source", src.description()).b("original", im.original).t("pages", moteur_pages).t("page_depart", depart).b("video", video_ok).t("iso", video_ok ? iso : L"").n("fichiers_pc", (double)im.fichiers.size()).n("octets_pc", (double)total).s.insert(0, ",")
        + ",\n\"jeux\":" + jeux_json + ",\n\"programmes\":" + ent + ",\n\"non_classes\":" + liste_json(im.rapport.non_classes) + ",\n\"avertissements\":" + liste_json(im.rapport.avertissements) + "}\n");
    std::wstring ancien = final + L".ancien"; supprimer_arbre(ancien);
    if (existe(final) && !extr::deplacer(final, ancien)) { supprimer_arbre(im.dvd_dir); return erreur(L"le dossier " + final + L" est utilisé : fermez ce qui l'ouvre et recommencez"); }
    if (!extr::deplacer(im.dvd_dir, final)) { if (existe(ancien)) extr::deplacer(ancien, final); supprimer_arbre(im.dvd_dir); return erreur(L"mise en place impossible : " + final); }
    supprimer_arbre(ancien);
    for (auto &a : im.rapport.avertissements) note(a);
    emettre(Obj().t("evenement", L"fin").b("ok", true).t("dvd", im.disque.dvd).t("dossier", final).n("programmes", (double)im.rapport.entrees.size()).n("avertissements", (double)im.rapport.avertissements.size()));
    return 0;
}
// ================================================================== dépendances du lecteur des DVD-ROM (PC nu)
// Installateurs officiels (adresses et empreintes : launcher\dependances\installateurs\SOURCES.csv), gardés dans
// --installateurs= ; --telecharger : ceux qui manquent sont téléchargés (l'accord de l'utilisateur est demandé par le
// launcher AVANT) ; puis leur contenu est extrait dans --vers= sans rien installer.
struct Installateur { const wchar_t *fichier, *url, *sha256, *titre; };
static const Installateur INSTALLATEURS[] = {
    { L"sw_lic_full_installer.msi", L"https://fpdownload.macromedia.com/get/shockwave/default/english/win95nt/latest/sw_lic_full_installer.msi",
      L"8e414c1a218157d2b83877fb0b6a5002c2e9bff4dc2a3095bae774a13e3e9dbf", L"Shockwave Player 12.3.5.205 (Adobe)" },
    { L"QuickTimeInstaller.exe", L"https://secure-appldnld.apple.com/QuickTime/031-43075-20160107-C0844134-B3CD-11E5-B1C0-43CA8D551951/QuickTimeInstaller.exe",
      L"56eff77b029b5f56c47d11fe58878627065dbeacbc3108d50d98a83420152c2b", L"QuickTime 7.7.9 (Apple)" },
    { L"vcredist_2010_sp1_x86.exe", L"https://download.microsoft.com/download/1/6/5/165255E7-1014-4D0A-B094-B6A430A6BFFC/vcredist_x86.exe",
      L"99dce3c841cc6028560830f7866c9ce2928c98cf3256892ef8e6cf755147b0d8", L"Visual C++ 2010 SP1 x86 (Microsoft)" },
    // Xtra « QuickTime 3 Asset » (menus et chronologies de HP2, HP3) : l'adresse que les films du disque donnent à Shockwave
    // (plug_shocksniff.dcr), suffixe .w32 de Windows ; paquet signé par Macromedia (relevé le 2026-11-23)
    { L"QuickTime3Asset.w32", L"http://download.macromedia.com/pub/shockwave85/xtras/QuickTime3Asset/QuickTime3Asset.w32",
      L"4b65f29a5a705947d28b65b85e4ce4e98504cfc1df22f33b72f1a2135876a626", L"Xtra QuickTime 3 Asset (Macromedia)" },
    // VLC : bandes-annonces et menus vidéo des DVD (image déchiffrée) ; version figée, empreinte publiée par VideoLAN
    { L"vlc-3.0.24-win64.msi", L"https://download.videolan.org/pub/videolan/vlc/3.0.24/win64/vlc-3.0.24-win64.msi",
      L"22172095ce4c2d5f5b600bb4c142d78105db29a77fa59a931941876f3b20f6d0", L"VLC 3.0.24 (VideoLAN)" } };
    // (Kinect for Windows SDK 1.8 RETIRÉ le 2026-12-15 : notre Xenia parle à la Kinect par WinUSB + libfreenect, jamais par
    // le SDK ; le pilote WinUSB est posé par l'assistant « Accio Kinect » du launcher — audit de la pré-V1, accord de HPEC)
static std::wstring chercher_nom(const std::wstring &dossier, const wchar_t *nom) {           // premier fichier de ce nom sous un dossier
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dossier + L"\\*").c_str(), &fd); std::wstring r; if (h == INVALID_HANDLE_VALUE) return r;
    do { std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue; std::wstring p = dossier + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { r = chercher_nom(p, nom); if (!r.empty()) break; } else if (!_wcsicmp(n.c_str(), nom)) { r = p; break; } } while (FindNextFileW(h, &fd));
    FindClose(h); return r;
}
// empreinte de NOTRE module DVD de VLC (launcher\dependances\vlc\libdvdnav_plugin.dll) — à mettre à jour à chaque
// reconstruction (batir_module.ps1 l'affiche)
static const wchar_t MODULE_DVDNAV_SHA256[] = L"876bd8b6d4c5e707f885ba6cf6589d221c9a3ff366c5a7fb50a5dd822cf26ba4";
static int cmd_dependances(const std::wstring &vers, const std::wstring &cache, bool telecharger, const std::wstring &modules, const std::wstring &dvlc, bool demarrer = true) {
    extr::creer_dossiers(vers); extr::creer_dossiers(cache);
    // dossier de travail À CÔTÉ de la destination (2026-12-07, mesuré : préparé dans le dossier temporaire de Windows sur
    // C:, VLC ne pouvait pas être DÉPLACÉ vers des dépendances placées sur un autre disque — Windows ne déplace pas un
    // dossier d'un volume à l'autre : « VLC : mise en place impossible ») ; il ne remplit plus non plus le disque C:
    std::wstring tmp = vers + L"\\_preparation_" + std::to_wstring(GetCurrentProcessId()); supprimer_arbre(tmp); extr::creer_dossiers(tmp);
    const int ETAPES = 5; int etape = 1;
    emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Installateurs officiels"));
    int i = 0;
    for (auto &ins : INSTALLATEURS) {
        std::wstring f = cache + L"\\" + ins.fichier;
        emettre(Obj().t("evenement", L"avance").n("etape", etape).n("fraction", (double)i++ / (sizeof(INSTALLATEURS) / sizeof(INSTALLATEURS[0]))).t("detail", ins.titre));
        if (deps::sha256(f) == ins.sha256) continue;
        if (!telecharger) { supprimer_arbre(tmp); return erreur(std::wstring(L"installateur manquant ou différent : ") + ins.fichier); }
        std::wstring err; DWORD dernier = 0;
        if (!deps::telecharger(ins.url, f, [&](uint64_t r, uint64_t t) { if (GetTickCount() - dernier > 300) { dernier = GetTickCount(); emettre(Obj().t("evenement", L"avance_detail").n("fraction", t ? (double)r / t : 0).t("detail", ins.titre)); } }, err))
            { supprimer_arbre(tmp); return erreur(std::wstring(L"téléchargement de ") + ins.titre + L" : " + err); }
        if (deps::sha256(f) != ins.sha256) { DeleteFileW(f.c_str()); supprimer_arbre(tmp); return erreur(std::wstring(L"empreinte inattendue pour ") + ins.fichier + L" : fichier refusé"); }
    }
    // VC++ 2010 : msvcr100 / msvcp100 (Shockwave 12 en a besoin), sortis de vc_red.msi + vc_red.cab
    etape = 2; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Visual C++ 2010"));
    std::wstring tvc = tmp + L"\\vc"; extr::creer_dossiers(tvc);
    if (deps::deballer_exe(cache + L"\\vcredist_2010_sp1_x86.exe", tvc, tmp) <= 0) { supprimer_arbre(tmp); return erreur(L"VC++ 2010 : archive introuvable"); }
    std::wstring vcmsi = chercher_nom(tvc, L"vc_red.msi"); auto xv = deps::extraire_msi(vcmsi, tvc + L"\\x", tmp);
    if (!xv.erreur.empty()) { supprimer_arbre(tmp); return erreur(L"VC++ 2010 : " + xv.erreur); }
    std::wstring dvc = vers + L"\\vcredist_2010_x86"; extr::creer_dossiers(dvc);
    for (auto n : { L"msvcr100.dll", L"msvcp100.dll" }) { std::wstring s = chercher_nom(tvc + L"\\x", n); if (s.empty() || !extr::copier(s, dvc + L"\\" + n)) { supprimer_arbre(tmp); return erreur(std::wstring(L"VC++ 2010 : ") + n + L" introuvable"); } }
    // Shockwave 12
    etape = 3; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"Shockwave 12"));
    std::wstring dsw = vers + L"\\shockwave_12.3.5.205"; supprimer_arbre(dsw); extr::creer_dossiers(dsw);
    auto xs = deps::extraire_msi(cache + L"\\sw_lic_full_installer.msi", dsw, tmp, nullptr, L"System32\\Adobe"); if (!xs.erreur.empty()) { supprimer_arbre(tmp); return erreur(L"Shockwave : " + xs.erreur); }
    deps::classes_com(cache + L"\\sw_lic_full_installer.msi", dsw, xs);
    { std::wstring d = chercher_nom(dsw, L"dirapi.dll"); d = d.substr(0, d.find_last_of(L'\\'));          // à côté du moteur de Shockwave
      for (auto n : { L"msvcr100.dll", L"msvcp100.dll" }) extr::copier(dvc + L"\\" + n, d + L"\\" + n);
      // l'Xtra QuickTime 3, déballée de son paquet dans les Xtras de Shockwave (là où Shockwave cherche ses Xtras)
      std::vector<std::wstring> sortis; std::wstring xt = chercher_nom(d, L"INetURL.x32"); xt = xt.substr(0, xt.find_last_of(L'\\'));
      if (!deps::deballer_pck2(cache + L"\\QuickTime3Asset.w32", xt, sortis)) { supprimer_arbre(tmp); return erreur(L"paquet de l'Xtra QuickTime 3 illisible"); }
      note(L"Xtra QuickTime 3 : " + sortis[0]); }
    // QuickTime 7 + Apple Application Support (les deux MSI de l'installateur d'Apple)
    etape = 4; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"QuickTime 7"));
    std::wstring tqt = tmp + L"\\qt"; extr::creer_dossiers(tqt);
    if (deps::deballer_exe(cache + L"\\QuickTimeInstaller.exe", tqt, tmp) <= 0) { supprimer_arbre(tmp); return erreur(L"QuickTime : archive introuvable"); }
    const struct { const wchar_t *msi, *dossier; } QT[] = { { L"QuickTime.msi", L"quicktime_7.7.9" }, { L"AppleApplicationSupport.msi", L"apple_application_support" } };
    for (auto &q : QT) {
        std::wstring d = vers + L"\\" + q.dossier; supprimer_arbre(d); extr::creer_dossiers(d);
        auto x = deps::extraire_msi(tqt + L"\\" + q.msi, d, tmp); if (!x.erreur.empty()) { supprimer_arbre(tmp); return erreur(std::wstring(q.msi) + L" : " + x.erreur); }
        if (!wcscmp(q.dossier, L"quicktime_7.7.9")) deps::classes_com(tqt + L"\\" + q.msi, d, x);
        note(std::wstring(q.msi) + L" : " + std::to_wstring(x.n) + L" fichiers");
    }
    // VLC portable : le contenu de son MSI (dossier de vlc.exe à la racine)
    etape = 5; emettre(Obj().t("evenement", L"etape").n("numero", etape).n("total", ETAPES).t("titre", L"VLC"));
    // --vlc= (launcher installé, 2026-12-07) : VLC dans son propre dossier (Emulateurs\VLC) ; sinon à côté des composants
    { std::wstring d = dvlc.empty() ? vers + L"\\vlc_3.0.24" : dvlc, t2 = tmp + L"\\vlc"; supprimer_arbre(d); extr::creer_dossiers(t2);
      extr::creer_dossiers(d.substr(0, d.find_last_of(L'\\')));
      auto x = deps::extraire_msi(cache + L"\\vlc-3.0.24-win64.msi", t2, tmp); if (!x.erreur.empty()) { supprimer_arbre(tmp); return erreur(L"VLC : " + x.erreur); }
      std::wstring exe = chercher_nom(t2, L"vlc.exe"); if (exe.empty()) { supprimer_arbre(tmp); return erreur(L"VLC : vlc.exe introuvable"); }
      if (!extr::deplacer(exe.substr(0, exe.find_last_of(L'\\')), d)) { supprimer_arbre(tmp); return erreur(L"VLC : mise en place impossible"); }
      note(L"VLC : " + std::to_wstring(x.n) + L" fichiers");
      // NOTRE module DVD à la place de celui de VideoLAN (2026-11-24) : surbrillance des boutons et sous-images
      // dans les TITRES, piste son du disque suivie (VLC d'origine : seulement dans les menus du disque). Construit par
      // launcher\module_vlc\batir_module.ps1 depuis les sources officielles (GPL v2+, sources et correctif livrés avec).
      std::wstring mod = modules + L"\\libdvdnav_plugin.dll", cible = d + L"\\plugins\\access\\libdvdnav_plugin.dll";
      if (deps::sha256(mod) != MODULE_DVDNAV_SHA256) { supprimer_arbre(tmp); return erreur(L"module DVD de la collection absent ou différent : " + mod); }
      if (!extr::copier(mod, cible) || deps::sha256(cible) != MODULE_DVDNAV_SHA256) { supprimer_arbre(tmp); return erreur(L"module DVD : remplacement impossible dans " + cible); }
      note(L"VLC : module DVD de la collection en place (surbrillance dans les titres)");
      // démarrage à blanc : au tout premier chargement d'une DLL nouvelle, l'antivirus de Windows l'analyse (mesuré :
      // 45 à 90 s, puis 1 s). On le paie ici, pendant la préparation, plutôt qu'au premier « Jouer » d'un DVD.
      // --sans-demarrage-a-blanc (gestionnaire d'ouverture, 2026-12-08) : il le fait lui-même EN ARRIÈRE-PLAN, sans attendre
      if (demarrer) { std::wstring dc = chemin_court(d);    // CreateProcess : pas de « \\?\ » (dossier de travail)
        std::wstring ligne = L"\"" + dc + L"\\vlc.exe\" --ignore-config --no-plugins-cache --intf=dummy vlc://quit";
        STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi = {}; DWORD t0 = GetTickCount();
        if (CreateProcessW(nullptr, &ligne[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dc.c_str(), &si, &pi)) {
            DWORD r = WaitForSingleObject(pi.hProcess, 300000); if (r == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 1);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            note(L"VLC : démarrage à blanc en " + std::to_wstring((GetTickCount() - t0) / 1000) + L" s" + (r == WAIT_TIMEOUT ? L" (interrompu)" : L"")); }
        else note(L"VLC : démarrage à blanc impossible"); } }
    supprimer_arbre(tmp);
    emettre(Obj().t("evenement", L"fin").b("ok", true).t("dossier", vers).n("shockwave", (double)xs.n));
    return 0;
}
static int cmd_annuler(const std::wstring &destination, const std::wstring &dvd) {   // Annuler dans Accio : rien ne reste
    supprimer_arbre(destination + L"\\" + nom_dvd(dvd) + L".import"); emettre(Obj().t("evenement", L"fin").b("ok", true)); return 0;
}

int wmain(int argc, wchar_t **argv) {
    SetConsoleOutputCP(CP_UTF8);
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (argc < 2) { fwprintf(stderr, L"importateur_dvd.exe detecter | identifier --source=… | importer --source=… --destination=… [--sans-video] | annuler --destination=… --dvd=HPx\n"); return 2; }
    std::wstring cmd = argv[1];
    // tous les CHEMINS reçus passent en forme longue (« \\?\ », voir chemin_long) : tout ce qui en dérive en hérite
    auto chemin = [&](const wchar_t *nom) { std::wstring c = arg(argc, argv, nom); while (c.size() > 3 && (c.back() == L'\\' || c.back() == L'/')) c.pop_back(); return chemin_long(c); };
    { std::wstring j = chemin(L"--journal="); if (!j.empty()) g_journal = CreateFileW(j.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, 0, CREATE_ALWAYS, 0, 0); }
    if (cmd == L"detecter") return cmd_detecter();
    if (cmd == L"annuler") return cmd_annuler(chemin(L"--destination="), arg(argc, argv, L"--dvd="));
    if (cmd == L"dependances") {
        // --modules= : dossier de nos modules de dépendances (défaut : <dossier de l'importateur>\..\dependances\vlc)
        std::wstring modules = chemin(L"--modules=");
        if (modules.empty()) { wchar_t m[MAX_PATH]; GetModuleFileNameW(0, m, MAX_PATH); modules = m; modules = chemin_long(modules.substr(0, modules.find_last_of(L'\\')) + L"\\..\\dependances\\vlc"); }
        return cmd_dependances(chemin(L"--vers="), chemin(L"--installateurs="), drapeau(argc, argv, L"--telecharger"), modules, chemin(L"--vlc="),
                               !drapeau(argc, argv, L"--sans-demarrage-a-blanc"));
    }
    g_verrou_leve = drapeau(argc, argv, L"--sans-verrou-original");
    auto src = source_de(arg(argc, argv, L"--source=")); if (!src) return erreur(L"source invalide");
    if (cmd == L"identifier") return cmd_identifier(*src);
    if (cmd == L"importer") { std::wstring dest = chemin(L"--destination="); if (dest.empty()) return erreur(L"--destination manquante"); extr::creer_dossiers(dest); return cmd_importer(*src, dest, drapeau(argc, argv, L"--sans-video"), chemin(L"--iso=")); }
    return erreur(L"commande inconnue : " + cmd);
}
