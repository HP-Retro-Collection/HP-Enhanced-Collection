// hote_shockwave.h — le contrôle Shockwave tel que les pages le voient (classe SWCtl {166B1BCA…}), pour le lecteur
// InterActual. Le moteur HTML héberge NOTRE contrôle ; c'est lui qui héberge le vrai Shockwave (SwDir.dll, isolé) avec un
// site que nous maîtrisons, comme le banc d'essai où le lecteur fonctionne. Ce que Shockwave demande au navigateur
// (adresse de sa page, navigation, gotoNetPage("javascript:…")) passe par une imitation du navigateur PROPRE AU CADRE de
// la page qui contient le film — et tout est consigné.
#pragma once
#include <exdisp.h>
#include <mshtml.h>
#include <hlink.h>
#include <psapi.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

static HMODULE g_hinst_hote;
static const CLSID CLSID_SWCtl = { 0x166B1BCA, 0x3F9C, 0x11CF, { 0x80, 0x75, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

// ------------------------------------------------------------------ le navigateur vu par Shockwave
// adresse = celle de la page du cadre ; navigation = dans ce cadre (javascript: exécuté dans ce cadre)
class NavigateurDuCadre : public IWebBrowser2 {
public:
    LONG n = 1; CComPtr<IHTMLDocument2> doc; HWND fenetre = 0;
    // adresse de la page, sous forme canonique (le moteur HTML donne « file://C:\… », que Shockwave ne prend pas pour un fichier local)
    std::wstring adresse() {
        CComBSTR u; if (doc) doc->get_URL(&u); std::wstring s = u ? std::wstring(u) : L"";
        wchar_t chemin[4096]; DWORD n1 = 4096;
        if (!_wcsnicmp(s.c_str(), L"file:", 5) && SUCCEEDED(PathCreateFromUrlW(s.c_str(), chemin, &n1, 0))) { wchar_t c[4096]; DWORD n2 = 4096; if (SUCCEEDED(UrlCreateFromPathW(chemin, c, &n2, 0))) s = c; }
        return s;
    }
    CComPtr<IHTMLWindow2> fen() { CComPtr<IHTMLWindow2> w; if (doc) doc->get_parentWindow(&w); return w; }
    static DWORD &dernier_appel() { static DWORD t = 0; return t; }   // heure du dernier appel d'un film vers sa page (liens sortants)
    void aller(const std::wstring &url, const std::wstring &cible) {
        dernier_appel() = GetTickCount();
        journal(L"[Shockwave → page] aller à %s (cible « %s »)", url.c_str(), cible.c_str());
        CComPtr<IHTMLWindow2> w = fen(); if (!w) return;
        if (!_wcsnicmp(url.c_str(), L"javascript:", 11)) {                        // gotoNetPage("javascript:…") : dans CE cadre
            std::wstring code = url.substr(11); wchar_t d[8192]; DWORD n2 = 8192;
            if (SUCCEEDED(UrlUnescapeW((LPWSTR)code.c_str(), d, &n2, 0))) code = d;
            CComVariant r; HRESULT h = w->execScript(CComBSTR(code.c_str()), CComBSTR(L"JScript"), &r);
            if (FAILED(h)) journal(L"[Shockwave → page] script en échec 0x%08X", h); return;
        }
        CComPtr<IHTMLWindow2> c = w;                                                 // cadre visé
        if (cible == L"_top") { CComPtr<IHTMLWindow2> t; w->get_top(&t); if (t) c = t; }
        else if (cible == L"_parent") { CComPtr<IHTMLWindow2> p; w->get_parent(&p); if (p) c = p; }
        else if (!cible.empty() && cible != L"_self" && cible != L"_blank") {
            CComPtr<IHTMLWindow2> t; w->get_top(&t); CComPtr<IHTMLFramesCollection2> fr; if (t) t->get_frames(&fr);
            if (fr) { CComVariant nom(cible.c_str()), x; if (SUCCEEDED(fr->item(&nom, &x)) && x.vt == VT_DISPATCH) { CComQIPtr<IHTMLWindow2> f(x.pdispVal); if (f) c = f; } }
        } else if (cible == L"_blank") { journal(L"[Shockwave → page] nouvelle fenêtre refusée"); return; }
        c->navigate(CComBSTR(url.c_str()));                                          // la règle du lecteur (disque seulement) s'applique
    }
    static std::wstring texte(VARIANT *v) { if (!v) return L""; CComVariant t; if (FAILED(t.ChangeType(VT_BSTR, v))) return L""; return t.bstrVal ? t.bstrVal : L""; }
    // IUnknown / IDispatch
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IDispatch || r == IID_IWebBrowser || r == IID_IWebBrowserApp || r == IID_IWebBrowser2) { *p = this; AddRef(); return S_OK; }
        *p = 0; journal(L"[navigateur du cadre] interface non fournie %s", guid(r).c_str()); return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&n); }
    STDMETHOD_(ULONG, Release)() { LONG r = InterlockedDecrement(&n); if (!r) delete this; return r; }
    STDMETHOD(GetTypeInfoCount)(UINT *c) { *c = 0; return S_OK; }
    STDMETHOD(GetTypeInfo)(UINT, LCID, ITypeInfo **t) { *t = 0; return E_NOTIMPL; }
    STDMETHOD(GetIDsOfNames)(REFIID, LPOLESTR *, UINT, LCID, DISPID *) { return DISP_E_UNKNOWNNAME; }
    STDMETHOD(Invoke)(DISPID, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *, EXCEPINFO *, UINT *) { return DISP_E_MEMBERNOTFOUND; }
#define RIEN(nom, sig) STDMETHOD(nom) sig { journal(L"[navigateur du cadre] " L#nom L" (non fourni)"); return E_NOTIMPL; }
    RIEN(GoBack, ()) RIEN(GoForward, ()) RIEN(GoHome, ()) RIEN(GoSearch, ()) RIEN(Refresh, ()) RIEN(Refresh2, (VARIANT *)) RIEN(Stop, ())
    STDMETHOD(Navigate)(BSTR u, VARIANT *, VARIANT *cible, VARIANT *, VARIANT *) { aller(u ? u : L"", texte(cible)); return S_OK; }
    STDMETHOD(Navigate2)(VARIANT *u, VARIANT *, VARIANT *cible, VARIANT *, VARIANT *) { aller(texte(u), texte(cible)); return S_OK; }
    STDMETHOD(get_Application)(IDispatch **d) { *d = this; AddRef(); return S_OK; }
    STDMETHOD(get_Parent)(IDispatch **d) { *d = this; AddRef(); return S_OK; }
    STDMETHOD(get_Container)(IDispatch **d) { *d = 0; return E_NOTIMPL; }
    STDMETHOD(get_Document)(IDispatch **d) { journal(L"[navigateur du cadre] get_Document"); *d = doc; if (doc) doc.p->AddRef(); return doc ? S_OK : E_FAIL; }
    STDMETHOD(get_TopLevelContainer)(VARIANT_BOOL *b) { *b = VARIANT_TRUE; return S_OK; }
    STDMETHOD(get_Type)(BSTR *t) { *t = SysAllocString(L"HTML Document"); return S_OK; }
    STDMETHOD(get_Left)(long *v) { *v = 0; return S_OK; } STDMETHOD(put_Left)(long) { return S_OK; }
    STDMETHOD(get_Top)(long *v) { *v = 0; return S_OK; } STDMETHOD(put_Top)(long) { return S_OK; }
    STDMETHOD(get_Width)(long *v) { RECT r = {}; GetClientRect(fenetre, &r); *v = r.right; return S_OK; } STDMETHOD(put_Width)(long) { return S_OK; }
    STDMETHOD(get_Height)(long *v) { RECT r = {}; GetClientRect(fenetre, &r); *v = r.bottom; return S_OK; } STDMETHOD(put_Height)(long) { return S_OK; }
    STDMETHOD(get_LocationName)(BSTR *t) { CComBSTR x; if (doc) doc->get_title(&x); *t = x.Detach(); return S_OK; }
    STDMETHOD(get_LocationURL)(BSTR *u) { std::wstring a = adresse(); journal(L"[navigateur du cadre] get_LocationURL -> %s", a.c_str()); *u = SysAllocString(a.c_str()); return S_OK; }
    STDMETHOD(get_Busy)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; }
    RIEN(Quit, ()) RIEN(ClientToWindow, (int *, int *))
    STDMETHOD(PutProperty)(BSTR p, VARIANT) { journal(L"[navigateur du cadre] PutProperty %s", p ? p : L""); return S_OK; }
    STDMETHOD(GetProperty)(BSTR p, VARIANT *v) { journal(L"[navigateur du cadre] GetProperty %s", p ? p : L""); VariantInit(v); return S_OK; }
    STDMETHOD(get_Name)(BSTR *t) { *t = SysAllocString(L"Microsoft Web Browser Control"); return S_OK; }
    STDMETHOD(get_HWND)(SHANDLE_PTR *h) { *h = (SHANDLE_PTR)GetAncestor(fenetre, GA_ROOT); return S_OK; }
    STDMETHOD(get_FullName)(BSTR *t) { wchar_t e[MAX_PATH]; GetModuleFileNameW(0, e, MAX_PATH); *t = SysAllocString(e); return S_OK; }
    STDMETHOD(get_Path)(BSTR *t) { wchar_t e[MAX_PATH]; GetModuleFileNameW(0, e, MAX_PATH); *wcsrchr(e, L'\\') = 0; *t = SysAllocString(e); return S_OK; }
    STDMETHOD(get_Visible)(VARIANT_BOOL *b) { *b = VARIANT_TRUE; return S_OK; } STDMETHOD(put_Visible)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_StatusBar)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_StatusBar)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_StatusText)(BSTR *t) { *t = SysAllocString(L""); return S_OK; } STDMETHOD(put_StatusText)(BSTR) { return S_OK; }
    STDMETHOD(get_ToolBar)(int *v) { *v = 0; return S_OK; } STDMETHOD(put_ToolBar)(int) { return S_OK; }
    STDMETHOD(get_MenuBar)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_MenuBar)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_FullScreen)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_FullScreen)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(QueryStatusWB)(OLECMDID, OLECMDF *f) { *f = (OLECMDF)0; return E_NOTIMPL; }
    STDMETHOD(ExecWB)(OLECMDID c, OLECMDEXECOPT, VARIANT *, VARIANT *) { journal(L"[navigateur du cadre] ExecWB %d (non fourni)", c); return E_NOTIMPL; }
    RIEN(ShowBrowserBar, (VARIANT *, VARIANT *, VARIANT *))
    STDMETHOD(get_ReadyState)(READYSTATE *r) { *r = READYSTATE_COMPLETE; return S_OK; }
    STDMETHOD(get_Offline)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_Offline)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_Silent)(VARIANT_BOOL *b) { *b = VARIANT_TRUE; return S_OK; } STDMETHOD(put_Silent)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_RegisterAsBrowser)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_RegisterAsBrowser)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_RegisterAsDropTarget)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_RegisterAsDropTarget)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_TheaterMode)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_TheaterMode)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_AddressBar)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_AddressBar)(VARIANT_BOOL) { return S_OK; }
    STDMETHOD(get_Resizable)(VARIANT_BOOL *b) { *b = VARIANT_FALSE; return S_OK; } STDMETHOD(put_Resizable)(VARIANT_BOOL) { return S_OK; }
#undef RIEN
};

// ------------------------------------------------------------------ site du vrai Shockwave (dans notre fenêtre)
class SiteShockwave : public IOleClientSite, public IOleInPlaceSite, public IOleInPlaceFrame, public IOleControlSite, public IDispatch, public IServiceProvider, public IHlinkFrame {
public:
    // Sans navigateur offert, Shockwave lit son film lui-même (avec un navigateur, il veut d'abord lancer son téléchargeur
    // SWDNLD, non installé — mesuré) et navigue par les hyperliens OLE (IHlinkFrame) : c'est ce mode qui est retenu.
    HWND w = 0; std::wstring page; NavigateurDuCadre *nav = nullptr; bool offrir_navigateur = false;
    CComPtr<IOleObject> obj; CComPtr<IOleInPlaceObject> ip;
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IServiceProvider) *p = (IServiceProvider *)this;
        else if (r == IID_IUnknown || r == IID_IOleClientSite) *p = (IOleClientSite *)this;
        else if (r == IID_IOleWindow || r == IID_IOleInPlaceSite) *p = (IOleInPlaceSite *)this;
        else if (r == IID_IOleInPlaceFrame || r == IID_IOleInPlaceUIWindow) *p = (IOleInPlaceFrame *)this;
        else if (r == IID_IOleControlSite) *p = (IOleControlSite *)this;
        else if (r == IID_IDispatch) *p = (IDispatch *)this;
        else if (r == IID_IHlinkFrame) *p = (IHlinkFrame *)this;
        else { *p = 0; return E_NOINTERFACE; }
        return S_OK;
    }
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }        // vit avec son hôte
    // IHlinkFrame : gotoNetPage(adresse, cadre) de Shockwave → navigation dans le cadre de la page (javascript: compris)
    STDMETHOD(SetBrowseContext)(IHlinkBrowseContext *) { return S_OK; }
    STDMETHOD(GetBrowseContext)(IHlinkBrowseContext **c) { *c = 0; return E_NOTIMPL; }
    STDMETHOD(Navigate)(DWORD, LPBC, IBindStatusCallback *, IHlink *h) {
        if (!h || !nav) return E_INVALIDARG;
        LPWSTR cible = 0, lieu = 0, cadre = 0;
        h->GetStringReference(HLINKGETREF_DEFAULT, &cible, &lieu); h->GetTargetFrameName(&cadre);
        std::wstring u = cible ? cible : L""; if (lieu && *lieu) u += std::wstring(L"#") + lieu;
        nav->aller(u, cadre ? cadre : L"");
        CoTaskMemFree(cible); CoTaskMemFree(lieu); CoTaskMemFree(cadre); return S_OK;
    }
    STDMETHOD(OnNavigate)(DWORD, IMoniker *, LPCWSTR, LPCWSTR, DWORD) { return S_OK; }
    STDMETHOD(UpdateHlink)(ULONG, IMoniker *, LPCWSTR, LPCWSTR) { return S_OK; }
    STDMETHOD(QueryService)(REFGUID s, REFIID r, void **p) {
        if (s == SID_SWebBrowserApp && nav && offrir_navigateur) { journal(L"[site Shockwave] navigateur du cadre fourni"); return nav->QueryInterface(r, p); }
        if (s == SID_SHlinkFrame) { if (r == IID_IHlinkFrame || r == IID_IUnknown) { *p = (IHlinkFrame *)this; return S_OK; } *p = 0; return E_NOINTERFACE; }
        if (s == SID_SWebBrowserApp) { *p = 0; return E_NOINTERFACE; }     // refus attendu (voir plus haut), sans le consigner à chaque fois
        *p = 0; journal(L"[site Shockwave] service %s refusé", guid(s).c_str()); return E_NOINTERFACE;
    }
    STDMETHOD(SaveObject)() { return E_NOTIMPL; }
    STDMETHOD(GetMoniker)(DWORD, DWORD, IMoniker **m) { return CreateURLMonikerEx(0, page.c_str(), m, URL_MK_UNIFORM); }
    STDMETHOD(GetContainer)(IOleContainer **c) { *c = 0; return E_NOINTERFACE; }
    STDMETHOD(ShowObject)() { return S_OK; } STDMETHOD(OnShowWindow)(BOOL) { return S_OK; } STDMETHOD(RequestNewObjectLayout)() { return E_NOTIMPL; }
    STDMETHOD(GetWindow)(HWND *h) { *h = w; return S_OK; } STDMETHOD(ContextSensitiveHelp)(BOOL) { return E_NOTIMPL; }
    STDMETHOD(CanInPlaceActivate)() { return S_OK; } STDMETHOD(OnInPlaceActivate)() { return S_OK; } STDMETHOD(OnUIActivate)() { return S_OK; }
    STDMETHOD(GetWindowContext)(IOleInPlaceFrame **f, IOleInPlaceUIWindow **d, LPRECT pos, LPRECT clip, LPOLEINPLACEFRAMEINFO fi) {
        *f = (IOleInPlaceFrame *)this; *d = 0; GetClientRect(w, pos); GetClientRect(w, clip);
        fi->fMDIApp = FALSE; fi->hwndFrame = w; fi->haccel = 0; fi->cAccelEntries = 0; return S_OK;
    }
    STDMETHOD(Scroll)(SIZE) { return E_NOTIMPL; } STDMETHOD(OnUIDeactivate)(BOOL) { return S_OK; } STDMETHOD(OnInPlaceDeactivate)() { return S_OK; }
    STDMETHOD(DiscardUndoState)() { return E_NOTIMPL; } STDMETHOD(DeactivateAndUndo)() { return E_NOTIMPL; }
    STDMETHOD(OnPosRectChange)(LPCRECT r) { if (ip) ip->SetObjectRects(r, r); return S_OK; }
    STDMETHOD(GetBorder)(LPRECT) { return INPLACE_E_NOTOOLSPACE; } STDMETHOD(RequestBorderSpace)(LPCBORDERWIDTHS) { return INPLACE_E_NOTOOLSPACE; }
    STDMETHOD(SetBorderSpace)(LPCBORDERWIDTHS) { return S_OK; } STDMETHOD(SetActiveObject)(IOleInPlaceActiveObject *, LPCOLESTR) { return S_OK; }
    STDMETHOD(InsertMenus)(HMENU, LPOLEMENUGROUPWIDTHS) { return S_OK; } STDMETHOD(SetMenu)(HMENU, HOLEMENU, HWND) { return S_OK; }
    STDMETHOD(RemoveMenus)(HMENU) { return S_OK; } STDMETHOD(SetStatusText)(LPCOLESTR) { return S_OK; } STDMETHOD(EnableModeless)(BOOL) { return S_OK; }
    STDMETHOD(TranslateAccelerator)(LPMSG, WORD) { return S_FALSE; }
    STDMETHOD(OnControlInfoChanged)() { return S_OK; } STDMETHOD(LockInPlaceActive)(BOOL) { return S_OK; }
    STDMETHOD(GetExtendedControl)(IDispatch **d) { *d = 0; return E_NOTIMPL; } STDMETHOD(TransformCoords)(POINTL *, POINTF *, DWORD) { return E_NOTIMPL; }
    STDMETHOD(TranslateAccelerator)(MSG *, DWORD) { return S_FALSE; } STDMETHOD(OnFocus)(BOOL) { return S_OK; } STDMETHOD(ShowPropertyFrame)() { return E_NOTIMPL; }
    STDMETHOD(GetTypeInfoCount)(UINT *n) { *n = 0; return S_OK; } STDMETHOD(GetTypeInfo)(UINT, LCID, ITypeInfo **t) { *t = 0; return E_NOTIMPL; }
    STDMETHOD(GetIDsOfNames)(REFIID, LPOLESTR *, UINT, LCID, DISPID *) { return E_NOTIMPL; }
    STDMETHOD(Invoke)(DISPID id, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *r, EXCEPINFO *, UINT *) {
        if (!r) return S_OK;
        switch (id) {
        case DISPID_AMBIENT_USERMODE: r->vt = VT_BOOL; r->boolVal = VARIANT_TRUE; return S_OK;
        case DISPID_AMBIENT_UIDEAD: case DISPID_AMBIENT_SHOWHATCHING: case DISPID_AMBIENT_SHOWGRABHANDLES: r->vt = VT_BOOL; r->boolVal = VARIANT_FALSE; return S_OK;
        case DISPID_AMBIENT_BACKCOLOR: r->vt = VT_I4; r->lVal = 0; return S_OK;
        case DISPID_AMBIENT_LOCALEID: r->vt = VT_I4; r->lVal = (LONG)GetUserDefaultLCID(); return S_OK;
        }
        return DISP_E_MEMBERNOTFOUND;
    }
};

// ------------------------------------------------------------------ le contrôle vu par le moteur HTML
class PropsShockwave : public IPropertyBag {               // paramètres <PARAM> relus par Shockwave
public:
    std::map<std::wstring, std::wstring> v;
    STDMETHOD(QueryInterface)(REFIID r, void **p) { if (r == IID_IUnknown || r == IID_IPropertyBag) { *p = this; return S_OK; } *p = 0; return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }
    STDMETHOD(Read)(LPCOLESTR nom, VARIANT *var, IErrorLog *) {
        auto it = v.find(minus(nom)); if (it == v.end()) return E_INVALIDARG;
        VARTYPE voulu = var->vt; VariantClear(var); var->vt = VT_BSTR; var->bstrVal = SysAllocString(it->second.c_str());
        if (voulu != VT_EMPTY && voulu != VT_BSTR) VariantChangeType(var, var, 0, voulu);
        return S_OK;
    }
    STDMETHOD(Write)(LPCOLESTR, VARIANT *) { return S_OK; }
};
static const wchar_t *g_noms_params[] = { L"src", L"swRemote", L"swStretchStyle", L"swStretchHAlign", L"swStretchVAlign", L"bgColor", L"swURL",
    L"swText", L"swForeColor", L"swBackColor", L"swFrame", L"swColor", L"swName", L"swPassword", L"swBanner", L"swSound", L"swVolume",
    L"swPreloadTime", L"swAudio", L"swList", L"sw1", L"sw2", L"sw3", L"sw4", L"sw5", L"sw6", L"sw7", L"sw8", L"sw9", L"AutoStart", L"Sound",
    L"logo", L"progress", L"PowerMenuEnabled", L"swContextMenu" };

class HoteShockwave : public IOleObject, public IOleInPlaceObject, public IOleInPlaceActiveObject, public IPersistPropertyBag,
                      public IDispatch, public IOleControl {
public:
    LONG n = 1;
    CComPtr<IOleClientSite> site_html; CComPtr<IHTMLDocument2> doc;
    HWND fenetre = 0; SIZEL etendue = { 20160, 12224 };    // 763 × 462 pixels à 96 ppp (HIMETRIC)
    PropsShockwave props; SiteShockwave site; NavigateurDuCadre *nav = new NavigateurDuCadre;
    CComPtr<IDispatch> interieur;                           // le vrai contrôle (évaluations de script des pages)
    // FILM AGRANDI (pages zoomées) : Shockwave n'étire pas ses films dans notre hébergement (mesuré : ni « meet » ni « fill »
    // d'origine, ni taille d'affichage, ni redimensionnement après chargement ; sa fenêtre de dessin reste 763 × 462). Il
    // dessine donc à sa taille NATIVE dans une « scène » (fenêtre hors écran), recopiée agrandie à chaque image à la
    // place du film dans la page ; souris et clavier sont renvoyés à la scène en coordonnées natives.
    // (Vignette DWM essayée d'abord : acceptée par Windows, source et destination valides, mais NOIRE à l'écran sous le
    // moteur HTML — mesuré 2026-11-23. Copie : PrintWindow(PW_RENDERFULLCONTENT), qui lit aussi une fenêtre hors écran.)
    HWND scene = 0; int nat_w = 0, nat_h = 0; HWND cible_clavier = 0;
    HDC copie_dc = 0; HBITMAP copie_bmp = 0; HGDIOBJ copie_avant = 0; volatile LONG copie_attendue = 0;
    static std::vector<HoteShockwave *> &g_scenes() { static std::vector<HoteShockwave *> v = [] { std::vector<HoteShockwave *> x; x.reserve(4096); return x; }(); return v; }   // réservé : lu par le fil de cadence sans réallocation
    bool scene_visible() { return scene && fenetre && !gardien && IsWindowVisible(fenetre) && GetAncestor(fenetre, GA_ROOT) != fenetre; }
    void maj_vignette() {}
    // une image : la scène (taille native) recopiée dans la fenêtre du film (agrandie, lissée)
    void peindre(HDC dc) {
        if (!scene_visible()) return;
        if (!copie_dc) { HDC e = GetDC(0); copie_dc = CreateCompatibleDC(e); copie_bmp = CreateCompatibleBitmap(e, nat_w, nat_h); ReleaseDC(0, e); copie_avant = SelectObject(copie_dc, copie_bmp); }
        PrintWindow(scene, copie_dc, PW_CLIENTONLY | 2 /* PW_RENDERFULLCONTENT */);
        RECT c; GetClientRect(fenetre, &c);
        SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0);
        StretchBlt(dc, 0, 0, c.right, c.bottom, copie_dc, 0, 0, nat_w, nat_h, SRCCOPY);
    }
    // cadence des copies : un fil à part qui DESSINE lui-même (aucun message : des messages postés en continu affament
    // les minuteries de Windows, donc les setTimeout des pages — mesuré : la page vidéo n'enchaînait plus sur l'accueil)
    static void cadence() {
        static bool lance = false; if (lance) return; lance = true;
        CreateThread(0, 0, [](LPVOID) -> DWORD {
            for (;;) {
                Sleep(16);
                size_t n = g_scenes().size();
                for (size_t i = 0; i < n; i++) { auto *s = g_scenes()[i];
                    if (!s->fenetre || !s->scene || s->gardien || !IsWindow(s->fenetre)) continue;
                    HDC dc = GetDCEx(s->fenetre, 0, DCX_CACHE | DCX_CLIPSIBLINGS); if (dc) { s->peindre(dc); ReleaseDC(s->fenetre, dc); } }
            }
        }, 0, 0, 0);
    }
    // point de la fenêtre du film dans la page -> fenêtre de dessin de la scène + point dans celle-ci
    HWND sous(POINT &p) {
        RECT c; GetClientRect(fenetre, &c); if (c.right <= 0 || c.bottom <= 0) return 0;
        p.x = MulDiv(p.x, nat_w, c.right); p.y = MulDiv(p.y, nat_h, c.bottom);
        HWND cible = scene, e; POINT q = p;
        while ((e = ChildWindowFromPointEx(cible, q, CWP_SKIPINVISIBLE)) && e != cible) { MapWindowPoints(cible, e, &q, 1); cible = e; }
        p = q; return cible;
    }
    static bool carte_souris(POINT &p) {                   // écran (page) -> écran (scène)
        for (auto *s : g_scenes()) {
            if (!s->scene_visible()) continue;
            RECT r; GetWindowRect(s->fenetre, &r); if (!PtInRect(&r, p)) continue;
            POINT q = { MulDiv(p.x - r.left, s->nat_w, r.right - r.left), MulDiv(p.y - r.top, s->nat_h, r.bottom - r.top) };
            ClientToScreen(s->scene, &q); p = q; return true;
        }
        return false;
    }
    static HWND carte_fenetre(HWND h, bool vers_scene) {   // fenêtre du film dans la page <-> scène
        if (!h) return h;
        for (auto *s : g_scenes()) {
            if (!s->scene) continue;
            if (vers_scene && h == s->fenetre) return s->cible_clavier ? s->cible_clavier : s->scene;
            if (!vers_scene && (h == s->scene || IsChild(s->scene, h))) return s->fenetre;
        }
        return h;
    }
    ~HoteShockwave() { journal(L"[hôte Shockwave] détruit (%s)", film.c_str()); if (site.obj) site.obj->Close(OLECLOSE_NOSAVE); if (fenetre) DestroyWindow(fenetre); nav->Release(); }
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IOleObject) *p = (IOleObject *)this;
        else if (r == IID_IOleWindow || r == IID_IOleInPlaceObject) *p = (IOleInPlaceObject *)this;
        else if (r == IID_IOleInPlaceActiveObject) *p = (IOleInPlaceActiveObject *)this;
        else if (r == IID_IPersistPropertyBag || r == IID_IPersist) *p = (IPersistPropertyBag *)this;
        else if (r == IID_IDispatch) *p = (IDispatch *)this;
        else if (r == IID_IOleControl) *p = (IOleControl *)this;
        else { *p = 0; return E_NOINTERFACE; }
        AddRef(); return S_OK;
    }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&n); }
    STDMETHOD_(ULONG, Release)() { LONG r = InterlockedDecrement(&n); if (!r) delete this; return r; }
    // IPersistPropertyBag : les <PARAM> de la page
    STDMETHOD(GetClassID)(CLSID *c) { *c = CLSID_SWCtl; return S_OK; }
    STDMETHOD(InitNew)() { return S_OK; }
    STDMETHOD(Load)(IPropertyBag *b, IErrorLog *e) {
        for (auto nm : g_noms_params) { CComVariant v; if (SUCCEEDED(b->Read(nm, &v, e)) && SUCCEEDED(v.ChangeType(VT_BSTR)) && v.bstrVal) props.v[minus(nm)] = v.bstrVal; }
        std::wstring l; for (auto &kv : props.v) l += kv.first + L"=" + kv.second + L" ; ";
        journal(L"[hôte Shockwave] paramètres : %s", l.c_str());
        return S_OK;
    }
    STDMETHOD(Save)(IPropertyBag *, BOOL, BOOL) { return S_OK; }
    // IOleObject
    STDMETHOD(SetClientSite)(IOleClientSite *s) {
        if (!s) journal(L"[hôte Shockwave] détaché de sa page (%s)", film.c_str());
        site_html = s; doc.Release();
        if (s) { CComPtr<IOleContainer> c; if (SUCCEEDED(s->GetContainer(&c)) && c) c->QueryInterface(IID_IHTMLDocument2, (void **)&doc); }
        nav->doc = doc; site.nav = nav;
        if (doc) { site.page = nav->adresse(); journal(L"[hôte Shockwave] page : %s", site.page.c_str()); }
        return S_OK;
    }
    STDMETHOD(GetClientSite)(IOleClientSite **s) { *s = site_html; if (*s) (*s)->AddRef(); return S_OK; }
    STDMETHOD(SetHostNames)(LPCOLESTR, LPCOLESTR) { return S_OK; }
    STDMETHOD(Close)(DWORD) { journal(L"[hôte Shockwave] fermé (%s)", film.c_str()); InPlaceDeactivate(); return S_OK; }
    STDMETHOD(SetMoniker)(DWORD, IMoniker *) { return E_NOTIMPL; }
    STDMETHOD(GetMoniker)(DWORD, DWORD, IMoniker **m) { *m = 0; return E_NOTIMPL; }
    STDMETHOD(InitFromData)(IDataObject *, BOOL, DWORD) { return E_NOTIMPL; }
    STDMETHOD(GetClipboardData)(DWORD, IDataObject **d) { *d = 0; return E_NOTIMPL; }
    STDMETHOD(DoVerb)(LONG verbe, LPMSG, IOleClientSite *s, LONG, HWND parent, LPCRECT r) {
        if (verbe == OLEIVERB_INPLACEACTIVATE || verbe == OLEIVERB_SHOW || verbe == OLEIVERB_UIACTIVATE || verbe == OLEIVERB_PRIMARY) return activer(parent, r);
        return S_OK;
    }
    STDMETHOD(EnumVerbs)(IEnumOLEVERB **e) { *e = 0; return E_NOTIMPL; }
    STDMETHOD(Update)() { return S_OK; } STDMETHOD(IsUpToDate)() { return S_OK; }
    STDMETHOD(GetUserClassID)(CLSID *c) { *c = CLSID_SWCtl; return S_OK; }
    STDMETHOD(GetUserType)(DWORD, LPOLESTR *t) { *t = 0; return E_NOTIMPL; }
    STDMETHOD(SetExtent)(DWORD, SIZEL *s) { if (s) etendue = *s; return S_OK; }
    STDMETHOD(GetExtent)(DWORD, SIZEL *s) { *s = etendue; return S_OK; }
    STDMETHOD(Advise)(IAdviseSink *, DWORD *c) { *c = 1; return S_OK; } STDMETHOD(Unadvise)(DWORD) { return S_OK; }
    STDMETHOD(EnumAdvise)(IEnumSTATDATA **e) { *e = 0; return E_NOTIMPL; }
    STDMETHOD(GetMiscStatus)(DWORD, DWORD *s) { *s = OLEMISC_RECOMPOSEONRESIZE | OLEMISC_CANTLINKINSIDE | OLEMISC_INSIDEOUT | OLEMISC_ACTIVATEWHENVISIBLE | OLEMISC_SETCLIENTSITEFIRST; return S_OK; }
    STDMETHOD(SetColorScheme)(LOGPALETTE *) { return E_NOTIMPL; }
    // IOleWindow / IOleInPlaceObject / IOleInPlaceActiveObject
    STDMETHOD(GetWindow)(HWND *h) { *h = fenetre; return fenetre ? S_OK : E_FAIL; }
    STDMETHOD(ContextSensitiveHelp)(BOOL) { return E_NOTIMPL; }
    // LE GARDIEN : quand le dernier film se ferme, Shockwave arrête son moteur, et cet arrêt se termine en différé ; un film
    // créé dans la foulée (changement de page) ne démarre alors pas (mesuré : 1 réussite sur 10 ; 4 sur 4 avec l'ancien
    // film conservé). Le film de la page quittée est donc arrêté, caché et GARDÉ ; c'est le gardien précédent qui est
    // fermé. Il reste ainsi toujours un film vivant, et le moteur ne s'arrête qu'à la sortie du lecteur.
    bool gardien = false, liberer = false;
    // Les films des pages quittées ne sont JAMAIS fermés pendant la session : mesuré, fermer un film (même au calme, même
    // pas le premier) casse parfois le chargeur de Shockwave pour TOUS les films suivants, selon le film fermé. Garder
    // coûte ~15 Mo par page visitée (306 Mo après 15 pages) ; le lecteur est compilé « large address aware » (4 Go).
    // LECTEUR_SW_CALME=<ms> rétablit la fermeture au calme, pour mesurer seulement.
    static std::vector<HoteShockwave *> &g_gardiens() { static std::vector<HoteShockwave *> v; return v; }
    static DWORD &g_dernier_demarrage() { static DWORD t = 0; return t; }
    static HoteShockwave *&g_premier() { static HoteShockwave *p = nullptr; return p; }   // MESURE : jamais fermé (LECTEUR_SW_PREMIER=1)
    static void menage_gardiens() {
        auto &v = g_gardiens();
        static DWORD calme = 0; if (!calme) { wchar_t e[16] = L""; GetEnvironmentVariableW(L"LECTEUR_SW_CALME", e, 16); calme = e[0] ? (DWORD)_wtoi(e) : 0xFFFFFFFF; }   // par défaut : JAMAIS (voir plus haut)
        if (v.size() <= 1 || GetTickCount() - g_dernier_demarrage() < calme) return;
        std::vector<HoteShockwave *> anciens(v.begin(), v.end() - 1); v.erase(v.begin(), v.end() - 1);
        for (auto *h : anciens) { journal(L"[hôte Shockwave] ancien film fermé au calme (%s)", h->film.c_str()); h->fermer_vraiment(); }
    }
    static void minuterie_menage() {                   // une fenêtre-message privée, réveillée chaque seconde
        static HWND w = 0; if (w) return;
        WNDCLASSW wc = {}; wc.lpfnWndProc = [](HWND h, UINT m, WPARAM a, LPARAM b) -> LRESULT { if (m == WM_TIMER) { menage_gardiens(); return 0; } return DefWindowProcW(h, m, a, b); };
        wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"MenageShockwave"; RegisterClassW(&wc);
        w = CreateWindowExW(0, L"MenageShockwave", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, wc.hInstance, 0); SetTimer(w, 1, 1000, 0);
    }
    void fermer_vraiment() { liberer = true; gardien = false; InPlaceDeactivate(); Release(); }
    STDMETHOD(InPlaceDeactivate)() {
        if (site.obj && !gardien && !liberer) {
            gardien = true; AddRef();
            if (interieur) { LPOLESTR nm = (LPOLESTR)L"Stop"; DISPID id; DISPPARAMS dp = {}; if (SUCCEEDED(interieur->GetIDsOfNames(IID_NULL, &nm, 1, 0, &id))) interieur->Invoke(id, IID_NULL, 0, DISPATCH_METHOD, &dp, 0, 0, 0); }
            if (scene) ShowWindow(scene, SW_HIDE);
            if (fenetre) { ShowWindow(fenetre, SW_HIDE); SetParent(fenetre, HWND_MESSAGE); }
            journal(L"[hôte Shockwave] film arrêté, gardé jusqu'au prochain changement de page (%s)", film.c_str());
            CComQIPtr<IOleInPlaceSite> ips(site_html); if (ips) ips->OnInPlaceDeactivate();
            { wchar_t e[4] = L""; GetEnvironmentVariableW(L"LECTEUR_SW_PREMIER", e, 4);
              if (e[0] == L'1' && this == g_premier()) journal(L"[hôte Shockwave] premier film gardé jusqu'à la fin (%s)", film.c_str());
              else { g_gardiens().push_back(this); minuterie_menage(); } }
            return S_OK;
        }
        if (gardien) return S_OK;
        if (site.obj) {                                   // fermeture dans l'ordre d'OLE : arrêt du film, désactivation, fermeture, site
            if (interieur) { LPOLESTR nm = (LPOLESTR)L"Stop"; DISPID id; DISPPARAMS dp = {}; if (SUCCEEDED(interieur->GetIDsOfNames(IID_NULL, &nm, 1, 0, &id))) interieur->Invoke(id, IID_NULL, 0, DISPATCH_METHOD, &dp, 0, 0, 0); }
            if (site.ip) site.ip->InPlaceDeactivate();
            site.obj->Close(OLECLOSE_NOSAVE); site.obj->SetClientSite(0);
            interieur.Release(); site.ip.Release(); site.obj.Release();
            journal(L"[hôte Shockwave] film arrêté et fermé (%s)", film.c_str());
        }
        if (fenetre) { DestroyWindow(fenetre); fenetre = 0; }
        actif = false;
        CComQIPtr<IOleInPlaceSite> ips(site_html); if (ips) ips->OnInPlaceDeactivate();
        return S_OK;
    }
    STDMETHOD(UIDeactivate)() { return S_OK; }
    STDMETHOD(SetObjectRects)(LPCRECT pos, LPCRECT) {
        journal(L"[hôte Shockwave] rectangle (%ld,%ld)-(%ld,%ld)", pos->left, pos->top, pos->right, pos->bottom);
        if (fenetre) MoveWindow(fenetre, pos->left, pos->top, pos->right - pos->left, pos->bottom - pos->top, TRUE);
        if (scene) { maj_vignette(); return S_OK; }      // la scène garde la taille native du film
        if (site.ip) { RECT r = { 0, 0, pos->right - pos->left, pos->bottom - pos->top }; site.ip->SetObjectRects(&r, &r); }
        return S_OK;
    }
    STDMETHOD(ReactivateAndUndo)() { return E_NOTIMPL; }
    STDMETHOD(TranslateAccelerator)(LPMSG) { return S_FALSE; }
    STDMETHOD(OnFrameWindowActivate)(BOOL) { return S_OK; } STDMETHOD(OnDocWindowActivate)(BOOL) { return S_OK; }
    STDMETHOD(ResizeBorder)(LPCRECT, IOleInPlaceUIWindow *, BOOL) { return S_OK; } STDMETHOD(EnableModeless)(BOOL) { return S_OK; }
    // IOleControl
    STDMETHOD(GetControlInfo)(CONTROLINFO *ci) { ci->cb = sizeof(*ci); ci->hAccel = 0; ci->cAccel = 0; ci->dwFlags = 0; return S_OK; }
    STDMETHOD(OnMnemonic)(MSG *) { return S_OK; } STDMETHOD(OnAmbientPropertyChange)(DISPID) { return S_OK; } STDMETHOD(FreezeEvents)(BOOL) { return S_OK; }
    // IDispatch : relayé au vrai contrôle (swObj.evalScript(…), etc.)
    // Objet créé par SCRIPT (CreateObject("SWCtl.SWCtl"), sans page ni affichage) : les pages s'en servent pour demander la
    // version de Shockwave (HP5 : ShockwaveVersion("") ≥ 10.1, sinon page « installez Shockwave »). Il est alors relayé à un
    // vrai contrôle créé sans film, gardé jusqu'à la fin du lecteur comme tous les films (voir plus haut).
    IDispatch *cible() {
        if (!interieur && !site_html && !actif) {
            static std::vector<CComPtr<IUnknown>> gardes;
            CComPtr<IClassFactory> fab; CComPtr<IUnknown> u;
            HRESULT h = servir(CLSID_SWCtl_REEL, IID_IClassFactory, (void **)&fab, false);
            if (SUCCEEDED(h)) h = fab->CreateInstance(0, IID_IUnknown, (void **)&u);
            if (SUCCEEDED(h)) { u->QueryInterface(IID_IDispatch, (void **)&interieur); gardes.push_back(u); }
            journal(L"[hôte Shockwave] objet de script (sans page) : vrai contrôle sans film -> 0x%08X", h);
        }
        return interieur;
    }
    STDMETHOD(GetTypeInfoCount)(UINT *c) { if (cible()) return interieur->GetTypeInfoCount(c); *c = 0; return S_OK; }
    STDMETHOD(GetTypeInfo)(UINT i, LCID l, ITypeInfo **t) { if (cible()) return interieur->GetTypeInfo(i, l, t); *t = 0; return E_NOTIMPL; }
    // OBJET D'UNE PAGE appelé par son script AVANT que le vrai film existe (le moteur HTML ne l'active qu'après le script
    // de fin de page, et notre création est différée d'un tour) : sous Internet Explorer, le contrôle Shockwave existait
    // dès l'analyse de la balise et répondait déjà, sans effet tant que son film n'était pas chargé. Les pages s'en
    // servent (HP2 : PageLangSet → narCheck → micCheck → swObj.evalScript « microphone off ») ; l'erreur « L'objet ne
    // gère pas evalScript » interrompait le script de la page — mesuré 2026-12-06 : les sous-pages de HP2 (économiseur,
    // puzzles, impressions, chronologie) ne posaient plus fLevel/vmPath et « Menu principal » menait à une page
    // introuvable. Désormais : les NOMS sont reconnus par un vrai contrôle TÉMOIN sans film (mêmes numéros que le
    // futur film, même classe) et l'appel est accepté sans effet, comme un film pas encore chargé.
    static IDispatch *temoin() {
        static CComPtr<IDispatch> t; static bool essaye = false; static std::vector<CComPtr<IUnknown>> gardes;
        if (!essaye) {
            essaye = true; CComPtr<IClassFactory> fab; CComPtr<IUnknown> u;
            HRESULT h = servir(CLSID_SWCtl_REEL, IID_IClassFactory, (void **)&fab, false);
            if (SUCCEEDED(h)) h = fab->CreateInstance(0, IID_IUnknown, (void **)&u);
            if (SUCCEEDED(h)) { u->QueryInterface(IID_IDispatch, (void **)&t); gardes.push_back(u); }
            journal(L"[hôte Shockwave] contrôle témoin (noms des appels faits avant le film) -> 0x%08X", h);
        }
        return t;
    }
    STDMETHOD(GetIDsOfNames)(REFIID r, LPOLESTR *ns, UINT c, LCID l, DISPID *ids) {
        if (cible()) return interieur->GetIDsOfNames(r, ns, c, l, ids);
        if (site_html && temoin()) return temoin()->GetIDsOfNames(r, ns, c, l, ids);
        return DISP_E_UNKNOWNNAME;
    }
    STDMETHOD(Invoke)(DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *ae) {
        if (!cible() && site_html && id >= 0) {   // (numéros négatifs = propriétés que le moteur HTML demande : comme avant)
            journal(L"[page → Shockwave] appel %ld avant le film (%s) : sans effet, comme un film pas encore chargé", id,
                    dp && dp->cArgs && dp->rgvarg[dp->cArgs - 1].vt == VT_BSTR ? dp->rgvarg[dp->cArgs - 1].bstrVal : L"");
            if (res) VariantInit(res);
            return S_OK;
        }
        if (!cible()) return DISP_E_MEMBERNOTFOUND;
        HRESULT h = interieur->Invoke(id, r, l, f, dp, res, ei, ae);
        if (dp && dp->cArgs && dp->rgvarg[dp->cArgs - 1].vt == VT_BSTR) journal(L"[page → Shockwave] appel %ld (%s) -> 0x%08X", id, dp->rgvarg[dp->cArgs - 1].bstrVal, h);
        if (!site_html && res && SUCCEEDED(h)) { CComVariant v; if (SUCCEEDED(v.ChangeType(VT_BSTR, res)) && v.bstrVal) journal(L"[hôte Shockwave] objet de script : appel %ld -> « %s »", id, v.bstrVal); }
        return h;
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        if (m == WM_TIMER && w == 1) { KillTimer(h, 1); auto *s = (HoteShockwave *)GetWindowLongPtrW(h, GWLP_USERDATA); if (s) s->demarrer(); return 0; }
        auto *s = (HoteShockwave *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (s && s->scene) {                             // film agrandi : la page reçoit, la scène joue
            if (m == WM_PAINT) { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }   // le fil de cadence repeint
            if (m == WM_ERASEBKGND) return 1;
            if ((m >= WM_MOUSEFIRST && m <= WM_MOUSELAST && m != WM_MOUSEWHEEL && m != WM_MOUSEHWHEEL) && m != WM_RBUTTONDOWN && m != WM_RBUTTONUP && m != WM_RBUTTONDBLCLK) {
                POINT p = { (short)LOWORD(l), (short)HIWORD(l) }; HWND c = s->sous(p); if (!c) return 0;
                if (m == WM_LBUTTONDOWN) { SetFocus(h); SetCapture(h); } else if (m == WM_LBUTTONUP && GetCapture() == h) ReleaseCapture();
                s->cible_clavier = c; PostMessageW(c, m, w, MAKELPARAM(p.x, p.y)); return 0;
            }
            if (m == WM_MOUSEWHEEL) { POINT p = { (short)LOWORD(l), (short)HIWORD(l) }; carte_souris(p); HWND c = WindowFromPoint(p); PostMessageW(c && IsChild(s->scene, c) ? c : s->scene, m, w, MAKELPARAM(p.x, p.y)); return 0; }
            if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT) {
                POINT p; GetCursorPos(&p); ScreenToClient(h, &p); HWND c = s->sous(p);
                if (c && SendMessageW(c, WM_SETCURSOR, (WPARAM)c, l)) return TRUE;
            }
            if ((m >= WM_KEYFIRST && m <= WM_KEYLAST) && s->cible_clavier) { PostMessageW(s->cible_clavier, m, w, l); return 0; }
            if (m == WM_SIZE) return 0;
        }
        if (m == WM_SIZE) { if (s && s->site.ip) { RECT r = { 0, 0, LOWORD(l), HIWORD(l) }; s->site.ip->SetObjectRects(&r, &r); } }
        if (m == WM_ERASEBKGND) { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; }
        return DefWindowProcW(h, m, w, l);
    }
    // Le vrai Shockwave est créé un instant APRÈS l'activation, une fois la boucle de messages repassée : mesuré, un
    // Shockwave créé dans la foulée de la fermeture du précédent (changement de page) ne démarre pas son film — la
    // fermeture de l'ancien se termine par des messages différés. Les appels de la page avant ce moment échouent, comme
    // dans Internet Explorer quand le film n'était pas encore chargé.
    std::wstring film; bool actif = false;
    HRESULT activer(HWND parent, LPCRECT r) {
        if (actif) return S_OK;
        CComQIPtr<IOleInPlaceSite> ips(site_html);
        if (ips) { if (ips->CanInPlaceActivate() != S_OK) return E_FAIL; ips->OnInPlaceActivate(); }
        HWND p = parent; if (!p && ips) ips->GetWindow(&p);
        static bool classe = false;
        if (!classe) { WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"HoteShockwave"; wc.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&wc); classe = true; }
        RECT rr = r ? *r : RECT{ 0, 0, 763, 462 }; journal(L"[hôte Shockwave] activation dans (%ld,%ld)-(%ld,%ld)", rr.left, rr.top, rr.right, rr.bottom);
        fenetre = CreateWindowExW(0, L"HoteShockwave", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, rr.left, rr.top, rr.right - rr.left, rr.bottom - rr.top, p, 0, GetModuleHandleW(0), 0);
        SetWindowLongPtrW(fenetre, GWLP_USERDATA, (LONG_PTR)this);
        site.w = fenetre; nav->fenetre = fenetre;
        { wchar_t v[4] = L""; GetEnvironmentVariableW(L"LECTEUR_SW_NAVIGATEUR", v, 4); site.offrir_navigateur = v[0] == L'1'; }   // mesure seulement
        // le film : adresse relative à la page (comme le navigateur la résolvait)
        film = props.v.count(L"src") ? props.v[L"src"] : L"";
        wchar_t abs[4096]; DWORD na = 4096;
        if (!film.empty() && SUCCEEDED(UrlCombineW(site.page.c_str(), film.c_str(), abs, &na, 0))) film = abs;
        wchar_t chemin[4096]; DWORD nc = 4096; if (!_wcsnicmp(film.c_str(), L"file:", 5) && SUCCEEDED(PathCreateFromUrlW(film.c_str(), chemin, &nc, 0))) film = chemin;
        journal(L"[hôte Shockwave] film : %s", film.c_str());
        actif = true; g_dernier_demarrage() = GetTickCount();   // un film va charger : pas de fermeture pendant ce temps
        { wchar_t v[8] = L""; GetEnvironmentVariableW(L"LECTEUR_SW_DELAI", v, 8); SetTimer(fenetre, 1, v[0] ? _wtoi(v) : 50, 0); }   // création du vrai Shockwave au prochain tour
        return S_OK;
    }
    void demarrer() {
        g_dernier_demarrage() = GetTickCount(); if (!g_premier()) g_premier() = this;
        { PROCESS_MEMORY_COUNTERS_EX pm = { sizeof(pm) }; K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&pm, sizeof(pm));
          journal(L"[hôte Shockwave] mémoire du lecteur : %u Mo privés, %u Mo en travail", (unsigned)(pm.PrivateUsage >> 20), (unsigned)(pm.WorkingSetSize >> 20)); }
        if (site.obj || !fenetre) return;
        CComPtr<IClassFactory> fab; HRESULT h = servir(CLSID_SWCtl_REEL, IID_IClassFactory, (void **)&fab, false);   // le vrai, pas notre imitation
        if (SUCCEEDED(h)) h = fab->CreateInstance(0, IID_IOleObject, (void **)&site.obj);
        journal(L"[hôte Shockwave] contrôle réel -> 0x%08X", h); if (FAILED(h)) return;
        site.obj->SetClientSite(&site);
        props.v[L"src"] = film;
        CComQIPtr<IPersistPropertyBag> ppb(site.obj); if (ppb) ppb->Load(&props, 0);
        site.obj->QueryInterface(IID_IDispatch, (void **)&interieur);
        RECT rc; GetClientRect(fenetre, &rc);
        if (g_facteur_pages != 1.0) creer_scene(rc);
        if (scene) rc = { 0, 0, nat_w, nat_h };
        h = site.obj->DoVerb(OLEIVERB_INPLACEACTIVATE, 0, &site, 0, scene ? scene : fenetre, &rc); journal(L"[hôte Shockwave] activation -> 0x%08X", h);
        site.obj->QueryInterface(IID_IOleInPlaceObject, (void **)&site.ip); if (site.ip) site.ip->SetObjectRects(&rc, &rc);
        if (interieur) {                                                  // comme le banc : SRC puis Play
            auto poser = [&](const wchar_t *nom, const std::wstring &val) { LPOLESTR nm = (LPOLESTR)nom; DISPID id; if (FAILED(interieur->GetIDsOfNames(IID_NULL, &nm, 1, 0, &id))) return;
                CComVariant v(val.c_str()); DISPID put = DISPID_PROPERTYPUT; DISPPARAMS dp = { &v, &put, 1, 1 }; interieur->Invoke(id, IID_NULL, 0, DISPATCH_PROPERTYPUT, &dp, 0, 0, 0); };
            for (auto &kv : props.v) if (kv.first != L"src") poser(kv.first.c_str(), kv.second);
            poser(L"SRC", film);
            LPOLESTR nm = (LPOLESTR)L"Play"; DISPID id; DISPPARAMS dp = {};
            if (SUCCEEDED(interieur->GetIDsOfNames(IID_NULL, &nm, 1, 0, &id))) interieur->Invoke(id, IID_NULL, 0, DISPATCH_METHOD, &dp, 0, 0, 0);
        }
    }
    // taille native = largeur/hauteur de l'<object> dans la page (le moteur HTML donne le rectangle agrandi)
    int attribut(const wchar_t *nom) {
        CComQIPtr<IOleControlSite> cs(site_html); CComPtr<IDispatch> ext; if (!cs || FAILED(cs->GetExtendedControl(&ext)) || !ext) return 0;
        LPOLESTR nm = (LPOLESTR)nom; DISPID id; if (FAILED(ext->GetIDsOfNames(IID_NULL, &nm, 1, 0, &id))) return 0;
        DISPPARAMS dp = {}; CComVariant v; if (FAILED(ext->Invoke(id, IID_NULL, 0, DISPATCH_PROPERTYGET, &dp, &v, 0, 0)) || FAILED(v.ChangeType(VT_I4))) return 0;
        return v.lVal;
    }
    void creer_scene(const RECT &rc) {
        nat_w = attribut(L"width"); nat_h = attribut(L"height");
        if (nat_w <= 0 || nat_h <= 0) { nat_w = (int)(rc.right / g_facteur_pages + 0.5); nat_h = (int)(rc.bottom / g_facteur_pages + 0.5); }
        static bool classe = false;
        if (!classe) { WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"SceneShockwave"; wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&wc); classe = true; }
        HWND racine = GetAncestor(fenetre, GA_ROOT);
        int x = GetSystemMetrics(SM_XVIRTUALSCREEN) - nat_w - 64, y = GetSystemMetrics(SM_YVIRTUALSCREEN);   // hors de tous les écrans
        { wchar_t e[4] = L""; GetEnvironmentVariableW(L"LECTEUR_SCENE_VISIBLE", e, 4); if (e[0] == L'1') { x = 1300; y = 0; } }   // MESURE : scène à l'écran
        scene = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"SceneShockwave", L"", WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN, x, y, nat_w, nat_h, racine, 0, GetModuleHandleW(0), 0);
        site.w = scene; g_scenes().push_back(this); g_carte_souris = carte_souris; g_carte_fenetre = carte_fenetre;
        cadence();
        journal(L"[hôte Shockwave] film agrandi : scène native %d × %d, recopiée en %ld × %ld", nat_w, nat_h, rc.right, rc.bottom);
    }
    static const CLSID CLSID_SWCtl_REEL;
};
const CLSID HoteShockwave::CLSID_SWCtl_REEL = CLSID_SWCtl;   // servi par SwDir.dll (classes_com.txt)
static IUnknown *creer_hote_shockwave() { return (IOleObject *)new HoteShockwave; }
