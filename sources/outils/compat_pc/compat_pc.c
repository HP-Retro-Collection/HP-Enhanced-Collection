/* compat_pc.c — COMPATIBILITÉ des vieux jeux PC (outil maison, 2026-11-26) : DLL 32 bits injectée par lanceur_pc.exe.
   Recettes et preuves : launcher\recettes_pc\. Rôles : redirection HKLM→HKCU (HPEC_REG_REDIRIGE), lecteur de CD virtuel
   (HPEC_CD_LETTRE / HPEC_CD_NOM / HPEC_CD_RACINE), journal de diagnostic optionnel (HPEC_JOURNAL).
   Historique : née comme trace de diagnostic (trace_registre.c) — DLL 32 bits injectée dans un vieux jeu PC par lanceur_trace.c,
   qui détourne (table d'import du programme principal) les appels au registre et les consigne dans trace_registre.log,
   SANS rien modifier (chaque appel est transmis tel quel à Windows). Sert à savoir ce qu'un jeu attend de son installateur.
   Construction : cl /LD /O2 trace_registre.c advapi32.lib user32.lib (environnement x86). */
#include <windows.h>
#include <stdio.h>
#include <tlhelp32.h>

static FILE *g_log;
static void appliquer_tout(void);
static void ecrire(const char *fmt, ...) {
    va_list a; va_start(a, fmt);
    if (g_log) { vfprintf(g_log, fmt, a); fputc('\n', g_log); fflush(g_log); }
    va_end(a);
}
static const char *racine(HKEY h) {
    static char t[32];
    if (h == HKEY_LOCAL_MACHINE) return "HKLM"; if (h == HKEY_CURRENT_USER) return "HKCU";
    if (h == HKEY_CLASSES_ROOT) return "HKCR"; if (h == HKEY_USERS) return "HKU";
    sprintf(t, "%p", (void *)h); return t;
}

static LONG (WINAPI *v_RegOpenKeyExA)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
static LONG (WINAPI *v_RegCreateKeyExA)(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, const LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD);
static LONG (WINAPI *v_RegQueryValueExA)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
static LONG (WINAPI *v_RegOpenKeyA)(HKEY, LPCSTR, PHKEY);
static LONG (WINAPI *v_RegCreateKeyA)(HKEY, LPCSTR, PHKEY);
static LONG (WINAPI *v_RegSetValueExA)(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD);

/* REDIRECTION (compatibilité) : la variable HPEC_REG_REDIRIGE = préfixe de clé (ex. « Software\LEGO Media ») ; toute
   ouverture/création SOUS HKLM avec ce préfixe est faite sous HKCU (le jeu écrivait dans HKLM, interdit sans droits
   d'administrateur). Rien n'est écrit dans HKLM. */
static char g_prefixe[260];
static HKEY rediriger(HKEY h, LPCSTR s) {
    if (h == HKEY_LOCAL_MACHINE && g_prefixe[0] && s && !_strnicmp(s, g_prefixe, strlen(g_prefixe))) { ecrire("  (redirigé HKLM → HKCU)"); return HKEY_CURRENT_USER; }
    return h;
}
static LONG WINAPI d_RegOpenKeyExA(HKEY h, LPCSTR s, DWORD o, REGSAM m, PHKEY r) {
    h = rediriger(h, s); LONG e = v_RegOpenKeyExA(h, s, o, m, r); ecrire("RegOpenKeyExA(%s, \"%s\", accès=0x%lx) = %ld → %p", racine(h), s ? s : "", (unsigned long)m, e, e ? 0 : (void *)*r); return e; }
static LONG WINAPI d_RegCreateKeyExA(HKEY h, LPCSTR s, DWORD z, LPSTR c, DWORD o, REGSAM m, const LPSECURITY_ATTRIBUTES a, PHKEY r, LPDWORD d) {
    h = rediriger(h, s); LONG e = v_RegCreateKeyExA(h, s, z, c, o, m, a, r, d); ecrire("RegCreateKeyExA(%s, \"%s\", accès=0x%lx) = %ld → %p", racine(h), s ? s : "", (unsigned long)m, e, e ? 0 : (void *)*r); return e; }
static LONG WINAPI d_RegQueryValueExA(HKEY h, LPCSTR n, LPDWORD z, LPDWORD t, LPBYTE b, LPDWORD l) {
    LONG e = v_RegQueryValueExA(h, n, z, t, b, l);
    ecrire("RegQueryValueExA(%s, \"%s\") = %ld%s%s", racine(h), n ? n : "", e, (!e && b && t && *t == REG_SZ) ? " = " : "", (!e && b && t && *t == REG_SZ) ? (char *)b : ""); return e; }
static LONG WINAPI d_RegOpenKeyA(HKEY h, LPCSTR s, PHKEY r) {
    h = rediriger(h, s); LONG e = v_RegOpenKeyA(h, s, r); ecrire("RegOpenKeyA(%s, \"%s\") = %ld → %p", racine(h), s ? s : "", e, e ? 0 : (void *)*r); return e; }
static LONG WINAPI d_RegCreateKeyA(HKEY h, LPCSTR s, PHKEY r) {
    h = rediriger(h, s); LONG e = v_RegCreateKeyA(h, s, r); ecrire("RegCreateKeyA(%s, \"%s\") = %ld → %p", racine(h), s ? s : "", e, e ? 0 : (void *)*r); return e; }
static LONG WINAPI d_RegSetValueExA(HKEY h, LPCSTR n, DWORD z, DWORD t, const BYTE *b, DWORD l) {
    LONG e = v_RegSetValueExA(h, n, z, t, b, l); ecrire("RegSetValueExA(%s, \"%s\", type %lu) = %ld", racine(h), n ? n : "", (unsigned long)t, e); return e; }

static HRESULT (WINAPI *v_CoCreateInstance)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
static HANDLE (WINAPI *v_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
/* DIAGNOSTIC DirectSound (2026-11-26, HP7.1 muet) : quand le jeu crée « DirectSound 8.0 Object », on journalise ses
   appels Initialize / SetCooperativeLevel / CreateSoundBuffer (options du tampon, format, résultat) par la table des
   méthodes de l'objet. Seulement avec un journal (HPEC_JOURNAL) : ne change rien au comportement. */
typedef struct { DWORD dwSize, dwFlags, dwBufferBytes, dwReserved; WAVEFORMATEX *lpwfxFormat; GUID guid3D; } DESC_TAMPON;
static HRESULT (WINAPI *v_ds_creer)(void *, DESC_TAMPON *, void **, void *);
static HRESULT (WINAPI *v_ds_coop)(void *, HWND, DWORD);
static HRESULT (WINAPI *v_ds_init)(void *, const GUID *);
/* tampons secondaires : Play, SetVolume, et l'AMPLITUDE des données écrites (Unlock) — le jeu remplit-il du son ? */
static HRESULT (WINAPI *v_tb_play)(void *, DWORD, DWORD, DWORD);
static HRESULT (WINAPI *v_tb_volume)(void *, LONG);
static HRESULT (WINAPI *v_tb_unlock)(void *, void *, DWORD, void *, DWORD);
static LONG g_unlocks;
static HRESULT WINAPI d_tb_play(void *t, DWORD a, DWORD b, DWORD f) { HRESULT h = v_tb_play(t, a, b, f); ecrire("Tampon.Play(options=0x%lX) = 0x%08lX", f, (unsigned long)h); return h; }
static HRESULT WINAPI d_tb_volume(void *t, LONG v) { HRESULT h = v_tb_volume(t, v); ecrire("Tampon.SetVolume(%ld) = 0x%08lX", v, (unsigned long)h); return h; }
static HRESULT WINAPI d_tb_unlock(void *t, void *p1, DWORD n1, void *p2, DWORD n2) {
    LONG k = InterlockedIncrement(&g_unlocks);
    if (k <= 5 || k % 500 == 0) {
        int crete = 0; short *s = (short *)p1;
        for (DWORD i = 0; p1 && i < n1 / 2; i++) { int a = s[i] < 0 ? -s[i] : s[i]; if (a > crete) crete = a; }
        ecrire("Tampon.Unlock n°%ld : %lu octets, crête %d / 32767", k, n1 + n2, crete);
    }
    return v_tb_unlock(t, p1, n1, p2, n2);
}
static void poser(void **table, int i, void *nouveau, void **ancien);
/* RÉSOLUTION DU PARCHEMIN pour les jeux qui retiennent un NUMÉRO dans la liste des modes Direct3D 9 (HP7.1 :
   config.txt « resolutionidx », 2026-11-26) : HPEC_D3D_MODE=LxH → la liste des modes rapportée au jeu ne contient que
   les modes réels de l'écran à cette taille (toutes fréquences) ; le numéro 0 désigne donc toujours la résolution
   choisie, jusqu'à la native de n'importe quel écran. Taille absente de l'écran : liste d'origine. */
typedef struct { UINT l, h, freq; DWORD format; } MODE9;
static UINT g_mode_l, g_mode_h;
/* HPEC_D3D_FREQ : fréquence choisie au parchemin. HP6 (mesuré 2026-11-27) prend la fréquence du PREMIER mode de sa taille
   dans la liste de l'adaptateur et en tire son intervalle d'image (2 balayages) ; sur une TV, ce premier mode est à 23 Hz →
   intervalle plus long que son pas de logique → sa vérification interne s'arrête (int3, hp6.exe+0x1e0ef6). Avec
   HPEC_D3D_MODE, la liste ne montre que la taille ET la fréquence choisies ; sans, CreateDevice reçoit la fréquence. */
static UINT g_freq;
static int g_etirer;
static UINT (WINAPI *v_d3_nb)(void *, UINT, DWORD);
static HRESULT (WINAPI *v_d3_mode)(void *, UINT, DWORD, UINT, MODE9 *);
static HRESULT (WINAPI *v_d3_creer)(void *, UINT, DWORD, HWND, DWORD, DWORD *, void **);
static void *(WINAPI *v_Direct3DCreate9)(UINT);
static int mode_reel(void *d3, UINT a, DWORD f, UINT voulu, MODE9 *m) {      /* voulu-ième mode réel à la bonne taille */
    UINT n = v_d3_nb(d3, a, f), k = 0;
    for (UINT i = 0; i < n; i++) { MODE9 x; if (FAILED(v_d3_mode(d3, a, f, i, &x))) continue;
        if (x.l == g_mode_l && x.h == g_mode_h && (!g_freq || x.freq == g_freq)) { if (k == voulu) { if (m) *m = x; return 1; } k++; } }
    return 0;
}
/* avec HPEC_ETIRER, le jeu n'occupe plus le mode de l'écran (fenêtre étirée) : la taille choisie au parchemin peut
   ne pas être un mode de l'écran (HP4 en 2880×2160, son 4:3 à la hauteur d'une TV 4K) → on la lui montre quand même,
   dans le format 32 bits (22, X8R8G8B8) que le jeu demande */
static int mode_invente(DWORD f) { return g_etirer && g_mode_l && f == 22; }
static UINT WINAPI d_d3_nb(void *d3, UINT a, DWORD f) {
    UINT n = v_d3_nb(d3, a, f), k = 0;
    while (mode_reel(d3, a, f, k, NULL)) k++;
    if (!k && mode_invente(f)) k = 1;
    ecrire("Direct3D9.GetAdapterModeCount(format %lu) = %u modes, %u à %ux%u", f, n, k, g_mode_l, g_mode_h);
    return k ? k : n;
}
static HRESULT WINAPI d_d3_mode(void *d3, UINT a, DWORD f, UINT i, MODE9 *m) {
    if (mode_reel(d3, a, f, 0, NULL)) return mode_reel(d3, a, f, i, m) ? 0 : 0x8876086C;   /* D3DERR_INVALIDCALL */
    if (mode_invente(f)) {
        if (i || !m) return 0x8876086C;
        m->l = g_mode_l; m->h = g_mode_h; m->freq = g_freq ? g_freq : 60; m->format = f; return 0;
    }
    return v_d3_mode(d3, a, f, i, m);
}
/* HPEC_ETIRER (jeux 4:3, HPEC 2026-11-27 : « mettre en 16:9 ») : le plein écran EXCLUSIF demandé par le jeu devient
   une fenêtre sans bord qui couvre tout l'écran, l'image du jeu gardant SA taille (2560×1920…) ; Direct3D 9 l'étire
   lui-même à la taille de la fenêtre au Present → 16:9 plein écran, sans changement de mode ni réglage du pilote.
   (Mesuré sur la TV : pendant un plein écran exclusif, Windows refuse tout changement de mise à l'échelle.) */
static HRESULT (WINAPI *v_d3d_reset)(void *, DWORD *);
static void etirer_fenetre(HWND w) {
    MONITORINFO mi = { sizeof mi };
    if (!w || !GetMonitorInfoA(MonitorFromWindow(w, MONITOR_DEFAULTTOPRIMARY), &mi)) return;
    SetWindowLongA(w, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowLongA(w, GWL_EXSTYLE, GetWindowLongA(w, GWL_EXSTYLE) & ~(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE | WS_EX_DLGMODALFRAME));
    SetWindowPos(w, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    ecrire("étirement : fenêtre %ldx%ld sur l'écran", mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top);
}
static int etirer_params(DWORD *pp, HWND f) {     /* plein écran exclusif → fenêtré étiré ; 1 si changé */
    if (!g_etirer || !pp || pp[8]) return 0;
    pp[8] = 1; pp[12] = 0;                          /* fenêtré ; la fréquence doit être 0 en fenêtré */
    etirer_fenetre(pp[7] ? (HWND)(ULONG_PTR)pp[7] : f);
    return 1;
}
static HRESULT WINAPI d_d3d_reset(void *dev, DWORD *pp) {
    etirer_params(pp, NULL);
    HRESULT h = v_d3d_reset(dev, pp);
    if (pp) ecrire("Direct3DDevice9.Reset(%lux%lu, fenêtré=%lu) = 0x%08lX", pp[0], pp[1], pp[8], (unsigned long)h);
    return h;
}
static HRESULT WINAPI d_d3_creer(void *d3, UINT a, DWORD t, HWND f, DWORD c, DWORD *pp, void **dev) {
    etirer_params(pp, f);
    /* plein écran à « 0 Hz » = la fréquence par défaut du pilote, qui sur une TV peut être 23/24 Hz : on donne celle du
       parchemin si l'adaptateur offre ce mode à cette fréquence (sinon rien ne change). AUSSI quand le jeu demande une
       AUTRE fréquence (marathon 4K, 2026-12-07 : LEGO 5-7 prend celle du premier mode de sa taille, 29,97 Hz sur la TV) */
    if (g_freq && pp && !pp[8] && pp[12] != g_freq) {
        if (pp[12]) ecrire("Direct3D9.CreateDevice : le jeu demande %lu Hz, le parchemin %u Hz", pp[12], g_freq);
        UINT n = v_d3_nb(d3, a, 22 /* D3DFMT_X8R8G8B8 */);
        for (UINT i = 0; i < n; i++) { MODE9 x;
            if (SUCCEEDED(v_d3_mode(d3, a, 22, i, &x)) && x.l == pp[0] && x.h == pp[1] && x.freq == g_freq) { pp[12] = g_freq; break; } }
    }
    HRESULT h = v_d3_creer(d3, a, t, f, c, pp, dev);
    if (g_etirer && SUCCEEDED(h) && dev && *dev) { void **tv = *(void ***)*dev;
        if (tv[16] != (void *)d_d3d_reset) poser(tv, 16, d_d3d_reset, (void **)&v_d3d_reset); }
    if (pp) ecrire("Direct3D9.CreateDevice(%lux%lu, fenêtré=%lu, %lu Hz) = 0x%08lX", pp[0], pp[1], pp[8], pp[12], (unsigned long)h);
    return h;
}
static void *WINAPI d_Direct3DCreate9(UINT v) {
    void *d3 = v_Direct3DCreate9(v);
    if (d3) { void **t = *(void ***)d3;
        if (g_mode_l) { poser(t, 6, d_d3_nb, (void **)&v_d3_nb); poser(t, 7, d_d3_mode, (void **)&v_d3_mode); }
        else { v_d3_nb = (UINT (WINAPI *)(void *, UINT, DWORD))t[6]; v_d3_mode = (HRESULT (WINAPI *)(void *, UINT, DWORD, UINT, MODE9 *))t[7]; }
        if (g_log || g_freq || g_etirer) poser(t, 16, d_d3_creer, (void **)&v_d3_creer); }
    return d3;
}
/* ---- Direct3D 8 (marathon 4K, 2026-12-07 : la Coupe du Monde de Quidditch passait en 1920×1080 à 29,97 Hz sur la TV,
   fréquence « par défaut » du pilote) : même règle que Direct3D 9 — en plein écran, la fréquence du parchemin
   (HPEC_D3D_FREQ) si l'adaptateur offre ce mode à cette fréquence. D3DPRESENT_PARAMETERS de Direct3D 8 : largeur 0,
   hauteur 1, fenêtré 7, fréquence 11 ; IDirect3D8 : GetAdapterModeCount 6, EnumAdapterModes 7, CreateDevice 15 ;
   IDirect3DDevice8 : Reset 14. ---- */
typedef struct { UINT l, h, freq; DWORD format; } MODE8;
static UINT (WINAPI *v_d38_nb)(void *, UINT);
static HRESULT (WINAPI *v_d38_mode)(void *, UINT, UINT, MODE8 *);
static HRESULT (WINAPI *v_d38_creer)(void *, UINT, DWORD, HWND, DWORD, DWORD *, void **);
static HRESULT (WINAPI *v_d38_reset)(void *, DWORD *);
static void *(WINAPI *v_Direct3DCreate8)(UINT);
static void *g_d38;
static void freq8(void *d3, UINT a, DWORD *pp) {
    if (!g_freq || !pp || pp[7] || pp[11] == g_freq || !d3) return;
    UINT n = v_d38_nb(d3, a);
    for (UINT i = 0; i < n; i++) { MODE8 x;
        if (SUCCEEDED(v_d38_mode(d3, a, i, &x)) && x.l == pp[0] && x.h == pp[1] && x.freq == g_freq) {
            ecrire("Direct3D8 : %lux%lu, le jeu demande %lu Hz, le parchemin %u Hz", pp[0], pp[1], pp[11], g_freq);
            pp[11] = g_freq; return; } }
}
static HRESULT WINAPI d_d38_reset(void *dev, DWORD *pp) {
    freq8(g_d38, 0, pp);
    HRESULT h = v_d38_reset(dev, pp);
    if (pp) ecrire("Direct3DDevice8.Reset(%lux%lu, fenêtré=%lu, %lu Hz) = 0x%08lX", pp[0], pp[1], pp[7], pp[11], (unsigned long)h);
    return h;
}
static HRESULT WINAPI d_d38_creer(void *d3, UINT a, DWORD t, HWND f, DWORD c, DWORD *pp, void **dev) {
    g_d38 = d3; freq8(d3, a, pp);
    HRESULT h = v_d38_creer(d3, a, t, f, c, pp, dev);
    if (SUCCEEDED(h) && dev && *dev) { void **tv = *(void ***)*dev;
        if (tv[14] != (void *)d_d38_reset) poser(tv, 14, d_d38_reset, (void **)&v_d38_reset); }
    if (pp) ecrire("Direct3D8.CreateDevice(%lux%lu, fenêtré=%lu, %lu Hz) = 0x%08lX", pp[0], pp[1], pp[7], pp[11], (unsigned long)h);
    return h;
}
static void *WINAPI d_Direct3DCreate8(UINT v) {
    void *d3 = v_Direct3DCreate8(v);
    if (d3) { void **t = *(void ***)d3;
        v_d38_nb = (UINT (WINAPI *)(void *, UINT))t[6]; v_d38_mode = (HRESULT (WINAPI *)(void *, UINT, UINT, MODE8 *))t[7];
        if (t[15] != (void *)d_d38_creer) poser(t, 15, d_d38_creer, (void **)&v_d38_creer); }
    return d3;
}
/* ---- DirectDraw 7 / Direct3D 7 (journal seulement, HPEC_JOURNAL) : mode d'affichage, surfaces, périphérique 3D ---- */
static HRESULT (WINAPI *v_dd7_qi)(void *, const GUID *, void **);
static HRESULT (WINAPI *v_dd7_surface)(void *, DWORD *, void **, void *);
static HRESULT (WINAPI *v_dd7_mode)(void *, DWORD, DWORD, DWORD, DWORD, DWORD);
static HRESULT (WINAPI *v_d3d7_creer)(void *, const GUID *, void *, void **);
static HRESULT (WINAPI *v_DirectDrawCreateEx)(GUID *, void **, const GUID *, void *);
static HRESULT WINAPI d_dd7_mode(void *dd, DWORD l, DWORD h, DWORD bpp, DWORD f, DWORD o) {
    HRESULT r;
    if (g_freq && f != g_freq) {            /* fréquence du parchemin (aussi à la place d'une autre demandée) ; refusée → celle du jeu */
        r = v_dd7_mode(dd, l, h, bpp, g_freq, o);
        ecrire("DirectDraw7.SetDisplayMode(%lux%lu, %lu bits, %u Hz du parchemin) = 0x%08lX", l, h, bpp, g_freq, (unsigned long)r);
        if (SUCCEEDED(r)) return r;
    }
    r = v_dd7_mode(dd, l, h, bpp, f, o);
    ecrire("DirectDraw7.SetDisplayMode(%lux%lu, %lu bits, %lu Hz, options 0x%lX) = 0x%08lX", l, h, bpp, f, o, (unsigned long)r); return r;
}
static HRESULT WINAPI d_dd7_surface(void *dd, DWORD *d, void **s, void *u) {
    HRESULT r = v_dd7_surface(dd, d, s, u);
    if (d) ecrire("DirectDraw7.CreateSurface(drapeaux 0x%lX, %lux%lu, arrière %lu, caps 0x%08lX) = 0x%08lX", d[1], d[3], d[2], d[5], d[26], (unsigned long)r);
    return r;
}
static HRESULT WINAPI d_d3d7_creer(void *d3, const GUID *g, void *s, void **dev) {
    HRESULT r = v_d3d7_creer(d3, g, s, dev);
    ecrire("Direct3D7.CreateDevice({%08lX-…}) = 0x%08lX", g ? g->Data1 : 0, (unsigned long)r); return r;
}
static HRESULT WINAPI d_dd7_qi(void *dd, const GUID *g, void **o) {
    HRESULT r = v_dd7_qi(dd, g, o);
    if (SUCCEEDED(r) && g && o && *o && g->Data1 == 0xf5049e77) {           /* IID_IDirect3D7 */
        void **t = *(void ***)*o; if (t[4] != (void *)d_d3d7_creer) poser(t, 4, d_d3d7_creer, (void **)&v_d3d7_creer); }
    return r;
}
static HRESULT WINAPI d_DirectDrawCreateEx(GUID *g, void **dd, const GUID *iid, void *u) {
    HRESULT r = v_DirectDrawCreateEx(g, dd, iid, u);
    ecrire("DirectDrawCreateEx(pilote %s) = 0x%08lX", g ? "choisi" : "principal", (unsigned long)r);
    if (SUCCEEDED(r) && dd && *dd) { void **t = *(void ***)*dd;
        if (t[0] != (void *)d_dd7_qi) { poser(t, 0, d_dd7_qi, (void **)&v_dd7_qi); poser(t, 6, d_dd7_surface, (void **)&v_dd7_surface);
                                        poser(t, 21, d_dd7_mode, (void **)&v_dd7_mode); } }
    return r;
}
static HRESULT WINAPI d_ds_creer(void *ds, DESC_TAMPON *d, void **b, void *u) {
    HRESULT h = v_ds_creer(ds, d, b, u);
    if (SUCCEEDED(h) && b && *b && d && !(d->dwFlags & 1)) {                   /* secondaire (pas DSBCAPS_PRIMARYBUFFER) */
        void **tb = *(void ***)*b;
        poser(tb, 12, d_tb_play, (void **)&v_tb_play); poser(tb, 15, d_tb_volume, (void **)&v_tb_volume); poser(tb, 19, d_tb_unlock, (void **)&v_tb_unlock);
    }
    WAVEFORMATEX *w = d ? d->lpwfxFormat : NULL;
    ecrire("DirectSound.CreateSoundBuffer(options=0x%08lX, octets=%lu, format=%u, %u canaux, %lu Hz, %u bits, masque=0x%08lX) = 0x%08lX",
           d ? d->dwFlags : 0, d ? d->dwBufferBytes : 0, w ? w->wFormatTag : 0, w ? w->nChannels : 0, w ? w->nSamplesPerSec : 0,
           w ? w->wBitsPerSample : 0, (w && w->wFormatTag == 0xFFFE && w->cbSize >= 22) ? *(DWORD *)((BYTE *)w + 20) : 0, (unsigned long)h);
    return h;
}
static HRESULT WINAPI d_ds_coop(void *ds, HWND f, DWORD n) { HRESULT h = v_ds_coop(ds, f, n); ecrire("DirectSound.SetCooperativeLevel(%lu) = 0x%08lX", n, (unsigned long)h); return h; }
static HRESULT WINAPI d_ds_init(void *ds, const GUID *g) { HRESULT h = v_ds_init(ds, g); ecrire("DirectSound.Initialize = 0x%08lX", (unsigned long)h); return h; }
/* HPEC_DS_STEREO=1 (recette) : la configuration d'enceintes rapportée au jeu est « stéréo » (DSSPEAKER_STEREO = 4) —
   Wwise de HP7.1 crée sinon des tampons 5.1 sur une sortie stéréo et le jeu est muet (mesuré le 2026-11-26) */
static HRESULT (WINAPI *v_ds_enceintes)(void *, DWORD *);
static int g_ds_stereo;
static HRESULT WINAPI d_ds_enceintes(void *ds, DWORD *c) {
    HRESULT h = v_ds_enceintes(ds, c);
    ecrire("DirectSound.GetSpeakerConfig = 0x%08lX (config 0x%08lX)%s", (unsigned long)h, c ? *c : 0, g_ds_stereo ? " → stéréo" : "");
    if (g_ds_stereo && SUCCEEDED(h) && c) *c = 4;
    return h;
}
static void poser(void **table, int i, void *nouveau, void **ancien) {
    DWORD p; if (table[i] == nouveau) return;
    VirtualProtect(&table[i], sizeof(void *), PAGE_EXECUTE_READWRITE, &p); *ancien = table[i]; table[i] = nouveau; VirtualProtect(&table[i], sizeof(void *), p, &p);
}
static void suivre_ds(void *objet) {           /* IDirectSound(8) obtenu par COM ou par DirectSoundCreate(8) */
    char v[8] = ""; GetEnvironmentVariableA("HPEC_DS_STEREO", v, sizeof v); g_ds_stereo = v[0] == '1';
    void **table = *(void ***)objet;
    if (g_ds_stereo) poser(table, 8, d_ds_enceintes, (void **)&v_ds_enceintes);
    if (g_log) { poser(table, 3, d_ds_creer, (void **)&v_ds_creer); poser(table, 6, d_ds_coop, (void **)&v_ds_coop); poser(table, 10, d_ds_init, (void **)&v_ds_init);
                 if (!g_ds_stereo) poser(table, 8, d_ds_enceintes, (void **)&v_ds_enceintes); }
}
/* DSOUND.dll importé PAR ORDINAL (HP6 : DirectSoundCreate = 1, DirectSoundCreate8 = 11) */
static HRESULT (WINAPI *v_DirectSoundCreate)(LPCGUID, void **, LPUNKNOWN);
static HRESULT (WINAPI *v_DirectSoundCreate8)(LPCGUID, void **, LPUNKNOWN);
static HRESULT WINAPI d_DirectSoundCreate(LPCGUID g, void **o, LPUNKNOWN u) {
    HRESULT h = v_DirectSoundCreate(g, o, u); if (SUCCEEDED(h) && o && *o) suivre_ds(*o); ecrire("DirectSoundCreate = 0x%08lX", (unsigned long)h); return h; }
static HRESULT WINAPI d_DirectSoundCreate8(LPCGUID g, void **o, LPUNKNOWN u) {
    HRESULT h = v_DirectSoundCreate8(g, o, u); if (SUCCEEDED(h) && o && *o) suivre_ds(*o); ecrire("DirectSoundCreate8 = 0x%08lX", (unsigned long)h); return h; }
/* ---- FENÊTRE VIDÉO DIRECTSHOW (2026-12-07, LEGO Creator CdS : film d'intro dans une fenêtre 640×480 au lieu du plein
   écran) : appels du jeu à IVideoWindow (graphe CLSID_FilterGraph) relevés au journal (HPEC_JOURNAL) ; premier plan donné
   avant le plein écran (d_vw_plein) ---- */
static HRESULT (WINAPI *v_graphe_qi)(void *, REFIID, void **);
static HRESULT (WINAPI *v_vw_plein)(void *, long);
static HRESULT (WINAPI *v_vw_proprio)(void *, LONG_PTR);
static HRESULT (WINAPI *v_vw_position)(void *, long, long, long, long);
static HRESULT (WINAPI *v_vw_style)(void *, long);
static HRESULT (WINAPI *v_vw_visible)(void *, long);
/* PLEIN ÉCRAN VIDÉO : PREMIER PLAN DONNÉ AU BON MOMENT (2026-12-07, LEGO Creator CdS ; HPEC : « il faut lui donner
   explicitement le premier plan […] la musique du launcher est sensible au premier plan »). MESURÉ (journal) : le jeu
   place la vidéo dans sa fenêtre de 640×480 (put_Owner, SetWindowPosition) puis demande put_FullScreenMode(OATRUE),
   qui réussit ; mais le plein écran de DirectShow ne tient que si la fenêtre du jeu est ACTIVE. Le suivi du launcher
   (installer_pc._suivre_groupe, toutes les 0,5 s) donnait le premier plan APRÈS cette demande : vidéo retombée en
   fenêtre. → juste avant de transmettre la demande, la fenêtre de plus haut niveau qui porte la vidéo prend le premier
   plan (entrées attachées au fil qui l'a, comme le launcher) ; le launcher perd la main (sa musique s'arrête) et le
   vrai plein écran de DirectShow tient. */
static HRESULT WINAPI d_vw_plein(void *v, long m) {
    HRESULT (WINAPI *proprio)(void *, LONG_PTR *) = (HRESULT (WINAPI *)(void *, LONG_PTR *))(*(void ***)v)[30];
    LONG_PTR w = 0;
    if (m && SUCCEEDED(proprio(v, &w)) && w && IsWindow((HWND)w)) {
        HWND haut = GetAncestor((HWND)w, GA_ROOT), fg = GetForegroundWindow();
        DWORD pfg = 0, fil_fg = fg ? GetWindowThreadProcessId(fg, &pfg) : 0, moi = GetCurrentThreadId();
        if (haut && pfg != GetCurrentProcessId()) {
            BOOL lie = fil_fg && fil_fg != moi && AttachThreadInput(fil_fg, moi, TRUE);
            BringWindowToTop(haut); SetForegroundWindow(haut); SetFocus(haut);
            if (lie) AttachThreadInput(fil_fg, moi, FALSE);
        }
        fg = GetForegroundWindow(); pfg = 0; if (fg) GetWindowThreadProcessId(fg, &pfg);
        ecrire("IVideoWindow : premier plan %s avant le plein écran", pfg == GetCurrentProcessId() ? "OBTENU" : "REFUSÉ");
    }
    HRESULT h = v_vw_plein(v, m); ecrire("IVideoWindow.put_FullScreenMode(%ld) = 0x%08lX", m, (unsigned long)h); return h; }
static HRESULT WINAPI d_vw_proprio(void *v, LONG_PTR w) { HRESULT h = v_vw_proprio(v, w);
    char c[64] = ""; if (w) GetClassNameA((HWND)w, c, sizeof c); ecrire("IVideoWindow.put_Owner(%p « %s ») = 0x%08lX", (void *)w, c, (unsigned long)h); return h; }
static HRESULT WINAPI d_vw_position(void *v, long x, long y, long l, long ht) { HRESULT h = v_vw_position(v, x, y, l, ht);
    ecrire("IVideoWindow.SetWindowPosition(%ld,%ld %ldx%ld) = 0x%08lX", x, y, l, ht, (unsigned long)h); return h; }
static HRESULT WINAPI d_vw_style(void *v, long st) { HRESULT h = v_vw_style(v, st); ecrire("IVideoWindow.put_WindowStyle(0x%08lX) = 0x%08lX", st, (unsigned long)h); return h; }
static HRESULT WINAPI d_vw_visible(void *v, long b) { HRESULT h = v_vw_visible(v, b);
    ecrire("IVideoWindow.put_Visible(%ld) = 0x%08lX, premier plan = %p", b, (unsigned long)h, (void *)GetForegroundWindow()); return h; }
static HRESULT WINAPI d_graphe_qi(void *g, REFIID i, void **o) {
    HRESULT h = v_graphe_qi(g, i, o);
    static const GUID VW = {0x56A868B4, 0x0AD4, 0x11CE, {0xB0, 0x3A, 0x00, 0x20, 0xAF, 0x0B, 0xA7, 0x70}};
    if (SUCCEEDED(h) && o && *o && IsEqualGUID(i, &VW)) {
        void **t = *(void ***)*o;
        if (t[36] != (void *)d_vw_plein) { poser(t, 36, d_vw_plein, (void **)&v_vw_plein); poser(t, 29, d_vw_proprio, (void **)&v_vw_proprio);
            poser(t, 39, d_vw_position, (void **)&v_vw_position); poser(t, 9, d_vw_style, (void **)&v_vw_style); poser(t, 19, d_vw_visible, (void **)&v_vw_visible); }
        ecrire("FilterGraph.QueryInterface(IVideoWindow) = ok");
    }
    return h;
}
static HRESULT WINAPI d_CoCreateInstance(REFCLSID c, LPUNKNOWN u, DWORD x, REFIID i, LPVOID *o) {
    HRESULT h = v_CoCreateInstance(c, u, x, i, o);
    static const GUID DS8 = {0x3901CC3F, 0x84B5, 0x4FA4, {0xBA, 0x35, 0xAA, 0x81, 0x72, 0xB8, 0xA0, 0x9B}};
    if (SUCCEEDED(h) && o && *o && IsEqualGUID(c, &DS8)) suivre_ds(*o);
    static const GUID GRAPHE = {0xE436EBB3, 0x524F, 0x11CE, {0x9F, 0x53, 0x00, 0x20, 0xAF, 0x0B, 0xA7, 0x70}};
    if (SUCCEEDED(h) && o && *o && IsEqualGUID(c, &GRAPHE)) { void **t = *(void ***)*o;
        if (t[0] != (void *)d_graphe_qi) poser(t, 0, d_graphe_qi, (void **)&v_graphe_qi); }
    ecrire("CoCreateInstance({%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}) = 0x%08lX", c->Data1, c->Data2, c->Data3,
           c->Data4[0], c->Data4[1], c->Data4[2], c->Data4[3], c->Data4[4], c->Data4[5], c->Data4[6], c->Data4[7], (unsigned long)h); return h; }
static const char *cd_chemin(LPCSTR n, char *tampon);
static HANDLE WINAPI d_CreateFileA(LPCSTR n, DWORD a, DWORD p, LPSECURITY_ATTRIBUTES s, DWORD c, DWORD f, HANDLE t) {
    char tc[MAX_PATH * 2]; HANDLE h = v_CreateFileA(cd_chemin(n, tc), a, p, s, c, f, t);
    ecrire("CreateFileA(\"%s\") = %s (%lu)", n ? n : "", h == INVALID_HANDLE_VALUE ? "ÉCHEC" : "ok", h == INVALID_HANDLE_VALUE ? GetLastError() : 0); return h; }

/* LANGUE DU JEU (HP6, 2026-11-26) : le jeu choisit sa langue d'après celle de Windows (GetUserDefaultLangID, mesuré par
   ses imports et ses fichiers fr-fr.str) ; HPEC_LANGID (identifiant décimal, ex. 1036 fr-FR, 2057 en-GB) lui donne celle
   du launcher. */
static LANGID g_langid;
static LANGID (WINAPI *v_GetUserDefaultLangID)(void);
static LANGID (WINAPI *v_GetSystemDefaultLangID)(void);
static LANGID (WINAPI *v_GetUserDefaultUILanguage)(void);
static LANGID WINAPI d_GetUserDefaultLangID(void) { LANGID l = g_langid ? g_langid : v_GetUserDefaultLangID(); ecrire("GetUserDefaultLangID = %u", l); return l; }
static LANGID WINAPI d_GetSystemDefaultLangID(void) { LANGID l = g_langid ? g_langid : v_GetSystemDefaultLangID(); ecrire("GetSystemDefaultLangID = %u", l); return l; }
static LANGID WINAPI d_GetUserDefaultUILanguage(void) { LANGID l = g_langid ? g_langid : v_GetUserDefaultUILanguage(); ecrire("GetUserDefaultUILanguage = %u", l); return l; }

static HRESULT (WINAPI *v_CoGetClassObject)(REFCLSID, DWORD, LPVOID, REFIID, LPVOID *);
static HMODULE (WINAPI *v_LoadLibraryA)(LPCSTR);
static HMODULE (WINAPI *v_LoadLibraryExA)(LPCSTR, HANDLE, DWORD);
static HRESULT WINAPI d_CoGetClassObject(REFCLSID c, DWORD x, LPVOID s, REFIID i, LPVOID *o) {
    HRESULT h = v_CoGetClassObject(c, x, s, i, o); if (h == S_OK) appliquer_tout();   /* le serveur COM vient d'être chargé */
    ecrire("CoGetClassObject({%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}) = 0x%08lX", c->Data1, c->Data2, c->Data3,
           c->Data4[0], c->Data4[1], c->Data4[2], c->Data4[3], c->Data4[4], c->Data4[5], c->Data4[6], c->Data4[7], (unsigned long)h); return h; }
static HMODULE WINAPI d_LoadLibraryA(LPCSTR n) { HMODULE m = v_LoadLibraryA(n); if (m) appliquer_tout(); ecrire("LoadLibraryA(\"%s\") = %s", n ? n : "", m ? "ok" : "ÉCHEC"); return m; }
static HMODULE WINAPI d_LoadLibraryExA(LPCSTR n, HANDLE f, DWORD d) { HMODULE m = v_LoadLibraryExA(n, f, d); if (m) appliquer_tout(); ecrire("LoadLibraryExA(\"%s\") = %s", n ? n : "", m ? "ok" : "ÉCHEC"); return m; }

static HRESULT WINAPI d_DirectDrawCreateEx(GUID *g, void **dd, const GUID *iid, void *u);
/* SAUVEGARDES DES JEUX PC (HPEC, 2026-12-08 : « on redirige les sauvegardes vers les saves de la collection, dans un
   sous-dossier PC à côté de celui des consoles »). MESURÉ (imports des 10 jeux tiers, atelier\imports_dossiers.py) :
   tous demandent leurs dossiers d'utilisateur à Windows par SHGetFolderPathA/W (shell32, ou shfolder pour LEGO Creator
   CdS) ou SHGetSpecialFolderPathA (Quidditch). Variables HPEC_DOCUMENTS / HPEC_APPDATA / HPEC_LOCALAPPDATA (posées par
   installer_pc.lancer) : « Mes documents », « AppData\Roaming » et « AppData\Local » du JEU deviennent ces dossiers
   (Documents\Enhanced Collection Saves\PC\<jeu>\…). Les vrais dossiers de l'utilisateur ne sont ni lus ni modifiés. */
static char g_dossierA[3][MAX_PATH]; static WCHAR g_dossierW[3][MAX_PATH];
static int dossier_redirige(int csidl) {
    switch (csidl & 0xFF) { case 0x05: return 0; case 0x1A: return 1; case 0x1C: return 2; }   /* PERSONAL, APPDATA, LOCAL_APPDATA */
    return -1;
}
static void creer_dossiersW(const WCHAR *p) {               /* comme CSIDL_FLAG_CREATE, pour tout le chemin */
    WCHAR t[MAX_PATH]; lstrcpynW(t, p, MAX_PATH);
    for (WCHAR *c = t + 3; *c; c++) if (*c == L'\\') { *c = 0; CreateDirectoryW(t, NULL); *c = L'\\'; }
    CreateDirectoryW(t, NULL);
}
static HRESULT (WINAPI *v_SHGetFolderPathA)(HWND, int, HANDLE, DWORD, LPSTR);
static HRESULT (WINAPI *v_SHGetFolderPathA_shf)(HWND, int, HANDLE, DWORD, LPSTR);
static HRESULT (WINAPI *v_SHGetFolderPathW)(HWND, int, HANDLE, DWORD, LPWSTR);
static BOOL (WINAPI *v_SHGetSpecialFolderPathA)(HWND, LPSTR, int, BOOL);
static BOOL (WINAPI *v_SHGetSpecialFolderPathW)(HWND, LPWSTR, int, BOOL);
static int dossierA(int csidl, LPSTR p) {
    int k = dossier_redirige(csidl);
    if (k < 0 || !g_dossierW[k][0] || !p) return 0;
    creer_dossiersW(g_dossierW[k]); lstrcpynA(p, g_dossierA[k], MAX_PATH);
    ecrire("dossier d'utilisateur 0x%02X → %s", csidl & 0xFF, p); return 1;
}
static int dossierW(int csidl, LPWSTR p) {
    int k = dossier_redirige(csidl);
    if (k < 0 || !g_dossierW[k][0] || !p) return 0;
    creer_dossiersW(g_dossierW[k]); lstrcpynW(p, g_dossierW[k], MAX_PATH);
    ecrire("dossier d'utilisateur 0x%02X → (W) %s", csidl & 0xFF, g_dossierA[k]); return 1;
}
static HRESULT WINAPI d_SHGetFolderPathA(HWND h, int c, HANDLE t, DWORD f, LPSTR p) { return dossierA(c, p) ? S_OK : v_SHGetFolderPathA(h, c, t, f, p); }
static HRESULT WINAPI d_SHGetFolderPathA_shf(HWND h, int c, HANDLE t, DWORD f, LPSTR p) { return dossierA(c, p) ? S_OK : v_SHGetFolderPathA_shf(h, c, t, f, p); }
static HRESULT WINAPI d_SHGetFolderPathW(HWND h, int c, HANDLE t, DWORD f, LPWSTR p) { return dossierW(c, p) ? S_OK : v_SHGetFolderPathW(h, c, t, f, p); }
static BOOL WINAPI d_SHGetSpecialFolderPathA(HWND h, LPSTR p, int c, BOOL f) { return dossierA(c, p) ? TRUE : v_SHGetSpecialFolderPathA(h, p, c, f); }
static BOOL WINAPI d_SHGetSpecialFolderPathW(HWND h, LPWSTR p, int c, BOOL f) { return dossierW(c, p) ? TRUE : v_SHGetSpecialFolderPathW(h, p, c, f); }
static void lire_dossiers(void) {
    const char *v[3] = { "HPEC_DOCUMENTS", "HPEC_APPDATA", "HPEC_LOCALAPPDATA" };
    for (int k = 0; k < 3; k++) {
        WCHAR w[MAX_PATH] = L""; WCHAR n[32]; MultiByteToWideChar(CP_ACP, 0, v[k], -1, n, 32);
        GetEnvironmentVariableW(n, w, MAX_PATH); lstrcpynW(g_dossierW[k], w, MAX_PATH);
        /* forme ANSI pour les jeux « A » : le nom court (8.3) si le chemin long n'est pas représentable */
        BOOL perdu = FALSE; WideCharToMultiByte(CP_ACP, 0, w, -1, g_dossierA[k], MAX_PATH, NULL, &perdu);
        if (perdu && w[0]) { WCHAR c[MAX_PATH]; creer_dossiersW(w); if (GetShortPathNameW(w, c, MAX_PATH)) WideCharToMultiByte(CP_ACP, 0, c, -1, g_dossierA[k], MAX_PATH, NULL, NULL); }
    }
}

static FARPROC (WINAPI *v_GetProcAddress)(HMODULE, LPCSTR);
static FARPROC WINAPI d_GetProcAddress(HMODULE m, LPCSTR n) {
    FARPROC f = v_GetProcAddress(m, n);
    if ((ULONG_PTR)n > 0xFFFF) {
        if ((g_log || g_freq) && !strcmp(n, "DirectDrawCreateEx") && f) { v_DirectDrawCreateEx = (void *)f; return (FARPROC)d_DirectDrawCreateEx; }
        if (g_dossierW[0][0] && f) {                     /* dossiers d'utilisateur demandés par leur nom */
            if (!strcmp(n, "SHGetFolderPathA")) {
                if (m == GetModuleHandleA("shfolder.dll")) { v_SHGetFolderPathA_shf = (void *)f; return (FARPROC)d_SHGetFolderPathA_shf; }
                v_SHGetFolderPathA = (void *)f; return (FARPROC)d_SHGetFolderPathA; }
            if (!strcmp(n, "SHGetFolderPathW")) { v_SHGetFolderPathW = (void *)f; return (FARPROC)d_SHGetFolderPathW; }
            if (!strcmp(n, "SHGetSpecialFolderPathA")) { v_SHGetSpecialFolderPathA = (void *)f; return (FARPROC)d_SHGetSpecialFolderPathA; }
            if (!strcmp(n, "SHGetSpecialFolderPathW")) { v_SHGetSpecialFolderPathW = (void *)f; return (FARPROC)d_SHGetSpecialFolderPathW; }
        }
        if (!strcmp(n, "CoGetClassObject")) { v_CoGetClassObject = (void *)f; ecrire("GetProcAddress(CoGetClassObject) détourné"); return (FARPROC)d_CoGetClassObject; }
        if (!strcmp(n, "CoCreateInstance")) { v_CoCreateInstance = (void *)f; ecrire("GetProcAddress(CoCreateInstance) détourné"); return (FARPROC)d_CoCreateInstance; }
        if (!strncmp(n, "Co", 2) || !strncmp(n, "Ole", 3) || strstr(n, "Agent") || strstr(n, "DirectShow")) ecrire("GetProcAddress(%s) = %s", n, f ? "ok" : "ÉCHEC");
    }
    return f;
}

static DWORD (WINAPI *v_GetLogicalDriveStringsA)(DWORD, LPSTR);
static UINT (WINAPI *v_GetDriveTypeA)(LPCSTR);
static BOOL (WINAPI *v_GetVolumeInformationA)(LPCSTR, LPSTR, DWORD, LPDWORD, LPDWORD, LPDWORD, LPSTR, DWORD);
static DWORD (WINAPI *v_GetFileAttributesA)(LPCSTR);
static HANDLE (WINAPI *v_FindFirstFileA)(LPCSTR, LPWIN32_FIND_DATAA);
/* LECTEUR DE CD VIRTUEL (compatibilité, PC sans lecteur) : HPEC_CD_LETTRE (ex. « Z »), HPEC_CD_NOM (nom de volume du vrai
   disque), HPEC_CD_RACINE (dossier qui tient lieu de racine du disque). La lettre apparaît comme un lecteur de CD-ROM qui
   porte le nom du volume d'origine ; tout chemin « Z:\… » est lu dans la racine fournie. */
static char g_cd_lettre, g_cd_nom[64], g_cd_racine[MAX_PATH];
static const char *cd_chemin(LPCSTR n, char *tampon) {
    if (g_cd_lettre && n && (n[0] & ~0x20) == g_cd_lettre && n[1] == ':') { sprintf(tampon, "%s%s", g_cd_racine, n[2] == '\\' || n[2] == '/' ? n + 2 : "\\"); return tampon; }
    return n;
}
static int est_cd(LPCSTR r) { return g_cd_lettre && r && (r[0] & ~0x20) == g_cd_lettre && r[1] == ':'; }
static DWORD WINAPI d_GetLogicalDriveStringsA(DWORD n, LPSTR b) {
    DWORD r = v_GetLogicalDriveStringsA(n, b);
    if (g_cd_lettre && r + 4 < n) { b[r] = g_cd_lettre; b[r + 1] = ':'; b[r + 2] = '\\'; b[r + 3] = 0; b[r + 4] = 0; r += 4; }
    ecrire("GetLogicalDriveStringsA = %lu", r); return r; }
static UINT WINAPI d_GetDriveTypeA(LPCSTR r) { UINT t = est_cd(r) ? DRIVE_CDROM : v_GetDriveTypeA(r); ecrire("GetDriveTypeA(\"%s\") = %u", r ? r : "(null)", t); return t; }
static BOOL WINAPI d_GetVolumeInformationA(LPCSTR r, LPSTR nom, DWORD nn, LPDWORD sn, LPDWORD mx, LPDWORD fl, LPSTR fs, DWORD nfs) {
    if (est_cd(r)) {
        if (nom && nn) lstrcpynA(nom, g_cd_nom, nn); if (sn) *sn = 0x48504543; if (mx) *mx = 110; if (fl) *fl = FILE_READ_ONLY_VOLUME | FILE_UNICODE_ON_DISK;
        if (fs && nfs) lstrcpynA(fs, "CDFS", nfs); ecrire("GetVolumeInformationA(\"%s\") = CD virtuel « %s »", r, g_cd_nom); return TRUE; }
    BOOL ok = v_GetVolumeInformationA(r, nom, nn, sn, mx, fl, fs, nfs); ecrire("GetVolumeInformationA(\"%s\") = %d nom=\"%s\"", r ? r : "", ok, ok && nom ? nom : ""); return ok; }
static DWORD WINAPI d_GetFileAttributesA(LPCSTR n) { char t[MAX_PATH * 2]; DWORD a = v_GetFileAttributesA(cd_chemin(n, t)); ecrire("GetFileAttributesA(\"%s\") = 0x%lX", n ? n : "", a); return a; }
static HANDLE WINAPI d_FindFirstFileA(LPCSTR n, LPWIN32_FIND_DATAA d) { char t[MAX_PATH * 2]; HANDLE h = v_FindFirstFileA(cd_chemin(n, t), d); ecrire("FindFirstFileA(\"%s\") = %s", n ? n : "", h == INVALID_HANDLE_VALUE ? "ÉCHEC" : "ok"); return h; }

/* dossier courant sur le CD virtuel : se placer dans « Z:\… » mène à la racine fournie ; le dossier courant est rapporté
   au jeu sous sa forme « Z:\… » (LEGO Creator vérifie son disque par SetCurrentDirectoryA(« Z:\ ») puis cherche hp.ico) */
static BOOL (WINAPI *v_SetCurrentDirectoryA)(LPCSTR);
static DWORD (WINAPI *v_GetCurrentDirectoryA)(DWORD, LPSTR);
static BOOL WINAPI d_SetCurrentDirectoryA(LPCSTR n) {
    char t[MAX_PATH * 2]; BOOL ok = v_SetCurrentDirectoryA(cd_chemin(n, t)); ecrire("SetCurrentDirectoryA(\"%s\") = %d", n ? n : "", ok); return ok; }
static DWORD WINAPI d_GetCurrentDirectoryA(DWORD n, LPSTR b) {
    char t[MAX_PATH * 2]; DWORD r = v_GetCurrentDirectoryA(sizeof t, t); size_t l = strlen(g_cd_racine);
    if (g_cd_lettre && r && l && !_strnicmp(t, g_cd_racine, l) && (t[l] == 0 || t[l] == '\\')) {
        char v[MAX_PATH * 2]; sprintf(v, "%c:%s", g_cd_lettre, t[l] ? t + l : "\\"); r = (DWORD)strlen(v);
        if (r < n) strcpy(b, v); else r = r + 1; return r; }
    if (r < n) strcpy(b, t); else r = r + 1; return r; }
static HANDLE (WINAPI *v_CreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static const wchar_t *cd_cheminW(LPCWSTR n, wchar_t *t) {
    if (g_cd_lettre && n && (n[0] & ~0x20) == g_cd_lettre && n[1] == L':') { wsprintfW(t, L"%S%s", g_cd_racine, n[2] == L'\\' || n[2] == L'/' ? n + 2 : L"\\"); return t; }
    return n;
}
static HANDLE WINAPI d_CreateFileW(LPCWSTR n, DWORD a, DWORD p, LPSECURITY_ATTRIBUTES s, DWORD c, DWORD f, HANDLE t) {
    wchar_t tc[MAX_PATH * 2]; HANDLE h = v_CreateFileW(cd_cheminW(n, tc), a, p, s, c, f, t);
    ecrire("CreateFileW(\"%S\") = %s (%lu)", n ? n : L"", h == INVALID_HANDLE_VALUE ? "ÉCHEC" : "ok", h == INVALID_HANDLE_VALUE ? GetLastError() : 0); return h; }

/* RÉGLAGES DE WINDOWS (2026-12-23) : LEGO Creator 1 confond « lire » et « changer » le lissage des polices (0x4B au lieu de 0x4A) : il le coupe
   puis le rallume au démarrage, et le coupe POUR DE BON en se fermant, dans le profil de l'utilisateur (0x60CBD7). Demande non transmise, réussite
   annoncée au jeu ; tous les autres réglages passent tels quels. */
static BOOL (WINAPI *v_SystemParametersInfoA)(UINT, UINT, PVOID, UINT);
static BOOL WINAPI d_SystemParametersInfoA(UINT a, UINT n, PVOID p, UINT f) {
    if (a == SPI_SETFONTSMOOTHING) { ecrire("lissage des polices de Windows : demande %u non transmise", n); return TRUE; }
    return v_SystemParametersInfoA(a, n, p, f); }

/* remplace, dans la table d'import d'un module, l'adresse d'une fonction importée de la DLL dll_cible */
static const char *dll_cible = "ADVAPI32.dll";
static void detourner(HMODULE m, const char *fonction, void *nouveau, void **ancien) {
    BYTE *b = (BYTE *)m; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dd->VirtualAddress) return;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd->VirtualAddress); d->Name; d++) {
        if (_stricmp((char *)(b + d->Name), dll_cible)) continue;
        IMAGE_THUNK_DATA *adr = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        if (!d->OriginalFirstThunk) {
            /* SANS table des noms (HP4 : gof_f.exe, 2026-11-26) : une fois le module chargé, FirstThunk ne contient plus que
               des ADRESSES (y lire des noms plantait la DLL dès DllMain) → on reconnaît la fonction à son adresse réelle */
            HMODULE dm = GetModuleHandleA((char *)(b + d->Name));
            ULONG_PTR vraie = dm ? (ULONG_PTR)GetProcAddress(dm, fonction) : 0;
            if (!vraie) continue;
            for (; adr->u1.Function; adr++) {
                if (adr->u1.Function != vraie) continue;
                DWORD p; VirtualProtect(&adr->u1.Function, sizeof(void *), PAGE_READWRITE, &p);
                if (!*ancien) *ancien = (void *)adr->u1.Function;
                adr->u1.Function = (ULONG_PTR)nouveau;
                VirtualProtect(&adr->u1.Function, sizeof(void *), p, &p);
            }
            continue;
        }
        IMAGE_THUNK_DATA *noms = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
        for (; noms->u1.AddressOfData; noms++, adr++) {
            if (IMAGE_SNAP_BY_ORDINAL(noms->u1.Ordinal)) continue;
            IMAGE_IMPORT_BY_NAME *n = (IMAGE_IMPORT_BY_NAME *)(b + noms->u1.AddressOfData);
            if (strcmp((char *)n->Name, fonction)) continue;
            DWORD p; VirtualProtect(&adr->u1.Function, sizeof(void *), PAGE_READWRITE, &p);
            if (!*ancien) *ancien = (void *)adr->u1.Function;
            adr->u1.Function = (ULONG_PTR)nouveau;
            VirtualProtect(&adr->u1.Function, sizeof(void *), p, &p);
        }
    }
}
/* même chose pour une fonction importée PAR ORDINAL */
static void detourner_ordinal(HMODULE m, WORD ordinal, void *nouveau, void **ancien) {
    BYTE *b = (BYTE *)m; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dd->VirtualAddress) return;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd->VirtualAddress); d->Name; d++) {
        if (_stricmp((char *)(b + d->Name), dll_cible)) continue;
        IMAGE_THUNK_DATA *adr = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        if (!d->OriginalFirstThunk) {               /* sans table des noms : reconnaître l'adresse (voir detourner) */
            HMODULE dm = GetModuleHandleA((char *)(b + d->Name));
            ULONG_PTR vraie = dm ? (ULONG_PTR)GetProcAddress(dm, MAKEINTRESOURCEA(ordinal)) : 0;
            if (!vraie) continue;
            for (; adr->u1.Function; adr++) {
                if (adr->u1.Function != vraie) continue;
                DWORD p; VirtualProtect(&adr->u1.Function, sizeof(void *), PAGE_READWRITE, &p);
                if (!*ancien) *ancien = (void *)adr->u1.Function;
                adr->u1.Function = (ULONG_PTR)nouveau;
                VirtualProtect(&adr->u1.Function, sizeof(void *), p, &p);
            }
            continue;
        }
        IMAGE_THUNK_DATA *noms = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
        for (; noms->u1.AddressOfData; noms++, adr++) {
            if (!IMAGE_SNAP_BY_ORDINAL(noms->u1.Ordinal) || IMAGE_ORDINAL(noms->u1.Ordinal) != ordinal) continue;
            DWORD p; VirtualProtect(&adr->u1.Function, sizeof(void *), PAGE_READWRITE, &p);
            if (!*ancien) *ancien = (void *)adr->u1.Function;
            adr->u1.Function = (ULONG_PTR)nouveau;
            VirtualProtect(&adr->u1.Function, sizeof(void *), p, &p);
        }
    }
}

static char g_dossier_jeu[MAX_PATH];
static void appliquer(HMODULE mo);
static void appliquer_tout(void) {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId()); MODULEENTRY32 me = { sizeof me };
    for (BOOL ok = Module32First(s, &me); ok; ok = Module32Next(s, &me))
        if (!_strnicmp(me.szExePath, g_dossier_jeu, strlen(g_dossier_jeu))) appliquer(me.hModule);   /* modules livrés avec le jeu */
        /* diagnostic : les runtimes C du jeu (fopen → CreateFile) — HP7.1 lit ses fichiers par msvcr80 (2026-11-26) */
        else if (g_log && (!_strnicmp(me.szModule, "msvcr", 5) || !_strnicmp(me.szModule, "msvcp", 5))) appliquer(me.hModule);
    CloseHandle(s);
}

BOOL WINAPI DllMain(HINSTANCE i, DWORD r, LPVOID x) {
    if (r != DLL_PROCESS_ATTACH) return TRUE;
    /* journal SEULEMENT sur demande (HPEC_JOURNAL = chemin du fichier) : diagnostic d'un nouveau jeu ; jamais en livraison */
    char c[MAX_PATH] = ""; GetEnvironmentVariableA("HPEC_JOURNAL", c, MAX_PATH); if (c[0]) g_log = fopen(c, "w");
    GetEnvironmentVariableA("HPEC_REG_REDIRIGE", g_prefixe, sizeof g_prefixe);
    { char l[8] = ""; GetEnvironmentVariableA("HPEC_CD_LETTRE", l, sizeof l); g_cd_lettre = (char)(l[0] & ~0x20);
      GetEnvironmentVariableA("HPEC_CD_NOM", g_cd_nom, sizeof g_cd_nom); GetEnvironmentVariableA("HPEC_CD_RACINE", g_cd_racine, sizeof g_cd_racine); }
    HMODULE prog = GetModuleHandleA(NULL);
    const char *noms[] = { "RegOpenKeyExA", "RegCreateKeyExA", "RegQueryValueExA", "RegOpenKeyA", "RegCreateKeyA", "RegSetValueExA" };
    void *det[] = { d_RegOpenKeyExA, d_RegCreateKeyExA, d_RegQueryValueExA, d_RegOpenKeyA, d_RegCreateKeyA, d_RegSetValueExA };
    void **anc[] = { (void **)&v_RegOpenKeyExA, (void **)&v_RegCreateKeyExA, (void **)&v_RegQueryValueExA, (void **)&v_RegOpenKeyA, (void **)&v_RegCreateKeyA, (void **)&v_RegSetValueExA };
    HMODULE adv = GetModuleHandleA("advapi32.dll");
    for (int k = 0; k < 6; k++) {
        *anc[k] = (void *)GetProcAddress(adv, noms[k]);
        detourner(prog, noms[k], det[k], anc[k]);
        HMODULE mfc = GetModuleHandleA("MFC42.DLL"); if (mfc) detourner(mfc, noms[k], det[k], anc[k]);
    }
    const char *modules[] = { NULL, "MFC42.DLL", "MSVCRT.dll", "MSVCP60.dll" };
    v_CoCreateInstance = (void *)GetProcAddress(GetModuleHandleA("ole32.dll"), "CoCreateInstance");
    v_CreateFileA = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateFileA");
    v_LoadLibraryA = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
    v_GetProcAddress = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetProcAddress");
    { HMODULE k32 = GetModuleHandleA("kernel32.dll");
      v_GetLogicalDriveStringsA = (void *)GetProcAddress(k32, "GetLogicalDriveStringsA"); v_GetDriveTypeA = (void *)GetProcAddress(k32, "GetDriveTypeA");
      v_GetVolumeInformationA = (void *)GetProcAddress(k32, "GetVolumeInformationA"); v_GetFileAttributesA = (void *)GetProcAddress(k32, "GetFileAttributesA");
      v_FindFirstFileA = (void *)GetProcAddress(k32, "FindFirstFileA"); v_CreateFileW = (void *)GetProcAddress(k32, "CreateFileW");
      v_SetCurrentDirectoryA = (void *)GetProcAddress(k32, "SetCurrentDirectoryA"); v_GetCurrentDirectoryA = (void *)GetProcAddress(k32, "GetCurrentDirectoryA"); }
    v_LoadLibraryExA = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryExA");
    { HMODULE k32 = GetModuleHandleA("kernel32.dll"); char l[16] = "";
      v_GetUserDefaultLangID = (void *)GetProcAddress(k32, "GetUserDefaultLangID");
      v_GetSystemDefaultLangID = (void *)GetProcAddress(k32, "GetSystemDefaultLangID");
      v_GetUserDefaultUILanguage = (void *)GetProcAddress(k32, "GetUserDefaultUILanguage");
      GetEnvironmentVariableA("HPEC_LANGID", l, sizeof l); g_langid = (LANGID)atoi(l); }
    v_CoGetClassObject = (void *)GetProcAddress(GetModuleHandleA("ole32.dll"), "CoGetClassObject");
    v_SystemParametersInfoA = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SystemParametersInfoA");
    { char *b; GetModuleFileNameA(NULL, g_dossier_jeu, MAX_PATH); b = strrchr(g_dossier_jeu, '\\'); if (b) b[1] = 0; }
    lire_dossiers();
    for (int k = 0; k < 4; k++) { HMODULE mo = k ? GetModuleHandleA(modules[k]) : prog; if (mo) appliquer(mo); }
    appliquer_tout();
    ecrire("trace du registre active");
    return TRUE;
}

/* tous les détournements dans la table d'import d'UN module */
static void appliquer(HMODULE mo) {
        const char *noms[] = { "RegOpenKeyExA", "RegCreateKeyExA", "RegQueryValueExA", "RegOpenKeyA", "RegCreateKeyA", "RegSetValueExA" };
        void *det[] = { d_RegOpenKeyExA, d_RegCreateKeyExA, d_RegQueryValueExA, d_RegOpenKeyA, d_RegCreateKeyA, d_RegSetValueExA };
        void **anc[] = { (void **)&v_RegOpenKeyExA, (void **)&v_RegCreateKeyExA, (void **)&v_RegQueryValueExA, (void **)&v_RegOpenKeyA, (void **)&v_RegCreateKeyA, (void **)&v_RegSetValueExA };
        dll_cible = "ADVAPI32.dll"; for (int k = 0; k < 6; k++) detourner(mo, noms[k], det[k], anc[k]);
        dll_cible = "ole32.dll"; detourner(mo, "CoCreateInstance", d_CoCreateInstance, (void **)&v_CoCreateInstance);
        { char m[32] = ""; GetEnvironmentVariableA("HPEC_D3D_MODE", m, sizeof m); sscanf(m, "%ux%u", &g_mode_l, &g_mode_h); }
        { char m[16] = ""; GetEnvironmentVariableA("HPEC_D3D_FREQ", m, sizeof m); g_freq = (UINT)atoi(m); }
        if (g_log || g_freq) { dll_cible = "DDRAW.dll"; detourner(mo, "DirectDrawCreateEx", d_DirectDrawCreateEx, (void **)&v_DirectDrawCreateEx); }
        { char m[8] = ""; GetEnvironmentVariableA("HPEC_ETIRER", m, sizeof m); g_etirer = m[0] == '1'; }
        if (g_mode_l || g_log || g_freq || g_etirer) { dll_cible = "d3d9.dll"; detourner(mo, "Direct3DCreate9", d_Direct3DCreate9, (void **)&v_Direct3DCreate9); }
        if (g_freq) { dll_cible = "d3d8.dll"; detourner(mo, "Direct3DCreate8", d_Direct3DCreate8, (void **)&v_Direct3DCreate8); }
        dll_cible = "KERNEL32.dll"; detourner(mo, "CreateFileA", d_CreateFileA, (void **)&v_CreateFileA);
        detourner(mo, "LoadLibraryA", d_LoadLibraryA, (void **)&v_LoadLibraryA);
        detourner(mo, "LoadLibraryExA", d_LoadLibraryExA, (void **)&v_LoadLibraryExA);
        detourner(mo, "GetProcAddress", d_GetProcAddress, (void **)&v_GetProcAddress);
        detourner(mo, "GetLogicalDriveStringsA", d_GetLogicalDriveStringsA, (void **)&v_GetLogicalDriveStringsA);
        detourner(mo, "GetDriveTypeA", d_GetDriveTypeA, (void **)&v_GetDriveTypeA);
        detourner(mo, "GetVolumeInformationA", d_GetVolumeInformationA, (void **)&v_GetVolumeInformationA);
        detourner(mo, "GetFileAttributesA", d_GetFileAttributesA, (void **)&v_GetFileAttributesA);
        detourner(mo, "FindFirstFileA", d_FindFirstFileA, (void **)&v_FindFirstFileA);
        detourner(mo, "CreateFileW", d_CreateFileW, (void **)&v_CreateFileW);
        detourner(mo, "SetCurrentDirectoryA", d_SetCurrentDirectoryA, (void **)&v_SetCurrentDirectoryA);
        detourner(mo, "GetCurrentDirectoryA", d_GetCurrentDirectoryA, (void **)&v_GetCurrentDirectoryA);
        { char v[8] = ""; GetEnvironmentVariableA("HPEC_DS_STEREO", v, sizeof v);
          if (v[0] == '1' || g_log) { dll_cible = "DSOUND.dll";
              detourner_ordinal(mo, 1, d_DirectSoundCreate, (void **)&v_DirectSoundCreate); detourner(mo, "DirectSoundCreate", d_DirectSoundCreate, (void **)&v_DirectSoundCreate);
              detourner_ordinal(mo, 11, d_DirectSoundCreate8, (void **)&v_DirectSoundCreate8); detourner(mo, "DirectSoundCreate8", d_DirectSoundCreate8, (void **)&v_DirectSoundCreate8);
              dll_cible = "KERNEL32.dll"; } }
        if (g_langid || g_log) {
            detourner(mo, "GetUserDefaultLangID", d_GetUserDefaultLangID, (void **)&v_GetUserDefaultLangID);
            detourner(mo, "GetSystemDefaultLangID", d_GetSystemDefaultLangID, (void **)&v_GetSystemDefaultLangID);
            detourner(mo, "GetUserDefaultUILanguage", d_GetUserDefaultUILanguage, (void **)&v_GetUserDefaultUILanguage);
        }
        dll_cible = "USER32.dll"; detourner(mo, "SystemParametersInfoA", d_SystemParametersInfoA, (void **)&v_SystemParametersInfoA);
        dll_cible = "ole32.dll"; detourner(mo, "CoGetClassObject", d_CoGetClassObject, (void **)&v_CoGetClassObject);
        if (g_dossierW[0][0]) {                             /* sauvegardes du jeu dans la collection (voir lire_dossiers) */
            dll_cible = "SHELL32.dll";
            detourner(mo, "SHGetFolderPathA", d_SHGetFolderPathA, (void **)&v_SHGetFolderPathA);
            detourner(mo, "SHGetFolderPathW", d_SHGetFolderPathW, (void **)&v_SHGetFolderPathW);
            detourner(mo, "SHGetSpecialFolderPathA", d_SHGetSpecialFolderPathA, (void **)&v_SHGetSpecialFolderPathA);
            detourner(mo, "SHGetSpecialFolderPathW", d_SHGetSpecialFolderPathW, (void **)&v_SHGetSpecialFolderPathW);
            dll_cible = "shfolder.dll"; detourner(mo, "SHGetFolderPathA", d_SHGetFolderPathA_shf, (void **)&v_SHGetFolderPathA_shf);
        }
}
