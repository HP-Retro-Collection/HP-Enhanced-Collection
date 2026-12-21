// lecteur_web.cpp — LECTEUR WEB de l'Enhanced Collection (2026-11-28).
// Le launcher LANCE les jeux, il ne les exécute pas lui-même : chaque jeu est un processus enfant, séparé, dans sa propre
// fenêtre. Les contenus « pages web » (DVD bonus de HP1 : pages HTML d'origine + animations Flash lues par Ruffle, version
// web) tournaient jusqu'ici DANS la fenêtre du launcher ; ce lecteur leur donne leur propre fenêtre, comme le lecteur
// InterActual (lecteur_dvdrom) pour HP2-HP5.
//  - moteur : WebView2, le moteur web intégré à Windows 10/11 (celui d'Edge) ; chargeur lié statiquement (kit officiel
//    Microsoft.Web.WebView2 1.0.4370.26, sdk\) : rien d'autre à livrer que cet exécutable ;
//  - fenêtre sans bord qui couvre l'écran PRINCIPAL (la couche écran du launcher l'a rendu principal le temps du jeu) ;
//  - RIEN ne sort vers Internet : seule l'adresse locale du launcher (127.0.0.1) est atteignable (résolution des noms
//    coupée, navigations vers ailleurs refusées, nouvelles fenêtres refusées) ;
//  - la page demande la fermeture (Échap) par chrome.webview.postMessage("quitter") ou window.close() → fin du processus ;
//  - ni menu contextuel du navigateur, ni outils de développement, ni raccourcis du navigateur (F5, Ctrl+P…), ni zoom.
//  - VIDÉO DU DVD (2026-11-28) : la page de l'objet InterActual (dvdvideo.htm) joue le DVD-Vidéo DANS la fenêtre ; ce lecteur
//    pose une ZONE (fenêtre fille) sur l'emplacement de l'objet et y fait dessiner video_dvd.exe (libvlc + notre module
//    DVD, image ISO certifiée) ; messages de la page « video zone x y l h » / « video cache » / « video cmd <commande> » /
//    « video fin », événements renvoyés à la page en « video <événement> ».
// Usage : lecteur_web.exe <adresse http://127.0.0.1:…> --donnees=<dossier du profil web> [--titre=<titre de la fenêtre>]
//         [--video=<video_dvd.exe> --vlc=<dossier de VLC> --iso=<image du DVD> --correctifs=<fichier> --langue=fr|en]
#include <windows.h>
#include <shellapi.h>
#include <wrl.h>
#include <string>
#include <cstdio>
#include <share.h>
#include <cmath>
#include <thread>
#include "WebView2.h"
#include "WebView2EnvironmentOptions.h"
// launcher INSTALLÉ (étape 7, 2026-12-07) : plus de serveur local ; avec --tube=<nom>, les pages viennent de l'adresse
// interne https://hpec.interface/ par le même pont que la fenêtre du launcher (fichiers lus ici, le reste au moteur)
#include "pont_moteur.h"
using namespace Microsoft::WRL;

static HWND g_fenetre = nullptr;
static ComPtr<ICoreWebView2Controller> g_controleur;
static ComPtr<ICoreWebView2> g_vue;
static std::wstring g_adresse, g_donnees, g_titre = L"HP Enhanced Collection";
static FILE* g_journal = nullptr;
// vidéo du DVD
static HWND g_zone = nullptr;
static std::wstring g_video, g_vlc, g_iso, g_correctifs, g_langue = L"fr";
// ESSAIS seulement : --script=<ms>,<code> exécute <code> dans la page après <ms> (comme le --script= du lecteur InterActual)
static int g_script_delai = -1; static std::wstring g_script;
static std::wstring g_pilote;                                   // ESSAIS : --pilote=<fichier de commandes>
static void cdp(const std::wstring& methode, const std::wstring& json);
static HANDLE g_video_entree = nullptr, g_video_processus = nullptr, g_travail = nullptr;
static double g_zoom = 1.0;                   // agrandissement des pages (taille déclarée → écran)
#define WM_VIDEO_EVENEMENT (WM_APP + 1)

static void journal(const wchar_t* fmt, ...) {
    if (!g_journal) return;
    va_list a; va_start(a, fmt); vfwprintf(g_journal, fmt, a); va_end(a); fputwc(L'\n', g_journal); fflush(g_journal);
}
static bool locale(const wchar_t* uri) {          // l'adresse locale du launcher (ou son adresse interne), ou une page vide
    std::wstring u = uri ? uri : L"";
    return u.rfind(L"http://127.0.0.1:", 0) == 0 || u.rfind(L"http://127.0.0.1/", 0) == 0 || u == L"about:blank" ||
           (!pont::g_tube.empty() && u.rfind(std::wstring(pont::ORIGINE) + L"/", 0) == 0);
}
static void erreur(const wchar_t* texte, HRESULT hr) {
    journal(L"[erreur] %s (0x%08X)", texte, (unsigned)hr);
    wchar_t m[512]; swprintf(m, 512, L"%s\n\n(code 0x%08X)", texte, (unsigned)hr);
    MessageBoxW(g_fenetre, m, g_titre.c_str(), MB_ICONERROR);
    if (g_fenetre) DestroyWindow(g_fenetre); else PostQuitMessage(1);
}

static std::wstring large(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0'); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); return w;
}
static bool video_demarrer() {
    if (g_video_processus && WaitForSingleObject(g_video_processus, 0) == WAIT_TIMEOUT) return true;
    if (g_video.empty() || g_iso.empty()) { journal(L"[vidéo] pas de vidéo pour ce disque"); return false; }
    SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
    HANDLE e_lit, e_ecrit, s_lit, s_ecrit;
    CreatePipe(&e_lit, &e_ecrit, &sa, 0); SetHandleInformation(e_ecrit, HANDLE_FLAG_INHERIT, 0);
    CreatePipe(&s_lit, &s_ecrit, &sa, 0); SetHandleInformation(s_lit, HANDLE_FLAG_INHERIT, 0);
    // corrections de langue du disque pour NOTRE module DVD (variable lue au démarrage de video_dvd.exe)
    SetEnvironmentVariableW(L"HPEC_CORRECTIFS", g_correctifs.empty() ? nullptr : g_correctifs.c_str());
    std::wstring ligne = L"\"" + g_video + L"\" --hwnd=" + std::to_wstring((INT_PTR)g_zone) + L" \"--vlc=" + g_vlc +
                         L"\" \"--iso=" + g_iso + L"\" --langue=" + g_langue;
    STARTUPINFOW si = { sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = e_lit; si.hStdOutput = s_ecrit; si.hStdError = s_ecrit;
    PROCESS_INFORMATION pi = {};
    BOOL ok = CreateProcessW(nullptr, &ligne[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(e_lit); CloseHandle(s_ecrit);
    if (!ok) { journal(L"[vidéo] lancement impossible (%lu)", GetLastError()); CloseHandle(e_ecrit); CloseHandle(s_lit); return false; }
    if (!g_travail) {                      // la vidéo s'arrête avec ce lecteur, quoi qu'il arrive
        g_travail = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li = {}; li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(g_travail, JobObjectExtendedLimitInformation, &li, sizeof(li));
    }
    AssignProcessToJobObject(g_travail, pi.hProcess);
    CloseHandle(pi.hThread); g_video_processus = pi.hProcess; g_video_entree = e_ecrit;
    journal(L"[vidéo] lancée : %s", ligne.c_str());
    std::thread([s_lit] {                  // événements de la vidéo → fil de la fenêtre → page
        std::string tampon; char b[256]; DWORD n;
        while (ReadFile(s_lit, b, sizeof b, &n, nullptr) && n) {
            tampon.append(b, n); size_t i;
            while ((i = tampon.find('\n')) != std::string::npos) {
                std::string l = tampon.substr(0, i); tampon.erase(0, i + 1); if (!l.empty() && l.back() == '\r') l.pop_back();
                PostMessageW(g_fenetre, WM_VIDEO_EVENEMENT, 0, (LPARAM)new std::wstring(large(l)));
            }
        }
        CloseHandle(s_lit);
    }).detach();
    return true;
}
static void video_commande(const std::wstring& c) {
    if (!video_demarrer()) return;
    std::string l = std::string(c.begin(), c.end()) + "\n"; DWORD n;
    WriteFile(g_video_entree, l.c_str(), (DWORD)l.size(), &n, nullptr);
    journal(L"[vidéo] commande %s", c.c_str());
}
// ================================================================== BORDS D'AMBIANCE (2026-12-07)
// Comme le lecteur InterActual de HP2-HP5 (lecteur_dvdrom, peindre_bords, choix de HPEC du 2026-11-23) : les pages de HP1
// (4:3 environ) ne remplissent pas un écran large ; la vue web occupe la ZONE des pages agrandies (taille déclarée) et les
// bandes libres prolongent les bords de la page : bord prélevé à l'écran, réduit puis agrandi en bilinéaire (flou doux),
// en miroir (les couleurs continuent depuis le bord), assombri à 40 %, ~20 images/s, par un fil à part. Une fenêtre posée
// par-dessus en plein écran (visionneuses : Vif d'or, visites à 360°) reprend tout l'écran (« bords plein ») le temps de
// son affichage.
static RECT g_zone_pages = {};                 // zone des pages (coordonnées de la fenêtre) ; vide = toute la fenêtre
static volatile bool g_plein = false;          // une visionneuse plein écran est posée par-dessus
static RECT bornes_vue() {
    RECT r; GetClientRect(g_fenetre, &r);
    if (!g_plein && !IsRectEmpty(&g_zone_pages)) return g_zone_pages;
    return r;
}
static void appliquer_bornes() { if (g_controleur) g_controleur->put_Bounds(bornes_vue()); }
#pragma comment(lib, "msimg32.lib")
static void peindre_bords(HDC dc) {
    RECT c; GetClientRect(g_fenetre, &c); RECT z = g_zone_pages;
    int zw = z.right - z.left, zh = z.bottom - z.top; if (zw <= 0 || zh <= 0 || g_plein) return;
    struct Bande { RECT cible; RECT source; bool horiz; bool miroir_debut; };
    int ex = max(8, zw / 10), ey = max(8, zh / 10);           // épaisseur du bord prélevé
    Bande b[4] = {
        { { 0, 0, z.left, c.bottom }, { z.left, z.top, z.left + ex, z.bottom }, true, true },              // gauche
        { { z.right, 0, c.right, c.bottom }, { z.right - ex, z.top, z.right, z.bottom }, true, false },    // droite
        { { z.left, 0, z.right, z.top }, { z.left, z.top, z.right, z.top + ey }, false, true },            // haut
        { { z.left, z.bottom, z.right, c.bottom }, { z.left, z.bottom - ey, z.right, z.bottom }, false, false } };   // bas
    HDC ecran = GetDC(0); POINT o = { 0, 0 }; ClientToScreen(g_fenetre, &o);
    const int PW = 6, PH = 24;
    static HDC petit = 0; static DWORD* pp = 0;
    if (!petit) { BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), PH, -PH, 1, 32, BI_RGB }; HBITMAP hb = CreateDIBSection(ecran, &bi, DIB_RGB_COLORS, (void**)&pp, 0, 0); petit = CreateCompatibleDC(ecran); SelectObject(petit, hb); }
    static HDC grand = 0; static DWORD* gp = 0; static HBITMAP gb = 0; static int gw = 0, gh = 0;
    for (auto& x : b) {
        int tw = x.cible.right - x.cible.left, th = x.cible.bottom - x.cible.top; if (tw <= 0 || th <= 0) continue;
        int pw = x.horiz ? PW : PH, ph = x.horiz ? PH : PW;
        SetStretchBltMode(petit, HALFTONE); SetBrushOrgEx(petit, 0, 0, 0);
        StretchBlt(petit, 0, 0, pw, ph, ecran, o.x + x.source.left, o.y + x.source.top, x.source.right - x.source.left, x.source.bottom - x.source.top, SRCCOPY);
        GdiFlush();
        if (!grand || tw > gw || th > gh) {
            if (grand) { DeleteDC(grand); DeleteObject(gb); }
            gw = max(gw, tw); gh = max(gh, th);
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), gw, -gh, 1, 32, BI_RGB };
            gb = CreateDIBSection(ecran, &bi, DIB_RGB_COLORS, (void**)&gp, 0, 0); grand = CreateCompatibleDC(ecran); SelectObject(grand, gb);
        }
        for (int y = 0; y < th; y++) {
            float fy = ((y + 0.5f) * ph / th) - 0.5f; if (!x.horiz && x.miroir_debut) fy = ph - 1 - fy;
            fy = max(0.f, min((float)ph - 1, fy)); int y0 = (int)fy, y1 = min(ph - 1, y0 + 1); float ay = fy - y0;
            DWORD* ligne = gp + (size_t)y * gw;
            for (int xx = 0; xx < tw; xx++) {
                float fx = ((xx + 0.5f) * pw / tw) - 0.5f; if (x.horiz && x.miroir_debut) fx = pw - 1 - fx;   // miroir : le bord touche la page
                fx = max(0.f, min((float)pw - 1, fx)); int x0 = (int)fx, x1 = min(pw - 1, x0 + 1); float ax = fx - x0;
                DWORD a = pp[y0 * PH + x0], bq = pp[y0 * PH + x1], cq = pp[y1 * PH + x0], d = pp[y1 * PH + x1];
                auto canal = [&](int sh) { float v = ((a >> sh & 255) * (1 - ax) + (bq >> sh & 255) * ax) * (1 - ay) + ((cq >> sh & 255) * (1 - ax) + (d >> sh & 255) * ax) * ay; return (DWORD)(v * 0.4f); };   // assombri (40 %)
                ligne[xx] = canal(16) << 16 | canal(8) << 8 | canal(0);
            }
        }
        BitBlt(dc, x.cible.left, x.cible.top, tw, th, grand, 0, 0, SRCCOPY);
    }
    ReleaseDC(0, ecran);
}
static void bords_demarrer() {
    std::thread([] {
        for (;;) {
            Sleep(50); if (!g_fenetre || !IsWindow(g_fenetre)) return;
            if (IsRectEmpty(&g_zone_pages) || g_plein) continue;
            HDC dc = GetDCEx(g_fenetre, 0, DCX_CACHE | DCX_CLIPCHILDREN); if (dc) { peindre_bords(dc); ReleaseDC(g_fenetre, dc); }
        }
    }).detach();
}
// message de la page au sujet de la vidéo (sans le préfixe « video »)
static void video_message(const std::wstring& m) {
    double x, y, l, h;
    if (swscanf_s(m.c_str(), L"zone %lf %lf %lf %lf", &x, &y, &l, &h) == 4) {
        double f = GetDpiForWindow(g_fenetre) / 96.0 * g_zoom;   // la page parle en pixels CSS (agrandis de g_zoom)
        RECT b = bornes_vue();                                    // la vue web peut n'occuper que la zone des pages
        SetWindowPos(g_zone, HWND_TOP, b.left + (int)(x * f + 0.5), b.top + (int)(y * f + 0.5), (int)(l * f + 0.5), (int)(h * f + 0.5), SWP_SHOWWINDOW | SWP_NOACTIVATE);
    }
    else if (m == L"cache") ShowWindow(g_zone, SW_HIDE);
    else if (m.rfind(L"cmd ", 0) == 0) video_commande(m.substr(4));
    else if (m == L"fin") { if (g_video_processus) video_commande(L"stop"); ShowWindow(g_zone, SW_HIDE); }
}
// TAILLE DÉCLARÉE PAR LA PAGE (2026-12-06) : « zoom L H » — la page du DVD déclare la taille de fenêtre qu'elle veut
// (comme pour le lecteur InterActual d'origine) ; on l'agrandit du plus grand facteur qui la fait tenir dans l'écran
// (même règle que notre lecteur natif de HP2-HP5). Les pages HP1 n'occupaient sinon que la moitié de l'écran.
static void agrandir(const wchar_t* m) {
    double l = 0, h = 0; if (swscanf_s(m, L"%lf %lf", &l, &h) != 2 || l <= 0 || h <= 0 || !g_controleur) return;
    RECT r; GetClientRect(g_fenetre, &r); double f = GetDpiForWindow(g_fenetre) / 96.0;
    double z = min(r.right / f / l, r.bottom / f / h);
    // ZONE DES PAGES (bords d'ambiance, HPEC 2026-12-07) : la vue web n'occupe plus que la page agrandie, centrée ;
    // les bandes libres sont peintes par le fil des bords
    int w = (int)(l * z * f + 0.5), hh = (int)(h * z * f + 0.5);
    RECT zone = { (r.right - w) / 2, (r.bottom - hh) / 2, (r.right - w) / 2 + w, (r.bottom - hh) / 2 + hh };
    bool meme = fabs(z - g_zoom) < 0.001 && EqualRect(&zone, &g_zone_pages);
    g_zone_pages = zone; appliquer_bornes();
    if (meme) return;
    g_zoom = z; g_controleur->put_ZoomFactor(z);
    journal(L"[écran] la page demande %g × %g : pages × %.3f, zone %ld,%ld %ld × %ld", l, h, z, zone.left, zone.top, (long)w, (long)hh);
}
static LRESULT CALLBACK procedure_zone(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN && w == VK_ESCAPE && g_vue) {      // Échap sur la vidéo : comme dans la page
        g_vue->ExecuteScript(L"fermerFenetreDVD() || quitter()", nullptr); return 0;
    }
    if (m == WM_KEYDOWN && g_vue) {                        // télécommande : mêmes touches que dans la page (interactual.js)
        const wchar_t* t = w == VK_UP ? L"haut" : w == VK_DOWN ? L"bas" : w == VK_LEFT ? L"gauche" : w == VK_RIGHT ? L"droite"
                         : w == VK_RETURN ? L"valide" : w == VK_BACK ? L"retour" : nullptr;
        if (t) { if (!((w == VK_RETURN || w == VK_BACK) && (l & (1 << 30)))) video_commande(std::wstring(L"nav ") + t); return 0; }
    }
    return DefWindowProcW(h, m, w, l);
}

static void creer_vue() {
    auto options = Make<CoreWebView2EnvironmentOptions>();
    // lecture automatique du son (Ruffle) ; aucun nom de machine résolu hors 127.0.0.1 (rien ne sort vers Internet)
    options->put_AdditionalBrowserArguments(L"--autoplay-policy=no-user-gesture-required "
                                            L"--host-resolver-rules=\"MAP * ~NOTFOUND , EXCLUDE 127.0.0.1\" --no-first-run");
    options->put_Language(L"fr-FR");
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(nullptr, g_donnees.c_str(), options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [](HRESULT r, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(r) || !env) { erreur(L"Le moteur web de Windows (WebView2) est introuvable ou ne démarre pas.", r); return S_OK; }
                ComPtr<ICoreWebView2Environment> ev(env);
                env->CreateCoreWebView2Controller(g_fenetre, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                    [ev](HRESULT r2, ICoreWebView2Controller* c) -> HRESULT {
                        if (FAILED(r2) || !c) { erreur(L"La fenêtre web n'a pas pu être créée.", r2); return S_OK; }
                        g_controleur = c; g_controleur->get_CoreWebView2(&g_vue);
                        ComPtr<ICoreWebView2Settings> s; g_vue->get_Settings(&s);
                        s->put_AreDefaultContextMenusEnabled(FALSE); s->put_AreDevToolsEnabled(FALSE);
                        s->put_IsStatusBarEnabled(FALSE); s->put_IsZoomControlEnabled(FALSE); s->put_AreDefaultScriptDialogsEnabled(TRUE);
                        ComPtr<ICoreWebView2Settings3> s3;
                        if (SUCCEEDED(s.As(&s3))) s3->put_AreBrowserAcceleratorKeysEnabled(FALSE);
                        // gestes de page web (2026-12-08) : ni flèche « page précédente » au balayage du pavé tactile, ni zoom au
                        // pincement, ni fichier lâché sur la fenêtre (il remplacerait la page)
                        ComPtr<ICoreWebView2Settings5> s5; if (SUCCEEDED(s.As(&s5))) s5->put_IsPinchZoomEnabled(FALSE);
                        ComPtr<ICoreWebView2Settings6> s6; if (SUCCEEDED(s.As(&s6))) s6->put_IsSwipeNavigationEnabled(FALSE);
                        ComPtr<ICoreWebView2Controller4> c4; if (SUCCEEDED(g_controleur.As(&c4))) c4->put_AllowExternalDrop(FALSE);
                        ComPtr<ICoreWebView2Controller2> c2;
                        if (SUCCEEDED(g_controleur.As(&c2))) c2->put_DefaultBackgroundColor({255, 0, 0, 0});
                        RECT r; GetClientRect(g_fenetre, &r); g_controleur->put_Bounds(r);
                        // launcher installé (--tube=) : pages servies par le pont, comme dans la fenêtre du launcher
                        if (!pont::g_tube.empty()) pont::brancher(g_vue.Get(), ev.Get(), g_fenetre);
                        EventRegistrationToken t;
                        // navigations : seulement l'adresse locale du launcher (page et cadres)
                        g_vue->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
                            [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* a) -> HRESULT {
                                LPWSTR u = nullptr; a->get_Uri(&u);
                                if (!locale(u)) { journal(L"[refusé] page %s", u ? u : L""); a->put_Cancel(TRUE); }
                                CoTaskMemFree(u); return S_OK; }).Get(), &t);
                        g_vue->add_FrameNavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
                            [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* a) -> HRESULT {
                                LPWSTR u = nullptr; a->get_Uri(&u);
                                if (!locale(u) && !(u && (wcsncmp(u, L"about:", 6) == 0 || wcsncmp(u, L"blob:", 5) == 0 || wcsncmp(u, L"data:", 5) == 0)))
                                    { journal(L"[refusé] cadre %s", u ? u : L""); a->put_Cancel(TRUE); }
                                CoTaskMemFree(u); return S_OK; }).Get(), &t);
                        // nouvelles fenêtres : refusées (la couche InterActual les gère déjà dans la page)
                        g_vue->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
                            [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* a) -> HRESULT {
                                LPWSTR u = nullptr; a->get_Uri(&u); journal(L"[refusé] fenêtre %s", u ? u : L""); CoTaskMemFree(u);
                                a->put_Handled(TRUE); return S_OK; }).Get(), &t);
                        // fermeture demandée par la page (Échap) : fin du processus, le launcher reprend la main
                        g_vue->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                            [](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* a) -> HRESULT {
                                LPWSTR m = nullptr;
                                if (SUCCEEDED(a->TryGetWebMessageAsString(&m)) && m && wcscmp(m, L"quitter") == 0) {
                                    journal(L"[fin] demandée par la page"); PostMessageW(g_fenetre, WM_CLOSE, 0, 0); }
                                else if (m && wcsncmp(m, L"video ", 6) == 0) video_message(m + 6);
                                else if (m && wcsncmp(m, L"zoom ", 5) == 0) agrandir(m + 5);
                                else if (m && wcscmp(m, L"bords plein") == 0) { g_plein = true; appliquer_bornes(); }     // visionneuse plein écran
                                else if (m && wcscmp(m, L"bords zone") == 0) { g_plein = false; appliquer_bornes(); }
                                CoTaskMemFree(m); return S_OK; }).Get(), &t);
                        g_vue->add_WindowCloseRequested(Callback<ICoreWebView2WindowCloseRequestedEventHandler>(
                            [](ICoreWebView2*, IUnknown*) -> HRESULT { journal(L"[fin] window.close()"); PostMessageW(g_fenetre, WM_CLOSE, 0, 0); return S_OK; }).Get(), &t);
                        g_vue->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>(
                            [](ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* a) -> HRESULT {
                                COREWEBVIEW2_PROCESS_FAILED_KIND k; a->get_ProcessFailedKind(&k); journal(L"[processus web en échec] genre %d", (int)k); return S_OK; }).Get(), &t);
                        if (!g_pilote.empty()) {   // essais : messages et erreurs JavaScript des pages au journal
                            for (const wchar_t* ev : { L"Runtime.consoleAPICalled", L"Runtime.exceptionThrown" }) {
                                ComPtr<ICoreWebView2DevToolsProtocolEventReceiver> rc;
                                if (SUCCEEDED(g_vue->GetDevToolsProtocolEventReceiver(ev, &rc)))
                                    rc->add_DevToolsProtocolEventReceived(Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>(
                                        [](ICoreWebView2*, ICoreWebView2DevToolsProtocolEventReceivedEventArgs* a) -> HRESULT {
                                            LPWSTR j = nullptr; a->get_ParameterObjectAsJson(&j);
                                            std::wstring s = j ? j : L""; CoTaskMemFree(j);
                                            journal(L"[page] %s", s.substr(0, 600).c_str()); return S_OK; }).Get(), &t);
                            }
                            cdp(L"Runtime.enable", L"{}");
                        }
                        journal(L"[ouverture] %s", g_adresse.c_str());
                        g_vue->Navigate(g_adresse.c_str());
                        g_controleur->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
                        if (g_script_delai >= 0) SetTimer(g_fenetre, 1, (UINT)g_script_delai, nullptr);   // essais : --script=
                        return S_OK; }).Get());
                return S_OK; }).Get());
    if (FAILED(hr)) erreur(L"Le moteur web de Windows (WebView2) est introuvable : il fait partie de Windows 10 et 11 (mises à jour de Windows).", hr);
}

// MODE PILOTE (ESSAIS seulement, 2026-12-06 : parcours des pages de HP1 « à la main ») : --pilote=<fichier texte> ;
// chaque NOUVELLE ligne complète est jouée aussitôt, sans toucher à la vraie souris :
//   clic x y | survol x y | touche <Escape|Enter|…> | image <fichier.bmp> | script <code> | fin
// (x y en pixels CSS de la fenêtre ; gestes envoyés au moteur web par son protocole de mise au point, Input.dispatch*).
// Chaque commande prise est notée « [pilote] n : … » ; « script » note aussi son résultat.
#define WM_PILOTE (WM_APP + 2)
// (g_pilote : déclaré en tête)
static void pilote_demarrer() {
    std::thread([] {
        size_t lu = 0; std::string reste;
        for (;;) {
            Sleep(100); if (g_fenetre && !IsWindow(g_fenetre)) return;
            HANDLE f = CreateFileW(g_pilote.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) continue;
            LARGE_INTEGER sz; GetFileSizeEx(f, &sz);
            if ((size_t)sz.QuadPart > lu) {
                std::string b((size_t)sz.QuadPart - lu, 0); LARGE_INTEGER p; p.QuadPart = (LONGLONG)lu; SetFilePointerEx(f, p, nullptr, FILE_BEGIN);
                DWORD n = 0; ReadFile(f, &b[0], (DWORD)b.size(), &n, nullptr); b.resize(n); lu += n; reste += b;
                size_t k;
                while ((k = reste.find('\n')) != std::string::npos) {
                    std::string ligne = reste.substr(0, k); reste.erase(0, k + 1);
                    while (!ligne.empty() && (ligne.back() == '\r' || ligne.back() == ' ')) ligne.pop_back();
                    if (!ligne.empty()) PostMessageW(g_fenetre, WM_PILOTE, 0, (LPARAM)new std::wstring(large(ligne)));
                }
            }
            CloseHandle(f);
        }
    }).detach();
}
static void cdp(const std::wstring& methode, const std::wstring& json) {
    if (g_vue) g_vue->CallDevToolsProtocolMethod(methode.c_str(), json.c_str(), nullptr);
}
static void capturer(const std::wstring& fichier) {
    RECT r; GetClientRect(g_fenetre, &r); int W = r.right, H = r.bottom;
    HDC e = GetDC(nullptr), m = CreateCompatibleDC(e);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 24;
    void* px; HBITMAP b = CreateDIBSection(e, &bi, DIB_RGB_COLORS, &px, nullptr, 0); HGDIOBJ old = SelectObject(m, b);
    POINT o = { 0, 0 }; ClientToScreen(g_fenetre, &o); BitBlt(m, 0, 0, W, H, e, o.x, o.y, SRCCOPY | CAPTUREBLT); GdiFlush();
    DWORD taille = ((W * 3 + 3) & ~3) * H; BITMAPFILEHEADER fh = {}; fh.bfType = 0x4D42; fh.bfOffBits = sizeof(fh) + sizeof(bi.bmiHeader); fh.bfSize = fh.bfOffBits + taille;
    FILE* f; if (!_wfopen_s(&f, fichier.c_str(), L"wb")) { fwrite(&fh, sizeof(fh), 1, f); fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, f); fwrite(px, taille, 1, f); fclose(f); }
    SelectObject(m, old); DeleteObject(b); DeleteDC(m); ReleaseDC(nullptr, e); journal(L"[pilote] capture %s", fichier.c_str());
}
static void pilote_commande(const std::wstring& c) {
    static int n = 0; n++; journal(L"[pilote] %d : %s", n, c.c_str());
    auto apres = [&](size_t k) { return c.size() > k ? c.substr(k) : std::wstring(); };
    double x = 0, y = 0;
    if (c.rfind(L"clic ", 0) == 0 || c.rfind(L"survol ", 0) == 0) {
        swscanf_s(c.c_str() + c.find(L' '), L"%lf %lf", &x, &y);
        wchar_t j[200];
        swprintf(j, 200, L"{\"type\":\"mouseMoved\",\"x\":%g,\"y\":%g,\"button\":\"none\"}", x, y); cdp(L"Input.dispatchMouseEvent", j);
        if (c[0] == L'c') {
            swprintf(j, 200, L"{\"type\":\"mousePressed\",\"x\":%g,\"y\":%g,\"button\":\"left\",\"buttons\":1,\"clickCount\":1}", x, y); cdp(L"Input.dispatchMouseEvent", j);
            swprintf(j, 200, L"{\"type\":\"mouseReleased\",\"x\":%g,\"y\":%g,\"button\":\"left\",\"buttons\":0,\"clickCount\":1}", x, y); cdp(L"Input.dispatchMouseEvent", j);
        }
    }
    else if (c.rfind(L"touche ", 0) == 0) {
        std::wstring t = apres(7); int vk = t == L"Escape" ? 27 : t == L"Enter" ? 13 : t == L"Backspace" ? 8 : t == L"ArrowLeft" ? 37 : t == L"ArrowUp" ? 38 : t == L"ArrowRight" ? 39 : t == L"ArrowDown" ? 40 : 0;
        for (const wchar_t* type : { L"rawKeyDown", L"keyUp" }) {
            std::wstring j = L"{\"type\":\"" + std::wstring(type) + L"\",\"key\":\"" + t + L"\",\"code\":\"" + t + L"\",\"windowsVirtualKeyCode\":" + std::to_wstring(vk) + L"}";
            cdp(L"Input.dispatchKeyEvent", j);
        }
    }
    else if (c.rfind(L"texte ", 0) == 0) {                 // texte tapé (sans guillemets ni barres obliques)
        cdp(L"Input.insertText", L"{\"text\":\"" + apres(6) + L"\"}");
    }
    else if (c.rfind(L"image ", 0) == 0) capturer(apres(6));
    else if (c.rfind(L"script ", 0) == 0 && g_vue) {
        std::wstring code = apres(7);
        g_vue->ExecuteScript(code.c_str(), Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [code](HRESULT, LPCWSTR r) -> HRESULT { journal(L"[pilote] résultat %s = %s", code.substr(0, 120).c_str(), r ? r : L"?"); return S_OK; }).Get());
    }
    else if (c == L"fin") PostMessageW(g_fenetre, WM_CLOSE, 0, 0);
    else journal(L"[pilote] commande inconnue : %s", c.c_str());
}

static LRESULT CALLBACK procedure(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == pont::g_msg_reponse) { pont::rendre((pont::Attente*)l); return 0; }   // réponse du moteur (pont)
    switch (m) {
    case WM_PILOTE: { std::wstring* c = (std::wstring*)l; pilote_commande(*c); delete c; return 0; }
    case WM_SIZE: appliquer_bornes(); return 0;
    case WM_ERASEBKGND: if (!IsRectEmpty(&g_zone_pages) && !g_plein) return 1; break;   // les bandes sont peintes par le fil des bords
    case WM_SETFOCUS: case WM_ACTIVATE:
        if (g_controleur && (m == WM_SETFOCUS || LOWORD(w) != WA_INACTIVE)) g_controleur->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        break;
    case WM_TIMER:
        if (w == 1) { KillTimer(h, 1); if (g_vue) { journal(L"[script] %s", g_script.c_str()); g_vue->ExecuteScript(g_script.c_str(), nullptr); } }
        return 0;
    case WM_VIDEO_EVENEMENT: {
        std::wstring* e = (std::wstring*)l;
        if (g_vue) g_vue->PostWebMessageAsString((L"video " + *e).c_str());
        journal(L"[vidéo] %s", e->c_str()); delete e; return 0; }
    case WM_CLOSE: if (g_video_processus) TerminateProcess(g_video_processus, 0);
        if (g_controleur) { g_controleur->Close(); g_controleur = nullptr; g_vue = nullptr; } DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int n = 0; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
    for (int i = 1; i < n; i++) {
        std::wstring x = a[i];
        if (x.rfind(L"--donnees=", 0) == 0) g_donnees = x.substr(10);
        else if (x.rfind(L"--titre=", 0) == 0) g_titre = x.substr(8);
        else if (x.rfind(L"--video=", 0) == 0) g_video = x.substr(8);
        else if (x.rfind(L"--vlc=", 0) == 0) g_vlc = x.substr(6);
        else if (x.rfind(L"--iso=", 0) == 0) g_iso = x.substr(6);
        else if (x.rfind(L"--correctifs=", 0) == 0) g_correctifs = x.substr(13);
        else if (x.rfind(L"--langue=", 0) == 0) g_langue = x.substr(9);
        else if (x.rfind(L"--script=", 0) == 0) { size_t v = x.find(L',', 9); if (v != std::wstring::npos) { g_script_delai = _wtoi(x.substr(9, v - 9).c_str()); g_script = x.substr(v + 1); } }
        else if (x.rfind(L"--pilote=", 0) == 0) g_pilote = x.substr(9);
        else if (x.rfind(L"--tube=", 0) == 0) pont::g_tube = L"\\\\.\\pipe\\" + x.substr(7);
        else if (x.rfind(L"--", 0) != 0) g_adresse = x;
    }
    LocalFree(a);
    if (!pont::g_tube.empty()) {                     // carte des dossiers du moteur (fichiers servis directement)
        std::string rep;
        if (pont::echanger("GET /api/moteur/carte HTTP/1.0\r\nHost: hpec.interface\r\n\r\n", rep))
            pont::lire_carte(rep.substr(rep.find("\r\n\r\n") == std::string::npos ? 0 : rep.find("\r\n\r\n") + 4));
    }
    if (g_adresse.empty() || !locale(g_adresse.c_str()) || g_donnees.empty()) {
        MessageBoxW(nullptr, L"Usage : lecteur_web.exe <adresse http://127.0.0.1:…> --donnees=<dossier> [--titre=…]", L"Lecteur web", MB_ICONERROR);
        return 2;
    }
    CreateDirectoryW(g_donnees.c_str(), nullptr);
    g_journal = _wfsopen((g_donnees + L"\\lecteur_web.log").c_str(), L"w, ccs=UTF-8", _SH_DENYNO);   // lisible pendant la partie
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW c = { sizeof(c) }; c.lpfnWndProc = procedure; c.hInstance = inst; c.lpszClassName = L"HPEC_LecteurWeb";
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassExW(&c);
    // plein écran : l'écran PRINCIPAL (le launcher y a mis l'écran choisi au parchemin)
    MONITORINFO mi = { sizeof(mi) }; GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi);
    RECT e = mi.rcMonitor;
    g_fenetre = CreateWindowExW(0, c.lpszClassName, g_titre.c_str(), WS_POPUP | WS_VISIBLE,
                                e.left, e.top, e.right - e.left, e.bottom - e.top, nullptr, nullptr, inst, nullptr);
    journal(L"[fenêtre] %ldx%ld en (%ld, %ld)", e.right - e.left, e.bottom - e.top, e.left, e.top);
    WNDCLASSEXW cz = { sizeof(cz) }; cz.lpfnWndProc = procedure_zone; cz.hInstance = inst; cz.lpszClassName = L"HPEC_ZoneVideo";
    cz.hCursor = LoadCursorW(nullptr, IDC_ARROW); cz.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassExW(&cz);
    g_zone = CreateWindowExW(0, cz.lpszClassName, L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 1, 1, g_fenetre, nullptr, inst, nullptr);
    SetForegroundWindow(g_fenetre);
    if (!g_pilote.empty()) { journal(L"[pilote] commandes lues dans %s ; échelle %.3f", g_pilote.c_str(), GetDpiForWindow(g_fenetre) / 96.0); pilote_demarrer(); }
    creer_vue();
    bords_demarrer();
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0)) { TranslateMessage(&m); DispatchMessageW(&m); }
    CoUninitialize();
    if (g_journal) fclose(g_journal);
    return 0;
}
