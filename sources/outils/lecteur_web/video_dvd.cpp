// video_dvd.cpp — VIDÉO DU DVD dans la fenêtre d'un lecteur de DVD-ROM (HPEC, 2026-11-28 : « quelque chose n'est juste
// pas branché »). Les pages InterActual (HP1 à HP5) jouent le DVD-Vidéo DANS leur fenêtre (objet « InterActual » de
// dvdvideo.htm : première lecture, menus du disque à la souris, titres « pièges » qui ramènent aux pages) et suivent ses
// événements (titre, chapitre, domaine, état). Ce programme est ce lecteur vidéo, partagé par nos deux lecteurs :
//  - lecteur_web.exe (HP1, 64 bits) et lecteur_interactual.exe (HP2-HP5, 32 bits : Shockwave) lui donnent une fenêtre
//    (--hwnd) posée sur la zone vidéo de la page ; il y dessine par le moteur de VLC (libvlc 64 bits du VLC portable du
//    launcher, avec NOTRE module DVD : image ISO certifiée, corrections de langue HPEC_CORRECTIFS posées par l'hôte) ;
//  - commandes sur l'entrée standard, une par ligne : play | title N | chapter T C | time T H M S | stop | pause |
//    resume | nav haut|bas|gauche|droite|valide|retour (télécommande : touches du clavier, 2026-12-19) | quit ;
//  - événements sur la sortie standard, une ligne chacun : etat <0-7> | title N | chapter N | domain D
//    (domaine InterActual : 5 = titre, 3 = menu, 8 = décodeur arrêté — fin de lecture, arrêt, erreur).
// Les fonctions de libvlc sont chargées à la main (aucun kit à télécharger).
// Usage : video_dvd.exe --hwnd=<n> --vlc=<dossier de VLC> --iso=<image> [--langue=fr|en]
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <deque>
#include <atomic>
#include <cstdio>

typedef struct libvlc_instance_t libvlc_instance_t;
typedef struct libvlc_media_t libvlc_media_t;
typedef struct libvlc_media_player_t libvlc_media_player_t;
#define F(nom, ret, ...) typedef ret (*t_##nom)(__VA_ARGS__); static t_##nom nom;
F(libvlc_new, libvlc_instance_t*, int, const char* const*)
F(libvlc_release, void, libvlc_instance_t*)
F(libvlc_media_new_path, libvlc_media_t*, libvlc_instance_t*, const char*)
F(libvlc_media_add_option, void, libvlc_media_t*, const char*)
F(libvlc_media_release, void, libvlc_media_t*)
F(libvlc_media_player_new_from_media, libvlc_media_player_t*, libvlc_media_t*)
F(libvlc_media_player_release, void, libvlc_media_player_t*)
F(libvlc_media_player_set_hwnd, void, libvlc_media_player_t*, void*)
F(libvlc_media_player_play, int, libvlc_media_player_t*)
F(libvlc_media_player_stop, void, libvlc_media_player_t*)
F(libvlc_media_player_set_pause, void, libvlc_media_player_t*, int)
F(libvlc_media_player_set_title, void, libvlc_media_player_t*, int)
F(libvlc_media_player_get_title, int, libvlc_media_player_t*)
F(libvlc_media_player_set_chapter, void, libvlc_media_player_t*, int)
F(libvlc_media_player_get_chapter, int, libvlc_media_player_t*)
F(libvlc_media_player_set_time, void, libvlc_media_player_t*, long long)
F(libvlc_media_player_get_state, int, libvlc_media_player_t*)
F(libvlc_media_player_navigate, void, libvlc_media_player_t*, unsigned)
F(libvlc_video_set_key_input, void, libvlc_media_player_t*, unsigned)
F(libvlc_video_set_mouse_input, void, libvlc_media_player_t*, unsigned)
F(libvlc_errmsg, const char*, void)
#undef F
enum { ETAT_RIEN, ETAT_OUVERTURE, ETAT_TAMPON, ETAT_LECTURE, ETAT_PAUSE, ETAT_ARRET, ETAT_FIN, ETAT_ERREUR };

static std::mutex g_verrou;
static std::deque<std::string> g_commandes;
static std::condition_variable g_reveil;             // une commande vient d'arriver (touches : sans attendre le tour suivant)
static std::atomic<bool> g_fin{ false };

static void dire(const char* fmt, ...) {            // un événement pour l'hôte
    va_list a; va_start(a, fmt); vfprintf(stdout, fmt, a); va_end(a); fputc('\n', stdout); fflush(stdout);
}
static std::string utf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0'); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr); return s;
}

int wmain(int argc, wchar_t** argv) {
    std::wstring vlc, iso, langue = L"fr"; HWND zone = nullptr;
    for (int i = 1; i < argc; i++) {
        std::wstring a = argv[i];
        if (a.rfind(L"--hwnd=", 0) == 0) zone = (HWND)(INT_PTR)_wcstoi64(a.c_str() + 7, nullptr, 10);
        else if (a.rfind(L"--vlc=", 0) == 0) vlc = a.substr(6);
        else if (a.rfind(L"--iso=", 0) == 0) iso = a.substr(6);
        else if (a.rfind(L"--langue=", 0) == 0) langue = a.substr(9);
    }
    if (!zone || vlc.empty() || iso.empty()) { dire("erreur usage"); return 2; }
    SetDllDirectoryW(vlc.c_str());
    HMODULE m = LoadLibraryW((vlc + L"\\libvlc.dll").c_str());
    if (!m) { dire("erreur libvlc introuvable"); return 3; }
#define C(nom) nom = (t_##nom)GetProcAddress(m, #nom); if (!nom) { dire("erreur fonction " #nom); return 3; }
    C(libvlc_new) C(libvlc_release) C(libvlc_media_new_path) C(libvlc_media_add_option) C(libvlc_media_release)
    C(libvlc_media_player_new_from_media) C(libvlc_media_player_release) C(libvlc_media_player_set_hwnd)
    C(libvlc_media_player_play) C(libvlc_media_player_stop) C(libvlc_media_player_set_pause)
    C(libvlc_media_player_set_title) C(libvlc_media_player_get_title) C(libvlc_media_player_set_chapter)
    C(libvlc_media_player_get_chapter) C(libvlc_media_player_set_time) C(libvlc_media_player_get_state)
    C(libvlc_media_player_navigate) C(libvlc_video_set_key_input) C(libvlc_video_set_mouse_input) C(libvlc_errmsg)
#undef C
    // mêmes réglages que la tuile « DVD interactif » (serveur.py) : rien d'écrit par VLC, aucune recherche réseau, première
    // lecture réécrite suivie (--no-dvdnav-menu), piste son de la langue du launcher (notre module la suit déjà)
    std::string audio = "--audio-language=" + utf8(langue);
    const char* opts[] = { "--ignore-config", "--no-dvdnav-menu", audio.c_str(), "--no-video-title-show", "--no-osd",
                           "--no-metadata-network-access", "--no-snapshot-preview", "--quiet" };
    libvlc_instance_t* vlc_i = libvlc_new((int)(sizeof(opts) / sizeof(*opts)), opts);
    if (!vlc_i) { dire("erreur libvlc_new %s", libvlc_errmsg() ? libvlc_errmsg() : ""); return 4; }
    libvlc_media_player_t* mp = nullptr;
    auto ouvrir = [&]() {                              // l'image du DVD, lue par notre module (--demux=dvd)
        if (mp) return;
        libvlc_media_t* md = libvlc_media_new_path(vlc_i, utf8(iso).c_str());
        libvlc_media_add_option(md, ":demux=dvd");
        mp = libvlc_media_player_new_from_media(md); libvlc_media_release(md);
        libvlc_media_player_set_hwnd(mp, zone);
        libvlc_video_set_key_input(mp, 0);             // le clavier reste à l'hôte (Échap)
        libvlc_video_set_mouse_input(mp, 1);           // la souris pilote les menus du disque
    };
    // le temps que le disque démarre avant de changer de titre. Juste après une commande de lecture, VLC peut encore donner
    // l'état « arrêté » de la lecture PRÉCÉDENTE (mesuré, HP2 « Retour au film » : arrêt signalé à tort, la page revenait
    // aussitôt à « Cliquez pour revenir au début ») : on attend la lecture, une erreur, ou 5 s
    auto attendre_lecture = [&]() {
        for (int i = 0; i < 100; i++) { int e = libvlc_media_player_get_state(mp); if (e == ETAT_LECTURE || e == ETAT_ERREUR) return; Sleep(50); }
    };
    DWORD demarrage = 0;                               // instant de la dernière commande de lecture (0 : aucune en cours)
    // commandes : un fil lit l'entrée standard
    std::thread([] {
        char l[512];
        while (fgets(l, sizeof l, stdin)) { std::string s = l; while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
            { std::lock_guard<std::mutex> g(g_verrou); g_commandes.push_back(s); } g_reveil.notify_one(); }
        { std::lock_guard<std::mutex> g(g_verrou); g_commandes.push_back("quit"); } g_reveil.notify_one();     // l'hôte est parti
    }).detach();
    int etat = -1, titre = -2, chapitre = -2;
    bool arrete_signale = false;
    for (;;) {
        std::deque<std::string> lot;
        { std::lock_guard<std::mutex> g(g_verrou); lot.swap(g_commandes); }
        for (auto& c : lot) {
            int a = 0, b = 0, h = 0, mi = 0, se = 0;
            if (c == "quit") { if (mp) { libvlc_media_player_stop(mp); libvlc_media_player_release(mp); } libvlc_release(vlc_i); return 0; }
            else if (c == "play") { ouvrir(); arrete_signale = false; demarrage = GetTickCount(); libvlc_media_player_play(mp); }
            else if (sscanf_s(c.c_str(), "title %d", &a) == 1) { ouvrir(); arrete_signale = false; demarrage = GetTickCount(); libvlc_media_player_play(mp); attendre_lecture(); libvlc_media_player_set_title(mp, a); }
            else if (sscanf_s(c.c_str(), "chapter %d %d", &a, &b) == 2) { ouvrir(); arrete_signale = false; demarrage = GetTickCount(); libvlc_media_player_play(mp); attendre_lecture();
                if (libvlc_media_player_get_title(mp) != a) { libvlc_media_player_set_title(mp, a); Sleep(300); } libvlc_media_player_set_chapter(mp, b - 1); }   // VLC compte les chapitres depuis 0
            else if (sscanf_s(c.c_str(), "time %d %d %d %d", &a, &h, &mi, &se) == 4) { ouvrir(); arrete_signale = false; demarrage = GetTickCount(); libvlc_media_player_play(mp); attendre_lecture();
                if (libvlc_media_player_get_title(mp) != a) { libvlc_media_player_set_title(mp, a); Sleep(300); } libvlc_media_player_set_time(mp, ((h * 60LL + mi) * 60 + se) * 1000); }
            else if (c == "stop") { demarrage = 0; if (mp) libvlc_media_player_stop(mp); }
            else if (c.rfind("nav ", 0) == 0) {        // TÉLÉCOMMANDE : mêmes effets que les touches de VLC seul (module DVD)
                static const struct { const char* nom; unsigned mode; } N[] = { { "valide", 0 }, { "haut", 1 }, { "bas", 2 }, { "gauche", 3 }, { "droite", 4 }, { "retour", 5 } };
                if (mp) for (auto& n : N) if (c.compare(4, std::string::npos, n.nom) == 0) libvlc_media_player_navigate(mp, n.mode); }
            else if (c == "pause") { if (mp) libvlc_media_player_set_pause(mp, 1); }
            else if (c == "resume") { if (mp) libvlc_media_player_set_pause(mp, 0); }
            else dire("inconnu %s", c.c_str());
        }
        if (mp) {                                      // événements : on suit l'état, le titre et le chapitre
            int e = libvlc_media_player_get_state(mp);
            if (demarrage) {                           // lecture demandée : l'arrêt d'avant ne compte pas tant qu'elle n'a pas repris
                if (e == ETAT_OUVERTURE || e == ETAT_TAMPON || e == ETAT_LECTURE || e == ETAT_PAUSE || e == ETAT_ERREUR || GetTickCount() - demarrage > 10000) demarrage = 0;
                else { Sleep(50); continue; }
            }
            if (e != etat) { etat = e; dire("etat %d", e); }
            if (e == ETAT_LECTURE || e == ETAT_PAUSE) {
                int t = libvlc_media_player_get_title(mp), ch = libvlc_media_player_get_chapter(mp);
                if (t != titre) { titre = t; dire("domain %d", t > 0 ? 5 : 3); dire("title %d", t); chapitre = -2; }
                if (t > 0 && ch != chapitre) { chapitre = ch; dire("chapter %d", ch + 1); }
            }
            if ((e == ETAT_ARRET || e == ETAT_FIN || e == ETAT_ERREUR) && !arrete_signale) { arrete_signale = true; titre = -2; dire("domain 8"); }
        }
        { std::unique_lock<std::mutex> g(g_verrou); g_reveil.wait_for(g, std::chrono::milliseconds(100), [] { return !g_commandes.empty(); }); }
    }
}
