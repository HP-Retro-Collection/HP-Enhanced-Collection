// lecteur_interactual.exe — le lecteur des DVD-ROM InterActual (2002-2007) de l'« émulateur spécial DVD » (HPEC,
// 2026-11-22). Il ouvre les pages D'ORIGINE du disque, NON modifiées, dans le moteur HTML d'Internet Explorer fourni par
// Windows (celui pour lequel elles ont été écrites : cadres, JavaScript, VBScript, ActiveX), et leur fournit les
// contrôles ActiveX attendus SANS rien installer :
//  - Shockwave (SWCtl) et le testeur de QuickTime : servis depuis nos dossiers extraits des installateurs officiels
//    (classes relevées par classes_com.ps1), isolés par isolation.h (registre virtuel, fichiers redirigés) ;
//  - le lecteur InterActual (vidéo du DVD) et OneVoice (commande vocale) : IMITÉS (« objets souples ») ;
//  - les événements des contrôles (<SCRIPT FOR=… EVENT=…>) sont distribués comme le faisait Internet Explorer ;
//  - RIEN ne sort vers Internet : toute navigation hors du disque est refusée et consignée.
// 32 bits obligatoire (Shockwave n'existe qu'en 32 bits). Construction : batir_lecteur.bat (MSVC 2022, x86).
// Usage : lecteur_interactual.exe <dossier Shockwave extrait> <page de départ du disque> --disque=<racine du disque>
//         [--quicktime=…] [--aas=…] [--correctifs=<table des pages corrigées>] [--langue=fr] [--dessus] [--image=f.bmp,ms] [--clic=x,y,ms] [--clicdroit=x,y,ms] [--survol=x,y,ms] [--script=ms,code]
//         [--video=<video_dvd.exe> --vlc=<dossier de VLC> --iso=<image du DVD> --correctifs-video=<fichier>] : VIDÉO DU DVD (2026-11-28)
#include <cmath>
#include <algorithm>
#include <set>
#include "isolation.h"
#include <exdisp.h>
#include <exdispid.h>
#include <mshtml.h>
#include <mshtmhst.h>
#include <mshtmdid.h>
#include "hote_shockwave.h"
#include "voix.h"

static bool g_hors_ligne = true;                   // mode hors ligne de WinInet + du navigateur (diagnostic : LECTEUR_EN_LIGNE=1)
static std::wstring g_disque;                       // racine du disque (dossier)
static HWND g_fenetre;
static RECT g_zone = { 0, 0, 800, 600 };          // rectangle des pages dans la fenêtre (agrandi, centré)
// taille LOGIQUE des pages : celle que chaque page demande au lecteur d'origine (<meta name="window_width"/"window_height"> :
// 764 × 500 pour les bonus, 763 × 432 pour la page vidéo) — le lecteur InterActual redimensionnait sa fenêtre page par page.
// 800 × 600 tant qu'aucune page n'a parlé, et toujours en mode --fenetre (essais)
static int g_log_w = 800, g_log_h = 600; static bool g_taille_des_pages = false;
static bool g_plein_ecran = false;
static CComPtr<IWebBrowser2> g_nav;

// ================================================================== objets souples : imitations des contrôles disparus
// Toute propriété peut être lue ou écrite (gardée en mémoire) ; toute méthode répond. Certains noms ont un comportement.
class ObjetSouple : public IDispatch {
public:
    std::wstring nom_classe, clsid; LONG n = 1;
    std::vector<std::wstring> noms;                  // DISPID = indice + 1
    std::map<std::wstring, CComVariant> valeurs;     // propriétés écrites par les pages
    std::map<std::wstring, std::function<CComVariant(DISPPARAMS *)>> comportements;   // nom (minuscules) -> réponse
    std::map<std::wstring, std::function<void(const VARIANT &)>> sur_ecriture;          // propriété écrite -> réaction
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IDispatch) { *p = (IDispatch *)this; AddRef(); return S_OK; }
        *p = 0; static std::set<std::wstring> vues; if (vues.insert(nom_classe + guid(r)).second) journal(L"[%s] interface non fournie %s (consigné une fois)", nom_classe.c_str(), guid(r).c_str()); return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&n); }
    STDMETHOD_(ULONG, Release)() { LONG r = InterlockedDecrement(&n); if (!r) delete this; return r; }
    STDMETHOD(GetTypeInfoCount)(UINT *c) { *c = 0; return S_OK; }
    STDMETHOD(GetTypeInfo)(UINT, LCID, ITypeInfo **t) { *t = 0; return E_NOTIMPL; }
    STDMETHOD(GetIDsOfNames)(REFIID, LPOLESTR *ns, UINT c, LCID, DISPID *ids) {
        for (UINT k = 0; k < c; k++) {
            std::wstring m = minus(ns[k]); size_t i = 0;
            for (; i < noms.size(); i++) if (noms[i] == m) break;
            if (i == noms.size()) noms.push_back(m);
            ids[k] = (DISPID)(i + 1);
        }
        return S_OK;
    }
    STDMETHOD(Invoke)(DISPID id, REFIID, LCID, WORD f, DISPPARAMS *dp, VARIANT *r, EXCEPINFO *, UINT *) {
        if (id < 1 || id > (DISPID)noms.size()) { if (r) VariantInit(r); return id == DISPID_VALUE ? S_OK : DISP_E_MEMBERNOTFOUND; }
        const std::wstring &m = noms[id - 1];
        if (f & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) {
            if (dp && dp->cArgs) { valeurs[m] = dp->rgvarg[0]; CComVariant t; t.ChangeType(VT_BSTR, &dp->rgvarg[0]); journal(L"[%s] %s = %s", nom_classe.c_str(), m.c_str(), t.vt == VT_BSTR ? t.bstrVal : L"?");
                auto s = sur_ecriture.find(m); if (s != sur_ecriture.end()) s->second(dp->rgvarg[0]); }
            return S_OK;
        }
        CComVariant v;
        auto c = comportements.find(m);
        if (c != comportements.end()) v = c->second(dp);
        else { auto x = valeurs.find(m); if (x != valeurs.end()) v = x->second; }
        std::wstring a; if (dp) for (int k = (int)dp->cArgs - 1; k >= 0; k--) { CComVariant t; t.ChangeType(VT_BSTR, &dp->rgvarg[k]); a += (a.empty() ? L"" : L", ") + std::wstring(t.vt == VT_BSTR ? t.bstrVal : L"?"); }
        journal(L"[%s] %s(%s)%s", nom_classe.c_str(), m.c_str(), a.c_str(), c != comportements.end() ? L" (comportement)" : L"");
        if (r) v.Detach(r);
        return S_OK;
    }
};

// ================================================================== événements des contrôles, comme Internet Explorer
// IE reliait <SCRIPT FOR="id" EVENT="Nom(a,b)">…</SCRIPT> à l'événement « Nom » du contrôle d'identifiant « id ». On fait de
// même dans chaque cadre : pour chaque <OBJECT> de cette classe, on exécute le corps de ses scripts FOR/EVENT avec les
// arguments de l'événement.
static void executer_dans(IHTMLWindow2 *w, const std::wstring &code) {
    CComBSTR c(code.c_str()), l(L"JScript"); CComVariant r;
    HRESULT h = w->execScript(c, l, &r); if (FAILED(h)) journal(L"[script] échec 0x%08X : %s", h, code.substr(0, 200).c_str());
}
static void pour_chaque_cadre(IHTMLWindow2 *w, const std::function<void(IHTMLWindow2 *)> &f) {
    if (!w) return; f(w);
    CComPtr<IHTMLFramesCollection2> fr; if (FAILED(w->get_frames(&fr)) || !fr) return;
    long n = 0; fr->get_length(&n);
    for (long i = 0; i < n; i++) {
        CComVariant idx(i), x; if (FAILED(fr->item(&idx, &x)) || x.vt != VT_DISPATCH || !x.pdispVal) continue;
        CComQIPtr<IHTMLWindow2> e(x.pdispVal); pour_chaque_cadre(e, f);
    }
}
static CComPtr<IHTMLWindow2> fenetre_haute() {
    CComPtr<IDispatch> d; if (!g_nav || FAILED(g_nav->get_Document(&d)) || !d) return nullptr;
    CComQIPtr<IHTMLDocument2> doc(d); CComPtr<IHTMLWindow2> w; if (doc) doc->get_parentWindow(&w); return w;
}
// LIENS SORTANTS DÉSACTIVÉS (HPEC, 2026-12-06 : « que les liens vers une adresse web, périmée ou pas, soient
// désactivés », plus de culs-de-sac). Modèle commun des DVD-ROM InterActual (HP2 à HP5, mesuré dans leurs scripts) :
// un lien vers Internet (GoLink → top.vari.smartGo = 2, adresse redirect.interactual.com) ou vers un programme
// d'installation (démo EA : smartGo = 1) fait d'abord passer la page des bonus sur « splash_x.htm » (« Cliquez pour
// revenir au début »), qui ouvre ensuite le site ou le programme. Hors ligne, il ne restait que cet écran : un
// cul-de-sac. Le départ vers splash_x.htm demandé par un tel lien est donc ANNULÉ (la page reste où elle était,
// le film continue) et la demande est effacée (smartGo, PageCheck : sinon windowClose() fermerait une fenêtre
// jamais ouverte). Le « splash_x » ordinaire (smartGo = 0 : fin d'une vidéo, retour au début) n'est pas touché.
static CComPtr<IHTMLWindow2> cadre_nomme(IHTMLWindow2 *w, const wchar_t *nom) {
    CComPtr<IHTMLFramesCollection2> fr; if (!w || FAILED(w->get_frames(&fr)) || !fr) return nullptr;
    CComVariant n(nom), x; if (FAILED(fr->item(&n, &x)) || x.vt != VT_DISPATCH || !x.pdispVal) return nullptr;
    CComQIPtr<IHTMLWindow2> e(x.pdispVal); return CComPtr<IHTMLWindow2>(e);
}
static bool lien_sortant_annule(const std::wstring &chemin) {
    const wchar_t *f = PathFindFileNameW(chemin.c_str()); if (!f || _wcsicmp(f, L"splash_x.htm")) return false;
    auto vari = cadre_nomme(fenetre_haute(), L"vari"); if (!vari) return false;
    CComQIPtr<IDispatchEx> dx(vari); if (!dx) return false;
    DISPID id; CComBSTR nom(L"smartGo"); if (FAILED(dx->GetDispID(nom, fdexNameCaseSensitive, &id))) return false;
    CComVariant v; DISPPARAMS dp = {}; if (FAILED(dx->InvokeEx(id, 0, DISPATCH_PROPERTYGET, &dp, &v, 0, 0)) || FAILED(v.ChangeType(VT_I4))) return false;
    if (v.lVal != 1 && v.lVal != 2) return false;
    executer_dans(vari, L"smartGo=0;PageCheck=0;");
    journal(L"[lien] %s désactivé : la page reste où elle était (%s)", v.lVal == 2 ? L"lien vers Internet" : L"lancement d'un programme d'installation", chemin.c_str());
    // Lien demandé PAR UN FILM (il vient d'appeler sa page) : le film est parti sur son écran d'attente (noir, mesuré HP4
    // « Cartes magiques ») et ne reviendra pas seul. Le disque prévoyait le retour depuis splash_x : « Cliquez pour
    // revenir au début » → retDirect(returnDirector) → returnDirector 2 = GoMainMenu() (le menu, sans réjouer l'intro).
    // On fait ce retour aussitôt, au tour suivant (pas pendant la navigation qu'on annule). Un lien de la barre du bas
    // ne touche pas au film : rien d'autre à faire.
    if (GetTickCount() - NavigateurDuCadre::dernier_appel() < 1500) {
        CComVariant r; CComBSTR rn(L"returnDirector");
        if (SUCCEEDED(dx->GetDispID(rn, fdexNameCaseSensitive, &id)) && SUCCEEDED(dx->InvokeEx(id, 0, DISPATCH_PROPERTYGET, &dp, &r, 0, 0)) && SUCCEEDED(r.ChangeType(VT_I4)) && r.lVal == 2) {
            journal(L"[lien] le film attendait de quitter sa page : retour à son menu (GoMainMenu, comme « Cliquez pour revenir au début »)");
            PostMessageW(g_fenetre, WM_APP + 12, 0, 0);
        }
    }
    return true;
}
static void declencher(const std::wstring &clsid, const std::wstring &evenement, const std::wstring &args) {
    journal(L"[événement] %s %s(%s)", clsid.c_str(), evenement.c_str(), args.c_str());
    std::wstring c = clsid.substr(1, clsid.size() - 2);           // sans accolades
    std::wstring code =
        L"(function(cls,nom,args){var o=document.getElementsByTagName('object');for(var i=0;i<o.length;i++){"
        L"var k=String(o[i].getAttribute('classid')||'').toUpperCase();if(k.indexOf(cls)<0)continue;var id=o[i].id;"
        L"var s=document.scripts;for(var j=0;j<s.length;j++){var e=String(s[j].event||'').replace(/^\\s+/,'');"
        L"if(s[j].htmlFor!=id||e.toUpperCase().indexOf(nom.toUpperCase()+'(')!=0)continue;"
        L"var p=e.substring(nom.length+1,e.indexOf(')'));var t=String(s[j].text).replace(/<!--|\\/\\/-->|-->/g,'');"
        L"(new Function(p,t)).apply(window,args);}}})('" + c + L"','" + evenement + L"',[" + args + L"]);";
    pour_chaque_cadre(fenetre_haute(), [&](IHTMLWindow2 *w) { executer_dans(w, code); });
}
#define WM_EVENEMENT (WM_APP + 1)
struct EvenementDiffere { std::wstring clsid, nom, args; };
static void plus_tard(const std::wstring &clsid, const std::wstring &nom, const std::wstring &args) {
    PostMessageW(g_fenetre, WM_EVENEMENT, 0, (LPARAM) new EvenementDiffere{ clsid, nom, args });
}

// ================================================================== les imitations
static const wchar_t *CLSID_LECTEUR = L"{E358A3BE-6E9A-4BD4-93FB-F95FAA72FC01}";   // InterActual (vidéo du DVD)
static const wchar_t *CLSID_ONEVOICE = L"{00C00B36-69FC-453A-BD54-52C4CFECD868}";  // OneVoiceSTT (commande vocale)
static std::wstring url_de(const std::wstring &chemin) { wchar_t u[4096]; DWORD n = 4096; UrlCreateFromPathW(chemin.c_str(), u, &n, 0); return u; }

// ================================================================== InterActual.Launch : la table des remplacements
// Les pages des DVD lançaient des programmes du disque (économiseurs, démos, Rappeltout…). AUCUN n'est exécuté : la table
// <DVD>\remplacements.json, écrite par l'importateur (importateur_dvd.exe) à côté de la copie du disque (<DVD>\pc\), dit
// ce qu'on montre à la place, à partir de ce qu'il a extrait (<DVD>\pc_extraits\). Type « projecteur » : notre lecteur, en
// hôte du moteur Director (--projecteur= --moteur=, plus les « options » de l'entrée) ; « swf » / « ipix » : visionneuses
// du launcher (transmis) ; « aucun » : mis de côté (raison). Chemins relatifs au dossier du DVD.
// Données inscriptibles (journal, pages fabriquées, cache de la voix, dossier temporaire du moteur Director) : --donnees=
// (le launcher installé est sous Program Files, en lecture seule) ; sauvegardes des programmes : --sauvegardes= (base).
static std::wstring g_donnees, g_sauvegardes_base;
struct Json { int t = 0; std::wstring s; std::vector<std::pair<std::wstring, Json>> o; std::vector<Json> a;   // t : 0 rien, 1 texte, 2 objet, 3 tableau
    const Json *operator[](const wchar_t *k) const { for (auto &p : o) if (p.first == k) return &p.second; return nullptr; } };
static Json lire_json(const wchar_t *&p) {
    auto blanc = [&] { while (*p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') p++; };
    auto texte = [&] { std::wstring r; p++; while (*p && *p != L'"') { if (*p == L'\\' && p[1]) { p++; wchar_t c = *p;
            if (c == L'n') c = L'\n'; else if (c == L't') c = L'\t'; else if (c == L'u') { c = (wchar_t)wcstoul(std::wstring(p + 1, 4).c_str(), 0, 16); p += 4; } r += c; }
            else r += *p; p++; } if (*p) p++; return r; };
    Json j; blanc();
    if (*p == L'"') { j.t = 1; j.s = texte(); }
    else if (*p == L'{') { j.t = 2; p++; for (;;) { blanc(); if (*p == L'}') { p++; break; } if (*p != L'"') break; std::wstring k = texte(); blanc(); if (*p == L':') p++;
            j.o.push_back({ k, lire_json(p) }); blanc(); if (*p == L',') p++; } }
    else if (*p == L'[') { j.t = 3; p++; for (;;) { blanc(); if (*p == L']') { p++; break; } if (!*p) break; j.a.push_back(lire_json(p)); blanc(); if (*p == L',') p++; } }
    else while (*p && !wcschr(L",}] \t\r\n", *p)) p++;   // nombres, vrai/faux : sans objet ici
    return j;
}
static void lancer_remplacement(std::wstring chemin, std::wstring args) {
    for (auto &c : chemin) c = c == L'\\' ? L'/' : towlower(c);
    std::wstring dvd = g_disque.substr(0, g_disque.size() - 1); dvd = dvd.substr(0, dvd.find_last_of(L'\\') + 1);   // <DVD>\ (parent de pc\)
    std::wstring nom_dvd = dvd.substr(0, dvd.size() - 1); nom_dvd = nom_dvd.substr(nom_dvd.find_last_of(L'\\') + 1);
    std::wstring fichier = dvd + L"remplacements.json"; std::string brut;
    { FILE *f; if (!_wfopen_s(&f, fichier.c_str(), L"rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof(b), f)) > 0) brut.append(b, n); fclose(f); } }
    if (brut.size() >= 3 && !memcmp(brut.data(), "\xEF\xBB\xBF", 3)) brut.erase(0, 3);
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, brut.data(), (int)brut.size(), 0, 0), 0); MultiByteToWideChar(CP_UTF8, 0, brut.data(), (int)brut.size(), &w[0], (int)w.size());
    const wchar_t *p = w.c_str(); Json table = lire_json(p);
    auto champ = [](const Json &e, const wchar_t *k) { const Json *v = e[k]; return v && v->t == 1 ? v->s : std::wstring(); };
    // l'argument d'IPLaunch : « ipix1 », « EA-logc:\install.log », « Lego -logc:\… » → la section du config.ini
    std::wstring section; for (wchar_t c : args) { if (!iswalnum(c) && c != L'_') break; section += c; }
    const Json *entrees = table[L"entrees"];
    if (!entrees || entrees->t != 3) { journal(L"[lancement] pas de table %s (DVD non importé ?) : %s %s", fichier.c_str(), chemin.c_str(), args.c_str()); return; }
    for (auto &e : entrees->a) {
        std::wstring motif = champ(e, L"motif"), a = champ(e, L"args"); for (auto &c : motif) c = c == L'\\' ? L'/' : towlower(c);
        if (motif.empty() || chemin.size() < motif.size() || chemin.compare(chemin.size() - motif.size(), motif.size(), motif)) continue;
        if (!a.empty() && _wcsicmp(a.c_str(), section.c_str())) continue;
        std::wstring type = champ(e, L"type"), titre = champ(e, L"titre");
        auto local = [&](const wchar_t *k) { std::wstring v = champ(e, k); for (auto &c : v) if (c == L'/') c = L'\\'; return v.empty() ? v : dvd + v; };
        if (type == L"projecteur") {
            std::wstring proj = local(L"projecteur"), moteur = local(L"moteur");
            // sauvegardes du programme : <base>\<DVD>\<dossier du programme> (Rappeltout : pense-bêtes, carnet d'adresses)
            std::wstring dossier = proj.substr(0, proj.find_last_of(L'\\')); dossier = dossier.substr(dossier.find_last_of(L'\\') + 1);
            std::wstring sauve = (g_sauvegardes_base.empty() ? g_donnees + L"sauvegardes\\" : g_sauvegardes_base) + nom_dvd + L"\\" + dossier;
            wchar_t exe[MAX_PATH]; GetModuleFileNameW(0, exe, MAX_PATH);
            // argument entre guillemets : sans « \ » final (il échapperait le guillemet, mesuré : les arguments suivants étaient avalés)
            auto a = [](const wchar_t *n, std::wstring v) { while (!v.empty() && v.back() == L'\\') v.pop_back(); return L" \"" + std::wstring(n) + v + L"\""; };
            std::wstring ligne = L"\"" + std::wstring(exe) + L"\"" + a(L"--projecteur=", proj) + a(L"--moteur=", moteur) + a(L"--donnees=", g_donnees) + a(L"--sauvegardes=", sauve)
                                + (g_dossier_prefs.empty() ? L"" : a(L"--preferences=", g_dossier_prefs));
            std::wstring options = champ(e, L"options"); if (!options.empty()) ligne += L" " + options;
            STARTUPINFOW si = { sizeof(si) }; PROCESS_INFORMATION pi = {};
            BOOL ok = GetFileAttributesW(proj.c_str()) != INVALID_FILE_ATTRIBUTES && CreateProcessW(exe, &ligne[0], 0, 0, FALSE, 0, 0, 0, &si, &pi);
            if (ok) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
            journal(L"[lancement] « %s » : notre hôte de projecteur sur %s -> %s", titre.c_str(), proj.c_str(), ok ? L"lancé" : L"ÉCHEC (contenu extrait absent ?)");
        } else if (type == L"swf" || type == L"ipix") journal(L"[lancement] « %s » : %s %s (visionneuse du launcher, transmis)", titre.c_str(), type.c_str(), local(L"fichier").c_str());
        else journal(L"[lancement] « %s » : mis de côté (%s)", titre.c_str(), champ(e, L"raison").c_str());
        return;
    }
    journal(L"[lancement] aucun remplacement pour %s %s", chemin.c_str(), args.c_str());
}

// ================================================================== CORRECTIFS DE PAGES, EN MÉMOIRE (2026-11-28)
// Certaines pages des disques ont des défauts d'ORIGINE qui les rendent inutilisables (HP5 : splash.htm, accolade oubliée →
// page noire). Le disque n'est jamais modifié : notre lecteur s'inscrit, DANS SON PROCESSUS SEULEMENT, comme lecteur des
// adresses « file: » (gestionnaire d'espace de noms d'URLMon, le mécanisme prévu par Internet Explorer). Pour une page de
// la table correctifs_pages.json (à côté de notre exe) qui est EXACTEMENT l'originale (nom, taille, SHA-256, chaque
// « avant » présent une seule fois), il sert le texte corrigé depuis la mémoire ; pour tout le reste, il rend la main au
// lecteur normal (INET_E_USE_DEFAULT_PROTOCOLHANDLER). L'adresse de la page ne change pas : ses liens relatifs marchent.
#include <bcrypt.h>
#include <urlmon.h>
#include <shlwapi.h>
struct CorrectifPage { std::wstring nom; ULONGLONG taille = 0; std::string sha256; std::vector<std::pair<std::string, std::string>> rempl; std::wstring pourquoi; };
static std::vector<CorrectifPage> g_correctifs;
static std::string octets_latin1(const std::wstring &w) { std::string s; for (wchar_t c : w) s += (char)(unsigned char)c; return s; }
static std::string sha256_hex(const std::string &d) {
    BYTE h[32]; if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, 0, 0, (PUCHAR)d.data(), (ULONG)d.size(), h, 32) != 0) return "";
    static const char *x = "0123456789abcdef"; std::string r; for (BYTE b : h) { r += x[b >> 4]; r += x[b & 15]; } return r;
}
// la table : --correctifs=<fichier> (donné par le launcher : launcher\moteurs\DVD\correctifs_pages.json, livrée avec nos
// moteurs), sinon à côté de notre exe (essais)
static std::wstring g_fichier_correctifs;
static void charger_correctifs(const std::wstring &dossier_exe) {
    std::wstring fichier = g_fichier_correctifs.empty() ? dossier_exe + L"correctifs_pages.json" : g_fichier_correctifs; std::string brut;
    { FILE *f; if (_wfopen_s(&f, fichier.c_str(), L"rb")) { journal(L"[correctifs] pas de table %s", fichier.c_str()); return; }
      char b[4096]; size_t n; while ((n = fread(b, 1, sizeof(b), f)) > 0) brut.append(b, n); fclose(f); }
    if (brut.size() >= 3 && !memcmp(brut.data(), "\xEF\xBB\xBF", 3)) brut.erase(0, 3);
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, brut.data(), (int)brut.size(), 0, 0), 0); MultiByteToWideChar(CP_UTF8, 0, brut.data(), (int)brut.size(), &w[0], (int)w.size());
    const wchar_t *p = w.c_str(); Json table = lire_json(p);
    auto champ = [](const Json &e, const wchar_t *k) { const Json *v = e[k]; return v && v->t == 1 ? v->s : std::wstring(); };
    const Json *liste = table[L"correctifs"]; if (!liste || liste->t != 3) { journal(L"[correctifs] table illisible %s", fichier.c_str()); return; }
    for (auto &e : liste->a) {
        CorrectifPage c; c.nom = minus(champ(e, L"fichier")); for (auto &ch : c.nom) if (ch == L'/') ch = L'\\';
        c.sha256 = octets_latin1(minus(champ(e, L"sha256"))); c.pourquoi = champ(e, L"pourquoi");
        // « taille » (nombre JSON) n'est là que pour le lecteur humain : l'empreinte SHA-256 garantit déjà l'original exact
        const Json *r = e[L"remplacements"];
        if (r && r->t == 3) for (auto &x : r->a) c.rempl.push_back({ octets_latin1(champ(x, L"avant")), octets_latin1(champ(x, L"apres")) });
        if (!c.nom.empty() && c.sha256.size() == 64 && !c.rempl.empty()) g_correctifs.push_back(c);
    }
    journal(L"[correctifs] %u correctif(s) de pages chargé(s)", (unsigned)g_correctifs.size());
}
// LANGUE DU LAUNCHER (HPEC, 2026-11-28 : « tous les jeux suivent la langue du launcher ») : les pages InterActual
// choisissent leur langue par navigator.systemLanguage (common.js, splash.htm : « if appName Microsoft → systemLanguage,
// sinon anglais »), c'est-à-dire la langue de WINDOWS — mesuré : en « en », HP2 à HP5 restaient en français. Avec
// --langue=<xx>, toute page ou script du disque qui lit navigator.systemLanguage / navigator.userLanguage reçoit à la
// place la langue du launcher (règle générique, tous les disques ; le disque n'est pas modifié). Un disque qui n'a pas
// cette langue retombe sur sa langue par défaut, comme sur une console.
static std::string g_locale;                       // « fr-FR », « en-GB »… vide = pas de --langue : rien n'est touché
static std::string locale_de(const std::wstring &l) {
    static const std::map<std::wstring, std::string> t = { {L"fr", "fr-FR"}, {L"en", "en-GB"}, {L"nl", "nl-NL"}, {L"de", "de-DE"},
                                                           {L"es", "es-ES"}, {L"it", "it-IT"} };
    auto i = t.find(l); return i != t.end() ? i->second : octets_latin1(l);
}
static bool langue_imposee(const std::wstring &chemin, std::string &d) {
    if (g_locale.empty()) return false;
    std::wstring m = minus(chemin);
    if (!(m.size() > 4 && (!m.compare(m.size() - 4, 4, L".htm") || !m.compare(m.size() - 5, 5, L".html") || !m.compare(m.size() - 3, 3, L".js")))) return false;
    bool fait = false;
    // SCRIPTS SÉPARÉS (mesuré sur HP2, 2026-11-28) : un script appelé par <script src="…"> sur une adresse « file: » est
    // relu DIRECTEMENT sur le disque par Internet Explorer, sans repasser par nous (même avec une copie en cache
    // désignée) → dans une page HTML, chaque script séparé qui lit la langue du système est recopié DANS la page (même
    // balise, sans src), langue remplacée plus bas comme le reste de la page. Les autres scripts restent tels quels.
    if (m.compare(m.size() - 3, 3, L".js")) {
        std::wstring dossier = chemin.substr(0, chemin.find_last_of(L'\\') + 1);
        std::string bas = d; for (auto &c : bas) c = (char)tolower((unsigned char)c);
        for (size_t i = 0; (i = bas.find("<script", i)) != std::string::npos; ) {
            size_t fin_bal = bas.find('>', i), ferme = fin_bal == std::string::npos ? fin_bal : bas.find("</script>", fin_bal);
            if (ferme == std::string::npos) break;
            size_t s = bas.find("src=", i); std::string src;
            if (s != std::string::npos && s < fin_bal) {
                size_t a = s + 4; char q = d[a]; if (q == '"' || q == '\'') a++; else q = ' ';
                size_t b = d.find_first_of(q == ' ' ? std::string(" >") : std::string(1, q), a); src = d.substr(a, b - a);
            }
            std::string contenu;
            if (!src.empty() && src.find(':') == std::string::npos) {
                std::wstring rel(src.begin(), src.end()); for (auto &c : rel) if (c == L'/') c = L'\\';
                FILE *f; if (!_wfopen_s(&f, (dossier + rel).c_str(), L"rb")) { char b[8192]; size_t n; while ((n = fread(b, 1, sizeof(b), f)) > 0) contenu.append(b, n); fclose(f); }
            }
            bool lit_langue = false;
            for (const char *motif : { "navigator.systemLanguage", "navigator.userLanguage", "navigator.browserLanguage", "navigator.language" })
                if (contenu.find(motif) != std::string::npos) lit_langue = true;
            if (!lit_langue) { i = ferme + 9; continue; }
            bool guillemets = d[s + 4] == '"' || d[s + 4] == '\'';
            size_t fin_attr = s + 4 + src.size() + (guillemets ? 2 : 0);          // juste après src="…"
            std::string balise = d.substr(i, s - i) + d.substr(fin_attr, fin_bal - fin_attr + 1);   // la balise, sans src
            std::string nouveau = balise + "\r\n" + contenu + "\r\n";
            d.replace(i, ferme - i, nouveau); bas.replace(i, ferme - i, std::string(nouveau.size(), ' '));
            journal(L"[langue] %s : script %S recopié dans la page", chemin.c_str(), src.c_str());
            fait = true; i += nouveau.size() + 9;
        }
    }
    // toutes les façons de lire la langue (HP3 splash.htm lit navigator.language) ; « navigator.languages » (pluriel,
    // inconnu de ces pages) est laissé tel quel : le motif doit être suivi d'un caractère qui n'est pas une lettre
    for (const char *motif : { "navigator.systemLanguage", "navigator.userLanguage", "navigator.browserLanguage", "navigator.language" }) {
        size_t l = strlen(motif);
        for (size_t i = 0; (i = d.find(motif, i)) != std::string::npos; ) {
            if (i + l < d.size() && isalnum((unsigned char)d[i + l])) { i += l; continue; }
            d.replace(i, l, "\"" + g_locale + "\""); fait = true; i += g_locale.size() + 2;
        }
    }
    if (fait) journal(L"[langue] %s : langue du système remplacée par celle du launcher", chemin.c_str());
    return fait;
}
// PAUSE DES PAGES (2026-12-19) : la page d'entrée des bonus (lang\xx\index.htm, HP2 à HP5) attend 800 ms, écran noir, avant
// d'ouvrir la suivante — le temps qu'un lecteur de DVD de l'époque s'arrête. Notre vidéo est déjà arrêtée :
// 160 ms suffisent, le temps que la page se peigne en noir (à 20 ms, mesuré sur HP2 : écran BLANC pendant tout le chargement).
static bool pause_raccourcie(const std::wstring &chemin, std::string &d) {
    static const std::string a = "setTimeout('delayFlash();',"; size_t i = d.find(a); if (i == std::string::npos) return false;
    size_t b = i + a.size(), f = b; while (f < d.size() && isdigit((unsigned char)d[f])) f++;
    if (f == b || f >= d.size() || d[f] != ')') return false;
    journal(L"[page] %s : pause de %S ms raccourcie", chemin.c_str(), d.substr(b, f - b).c_str()); d.replace(b, f - b, "160"); return true;
}
// le texte corrigé d'un fichier du disque, ou rien (pas dans la table, pas l'original exact, « avant » absent ou multiple)
static bool page_corrigee(const std::wstring &chemin, std::string &sortie) {
    std::wstring m = minus(chemin);
    bool table = false;
    for (auto &c : g_correctifs) {
        if (m.size() < c.nom.size() + 1 || m.compare(m.size() - c.nom.size(), c.nom.size(), c.nom) || m[m.size() - c.nom.size() - 1] != L'\\') continue;
        // (2026-11-28) un fichier du MÊME NOM sur un autre disque (splash.htm de HP2 face au correctif de HP5) n'est pas
        // concerné : on passe au suivant au lieu d'abandonner, pour que la langue du launcher s'applique quand même
        std::string d; { FILE *f; if (_wfopen_s(&f, chemin.c_str(), L"rb")) return false; char b[8192]; size_t n; while ((n = fread(b, 1, sizeof(b), f)) > 0) d.append(b, n); fclose(f); }
        if (sha256_hex(d) != c.sha256) { journal(L"[correctifs] %s : ce n'est pas l'original attendu, pas de correctif", chemin.c_str()); continue; }
        bool ok = true;
        for (auto &r : c.rempl) {
            size_t i = d.find(r.first);
            if (i == std::string::npos || d.find(r.first, i + 1) != std::string::npos) { journal(L"[correctifs] %s : texte à corriger absent ou multiple, pas de correctif", chemin.c_str()); ok = false; break; }
            d.replace(i, r.first.size(), r.second);
        }
        if (!ok) continue;
        journal(L"[correctifs] %s corrigé en mémoire (%s)", chemin.c_str(), c.pourquoi.c_str());
        sortie = d; table = true; break;
    }
    if (!table) {                                   // pas de correctif de table : le fichier tel quel, pour la langue
        if (g_locale.empty()) return false;
        sortie.clear(); FILE *f; if (_wfopen_s(&f, chemin.c_str(), L"rb")) return false;
        char b[8192]; size_t n; while ((n = fread(b, 1, sizeof(b), f)) > 0) sortie.append(b, n); fclose(f);
    }
    bool langue = langue_imposee(chemin, sortie), pause = pause_raccourcie(chemin, sortie);
    return table || langue || pause;
}
// type du fichier servi depuis la mémoire (un script annoncé en text/html serait mal interprété)
static const wchar_t *type_mime(const std::wstring &chemin) {
    std::wstring m = minus(chemin);
    return m.size() > 3 && !m.compare(m.size() - 3, 3, L".js") ? L"application/x-javascript" : L"text/html";
}
class LecteurFichiersCorriges : public IInternetProtocol {
    LONG n = 1; std::string donnees; size_t lu = 0;
public:
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IInternetProtocolRoot || r == IID_IInternetProtocol) { *p = (IInternetProtocol *)this; AddRef(); return S_OK; }
        *p = 0; return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&n); }
    STDMETHOD_(ULONG, Release)() { LONG r = InterlockedDecrement(&n); if (!r) delete this; return r; }
    STDMETHOD(Start)(LPCWSTR url, IInternetProtocolSink *puits, IInternetBindInfo *, DWORD, HANDLE_PTR) {
        wchar_t chemin[MAX_PATH * 2]; DWORD l = MAX_PATH * 2;
        if (!url || FAILED(PathCreateFromUrlW(url, chemin, &l, 0)) || !page_corrigee(chemin, donnees)) return INET_E_USE_DEFAULT_PROTOCOLHANDLER;
        puits->ReportProgress(BINDSTATUS_VERIFIEDMIMETYPEAVAILABLE, type_mime(chemin));
        puits->ReportData(BSCF_FIRSTDATANOTIFICATION | BSCF_LASTDATANOTIFICATION | BSCF_DATAFULLYAVAILABLE, (ULONG)donnees.size(), (ULONG)donnees.size());
        puits->ReportResult(S_OK, 0, 0);
        return S_OK;
    }
    STDMETHOD(Continue)(PROTOCOLDATA *) { return S_OK; }
    STDMETHOD(Abort)(HRESULT, DWORD) { return S_OK; }
    STDMETHOD(Terminate)(DWORD) { return S_OK; }
    STDMETHOD(Suspend)() { return E_NOTIMPL; }
    STDMETHOD(Resume)() { return E_NOTIMPL; }
    STDMETHOD(Read)(void *pv, ULONG cb, ULONG *lus) {
        size_t k = min((size_t)cb, donnees.size() - lu); memcpy(pv, donnees.data() + lu, k); lu += k; if (lus) *lus = (ULONG)k;
        return lu < donnees.size() ? S_OK : S_FALSE; }
    STDMETHOD(Seek)(LARGE_INTEGER, DWORD, ULARGE_INTEGER *) { return E_FAIL; }
    STDMETHOD(LockRequest)(DWORD) { return S_OK; }
    STDMETHOD(UnlockRequest)() { return S_OK; }
};
class FabriqueFichiersCorriges : public IClassFactory {
public:
    STDMETHOD(QueryInterface)(REFIID r, void **p) { if (r == IID_IUnknown || r == IID_IClassFactory) { *p = this; return S_OK; } *p = 0; return E_NOINTERFACE; }
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }   // vit tout le processus
    STDMETHOD(CreateInstance)(IUnknown *o, REFIID r, void **p) { *p = 0; if (o) return CLASS_E_NOAGGREGATION;
        auto *x = new LecteurFichiersCorriges; HRESULT h = x->QueryInterface(r, p); x->Release(); return h; }
    STDMETHOD(LockServer)(BOOL) { return S_OK; }
};
static void inscrire_correctifs(const std::wstring &dossier_exe) {
    charger_correctifs(dossier_exe);
    if (g_correctifs.empty() && g_locale.empty()) return;
    static FabriqueFichiersCorriges fabrique;
    // {6E3A2B1C-7D44-4F1A-9C3E-48454543504C} : identifiant propre à ce gestionnaire (aucune inscription dans Windows)
    static const CLSID clsid = { 0x6e3a2b1c, 0x7d44, 0x4f1a, { 0x9c, 0x3e, 0x48, 0x45, 0x45, 0x43, 0x50, 0x4c } };
    CComPtr<IInternetSession> session;
    HRESULT h = CoInternetGetSession(0, &session, 0);
    if (SUCCEEDED(h)) h = session->RegisterNameSpace(&fabrique, clsid, L"file", 0, 0, 0);
    journal(L"[correctifs] lecteur des pages corrigées inscrit -> 0x%08X", h);
}

// ================================================================== VIDÉO DU DVD (HPEC, 2026-11-28 : « quelque chose n'est juste
// pas branché ») — dvdvideo.htm joue le DVD-Vidéo DANS la fenêtre (objet InterActual : première lecture, menus du disque à la
// souris, titres « pièges » qui ramènent aux pages, et à la fin l'écran « Cliquez pour revenir au début »). Jusqu'ici le
// lecteur faisait comme s'il n'avait pas de décodeur : le bouton relançait une vidéo aussitôt arrêtée (rien ne se passait).
// Désormais : une ZONE (fenêtre fille) posée sur l'objet, où dessine video_dvd.exe (64 bits : libvlc + NOTRE module DVD,
// image ISO certifiée, corrections de langue) ; commandes vers lui, événements « MediaEvent » vers les pages. Sans image
// (--iso absent : DVD importé sans sa vidéo), l'ancien comportement « sans décodeur » reste.
static HWND g_zone_video = nullptr;
static std::wstring g_video, g_vlc, g_iso, g_correctifs_video;
static HANDLE g_video_entree = nullptr, g_video_processus = nullptr, g_travail_video = nullptr;
static long g_v_titre = 0, g_v_chapitre = 0, g_v_domaine = 8, g_v_etat = 0;
static bool g_video_active = false;
#define WM_VIDEO_EVENEMENT (WM_APP + 11)
static bool video_disponible() { return !g_video.empty() && !g_iso.empty(); }
static bool video_demarrer() {
    if (g_video_processus && WaitForSingleObject(g_video_processus, 0) == WAIT_TIMEOUT) return true;
    if (!video_disponible()) return false;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
    HANDLE e_lit, e_ecrit, s_lit, s_ecrit;
    CreatePipe(&e_lit, &e_ecrit, &sa, 0); SetHandleInformation(e_ecrit, HANDLE_FLAG_INHERIT, 0);
    CreatePipe(&s_lit, &s_ecrit, &sa, 0); SetHandleInformation(s_lit, HANDLE_FLAG_INHERIT, 0);
    SetEnvironmentVariableW(L"HPEC_CORRECTIFS", g_correctifs_video.empty() ? nullptr : g_correctifs_video.c_str());
    std::wstring ligne = L"\"" + g_video + L"\" --hwnd=" + std::to_wstring((long long)(INT_PTR)g_zone_video) + L" \"--vlc=" + g_vlc +
                         L"\" \"--iso=" + g_iso + L"\" --langue=" + (g_voix.langue.empty() ? std::wstring(L"fr") : g_voix.langue);
    STARTUPINFOW si = { sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = e_lit; si.hStdOutput = s_ecrit; si.hStdError = s_ecrit;
    PROCESS_INFORMATION pi = {};
    BOOL ok = CreateProcessW(nullptr, &ligne[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(e_lit); CloseHandle(s_ecrit);
    if (!ok) { journal(L"[vidéo] lancement impossible (%lu) : %s", GetLastError(), ligne.c_str()); CloseHandle(e_ecrit); CloseHandle(s_lit); return false; }
    if (!g_travail_video) {               // la vidéo s'arrête avec ce lecteur, quoi qu'il arrive
        g_travail_video = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li = {}; li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(g_travail_video, JobObjectExtendedLimitInformation, &li, sizeof(li));
    }
    AssignProcessToJobObject(g_travail_video, pi.hProcess);
    CloseHandle(pi.hThread); g_video_processus = pi.hProcess; g_video_entree = e_ecrit;
    journal(L"[vidéo] lancée : %s", ligne.c_str());
    CreateThread(0, 0, [](LPVOID h) -> DWORD {   // événements de la vidéo → fil de la fenêtre
        HANDLE s_lit = (HANDLE)h; std::string tampon; char b[256]; DWORD n;
        while (ReadFile(s_lit, b, sizeof b, &n, nullptr) && n) {
            tampon.append(b, n); size_t i;
            while ((i = tampon.find('\n')) != std::string::npos) {
                std::string l = tampon.substr(0, i); tampon.erase(0, i + 1); if (!l.empty() && l.back() == '\r') l.pop_back();
                PostMessageW(g_fenetre, WM_VIDEO_EVENEMENT, 0, (LPARAM) new std::string(l));
            }
        }
        CloseHandle(s_lit); return 0; }, s_lit, 0, 0);
    return true;
}
static void video_commande(const std::string &c) {
    if (!video_demarrer()) return;
    std::string l = c + "\n"; DWORD n; WriteFile(g_video_entree, l.c_str(), (DWORD)l.size(), &n, nullptr);
    journal(L"[vidéo] commande %S", c.c_str());
}
// l'objet InterActual de la page (dans n'importe quel cadre) : son rectangle dans la fenêtre du lecteur
static bool rect_objet_video(RECT &res) {
    bool trouve = false; double fx = 0, fy = 0, fr = 0, fb = 0;
    std::function<void(IHTMLWindow2 *, double, double)> parcourir = [&](IHTMLWindow2 *w, double ox, double oy) {
        if (trouve || !w) return;
        CComPtr<IHTMLDocument2> doc; if (FAILED(w->get_document(&doc)) || !doc) return;
        CComQIPtr<IHTMLDocument3> d3(doc); CComPtr<IHTMLElementCollection> objs;
        if (d3 && SUCCEEDED(d3->getElementsByTagName(CComBSTR(L"object"), &objs)) && objs) {
            long n = 0; objs->get_length(&n);
            for (long i = 0; i < n && !trouve; i++) {
                CComVariant idx(i), vide; CComPtr<IDispatch> d; if (FAILED(objs->item(idx, vide, &d)) || !d) continue;
                CComQIPtr<IHTMLElement> e(d); if (!e) continue;
                CComVariant cls; e->getAttribute(CComBSTR(L"classid"), 0, &cls);
                if (cls.vt != VT_BSTR || !cls.bstrVal || !StrStrIW(cls.bstrVal, L"E358A3BE")) continue;
                CComQIPtr<IHTMLElement2> e2(d); CComPtr<IHTMLRect> r; if (!e2 || FAILED(e2->getBoundingClientRect(&r)) || !r) continue;
                long l, t, rr, b; r->get_left(&l); r->get_top(&t); r->get_right(&rr); r->get_bottom(&b);
                fx = ox + l; fy = oy + t; fr = ox + rr; fb = oy + b; trouve = true;
            }
        }
        CComPtr<IHTMLFramesCollection2> frs; if (trouve || FAILED(w->get_frames(&frs)) || !frs) return;
        long n = 0; frs->get_length(&n);
        for (long i = 0; i < n && !trouve; i++) {
            CComVariant idx(i), x; if (FAILED(frs->item(&idx, &x)) || x.vt != VT_DISPATCH || !x.pdispVal) continue;
            CComQIPtr<IHTMLWindow2> c(x.pdispVal); CComQIPtr<IHTMLWindow4> c4(x.pdispVal); if (!c || !c4) continue;
            CComPtr<IHTMLFrameBase> fe; double cx = ox, cy = oy;
            if (SUCCEEDED(c4->get_frameElement(&fe)) && fe) {
                CComQIPtr<IHTMLElement2> fe2(fe); CComPtr<IHTMLRect> r;
                if (fe2 && SUCCEEDED(fe2->getBoundingClientRect(&r)) && r) { long l, t; r->get_left(&l); r->get_top(&t); cx += l; cy += t; }
            }
            parcourir(c, cx, cy);
        }
    };
    parcourir(fenetre_haute(), 0, 0);
    if (!trouve) return false;
    // les rectangles du moteur HTML sont en pixels de PAGE (mesuré) : agrandis par le facteur des pages, dans la zone des pages
    double f = g_facteur_pages;
    res = { g_zone.left + (LONG)lround(fx * f), g_zone.top + (LONG)lround(fy * f), g_zone.left + (LONG)lround(fr * f), g_zone.top + (LONG)lround(fb * f) };
    journal(L"[vidéo] objet en (%.0f, %.0f)-(%.0f, %.0f) de page, × %.3f -> (%ld, %ld) %ld × %ld", fx, fy, fr, fb, f, res.left, res.top, res.right - res.left, res.bottom - res.top);
    return true;
}
static void placer_video() {
    if (!g_video_active) return;
    RECT r; if (!rect_objet_video(r)) { journal(L"[vidéo] objet disparu : arrêt"); g_video_active = false;
        SetTimer(g_fenetre, 93, 250, 0);              // l'image reste un instant, le temps que la page suivante se peigne (éclair blanc sinon)
        if (g_video_processus) video_commande("stop"); return; }
    SetWindowPos(g_zone_video, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_SHOWWINDOW | SWP_NOACTIVATE);
}
static void video_evenement(const std::string &l) {   // une ligne de video_dvd.exe → MediaEvent des pages
    journal(L"[vidéo] %S", l.c_str());
    long v = 0; int i = -1;
    if (sscanf_s(l.c_str(), "title %ld", &v) == 1) { g_v_titre = v; i = 1; }
    else if (sscanf_s(l.c_str(), "chapter %ld", &v) == 1) { g_v_chapitre = v; i = 2; }
    else if (sscanf_s(l.c_str(), "domain %ld", &v) == 1) { g_v_domaine = v; i = 13; }
    else if (sscanf_s(l.c_str(), "etat %ld", &v) == 1) { g_v_etat = v == 3 ? 1 : v == 4 ? 2 : 0; v = g_v_etat; i = 10; }
    if (i >= 0 && g_video_active) declencher(CLSID_LECTEUR, L"MediaEvent", std::to_wstring(i) + L"," + std::to_wstring(v) + L",0,0");
}
// TÉLÉCOMMANDE (HPEC, 2026-12-19 : perdue en réunissant DVD-Vidéo et DVD-ROM) : pendant la vidéo du disque, les flèches
// choisissent un bouton, Entrée valide, Retour arrière passe la vidéo en cours (comme le clic droit). Vrai = touche prise.
static bool touche_video(const MSG &m) {
    if (m.message != WM_KEYDOWN || !g_video_active || g_v_domaine == 8 || !IsWindowVisible(g_zone_video)) return false;
    if (GetAncestor(m.hwnd, GA_ROOT) != g_fenetre) return false;          // une fenêtre de page ou la visionneuse est devant
    const char *c = m.wParam == VK_UP ? "haut" : m.wParam == VK_DOWN ? "bas" : m.wParam == VK_LEFT ? "gauche" : m.wParam == VK_RIGHT ? "droite"
                  : m.wParam == VK_RETURN ? "valide" : m.wParam == VK_BACK ? "retour" : nullptr;
    if (!c) return false;
    if ((m.wParam == VK_RETURN || m.wParam == VK_BACK) && (m.lParam & (1 << 30))) return true;   // touche tenue : un seul effet
    video_commande(std::string("nav ") + c); return true;
}
static LRESULT CALLBACK proc_zone_video(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN && w == VK_ESCAPE && g_plein_ecran) { journal(L"[écran] Échap (vidéo) : fin du lecteur"); DestroyWindow(g_fenetre); return 0; }
    return DefWindowProcW(h, m, w, l);
}

// LECTURE D'AVANCE (2026-12-19) : pendant que la vidéo du disque joue, trois fils lisent une fois les modules de Shockwave, puis
// de QuickTime, et les menus du disque dans la langue choisie. Après chaque mise à jour de ses signatures, l'antivirus de
// Windows réexamine chaque programme à sa première ouverture : mesuré chez HPEC, 50 s d'écran noir au premier clic sur les
// bonus. Lu d'avance, un module se charge ensuite aussitôt (80 modules : 2,3 s → 0,04 s). Rien n'est exécuté ni gardé.
static std::vector<std::wstring> g_a_lire; static LONG g_lus = 0;
static void a_lire(const std::wstring &dossier, std::initializer_list<const wchar_t *> genres) {
    WIN32_FIND_DATAW d; HANDLE h = v_FindFirstFileW((dossier + L"*").c_str(), &d); if (h == INVALID_HANDLE_VALUE) return;
    do { std::wstring n = d.cFileName; if (n == L"." || n == L"..") continue;
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { a_lire(dossier + n + L"\\", genres); continue; }
        for (auto g : genres) if (n.size() > wcslen(g) && !_wcsicmp(n.c_str() + n.size() - wcslen(g), g)) { g_a_lire.push_back(dossier + n); break; }
    } while (v_FindNextFileW(h, &d)); v_FindClose(h);
}
static void lire_d_avance() {
    CreateThread(0, 0, [](LPVOID) -> DWORD {
        DWORD t = GetTickCount(); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        for (auto *r : { &g_racine, &g_qt, &g_aas }) if (!r->empty()) a_lire(*r, { L".dll", L".x32", L".qts", L".qtx", L".ocx", L".qtr" });
        if (!g_disque.empty()) a_lire(g_disque + L"common\\win\\lang\\" + (g_voix.langue.empty() ? std::wstring(L"fr") : g_voix.langue) + L"\\", { L".dcr" });
        HANDLE f[3]; static LONG suivant; suivant = 0;
        for (auto &x : f) x = CreateThread(0, 0, [](LPVOID) -> DWORD {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); std::vector<char> b(1 << 20);
            for (;;) { size_t i = (size_t)InterlockedIncrement(&suivant) - 1; if (i >= g_a_lire.size()) return 0;
                HANDLE h = v_CreateFileW(g_a_lire[i].c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0); if (h == INVALID_HANDLE_VALUE) continue;
                DWORD n; while (ReadFile(h, b.data(), (DWORD)b.size(), &n, 0) && n) {} CloseHandle(h); InterlockedIncrement(&g_lus); } }, 0, 0, 0);
        WaitForMultipleObjects(3, f, TRUE, INFINITE); for (auto x : f) CloseHandle(x);
        journal(L"[avance] %ld fichiers lus d'avance en %.1f s", g_lus, (GetTickCount() - t) / 1000.0); return 0; }, 0, 0, 0);
}

static IUnknown *creer_lecteur() {
    auto *o = new ObjetSouple; o->nom_classe = L"lecteur InterActual"; o->clsid = CLSID_LECTEUR;
    // racine du disque, comme le lecteur la donnait (les pages y ajoutent « common/win/… »)
    o->comportements[L"discdirectory"] = [](DISPPARAMS *) { std::wstring d = g_disque; for (auto &c : d) if (c == L'\\') c = L'/'; return CComVariant(d.c_str()); };
    // Cette branche du launcher est celle du DVD-ROM : la vidéo du DVD se joue dans sa propre entrée (VLC). Le lecteur se
    // comporte donc comme un lecteur SANS décodeur DVD : toute demande de lecture répond par l'arrêt du décodeur
    // (événement de domaine 8, « DecoderShutDown » des scripts InterActual), et les pages reprennent la main.
    auto sans_decodeur = [](DISPPARAMS *) { plus_tard(CLSID_LECTEUR, L"MediaEvent", L"13,8,0,0"); return CComVariant(0L); };
    if (!video_disponible()) {
        for (auto m : { L"play", L"playtitle", L"playchapter", L"playtime" }) o->comportements[m] = sans_decodeur;
        o->comportements[L"playstate"] = [](DISPPARAMS *) { return CComVariant(-1L); };
    } else {                                  // VIDÉO DU DVD : commandes vers video_dvd.exe, zone posée sur l'objet
        auto entier = [](DISPPARAMS *dp, UINT k) -> long {   // k-ième argument (dans l'ordre de la page)
            if (!dp || k >= dp->cArgs) return 0; CComVariant v; v.ChangeType(VT_I4, &dp->rgvarg[dp->cArgs - 1 - k]); return v.vt == VT_I4 ? v.lVal : 0; };
        auto lancer = [](const std::string &c) { g_video_active = true; placer_video(); video_commande(c); return CComVariant(0L); };
        o->comportements[L"play"] = [lancer](DISPPARAMS *) { return lancer("play"); };
        o->comportements[L"playtitle"] = [lancer, entier](DISPPARAMS *dp) { return lancer("title " + std::to_string(entier(dp, 0))); };
        o->comportements[L"playchapter"] = [lancer, entier](DISPPARAMS *dp) { return lancer("chapter " + std::to_string(entier(dp, 0)) + " " + std::to_string(entier(dp, 1))); };
        o->comportements[L"playtime"] = [lancer, entier](DISPPARAMS *dp) { return lancer("time " + std::to_string(entier(dp, 0)) + " " + std::to_string(entier(dp, 1)) + " " + std::to_string(entier(dp, 2)) + " " + std::to_string(entier(dp, 3))); };
        o->comportements[L"stop"] = [](DISPPARAMS *) { if (g_video_processus) video_commande("stop"); return CComVariant(0L); };
        o->comportements[L"pause"] = [](DISPPARAMS *) { if (g_video_processus) video_commande("pause"); return CComVariant(0L); };
        o->comportements[L"playstate"] = [](DISPPARAMS *) { return CComVariant(g_v_etat); };
        o->comportements[L"titlenumber"] = [](DISPPARAMS *) { return CComVariant(g_v_titre); };
        o->comportements[L"chapternumber"] = [](DISPPARAMS *) { return CComVariant(g_v_chapitre); };
        o->comportements[L"domain"] = [](DISPPARAMS *) { return CComVariant(g_v_domaine); };
    }
    o->comportements[L"launch"] = [](DISPPARAMS *dp) {
        CComVariant c, a; if (dp && dp->cArgs) c.ChangeType(VT_BSTR, &dp->rgvarg[dp->cArgs - 1]); if (dp && dp->cArgs > 1) a.ChangeType(VT_BSTR, &dp->rgvarg[dp->cArgs - 2]);
        std::wstring chemin = c.vt == VT_BSTR && c.bstrVal ? c.bstrVal : L"", args = a.vt == VT_BSTR && a.bstrVal ? a.bstrVal : L"";
        journal(L"[lecteur InterActual] lancement demandé : %s %s", chemin.c_str(), args.c_str());
        lancer_remplacement(chemin, args); return CComVariant(0L);
    };
    return (IDispatch *)o;
}
static IUnknown *creer_onevoice() {
    auto *o = new ObjetSouple; o->nom_classe = L"OneVoice"; o->clsid = CLSID_ONEVOICE;
    // commande vocale RESTAURÉE (voix.h) : micro « réglé » (le réglage d'origine n'a plus lieu d'être), grammaires du disque
    o->comportements[L"audiosetupcompleted"] = [](DISPPARAMS *) { return CComVariant(true); };
    auto texte = [](DISPPARAMS *dp) { CComVariant t; if (dp && dp->cArgs) t.ChangeType(VT_BSTR, &dp->rgvarg[dp->cArgs - 1]); return std::wstring(t.vt == VT_BSTR && t.bstrVal ? t.bstrVal : L""); };
    o->comportements[L"setgrammardirectory"] = [texte](DISPPARAMS *dp) { g_voix.repertoire = texte(dp); return CComVariant(0L); };
    o->comportements[L"setglobalgrammar"] = [texte](DISPPARAMS *dp) { g_voix.globale = texte(dp); g_voix.appliquer(); return CComVariant(0L); };
    o->comportements[L"setgrammar"] = [texte](DISPPARAMS *dp) { g_voix.courante = texte(dp); g_voix.appliquer(); return CComVariant(0L); };
    o->comportements[L"grammar"] = [](DISPPARAMS *) { return CComVariant(g_voix.courante.c_str()); };
    o->sur_ecriture[L"microphoneactive"] = [](const VARIANT &v) { g_voix.micro = vrai_de(v); g_voix.appliquer(); };
    o->sur_ecriture[L"mute"] = [](const VARIANT &v) { g_voix.muet = vrai_de(v); g_voix.appliquer(); };
    return (IDispatch *)o;
}

// ================================================================== hôte du navigateur
static IDispatch *ouvrir_fantome();
class Hote; static void montrer_fantome(Hote *p);
static void appliquer_zoom(bool toujours);
static void taille_declaree(IDispatch *cadre);
// pages agrandies : l'arrondi du zoom fait déborder certains cadres d'un pixel (barres de défilement qui n'existent pas à
// 800 × 600) ; les cadres des DVD ne défilent jamais (SCROLL="NO" dans les pages, attribut que le moteur ignore) : on le
// leur applique à l'affichage, sans toucher aux fichiers
static void sans_defilement(IDispatch *cadre) {
    if (g_facteur_pages == 1.0 || !cadre) return;
    CComQIPtr<IWebBrowser2> wb(cadre); CComPtr<IDispatch> d; if (!wb || FAILED(wb->get_Document(&d)) || !d) return;
    CComQIPtr<IHTMLDocument2> doc(d); CComPtr<IHTMLElement> corps; if (!doc || FAILED(doc->get_body(&corps)) || !corps) return;
    CComQIPtr<IHTMLBodyElement> b(corps); if (b) b->put_scroll(CComBSTR(L"no"));
    CComPtr<IHTMLStyle> st; if (SUCCEEDED(corps->get_style(&st)) && st) st->put_overflow(CComBSTR(L"hidden"));
}
// taille de fenêtre déclarée par une page (balises « window_width » / « window_height » que lisait le lecteur InterActual)
static bool meta_taille(IDispatch *cadre, int &lw, int &lh) {
    lw = lh = 0; if (!cadre) return false;
    CComQIPtr<IWebBrowser2> wb(cadre); CComPtr<IDispatch> d; if (!wb || FAILED(wb->get_Document(&d)) || !d) return false;
    CComQIPtr<IHTMLDocument3> doc(d); CComPtr<IHTMLElementCollection> metas; if (!doc || FAILED(doc->getElementsByTagName(CComBSTR(L"meta"), &metas)) || !metas) return false;
    long n = 0; metas->get_length(&n);
    for (long i = 0; i < n; i++) {
        CComPtr<IDispatch> e; CComVariant idx(i), z; if (FAILED(metas->item(idx, z, &e)) || !e) continue;
        CComQIPtr<IHTMLMetaElement> m(e); if (!m) continue;
        CComBSTR nom, val; m->get_name(&nom); m->get_content(&val); if (!nom || !val) continue;
        if (!_wcsicmp(nom, L"window_width")) lw = _wtoi(val); else if (!_wcsicmp(nom, L"window_height")) lh = _wtoi(val);
    }
    return lw > 0 && lh > 0;
}
// visionneuse des imprimables (visionneuse_pdf.cpp) : un PDF ouvert dans une fenêtre de page s'y affiche
HWND ouvrir_visionneuse_pdf(const wchar_t *chemin, HWND proprietaire, int largeur, int hauteur, double facteur, void (*j)(const wchar_t *));
void visionneuse_langue(const wchar_t *l);                     // textes de la visionneuse : langue du launcher
bool message_visionneuse_pdf(MSG *m);
void attendre_impressions(DWORD ms);
static void journal_texte(const wchar_t *t) { journal(L"%s", t); }
class Hote : public IOleClientSite, public IOleInPlaceSite, public IOleInPlaceFrame, public IDocHostUIHandler,
             public IServiceProvider, public IInternetSecurityManager, public IDispatch, public IOleCommandTarget, public IDocHostShowUI {
public:
    CComPtr<IOleObject> obj;
    HWND fen = 0; bool fantome = false; CComPtr<IWebBrowser2> nav;   // fantome : fenêtre ouverte par un script (window.open)
    int dw = 0, dh = 0; HWND visionneuse = 0;        // fantôme : taille déclarée par sa page ; visionneuse PDF qu'elle a ouverte
    bool refuse = false, montre = false;             // fantôme : navigation vers internet refusée (reste invisible) ; rendu visible
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IOleClientSite) *p = (IOleClientSite *)this;
        else if (r == IID_IOleWindow || r == IID_IOleInPlaceSite) *p = (IOleInPlaceSite *)this;
        else if (r == IID_IOleInPlaceFrame || r == IID_IOleInPlaceUIWindow) *p = (IOleInPlaceFrame *)this;
        else if (r == IID_IDocHostUIHandler) *p = (IDocHostUIHandler *)this;
        else if (r == IID_IServiceProvider) *p = (IServiceProvider *)this;
        else if (r == IID_IInternetSecurityManager) *p = (IInternetSecurityManager *)this;
        else if (r == IID_IDispatch || r == DIID_DWebBrowserEvents2) *p = (IDispatch *)this;
        else if (r == IID_IOleCommandTarget) *p = (IOleCommandTarget *)this;
        else if (r == IID_IDocHostShowUI) *p = (IDocHostShowUI *)this;
        else { *p = 0; return E_NOINTERFACE; }
        return S_OK;
    }
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }
    // IOleClientSite
    STDMETHOD(SaveObject)() { return E_NOTIMPL; }
    STDMETHOD(GetMoniker)(DWORD, DWORD, IMoniker **m) { *m = 0; return E_NOTIMPL; }
    STDMETHOD(GetContainer)(IOleContainer **c) { *c = 0; return E_NOINTERFACE; }
    STDMETHOD(ShowObject)() { return S_OK; }
    STDMETHOD(OnShowWindow)(BOOL) { return S_OK; }
    STDMETHOD(RequestNewObjectLayout)() { return E_NOTIMPL; }
    // IOleWindow / IOleInPlaceSite
    STDMETHOD(GetWindow)(HWND *h) { *h = fen ? fen : g_fenetre; return S_OK; }
    STDMETHOD(ContextSensitiveHelp)(BOOL) { return E_NOTIMPL; }
    STDMETHOD(CanInPlaceActivate)() { return S_OK; }
    STDMETHOD(OnInPlaceActivate)() { return S_OK; }
    STDMETHOD(OnUIActivate)() { return S_OK; }
    STDMETHOD(GetWindowContext)(IOleInPlaceFrame **f, IOleInPlaceUIWindow **d, LPRECT pos, LPRECT clip, LPOLEINPLACEFRAMEINFO fi) {
        HWND w = fen ? fen : g_fenetre; *f = (IOleInPlaceFrame *)this; *d = 0; GetClientRect(w, pos); GetClientRect(w, clip); if (!fen) *pos = *clip = g_zone;
        fi->fMDIApp = FALSE; fi->hwndFrame = w; fi->haccel = 0; fi->cAccelEntries = 0; return S_OK;
    }
    STDMETHOD(Scroll)(SIZE) { return E_NOTIMPL; }
    STDMETHOD(OnUIDeactivate)(BOOL) { return S_OK; }
    STDMETHOD(OnInPlaceDeactivate)() { return S_OK; }
    STDMETHOD(DiscardUndoState)() { return E_NOTIMPL; }
    STDMETHOD(DeactivateAndUndo)() { return E_NOTIMPL; }
    STDMETHOD(OnPosRectChange)(LPCRECT) { return S_OK; }
    // IOleInPlaceFrame
    STDMETHOD(GetBorder)(LPRECT) { return INPLACE_E_NOTOOLSPACE; }
    STDMETHOD(RequestBorderSpace)(LPCBORDERWIDTHS) { return INPLACE_E_NOTOOLSPACE; }
    STDMETHOD(SetBorderSpace)(LPCBORDERWIDTHS) { return S_OK; }
    STDMETHOD(SetActiveObject)(IOleInPlaceActiveObject *, LPCOLESTR) { return S_OK; }
    STDMETHOD(InsertMenus)(HMENU, LPOLEMENUGROUPWIDTHS) { return S_OK; }
    STDMETHOD(SetMenu)(HMENU, HOLEMENU, HWND) { return S_OK; }
    STDMETHOD(RemoveMenus)(HMENU) { return S_OK; }
    STDMETHOD(SetStatusText)(LPCOLESTR) { return S_OK; }
    STDMETHOD(EnableModeless)(BOOL) { return S_OK; }
    STDMETHOD(TranslateAccelerator)(LPMSG, WORD) { return S_FALSE; }
    // IDocHostUIHandler : pas de menu contextuel, pas de bordure ni de barre de défilement (le lecteur d'origine non plus)
    // menu contextuel : supprimé, sauf sur une IMAGE d'une fenêtre de page (fonds d'écran de HP2 : « clic droit, établir
    // en tant que papier peint ») → « Enregistrer l'image sous… » (2026-11-23) : l'utilisateur la range où il
    // veut ; le papier peint, qui écrirait dans les réglages de Windows, n'est pas proposé
    STDMETHOD(ShowContextMenu)(DWORD id, POINT *pt, IUnknown *, IDispatch *elem) {
        if (!fantome || id != CONTEXT_MENU_IMAGE || !elem || !pt) return S_OK;
        CComQIPtr<IHTMLImgElement> img(elem); CComBSTR src; if (!img || FAILED(img->get_src(&src)) || !src) return S_OK;
        wchar_t chemin[MAX_PATH]; DWORD n = MAX_PATH;
        if (FAILED(PathCreateFromUrlW(src, chemin, &n, 0)) || GetFileAttributesW(chemin) == INVALID_FILE_ATTRIBUTES) return S_OK;
        HMENU m = CreatePopupMenu(); AppendMenuW(m, MF_STRING, 1, L"Enregistrer l'image sous…");
        int choix = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt->x, pt->y, 0, fen, 0); DestroyMenu(m);
        if (choix != 1) return S_OK;
        std::wstring nom = wcsrchr(chemin, L'\\') ? wcsrchr(chemin, L'\\') + 1 : chemin, ext = PathFindExtensionW(chemin);
        wchar_t dest[MAX_PATH]; wcscpy_s(dest, nom.c_str());
        std::wstring filtre = L"Image (*" + ext + L")|*" + ext + L"|Tous les fichiers (*.*)|*.*||"; for (auto &c : filtre) if (c == L'|') c = 0;
        OPENFILENAMEW of = { sizeof(of) }; of.hwndOwner = fen; of.lpstrFilter = filtre.c_str(); of.lpstrFile = dest; of.nMaxFile = MAX_PATH;
        of.lpstrDefExt = ext.size() > 1 ? ext.c_str() + 1 : 0; of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        of.lpstrTitle = L"Enregistrer l'image sous";
        if (GetSaveFileNameW(&of)) { BOOL ok = CopyFileW(chemin, dest, FALSE); journal(L"[fenêtre] image %s enregistrée sous %s -> %s", chemin, dest, ok ? L"ok" : L"ÉCHEC"); }
        return S_OK;
    }
    // fenêtres des pages (window.open « scrollbars=1 ») : elles défilent ; les pages du lecteur, jamais
    STDMETHOD(GetHostInfo)(DOCHOSTUIINFO *i) { i->cbSize = sizeof(*i); i->dwFlags = DOCHOSTUIFLAG_NO3DBORDER | (fantome ? 0 : DOCHOSTUIFLAG_SCROLL_NO) | DOCHOSTUIFLAG_DISABLE_HELP_MENU | DOCHOSTUIFLAG_NO3DOUTERBORDER; i->dwDoubleClick = DOCHOSTUIDBLCLK_DEFAULT; return S_OK; }
    STDMETHOD(ShowUI)(DWORD, IOleInPlaceActiveObject *, IOleCommandTarget *, IOleInPlaceFrame *, IOleInPlaceUIWindow *) { return S_OK; }
    STDMETHOD(HideUI)() { return S_OK; }
    STDMETHOD(UpdateUI)() { return S_OK; }
    STDMETHOD(EnableModeless)(BOOL, int) { return S_OK; }
    STDMETHOD(OnDocWindowActivate)(BOOL) { return S_OK; }
    STDMETHOD(OnFrameWindowActivate)(BOOL) { return S_OK; }
    STDMETHOD(ResizeBorder)(LPCRECT, IOleInPlaceUIWindow *, BOOL) { return S_OK; }
    STDMETHOD(TranslateAccelerator)(LPMSG, const GUID *, DWORD) { return S_FALSE; }
    STDMETHOD(GetOptionKeyPath)(LPOLESTR *k, DWORD) { *k = 0; return E_NOTIMPL; }
    STDMETHOD(GetDropTarget)(IDropTarget *, IDropTarget **d) { *d = 0; return E_NOTIMPL; }
    STDMETHOD(GetExternal)(IDispatch **d) { *d = 0; return E_NOTIMPL; }
    STDMETHOD(TranslateUrl)(DWORD, LPWSTR, LPWSTR *o) { *o = 0; return S_FALSE; }
    STDMETHOD(FilterDataObject)(IDataObject *, IDataObject **o) { *o = 0; return S_FALSE; }
    // IOleCommandTarget : les erreurs de script des pages sont CONSIGNÉES, jamais affichées (pas de fenêtre modale), et
    // les scripts continuent (réponse « oui » à « continuer à exécuter les scripts ? »)
    STDMETHOD(QueryStatus)(const GUID *, ULONG, OLECMD *, OLECMDTEXT *) { return OLECMDERR_E_UNKNOWNGROUP; }
    STDMETHOD(Exec)(const GUID *g, DWORD id, DWORD, VARIANT *in, VARIANT *out) {
        if (g && *g == CGID_DocHostCommandHandler && id == OLECMDID_SHOWSCRIPTERROR) {
            std::wstring msg = L"?", ligne = L"?", url = L"?";
            if (in && in->vt == VT_UNKNOWN && in->punkVal) {
                CComQIPtr<IHTMLDocument2> doc(in->punkVal); CComPtr<IHTMLWindow2> w; CComPtr<IHTMLEventObj> ev;
                if (doc) doc->get_parentWindow(&w); if (w) w->get_event(&ev);
                CComQIPtr<IDispatch> de(ev);
                auto prop = [&](const wchar_t *n) -> std::wstring { if (!de) return L"?"; LPOLESTR nm = (LPOLESTR)n; DISPID i; if (FAILED(de->GetIDsOfNames(IID_NULL, &nm, 1, 0, &i))) return L"?";
                    DISPPARAMS dp = {}; CComVariant v; if (FAILED(de->Invoke(i, IID_NULL, 0, DISPATCH_PROPERTYGET, &dp, &v, 0, 0)) || FAILED(v.ChangeType(VT_BSTR))) return L"?"; return v.bstrVal ? v.bstrVal : L""; };
                msg = prop(L"errorMessage"); ligne = prop(L"errorLine"); url = prop(L"errorUrl");
            }
            journal(L"[erreur de script] %s (ligne %s) dans %s", msg.c_str(), ligne.c_str(), url.c_str());
            if (out) { VariantClear(out); out->vt = VT_BOOL; out->boolVal = VARIANT_TRUE; }
            return S_OK;
        }
        return OLECMDERR_E_NOTSUPPORTED;
    }
    // IDocHostShowUI : les alert()/confirm() des pages (messages de débogage laissés sur les disques : « unknown page sent »,
    // « path = … ») ne sont JAMAIS affichés (aucune fenêtre modale) : consignés, et la page continue comme après « OK »
    STDMETHOD(ShowMessage)(HWND, LPOLESTR texte, LPOLESTR titre, DWORD type, LPOLESTR, DWORD, LRESULT *res) {
        journal(L"[page] message non affiché : « %s » (%s)", texte ? texte : L"", titre ? titre : L"");
        if (res) *res = (type & MB_TYPEMASK) == MB_YESNO || (type & MB_TYPEMASK) == MB_YESNOCANCEL ? IDYES : IDOK;
        return S_OK;
    }
    STDMETHOD(ShowHelp)(HWND, LPOLESTR, UINT, DWORD, POINT, IDispatch *) { journal(L"[page] aide non affichée"); return S_OK; }
    // IServiceProvider : notre gestionnaire de sécurité
    STDMETHOD(QueryService)(REFGUID s, REFIID r, void **p) {
        if (s == SID_SInternetSecurityManager) return QueryInterface(r, p);
        *p = 0; return E_NOINTERFACE;
    }
    // IInternetSecurityManager : le disque est de confiance (contrôles, scripts) ; tout le reste suit la règle de Windows
    STDMETHOD(SetSecuritySite)(IInternetSecurityMgrSite *) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(GetSecuritySite)(IInternetSecurityMgrSite **) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(MapUrlToZone)(LPCWSTR, DWORD *, DWORD) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(GetSecurityId)(LPCWSTR, BYTE *, DWORD *, DWORD_PTR) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(ProcessUrlAction)(LPCWSTR u, DWORD action, BYTE *pol, DWORD cb, BYTE *, DWORD, DWORD, DWORD) {
        if (!pol || cb < sizeof(DWORD)) return INET_E_DEFAULT_ACTION;
        // JAMAIS de téléchargement ni d'installation de contrôle ActiveX (URLACTION_DOWNLOAD_* : 0x1000-0x11FF), d'où que vienne la page
        if (action >= URLACTION_DOWNLOAD_MIN && action <= URLACTION_DOWNLOAD_MAX) { *(DWORD *)pol = URLPOLICY_DISALLOW; journal(L"[sécurité] téléchargement de contrôle REFUSÉ (action 0x%X) : %s", action, u ? u : L""); return S_OK; }
        bool disque = u && (!_wcsnicmp(u, L"file:", 5) || (iswalpha(u[0]) && u[1] == L':'));
        if (disque) { *(DWORD *)pol = URLPOLICY_ALLOW; return S_OK; }              // le disque : tout
        if (u && adresse_reseau(u)) { *(DWORD *)pol = URLPOLICY_DISALLOW; journal(L"[sécurité] action 0x%X REFUSÉE (réseau) : %s", action, u); return S_OK; }
        return INET_E_DEFAULT_ACTION;                                              // about:, javascript: : héritent de leur page
    }
    STDMETHOD(QueryCustomPolicy)(LPCWSTR, REFGUID, BYTE **, DWORD *, BYTE *, DWORD, DWORD) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(SetZoneMapping)(DWORD, LPCWSTR, DWORD) { return INET_E_DEFAULT_ACTION; }
    STDMETHOD(GetZoneMappings)(DWORD, IEnumString **, DWORD) { return INET_E_DEFAULT_ACTION; }
    // IDispatch : propriétés ambiantes + événements du navigateur (DWebBrowserEvents2)
    STDMETHOD(GetTypeInfoCount)(UINT *n) { *n = 0; return S_OK; }
    STDMETHOD(GetTypeInfo)(UINT, LCID, ITypeInfo **t) { *t = 0; return E_NOTIMPL; }
    STDMETHOD(GetIDsOfNames)(REFIID, LPOLESTR *, UINT, LCID, DISPID *) { return E_NOTIMPL; }
    STDMETHOD(Invoke)(DISPID id, REFIID, LCID, WORD, DISPPARAMS *dp, VARIANT *r, EXCEPINFO *, UINT *) {
        auto chaine = [](VARIANT &v) -> std::wstring { VARIANT *x = (v.vt == (VT_VARIANT | VT_BYREF)) ? v.pvarVal : &v; return x->vt == VT_BSTR && x->bstrVal ? x->bstrVal : L""; };
        switch (id) {
        case DISPID_AMBIENT_DLCONTROL:       // images, vidéos, sons, scripts et contrôles : oui
            // … mais jamais de téléchargement de contrôle ActiveX, et hors ligne (cache seulement, aucune connexion)
            if (r) { r->vt = VT_I4; r->lVal = DLCTL_DLIMAGES | DLCTL_VIDEOS | DLCTL_BGSOUNDS | DLCTL_NO_DLACTIVEXCTLS | (g_hors_ligne ? DLCTL_FORCEOFFLINE : 0); } return S_OK;
        case DISPID_BEFORENAVIGATE2: {
            std::wstring u = chaine(dp->rgvarg[5]);
            bool fichier_local = u.size() > 2 && iswalpha(u[0]) && u[1] == L':';     // le navigateur donne les fichiers en chemin Windows
            bool permis = fichier_local || !_wcsnicmp(u.c_str(), L"file:", 5) || !_wcsnicmp(u.c_str(), L"javascript:", 11) || !_wcsnicmp(u.c_str(), L"about:", 6) || !_wcsnicmp(u.c_str(), L"res:", 4) || u.empty();
            if (fantome) KillTimer(fen, 1);                // la fenêtre n'est pas encore posée sur sa page
            if (!permis) { *dp->rgvarg[0].pboolVal = VARIANT_TRUE; if (fantome) refuse = true; journal(L"[navigation] REFUSÉE (hors du disque) : %s", u.c_str()); return S_OK; }
            if (fantome && _wcsnicmp(u.c_str(), L"javascript:", 11)) {   // fenêtre réutilisée (même nom) pour une page du disque :
                refuse = false;                                          // elle remplace le PDF qu'elle montrait
                if (visionneuse && IsWindow(visionneuse)) DestroyWindow(visionneuse); visionneuse = 0;
            }
            // un PDF du disque (imprimables) : le moteur IE ne l'affiche pas (il fallait le module Acrobat) -> notre visionneuse,
            // à la taille que la page de la fenêtre avait déclarée (à défaut, celle des pages)
            std::wstring chemin = u; if (!_wcsnicmp(u.c_str(), L"file:", 5)) { wchar_t c[MAX_PATH]; DWORD n = MAX_PATH; if (SUCCEEDED(PathCreateFromUrlW(u.c_str(), c, &n, 0))) chemin = c; }
            if (!fantome && lien_sortant_annule(chemin)) { *dp->rgvarg[0].pboolVal = VARIANT_TRUE; return S_OK; }   // lien sortant : désactivé
            if (chemin.size() > 4 && !_wcsicmp(chemin.c_str() + chemin.size() - 4, L".pdf") && GetFileAttributesW(chemin.c_str()) != INVALID_FILE_ATTRIBUTES) {
                *dp->rgvarg[0].pboolVal = VARIANT_TRUE;
                if (visionneuse && IsWindow(visionneuse)) DestroyWindow(visionneuse);
                if (fantome && montre) { ShowWindow(fen, SW_HIDE); montre = false; }   // la visionneuse remplace la fenêtre (réutilisée)
                visionneuse = ouvrir_visionneuse_pdf(chemin.c_str(), g_fenetre, dw ? dw : g_log_w, dh ? dh : g_log_h, g_facteur_pages, journal_texte);
                journal(L"[navigation] PDF %s -> visionneuse des imprimables", chemin.c_str());
                return S_OK;
            }
            journal(L"[navigation] %s", u.c_str());
            return S_OK;
        }
        case DISPID_FILEDOWNLOAD:            // aucun téléchargement de fichier (l'événement vaut aussi pour les pages : on les laisse)
            if (dp->cArgs >= 2 && dp->rgvarg[1].vt == VT_BOOL && dp->rgvarg[1].boolVal == VARIANT_TRUE) return S_OK;
            *dp->rgvarg[0].pboolVal = VARIANT_TRUE; journal(L"[téléchargement] REFUSÉ"); return S_OK;
        case DISPID_NEWWINDOW3: {             // window.open : une fenêtre FANTÔME (invisible, mêmes verrous) que le script peut piloter et fermer
            std::wstring u = chaine(dp->rgvarg[0]);
            IDispatch *d = ouvrir_fantome();
            if (d && (dp->rgvarg[4].vt & VT_BYREF)) { *dp->rgvarg[4].ppdispVal = d; journal(L"[fenêtre] nouvelle fenêtre : %s -> fantôme (invisible)", u.c_str()); }
            else { if (d) d->Release(); *dp->rgvarg[3].pboolVal = VARIANT_TRUE; journal(L"[fenêtre] nouvelle fenêtre REFUSÉE : %s", u.c_str()); }
            return S_OK;
        }
        case DISPID_DOCUMENTCOMPLETE:
            journal(L"[page] chargée : %s", chaine(dp->rgvarg[0]).c_str());
            if (!fantome) { taille_declaree(dp->rgvarg[1].vt == VT_DISPATCH ? dp->rgvarg[1].pdispVal : 0); appliquer_zoom(false); sans_defilement(dp->rgvarg[1].vt == VT_DISPATCH ? dp->rgvarg[1].pdispVal : 0); placer_video(); }
            else {
                IDispatch *cadre = dp->rgvarg[1].vt == VT_DISPATCH ? dp->rgvarg[1].pdispVal : 0;
                int lw, lh; if (meta_taille(cadre, lw, lh)) { dw = lw; dh = lh; journal(L"[fenêtre] fantôme : sa page déclare %d × %d", lw, lh); }
                // page de la fenêtre elle-même (pas un de ses cadres) chargée : si rien ne la remplace aussitôt (pages relais
                // popwin.htm / popnew.htm qui changent de page au chargement), elle est montrée
                CComPtr<IUnknown> a, b; if (cadre) cadre->QueryInterface(IID_IUnknown, (void **)&a); if (nav) nav->QueryInterface(IID_IUnknown, (void **)&b);
                if (a && a == b && !refuse) SetTimer(fen, 1, 400, 0);
            }
            return S_OK;
        case DISPID_NAVIGATEERROR: journal(L"[page] ERREUR %s", chaine(dp->rgvarg[3]).c_str()); return S_OK;
        case DISPID_WINDOWCLOSING:
            *dp->rgvarg[0].pboolVal = VARIANT_TRUE;
            if (fantome) { journal(L"[fenêtre] fantôme fermée par sa page"); PostMessageW(fen, WM_CLOSE, 0, 0); }
            else journal(L"[page] demande de fermeture de la fenêtre (ignorée)");
            return S_OK;
        }
        return DISP_E_MEMBERNOTFOUND;
    }
};
static Hote g_hote;

// ================================================================== fenêtres fantômes (window.open des pages)
// Les pages ouvrent des fenêtres (liens internet de 2002-2004 via popwin.htm, impressions…) et les referment ensuite par
// script (windowClose : top.vari.WebPage.close()). Refuser l'ouverture rend null au script, qui plante alors à la fermeture
// (mesuré, HP3 : « Cliquez pour revenir au début » ne revenait plus). La fenêtre est donc créée, INVISIBLE, avec le même
// hôte (navigation hors du disque refusée, aucun téléchargement) ; elle disparaît quand sa page la ferme.
// Quand elle se pose sur une page DU DISQUE (fonds d'écran de HP2…), elle est MONTRÉE comme les programmes en fenêtre
// (2026-11-23) : au premier plan par-dessus le contenu en plein écran, à la taille déclarée par sa page (× le
// facteur des pages), centrée ; une fenêtre partie vers internet (refusé) reste invisible ; un PDF va à la visionneuse.
// La fermer (X, Échap) la CACHE seulement : la page garde sa fenêtre et la refermera elle-même (windowClose), comme avant.
static void montrer_fantome(Hote *p) {
    int lw = p->dw ? p->dw : g_log_w, lh = p->dh ? p->dh : g_log_h;
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, ex = WS_EX_TOPMOST;
    RECT rc = { 0, 0, (LONG)lround(lw * g_facteur_pages), (LONG)lround(lh * g_facteur_pages) }; AdjustWindowRectEx(&rc, style, FALSE, ex);
    MONITORINFO mi = { sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(g_fenetre, MONITOR_DEFAULTTOPRIMARY), &mi);
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    SetWindowLongPtrW(p->fen, GWL_STYLE, style); SetWindowLongPtrW(p->fen, GWL_EXSTYLE, ex);
    SetWindowPos(p->fen, HWND_TOPMOST, (mi.rcMonitor.left + mi.rcMonitor.right - W) / 2, (mi.rcMonitor.top + mi.rcMonitor.bottom - H) / 2, W, H, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    RECT c; GetClientRect(p->fen, &c); CComQIPtr<IOleInPlaceObject> ip(p->obj); if (ip) ip->SetObjectRects(&c, &c);
    // le zoom reste acquis à la fenêtre d'une page à l'autre : appliqué à sa première apparition seulement
    if (!p->montre && g_zoom_pages != 100 && p->nav) { CComVariant z(g_zoom_pages); p->nav->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, &z, 0); }
    CComBSTR titre, u; if (p->nav) { p->nav->get_LocationURL(&u);
        CComPtr<IDispatch> d; if (SUCCEEDED(p->nav->get_Document(&d)) && d) { CComQIPtr<IHTMLDocument2> doc(d); if (doc) doc->get_title(&titre); } }
    SetWindowTextW(p->fen, titre && titre.Length() ? (wchar_t *)titre : L"");
    SetForegroundWindow(p->fen);
    if (!p->montre) journal(L"[fenêtre] montrée : %s (%d × %d × %.3f)", u ? (wchar_t *)u : L"?", lw, lh, g_facteur_pages);
    p->montre = true;
}
static LRESULT CALLBACK proc_fantome(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_TIMER && w == 1) {
        KillTimer(h, 1); auto *p = (Hote *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (p && !p->refuse && !(p->visionneuse && IsWindow(p->visionneuse))) montrer_fantome(p);   // montrée, ou mise à jour (titre)
        return 0;
    }
    if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_CLOSE) {   // X de la fenêtre montrée : cachée (sa page la refermera)
        auto *p = (Hote *)GetWindowLongPtrW(h, GWLP_USERDATA); ShowWindow(h, SW_HIDE); if (p) p->montre = false;
        journal(L"[fenêtre] fermée par l'utilisateur (cachée, la page la refermera)"); return 0;
    }
    if (m == WM_CLOSE) {
        auto *p = (Hote *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (p && p->visionneuse && IsWindow(p->visionneuse)) DestroyWindow(p->visionneuse);   // la page referme sa fenêtre (windowClose) : l'imprimable avec
        if (p) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); p->nav.Release(); if (p->obj) { p->obj->Close(OLECLOSE_NOSAVE); p->obj->SetClientSite(0); p->obj.Release(); } }
        DestroyWindow(h); return 0;                   // l'objet Hote lui-même est gardé (compte de références factice)
    }
    return DefWindowProcW(h, m, w, l);
}
static IDispatch *ouvrir_fantome() {
    static bool classe = false;
    if (!classe) { WNDCLASSW wc = {}; wc.lpfnWndProc = proc_fantome; wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"LecteurFantome"; RegisterClassW(&wc); classe = true; }
    auto *p = new Hote; p->fantome = true;
    p->fen = CreateWindowExW(WS_EX_TOOLWINDOW, L"LecteurFantome", L"", WS_POPUP | WS_CLIPCHILDREN, 0, 0, 800, 600, g_fenetre, 0, GetModuleHandleW(0), 0);
    SetWindowLongPtrW(p->fen, GWLP_USERDATA, (LONG_PTR)p);
    if (FAILED(v_CoCreateInstance(CLSID_WebBrowser, 0, CLSCTX_INPROC_SERVER, IID_IOleObject, (void **)&p->obj))) { DestroyWindow(p->fen); return 0; }
    p->obj->SetClientSite(p);
    RECT r; GetClientRect(p->fen, &r); p->obj->DoVerb(OLEIVERB_INPLACEACTIVATE, 0, p, 0, p->fen, &r);
    p->obj->QueryInterface(IID_IWebBrowser2, (void **)&p->nav); if (!p->nav) { PostMessageW(p->fen, WM_CLOSE, 0, 0); return 0; }
    { CComQIPtr<IConnectionPointContainer> cpc(p->nav); CComPtr<IConnectionPoint> cp; DWORD cookie;
      if (cpc && SUCCEEDED(cpc->FindConnectionPoint(DIID_DWebBrowserEvents2, &cp))) cp->Advise((IDispatch *)p, &cookie); }
    p->nav->put_Silent(VARIANT_TRUE); p->nav->put_RegisterAsBrowser(VARIANT_TRUE);
    IDispatch *d = 0; p->nav->get_Application(&d); return d;
}

// ================================================================== scénario d'essai (captures, clics, scripts)
struct Etape { DWORD quand; int x, y; std::wstring capture, script, texte; bool fin; int phase; };   // phase : 1 survol, 2 bouton enfoncé, 3 relâché
static std::vector<Etape> g_etapes; static DWORD g_debut;
static void capturer(HWND h, const std::wstring &fichier) {
    RECT r; GetClientRect(h, &r); int W = r.right, H = r.bottom;
    HDC dc = GetDC(h), m = CreateCompatibleDC(dc);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = H;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 24; void *px;
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, 0, 0); HGDIOBJ old = SelectObject(m, b);
    POINT o = { 0, 0 }; ClientToScreen(h, &o); HDC e = GetDC(0); BitBlt(m, 0, 0, W, H, e, o.x, o.y, SRCCOPY | CAPTUREBLT); ReleaseDC(0, e); GdiFlush();
    DWORD taille = ((W * 3 + 3) & ~3) * H;
    BITMAPFILEHEADER fh = {}; fh.bfType = 0x4D42; fh.bfOffBits = sizeof(fh) + sizeof(bi.bmiHeader); fh.bfSize = fh.bfOffBits + taille;
    FILE *f; if (!_wfopen_s(&f, fichier.c_str(), L"wb")) { fwrite(&fh, sizeof(fh), 1, f); fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, f); fwrite(px, taille, 1, f); fclose(f); }
    SelectObject(m, old); DeleteObject(b); DeleteDC(m); ReleaseDC(h, dc); journal(L"capture : %s", fichier.c_str());
}
// un geste de souris d'essai : messages à la fenêtre sous le point ET souris virtuelle pour Director (isolation.h)
static HWND g_cible_texte = 0;                  // fenêtre du dernier geste : reçoit le texte d'essai (--texte)
static bool g_coords_page = false;              // --coords=page : les gestes d'essai sont en coordonnées de la PAGE (avant agrandissement)
static void cliquer(HWND h, int x, int y, int phase) {
    if (g_coords_page) { x = g_zone.left + (int)(x * g_facteur_pages + 0.5); y = g_zone.top + (int)(y * g_facteur_pages + 0.5); }
    POINT pt = { x, y }, ecran = { x, y }; HWND cible = h, c; ClientToScreen(h, &ecran);
    while ((c = ChildWindowFromPointEx(cible, pt, CWP_SKIPINVISIBLE)) && c != cible) { MapWindowPoints(cible, c, &pt, 1); cible = c; }
    LPARAM l = MAKELPARAM(pt.x, pt.y);
    g_souris_essai = true; g_souris_pos = ecran;
    if (phase == 1) PostMessageW(cible, WM_MOUSEMOVE, g_souris_bouton ? MK_LBUTTON : 0, l);
    else if (phase == 2) { g_souris_bouton = true; PostMessageW(cible, WM_LBUTTONDOWN, MK_LBUTTON, l); }
    else if (phase == 3) { g_souris_bouton = false; PostMessageW(cible, WM_LBUTTONUP, 0, l); }
    else if (phase == 4) { g_souris_droit = true; PostMessageW(cible, WM_RBUTTONDOWN, MK_RBUTTON, l); }
    else {                                     // un menu contextuel éventuel est refermé 2 s plus tard (EndMenu, par le fil de la fenêtre)
        g_souris_droit = false; PostMessageW(cible, WM_RBUTTONUP, 0, l); PostMessageW(cible, WM_CONTEXTMENU, (WPARAM)cible, MAKELPARAM(g_souris_pos.x, g_souris_pos.y));
        CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(2000); PostMessageW(g_fenetre, WM_APP + 7, 0, 0); return 0; }, 0, 0, 0);
    }
    static const wchar_t *noms[] = { L"", L"survol", L"enfoncé", L"relâché", L"droit enfoncé", L"droit relâché" };
    g_cible_texte = cible;
    wchar_t cl[64]; GetClassNameW(cible, cl, 64); journal(L"[souris] %s (%d,%d) -> fenêtre %s (%ld,%ld)", noms[phase], x, y, cl, pt.x, pt.y);
}
// MODE PILOTE (essais seulement, 2026-12-06 : parcours des pages des DVD-ROM « à la main ») : --pilote=<fichier texte> ;
// un fil relit le fichier toutes les 100 ms et chaque NOUVELLE ligne complète devient une étape jouée aussitôt :
//   clic x y | survol x y | droit x y | glisser x1 y1 x2 y2 | image <fichier.bmp> | script <code> | texte <t> | touche <t> | fin
// (coordonnées comme --clic : fenêtre, ou page avec --coords=page). Chaque commande prise est notée « [pilote] n : … ».
static std::wstring g_pilote_fichier; static CRITICAL_SECTION g_pilote_cs; static std::vector<std::wstring> g_pilote_lignes;
static void pilote_recevoir(DWORD t) {
    if (g_pilote_fichier.empty()) return;
    std::vector<std::wstring> l; EnterCriticalSection(&g_pilote_cs); l.swap(g_pilote_lignes); LeaveCriticalSection(&g_pilote_cs);
    static int n = 0;
    for (auto &c : l) {
        n++; journal(L"[pilote] %d : %s", n, c.c_str());
        DWORD q = t + 1; Etape e = {}; e.quand = q;
        auto mot = [&](const wchar_t *m) { size_t k = wcslen(m); return !c.compare(0, k, m) && (c.size() == k || c[k] == L' '); };
        auto reste = [&](size_t k) { return c.size() > k ? c.substr(k) : std::wstring(); };
        int x = 0, y = 0, x2 = 0, y2 = 0;
        if (mot(L"clic") || mot(L"survol") || mot(L"droit")) {
            bool clic = mot(L"clic"), droit = mot(L"droit"); swscanf_s(c.c_str() + c.find(L' '), L"%d %d", &x, &y);
            int fin = clic || droit ? 3 : 1;
            for (int ph = 1; ph <= fin; ph++) { Etape f = {}; f.x = x; f.y = y; f.phase = droit && ph > 1 ? ph + 2 : ph; f.quand = q + (ph - 1) * 150; g_etapes.push_back(f); }
        }
        else if (mot(L"glisser")) {
            swscanf_s(c.c_str() + 7, L"%d %d %d %d", &x, &y, &x2, &y2);
            auto pas = [&](int ph, int a, int b, DWORD d) { Etape f = {}; f.phase = ph; f.x = a; f.y = b; f.quand = q + d; g_etapes.push_back(f); };
            pas(1, x, y, 0); pas(2, x, y, 150);
            for (int k = 1; k <= 8; k++) pas(1, x + (x2 - x) * k / 8, y + (y2 - y) * k / 8, 150 + k * 120);
            pas(3, x2, y2, 150 + 9 * 120);
        }
        else if (mot(L"image")) { e.capture = reste(6); g_etapes.push_back(e); }
        else if (mot(L"script")) { e.script = reste(7); g_etapes.push_back(e); }
        else if (mot(L"valeur")) {                 // valeur <expression> : évaluée dans la fenêtre haute, notée au journal
            auto w2 = fenetre_haute();
            if (w2) {
                executer_dans(w2, L"try{top.document.title='HPEC:'+(" + reste(7) + L")}catch(e){top.document.title='HPEC:erreur '+e.message}");
                CComPtr<IHTMLDocument2> d; BSTR t = 0;
                if (SUCCEEDED(w2->get_document(&d)) && d && SUCCEEDED(d->get_title(&t)) && t) { journal(L"[pilote] valeur %s = %s", reste(7).c_str(), t + (wcslen(t) >= 5 ? 5 : 0)); SysFreeString(t); }
            }
        }
        else if (mot(L"texte")) { e.texte = reste(6); g_etapes.push_back(e); }
        else if (mot(L"touche")) {                 // touche <haut|bas|gauche|droite|valide|retour> : à la fenêtre qui a le clavier
            static const struct { const wchar_t *nom; WPARAM vk; } N[] = { { L"haut", VK_UP }, { L"bas", VK_DOWN }, { L"gauche", VK_LEFT }, { L"droite", VK_RIGHT }, { L"valide", VK_RETURN }, { L"retour", VK_BACK } };
            HWND f = GetFocus(), b = f ? f : g_fenetre; wchar_t cl[64] = L""; GetClassNameW(b, cl, 64); journal(L"[pilote] clavier : %s%s", cl, f ? L"" : L" (aucune fenêtre n'a le clavier)");
            for (auto &k : N) if (reste(7) == k.nom) { PostMessageW(b, WM_KEYDOWN, k.vk, 1); PostMessageW(b, WM_KEYUP, k.vk, 0xC0000001); }
        }
        else if (mot(L"fin")) { e.fin = true; g_etapes.push_back(e); }
        else journal(L"[pilote] commande inconnue : %s", c.c_str());
    }
}
static void pilote_demarrer() {
    InitializeCriticalSection(&g_pilote_cs);
    CreateThread(0, 0, [](LPVOID) -> DWORD {
        size_t lu = 0; std::string reste;
        for (;;) {
            Sleep(100); if (g_fenetre && !IsWindow(g_fenetre)) return 0;
            HANDLE f = CreateFileW(g_pilote_fichier.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
            if (f == INVALID_HANDLE_VALUE) continue;
            LARGE_INTEGER sz; GetFileSizeEx(f, &sz);
            if ((size_t)sz.QuadPart > lu) {
                std::string b((size_t)sz.QuadPart - lu, 0); LARGE_INTEGER p; p.QuadPart = lu; SetFilePointerEx(f, p, 0, FILE_BEGIN);
                DWORD n = 0; ReadFile(f, &b[0], (DWORD)b.size(), &n, 0); b.resize(n); lu += n; reste += b;
                size_t k;
                while ((k = reste.find('\n')) != std::string::npos) {
                    std::string ligne = reste.substr(0, k); reste.erase(0, k + 1);
                    while (!ligne.empty() && (ligne.back() == '\r' || ligne.back() == ' ')) ligne.pop_back();
                    if (ligne.empty()) continue;
                    int w = MultiByteToWideChar(CP_UTF8, 0, ligne.c_str(), (int)ligne.size(), 0, 0); std::wstring u(w, 0);
                    MultiByteToWideChar(CP_UTF8, 0, ligne.c_str(), (int)ligne.size(), &u[0], w);
                    EnterCriticalSection(&g_pilote_cs); g_pilote_lignes.push_back(u); LeaveCriticalSection(&g_pilote_cs);
                }
            }
            CloseHandle(f);
        }
    }, 0, 0, 0);
}

// ================================================================== plein écran : les pages agrandies d'un même facteur
// facteur = le plus grand qui fait tenir 800 × 600 dans la fenêtre (en pour cent entiers, comme le zoom du moteur HTML) ;
// les pages sont centrées, le reste est noir (les pages sont en 4:3, leur fond est noir)
static void calculer_zone(HWND h) {
    RECT c; GetClientRect(h, &c); int W = c.right, H = c.bottom; if (W <= 0 || H <= 0) return;
    // le moteur HTML zoome par pour cent entiers RAPPORTÉS à l'échelle d'affichage de Windows (mesuré : à 125 %, un zoom de
    // 150 donne un facteur 1,2) : on choisit le plus grand zoom entier qui tient, et le facteur exact qui en découle
    int ppp = 96; { HDC dc = GetDC(0); ppp = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(0, dc); }
    int ajuste = min(W * 100 / g_log_w, H * 100 / g_log_h);
    if (ajuste == 100) { g_zoom_pages = 100; g_facteur_pages = 1.0; }
    else { g_zoom_pages = max(10, ajuste * ppp / 96); g_facteur_pages = g_zoom_pages * 96.0 / ppp / 100.0; }
    int w = (int)(g_log_w * g_facteur_pages + 0.5), hh = (int)(g_log_h * g_facteur_pages + 0.5);
    g_zone = { (W - w) / 2, (H - hh) / 2, (W - w) / 2 + w, (H - hh) / 2 + hh };
}
// facteur RÉELLEMENT appliqué par le moteur HTML (screen.deviceXDPI / logicalXDPI), 0 si illisible
static double facteur_mesure() {
    CComPtr<IDispatch> d; if (!g_nav || FAILED(g_nav->get_Document(&d)) || !d) return 0;
    CComQIPtr<IHTMLDocument2> doc(d); CComPtr<IHTMLWindow2> w; CComPtr<IHTMLScreen> sc; if (!doc || FAILED(doc->get_parentWindow(&w)) || !w || FAILED(w->get_screen(&sc)) || !sc) return 0;
    CComQIPtr<IHTMLScreen2> s2(sc); long dev = 0, log = 0; if (!s2 || FAILED(s2->get_deviceXDPI(&dev)) || FAILED(s2->get_logicalXDPI(&log)) || !log) return 0;
    return (double)dev / log;
}
static void appliquer_zoom(bool toujours) {
    static int applique = 100; static bool corrige = false;
    if (toujours) corrige = false;
    if (!g_nav || (!toujours && applique == g_zoom_pages && g_zoom_pages == 100)) return;
    int ppp = 96; { HDC dc = GetDC(0); ppp = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(0, dc); }
    CComVariant z(g_zoom_pages); HRESULT hr = g_nav->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, &z, 0);
    double reel = facteur_mesure();
    if (applique != g_zoom_pages || FAILED(hr)) journal(L"[écran] pages × %.3f (%ld × %ld au centre ; zoom du moteur HTML %d, échelle %d ppp ; facteur mesuré %.3f) -> 0x%08X", g_facteur_pages, g_zone.right - g_zone.left, g_zone.bottom - g_zone.top, g_zoom_pages, ppp, reel, hr);
    applique = g_zoom_pages;
    // vérification : si le moteur n'applique pas le facteur voulu (autre échelle d'affichage, autre version de Windows),
    // le zoom demandé est corrigé dans la proportion mesurée, une fois
    if (reel > 0 && g_facteur_pages != 1.0 && !corrige && fabs(reel - g_facteur_pages) > 0.005 * g_facteur_pages) {
        corrige = true; int avant = g_zoom_pages;
        g_zoom_pages = max(10, (int)(g_zoom_pages * g_facteur_pages / reel));
        CComVariant z2(g_zoom_pages); g_nav->ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, &z2, 0);
        double r2 = facteur_mesure(); if (r2 > 0) g_facteur_pages = r2;
        journal(L"[écran] CORRECTION : le moteur appliquait × %.3f ; zoom %d -> %d, facteur mesuré × %.3f", reel, avant, g_zoom_pages, r2);
        applique = g_zoom_pages;
    }
}
// la page chargée déclare-t-elle la taille de fenêtre voulue ? (comme le lecteur d'origine) -> nouveau cadrage
static void taille_declaree(IDispatch *cadre) {
    if (!g_taille_des_pages || !cadre) return;
    int lw, lh; meta_taille(cadre, lw, lh); CComQIPtr<IWebBrowser2> wb(cadre);
    if (lw < 200 || lh < 150 || (lw == g_log_w && lh == g_log_h)) return;
    CComBSTR u; wb->get_LocationURL(&u);
    g_log_w = lw; g_log_h = lh; calculer_zone(g_fenetre);
    journal(L"[écran] la page demande %d × %d (%s) : pages × %.3f, %ld × %ld", lw, lh, u ? (wchar_t *)u : L"?", g_facteur_pages, g_zone.right - g_zone.left, g_zone.bottom - g_zone.top);
    if (g_hote.obj) { CComQIPtr<IOleInPlaceObject> ip(g_hote.obj); if (ip) ip->SetObjectRects(&g_zone, &g_zone); }
    appliquer_zoom(true); InvalidateRect(g_fenetre, 0, TRUE);
}
// ================================================================== bords d'ambiance (2026-11-23)
// Les pages (4:3 environ) ne remplissent pas un écran large : un vrai « widescreen » est impossible (les scènes Director sont
// des images fixes, rien n'existe hors du cadre). Les bandes libres prolongent donc les bords de la page : bande du bord
// prélevée à l'écran, réduite puis étirée (flou très doux), en miroir (les couleurs continuent depuis le bord), assombrie.
// ~20 images/s, dessinées par un fil à part (aucun message à la fenêtre des pages). --bords=noirs : bandes noires.
static bool g_bords_ambiance = true; static volatile LONG g_bords_attendu = 0;
#pragma comment(lib, "msimg32.lib")
static void peindre_bords(HDC dc) {
    RECT c; GetClientRect(g_fenetre, &c); RECT z = g_zone;
    int zw = z.right - z.left, zh = z.bottom - z.top; if (zw <= 0 || zh <= 0) return;
    struct Bande { RECT cible; RECT source; bool horiz; bool miroir_debut; };
    int ex = max(8, zw / 10), ey = max(8, zh / 10);           // épaisseur du bord prélevé
    Bande b[4] = {
        { { 0, 0, z.left, c.bottom }, { z.left, z.top, z.left + ex, z.bottom }, true, true },              // gauche
        { { z.right, 0, c.right, c.bottom }, { z.right - ex, z.top, z.right, z.bottom }, true, false },    // droite
        { { z.left, 0, z.right, z.top }, { z.left, z.top, z.right, z.top + ey }, false, true },            // haut
        { { z.left, z.bottom, z.right, c.bottom }, { z.left, z.bottom - ey, z.right, z.bottom }, false, false } };   // bas
    HDC ecran = GetDC(0); POINT o = { 0, 0 }; ClientToScreen(g_fenetre, &o);
    // petite image du bord (moyennée par HALFTONE), puis agrandissement BILINÉAIRE calculé ici (HALFTONE agrandit en pavés)
    const int PW = 6, PH = 24;
    static HDC petit = 0; static DWORD *pp = 0;
    if (!petit) { BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), PH, -PH, 1, 32, BI_RGB }; HBITMAP hb = CreateDIBSection(ecran, &bi, DIB_RGB_COLORS, (void **)&pp, 0, 0); petit = CreateCompatibleDC(ecran); SelectObject(petit, hb); }
    static HDC grand = 0; static DWORD *gp = 0; static HBITMAP gb = 0; static int gw = 0, gh = 0;
    for (auto &x : b) {
        int tw = x.cible.right - x.cible.left, th = x.cible.bottom - x.cible.top; if (tw <= 0 || th <= 0) continue;
        if (!g_bords_ambiance) { FillRect(dc, &x.cible, (HBRUSH)GetStockObject(BLACK_BRUSH)); continue; }
        int pw = x.horiz ? PW : PH, ph = x.horiz ? PH : PW;
        SetStretchBltMode(petit, HALFTONE); SetBrushOrgEx(petit, 0, 0, 0);
        StretchBlt(petit, 0, 0, pw, ph, ecran, o.x + x.source.left, o.y + x.source.top, x.source.right - x.source.left, x.source.bottom - x.source.top, SRCCOPY);
        GdiFlush();
        if (!grand || tw > gw || th > gh) {
            if (grand) { DeleteDC(grand); DeleteObject(gb); }
            gw = max(gw, tw); gh = max(gh, th);
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), gw, -gh, 1, 32, BI_RGB };
            gb = CreateDIBSection(ecran, &bi, DIB_RGB_COLORS, (void **)&gp, 0, 0); grand = CreateCompatibleDC(ecran); SelectObject(grand, gb);
        }
        for (int y = 0; y < th; y++) {
            float fy = ((y + 0.5f) * ph / th) - 0.5f; if (!x.horiz && x.miroir_debut) fy = ph - 1 - fy;
            fy = max(0.f, min((float)ph - 1, fy)); int y0 = (int)fy, y1 = min(ph - 1, y0 + 1); float ay = fy - y0;
            DWORD *ligne = gp + (size_t)y * gw;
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
static LRESULT CALLBACK proc_fenetre(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ERASEBKGND && g_taille_des_pages) return 1;
    if (m == WM_PAINT && g_taille_des_pages) { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }   // le fil des bords repeint
    if (m == WM_VOIX) { g_voix.reconnu(); return 0; }
    if (m == WM_TIMER && (w == 91 || w == 92)) {
        if (w == 92 && GetTickCount() - HoteShockwave::g_dernier_demarrage() < 4000) { SetTimer(h, 92, 500, 0); return 0; }   // un film s'ouvre : la voix attend
        KillTimer(h, (UINT_PTR)w); g_voix.appliquer_maintenant(); return 0; }
    if (m == WM_TIMER && w == 93) { KillTimer(h, 93); if (!g_video_active) ShowWindow(g_zone_video, SW_HIDE); return 0; }
    if (m == WM_APP + 7) { journal(L"[souris] menu contextuel refermé : %d", EndMenu()); return 0; }
    if (m == WM_APP + 12) {                        // lien sortant d'un film désactivé : retour à son menu (voir lien_sortant_annule)
        auto v = cadre_nomme(cadre_nomme(fenetre_haute(), L"topframe"), L"videospace");
        if (v) executer_dans(v, L"if(typeof GoMainMenu=='function')GoMainMenu();");
        return 0;
    }
    if (m == WM_EVENEMENT) { auto *e = (EvenementDiffere *)l; declencher(e->clsid, e->nom, e->args); delete e; return 0; }
    if (m == WM_VIDEO_EVENEMENT) { auto *e = (std::string *)l; video_evenement(*e); delete e; return 0; }
    if ((m == WM_TIMER && w == 78) || m == WM_APP + 2) {
        DWORD t = GetTickCount() - g_debut;
        pilote_recevoir(t);                        // mode pilote (essais) : commandes arrivées entre-temps, à jouer maintenant
        for (auto &e : g_etapes) if (e.quand && t >= e.quand) {
            e.quand = 0;
            if (!e.capture.empty()) capturer(h, e.capture);
            else if (!e.script.empty()) { journal(L"[essai] script : %s", e.script.c_str()); auto w2 = fenetre_haute(); if (w2) executer_dans(w2, e.script); }
            else if (!e.texte.empty()) {           // texte d'essai : caractères (« | » = Entrée) à la fenêtre du dernier geste
                journal(L"[essai] texte « %s »", e.texte.c_str());
                for (wchar_t c : e.texte) PostMessageW(g_cible_texte, WM_CHAR, c == L'|' ? L'\r' : c, 1);
            }
            else if (e.fin) { KillTimer(h, 78); DestroyWindow(h); return 0; }
            else cliquer(h, e.x, e.y, e.phase);
        }
        return 0;
    }
    if (m == WM_SIZE) {
        calculer_zone(h);
        if (g_hote.obj) { CComQIPtr<IOleInPlaceObject> ip(g_hote.obj); if (ip) ip->SetObjectRects(&g_zone, &g_zone); appliquer_zoom(true); }
        placer_video();
    }
    if (m == WM_DESTROY && g_video_processus) TerminateProcess(g_video_processus, 0);
    if (m == WM_DESTROY) { if (g_hote.obj) g_hote.obj->Close(OLECLOSE_NOSAVE); PostQuitMessage(0); }
    return DefWindowProcW(h, m, w, l);
}


// ================================================================== sentinelle du vrai registre (« rien ne sort »)
// Relevé, au début et à la fin de la session, des clés des éditeurs dans le VRAI registre (dates de dernière écriture,
// sous-clés comprises) : toute différence est consignée. Lecture seule. (2026-11-23 : une clé « rightmousing » de Shockwave
// est apparue une fois dans HKCU\Software\AppDataLow sans que l'écriture passe par nos détours ; non reproduite depuis.)
static void relever(HKEY racine, const std::wstring &chemin, std::map<std::wstring, ULONGLONG> &v, int profondeur = 0) {
    HKEY h; if (RegOpenKeyExW(racine, chemin.c_str(), 0, KEY_READ | KEY_WOW64_32KEY, &h) != ERROR_SUCCESS) return;
    FILETIME ft; DWORD n = 0;
    if (RegQueryInfoKeyW(h, 0, 0, 0, &n, 0, 0, 0, 0, 0, 0, &ft) == ERROR_SUCCESS) v[(racine == HKEY_CURRENT_USER ? L"HKCU\\" : L"HKLM\\") + chemin] = ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    for (DWORD i = 0; i < n && profondeur < 8; i++) { wchar_t nom[256]; DWORD l = 256; if (RegEnumKeyExW(h, i, nom, &l, 0, 0, 0, 0) == ERROR_SUCCESS) relever(racine, chemin + L"\\" + nom, v, profondeur + 1); }
    RegCloseKey(h);
}
static std::map<std::wstring, ULONGLONG> releve_registre() {
    std::map<std::wstring, ULONGLONG> v;
    for (auto e : { L"Adobe", L"Macromedia", L"Apple Computer, Inc.", L"Apple Inc." }) {
        relever(HKEY_CURRENT_USER, std::wstring(L"Software\\") + e, v);
        relever(HKEY_CURRENT_USER, std::wstring(L"Software\\AppDataLow\\Software\\") + e, v);
        relever(HKEY_LOCAL_MACHINE, std::wstring(L"Software\\") + e, v);
    }
    return v;
}
static std::map<std::wstring, ULONGLONG> g_releve;
static void sentinelle_fin() {
    auto apres = releve_registre(); int n = 0;
    for (auto &k : apres) { auto it = g_releve.find(k.first); if (it == g_releve.end() || it->second != k.second) { journal(L"[SENTINELLE] registre réel MODIFIÉ pendant la session : %s", k.first.c_str()); n++; } }
    for (auto &k : g_releve) if (!apres.count(k.first)) { journal(L"[SENTINELLE] registre réel : clé disparue %s", k.first.c_str()); n++; }
    journal(L"[sentinelle] registre réel des éditeurs : %d clé(s) relevée(s), %d différence(s)", (int)apres.size(), n);
}

static std::wstring module_de(void *adr) {
    HMODULE m = 0; wchar_t n[MAX_PATH] = L"?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)adr, &m)) GetModuleFileNameW(m, n, MAX_PATH);
    wchar_t b[MAX_PATH + 40]; swprintf(b, MAX_PATH + 40, L"%s+0x%X", wcsrchr(n, L'\\') ? wcsrchr(n, L'\\') + 1 : n, (unsigned)((BYTE *)adr - (BYTE *)m)); return b;
}
static LONG CALLBACK exception_vue(EXCEPTION_POINTERS *e) {
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c == 0xC0000005 || c == 0xC000001D || c == 0xC0000096 || c == 0xC00000FD || c == 0xC0000409 || c == 0xC0000374) {
        journal(L"[EXCEPTION] 0x%08X à %s, adresse visée %p (thread %lu)", c, module_de(e->ExceptionRecord->ExceptionAddress).c_str(),
                e->ExceptionRecord->NumberParameters > 1 ? (void *)e->ExceptionRecord->ExceptionInformation[1] : 0, GetCurrentThreadId());
        DWORD *pile = (DWORD *)e->ContextRecord->Esp; int vus = 0;
        for (int i = 0; i < 256 && vus < 16; i++) { if (IsBadReadPtr(pile + i, 4)) break; std::wstring m = module_de((void *)pile[i]); if (m[0] != L'?') { journal(L"   pile[%d] %s", i, m.c_str()); vus++; } }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// ================================================================== --film=<film Director> : un film seul, comme son projecteur
// Les programmes des DVD qui étaient des PROJECTEURS Director (démo du jeu de cartes de HP1, Rappeltout…) : leurs films,
// extraits par extraire_projecteur.py, sont joués par notre Shockwave dans une page minimale fabriquée ici, à la taille
// de leur scène (lue dans le film : bloc de configuration « DRCF » trouvé par la carte du fichier).
static bool scene_du_film(const std::wstring &f, int &w, int &h) {
    FILE *fp; if (_wfopen_s(&fp, f.c_str(), L"rb")) return false;
    std::vector<unsigned char> b(1 << 20); size_t n = fread(b.data(), 1, b.size(), fp); fclose(fp); b.resize(n);
    if (n < 64) return false;
    bool xfir = !memcmp(b.data(), "XFIR", 4), rifx = !memcmp(b.data(), "RIFX", 4); if (!xfir && !rifx) return false;
    const char *code = xfir ? "FCRD" : "DRCF";
    for (size_t i = 12; i + 12 < n; i++) if (!memcmp(&b[i], code, 4)) {
        unsigned o = xfir ? (b[i + 8] | b[i + 9] << 8 | b[i + 10] << 16 | (unsigned)b[i + 11] << 24) : ((unsigned)b[i + 8] << 24 | b[i + 9] << 16 | b[i + 10] << 8 | b[i + 11]);
        if (o + 8 + 12 > n || memcmp(&b[o], code, 4)) continue;
        auto be16 = [&](size_t k) { return (short)(b[o + 8 + k] << 8 | b[o + 8 + k + 1]); };   // données de configuration : gros-boutistes
        int haut = be16(4), gauche = be16(6), bas = be16(8), droite = be16(10);
        if (droite - gauche > 16 && bas - haut > 16) { w = droite - gauche; h = bas - haut; return true; }
    }
    return false;
}
static std::wstring page_du_film(const std::wstring &film, const std::wstring &ici) {
    int w = 640, h = 480; bool lu = scene_du_film(film, w, h);
    wchar_t url[4096]; DWORD nu = 4096; UrlCreateFromPathW(film.c_str(), url, &nu, 0);
    std::wstring dossier = ici + L"pages\\"; CreateDirectoryW(dossier.c_str(), 0);
    std::wstring page = dossier + L"film_" + std::to_wstring(std::hash<std::wstring>()(minus(film))) + L".htm";
    wchar_t html[8192];
    swprintf(html, 8192, L"<html><head><meta name=\"window_width\" content=\"%d\"><meta name=\"window_height\" content=\"%d\"></head>"
        L"<body bgcolor=\"#000000\" leftmargin=0 topmargin=0 marginwidth=0 marginheight=0 scroll=no>"
        L"<object classid=\"clsid:166B1BCA-3F9C-11CF-8075-444553540000\" width=%d height=%d id=film>"
        L"<param name=src value=\"%s\"><param name=swStretchStyle value=none><param name=swRemote value=\"swContextMenu='false'\"></object></body></html>",
        w, h, w, h, url);
    FILE *fp; if (!_wfopen_s(&fp, page.c_str(), L"w, ccs=UTF-8")) { fputws(html, fp); fclose(fp); }
    journal(L"[film] %s : scène %d × %d%s -> %s", film.c_str(), w, h, lu ? L"" : L" (taille non lue, par défaut)", page.c_str());
    return page;
}

// ================================================================== --projecteur=<projecteur Director> --moteur=<dossier>
// Les programmes des DVD faits en PROJECTEUR Director (Rappeltout de HP1…) ouvrent des fenêtres (films en fenêtre) que
// Shockwave ignore. Pour un comportement identique, on héberge LEUR moteur (Director 8.5 : Proj.dll, DIRAPI, IML32, sorti
// du projecteur par extraire_moteur.py), isolé comme Shockwave, et on l'appelle comme le faisait le petit lanceur du
// projecteur : ProjectorMain(hInstance, hPrev, ligne de commande, affichage, &info), info = { 1, 0x18, 0, 0, 0, mode }
// (mesuré dans le lanceur ; mode 1 = Proj.dll à côté du projecteur). Le projecteur n'est jamais exécuté : Proj.dll le relit
// comme données (films, Xtras embarqués).
// essais du projecteur hébergé : --clic=x,y,ms (coordonnées dans la fenêtre principale du projecteur) et --image=f.bmp,ms
// (capture de tout l'écran : le projecteur ouvre ses propres fenêtres) ; un fil à part, souris d'essai pour le moteur
struct EssaiProj { DWORD quand; int x, y; std::wstring image; };
static HWND g_scene_proj = 0;                     // fenêtre de scène du projecteur (repérée par le fil de présentation)
static std::vector<EssaiProj> g_essais_proj;
static HWND fenetre_projecteur() {               // la scène repérée ; à défaut, la plus grande fenêtre visible du projecteur
    if (g_scene_proj && IsWindow(g_scene_proj)) return g_scene_proj;
    struct C { HWND h = 0; long aire = 0; } c;
    EnumWindows([](HWND h, LPARAM l) -> BOOL { DWORD pid; GetWindowThreadProcessId(h, &pid); auto *c = (C *)l;
        wchar_t cl[64]; GetClassNameW(h, cl, 64); if (!wcscmp(cl, L"FondProjecteur") || !wcscmp(cl, L"ImlWinBackdropClass")) return TRUE;
        if (pid == GetCurrentProcessId() && IsWindowVisible(h)) { RECT r; GetWindowRect(h, &r); long a = (r.right - r.left) * (r.bottom - r.top); if (a > c->aire) { c->aire = a; c->h = h; } }
        return TRUE; }, (LPARAM)&c);
    return c.h;
}
static DWORD WINAPI fil_essais_projecteur(LPVOID) {
    DWORD t0 = GetTickCount();
    for (auto &e : g_essais_proj) {
        while (GetTickCount() - t0 < e.quand) Sleep(20);
        if (!e.image.empty()) {
            int W = GetSystemMetrics(SM_CXSCREEN), H = GetSystemMetrics(SM_CYSCREEN); HDC s = GetDC(0), m = CreateCompatibleDC(s);
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), W, H, 1, 24, BI_RGB }; void *px; HBITMAP b = CreateDIBSection(s, &bi, DIB_RGB_COLORS, &px, 0, 0);
            HGDIOBJ old = SelectObject(m, b); BitBlt(m, 0, 0, W, H, s, 0, 0, SRCCOPY | CAPTUREBLT); GdiFlush();
            DWORD taille = ((W * 3 + 3) & ~3) * H; BITMAPFILEHEADER fh = {}; fh.bfType = 0x4D42; fh.bfOffBits = sizeof(fh) + sizeof(bi.bmiHeader); fh.bfSize = fh.bfOffBits + taille;
            FILE *f; if (!_wfopen_s(&f, e.image.c_str(), L"wb")) { fwrite(&fh, sizeof(fh), 1, f); fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, f); fwrite(px, taille, 1, f); fclose(f); }
            SelectObject(m, old); DeleteObject(b); DeleteDC(m); ReleaseDC(0, s); journal(L"[essai] capture %s", e.image.c_str());
            continue;
        }
        HWND w = fenetre_projecteur(); if (!w) { journal(L"[essai] pas de fenêtre du projecteur"); continue; }
        POINT ecran = { e.x, e.y }; ClientToScreen(w, &ecran);
        HWND cible = WindowFromPoint(ecran); POINT pt = ecran; ScreenToClient(cible, &pt); LPARAM l = MAKELPARAM(pt.x, pt.y);
        g_souris_essai = true; g_souris_pos = ecran;
        PostMessageW(cible, WM_MOUSEMOVE, 0, l); Sleep(150);
        g_souris_bouton = true; PostMessageW(cible, WM_LBUTTONDOWN, MK_LBUTTON, l); Sleep(150);
        g_souris_bouton = false; PostMessageW(cible, WM_LBUTTONUP, 0, l);
        wchar_t cl[64]; GetClassNameW(cible, cl, 64); journal(L"[essai] clic (%d,%d) -> fenêtre %s", e.x, e.y, cl);
    }
    return 0;
}
// RENDRE LA MAIN (parcours du 2026-12-06 : démo de cartes de HP1 fermée → Windows donnait le premier plan à une autre
// fenêtre, celle du DVD restait derrière) : la fenêtre qui avait la main quand le programme a été lancé (le DVD, où le
// joueur a cliqué) la reprend à la fermeture. C'est NOUS qui l'avons à ce moment : Windows nous laisse la donner.
static HWND g_avant_projecteur = 0;
static void rendre_la_main() {
    if (!g_avant_projecteur || !IsWindow(g_avant_projecteur)) return;
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId()) return;            // la main est déjà ailleurs : on n'y touche pas
    AllowSetForegroundWindow(ASFW_ANY); SetForegroundWindow(g_avant_projecteur);
    journal(L"[projecteur] la main revient à la fenêtre d'avant");
}
static int heberger_projecteur(int argc, wchar_t **argv, const std::wstring &ici) {
    g_avant_projecteur = GetForegroundWindow();
    for (int i = 1; i < argc; i++) {
        EssaiProj e = {};
        if (!wcsncmp(argv[i], L"--clic=", 7)) swscanf_s(argv[i] + 7, L"%d,%d,%lu", &e.x, &e.y, &e.quand);
        else if (!wcsncmp(argv[i], L"--image=", 8)) { std::wstring a = argv[i] + 8; size_t v = a.rfind(L','); e.image = a.substr(0, v); e.quand = _wtoi(a.substr(v + 1).c_str()); }
        else continue;
        g_essais_proj.push_back(e);
    }
    if (!g_essais_proj.empty()) {
        std::sort(g_essais_proj.begin(), g_essais_proj.end(), [](const EssaiProj &a, const EssaiProj &b) { return a.quand < b.quand; });
        CreateThread(0, 0, fil_essais_projecteur, 0, 0, 0);
        DWORD fin = g_essais_proj.back().quand + 1500;
        CreateThread(0, 0, [](LPVOID p) -> DWORD { Sleep((DWORD)(UINT_PTR)p); journal(L"[essai] fin"); sentinelle_fin(); journal(L"fin"); if (g_log) fflush(g_log); TerminateProcess(GetCurrentProcess(), 0); return 0; }, (LPVOID)(UINT_PTR)fin, 0, 0);
    }
    std::wstring projecteur, moteur;
    for (int i = 1; i < argc; i++) { if (!wcsncmp(argv[i], L"--projecteur=", 13)) projecteur = argv[i] + 13; if (!wcsncmp(argv[i], L"--moteur=", 9)) moteur = argv[i] + 9; }
    // --economiseur : le projecteur est un ÉCONOMISEUR D'ÉCRAN (HP2 : projecteur sorti de l'enveloppe CineMac par
    // extraire_economiseur.py). Son film ne gère aucune sortie : c'est l'enveloppe qui l'arrêtait au moindre geste (accroches
    // souris/clavier « mickey »). Même règle ici, par simple lecture de l'état de la souris et du clavier (aucune accroche
    // installée) : mouvement de souris au-delà de quelques pixels, bouton ou touche -> fin.
    static bool economiseur = false;
    for (int i = 1; i < argc; i++) if (!wcscmp(argv[i], L"--economiseur")) economiseur = true;
    if (moteur.empty()) moteur = projecteur.substr(0, projecteur.find_last_of(L'\\') + 1) + L"moteur";
    if (moteur.back() != L'\\') moteur += L'\\';
    g_moteur = moteur; g_racine = moteur;
    // dossier temporaire du moteur : dans les données inscriptibles, un par moteur (le moteur peut être en lecture seule)
    g_temp_isole = ici + L"temp\\" + std::to_wstring(std::hash<std::wstring>()(minus(moteur))) + L"\\"; SHCreateDirectoryExW(0, g_temp_isole.c_str(), 0);
    { int n = WideCharToMultiByte(CP_ACP, 0, projecteur.c_str(), -1, 0, 0, 0, 0); g_projecteur.assign(n, 0); WideCharToMultiByte(CP_ACP, 0, projecteur.c_str(), -1, &g_projecteur[0], n, 0, 0); g_projecteur.resize(n - 1); }
    g_dossier_film = projecteur.substr(0, projecteur.find_last_of(L'\\') + 1);
    std::wstring nom = g_dossier_film.substr(0, g_dossier_film.size() - 1); nom = nom.substr(nom.find_last_of(L'\\') + 1);
    g_sauvegardes = ici + L"sauvegardes\\" + nom + L"\\";
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--sauvegardes=", 14)) { g_sauvegardes = argv[i] + 14; if (g_sauvegardes.back() != L'\\') g_sauvegardes += L'\\'; }
    journal(L"[projecteur] %s ; moteur %s ; écritures -> %s", projecteur.c_str(), moteur.c_str(), g_sauvegardes.c_str());
    preparer_isolation(argc, argv);
    SetCurrentDirectoryW(g_dossier_film.c_str());
    HMODULE proj = LoadLibraryExW((moteur + L"Proj.dll").c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH);
    detourner_nouveaux();
    if (!proj) { journal(L"[projecteur] Proj.dll introuvable (%lu)", GetLastError()); return 4; }
    typedef int (WINAPI *PM)(HINSTANCE, HINSTANCE, LPSTR, int, void *);
    PM pm = (PM)GetProcAddress(proj, "ProjectorMain"); if (!pm) { journal(L"[projecteur] ProjectorMain absent"); return 5; }
    // PRÉSENTATION (2026-11-23) : un projecteur FENÊTRÉ (Rappeltout…) était un petit programme de bureau ; ses
    // fenêtres s'ouvrent PAR-DESSUS le contenu déjà en plein écran (menu du DVD dans le launcher), TOUJOURS AU PREMIER
    // PLAN, centrées ensemble (même écart pour toutes : leur disposition d'origine est gardée) ; les fermer ramène au
    // contenu. Un projecteur réglé en plein écran (fond ImlWinBackdropClass : démo de cartes) garde son plein écran natif.
    static HWND fond = 0;
    CreateThread(0, 0, [](LPVOID) -> DWORD {
        static std::set<HWND> vues; int dx = 0, dy = 0; bool centre = false;
        DWORD t0 = GetTickCount(); POINT p0 = {}; bool arme = false;
        for (;;) {
            Sleep(40);
            if (economiseur) {
                // une seconde de grâce (l'écran se met en place, la touche ou le clic qui l'a lancé se relâche), puis la
                // position de départ ; ensuite tout geste arrête l'économiseur
                if (!arme) { if (GetTickCount() - t0 > 1000) { GetCursorPos(&p0); for (int k = 1; k < 256; k++) GetAsyncKeyState(k); arme = true; } }
                else {
                    POINT p; GetCursorPos(&p); const wchar_t *pourquoi = 0;
                    if (abs(p.x - p0.x) > 4 || abs(p.y - p0.y) > 4) pourquoi = L"souris déplacée";
                    for (int k = 1; k < 256 && !pourquoi; k++) if (GetAsyncKeyState(k) & 0x8001) pourquoi = k <= VK_XBUTTON2 && k != VK_CANCEL ? L"bouton de souris" : L"touche";
                    if (pourquoi) { journal(L"[économiseur] %s : fin", pourquoi); rendre_la_main(); sentinelle_fin(); journal(L"fin"); if (g_log) fflush(g_log); TerminateProcess(GetCurrentProcess(), 0); }
                }
            }
            if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000)) { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
                if (pid == GetCurrentProcessId()) { journal(L"[projecteur] Échap : fin"); rendre_la_main(); sentinelle_fin(); journal(L"fin"); if (g_log) fflush(g_log); TerminateProcess(GetCurrentProcess(), 0); } }
            struct L { std::vector<HWND> v; } l;
            EnumWindows([](HWND h, LPARAM p) -> BOOL { DWORD pid; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId() && IsWindowVisible(h)) ((L *)p)->v.push_back(h); return TRUE; }, (LPARAM)&l);
            bool fond_director = false;
            for (HWND h : l.v) { wchar_t cl[64]; GetClassNameW(h, cl, 64); if (!wcscmp(cl, L"ImlWinBackdropClass")) fond_director = true; }
            if (fond_director && fond) { ShowWindow(fond, SW_HIDE); }
            for (HWND h : l.v) {
                if (h == fond || vues.count(h)) continue;
                wchar_t cl[64]; GetClassNameW(h, cl, 64); if (!wcscmp(cl, L"ImlWinBackdropClass")) { vues.insert(h); continue; }
                RECT r; GetWindowRect(h, &r);
                // fenêtres utilitaires de Director (hors écran, minuscules) : ni scène ni film en fenêtre, on les ignore
                // (la scène naît hors écran en 166 × 47 puis est placée : réexaminée tant qu'elle n'est pas à sa place)
                if (IsIconic(h) || r.left <= -10000 || r.top <= -10000 || r.right - r.left < 100 || r.bottom - r.top < 100) continue;
                vues.insert(h);
                { wchar_t ti[128] = L""; GetWindowTextW(h, ti, 128); journal(L"[projecteur] fenêtre %s « %s » (%ld,%ld) %ld × %ld, style 0x%08lX", cl, ti, r.left, r.top, r.right - r.left, r.bottom - r.top, GetWindowLongW(h, GWL_STYLE)); }

                if (fond_director) continue;                       // plein écran natif : Director place déjà tout
                if (!centre) {                                     // la première fenêtre est la scène : écart qui la centre
                    MONITORINFO mi = { sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);
                    dx = (mi.rcMonitor.left + mi.rcMonitor.right - (r.right - r.left)) / 2 - r.left; dy = (mi.rcMonitor.top + mi.rcMonitor.bottom - (r.bottom - r.top)) / 2 - r.top; centre = true;
                    journal(L"[projecteur] scène %ld × %ld centrée (écart %d, %d)", r.right - r.left, r.bottom - r.top, dx, dy); g_scene_proj = h;
                }
                SetWindowPos(h, HWND_TOPMOST, r.left + dx, r.top + dy, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
            }
            if (!fond_director) for (HWND h : l.v) if (vues.count(h) && !(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST)) {
                wchar_t cl[64]; GetClassNameW(h, cl, 64); if (wcscmp(cl, L"ImlWinBackdropClass")) SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
        }
    }, 0, 0, 0);
    DWORD info[6] = { 1, 0x18, 0, 0, 0, 1 };
    char ligne[4] = "";
    journal(L"[projecteur] ProjectorMain…");
    int r = pm(GetModuleHandleW(0), 0, ligne, SW_SHOWNORMAL, info);
    journal(L"[projecteur] ProjectorMain -> %d", r);
    rendre_la_main(); sentinelle_fin(); journal(L"fin"); if (g_log) fflush(g_log); TerminateProcess(GetCurrentProcess(), 0); return r;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
    int argc; wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(0, exe, MAX_PATH);
    // « ici » = le dossier des DONNÉES inscriptibles : --donnees=… (launcher installé : %LOCALAPPDATA%\Enhanced Collection\…),
    // sinon le dossier du lecteur (essais)
    std::wstring ici = exe; ici = ici.substr(0, ici.find_last_of(L'\\') + 1);
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--donnees=", 10)) { ici = argv[i] + 10; if (ici.back() != L'\\') ici += L'\\'; SHCreateDirectoryExW(0, ici.c_str(), 0); }
    g_donnees = ici; g_dossier_profil = ici + L"profil_shockwave\\";
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--preferences=", 14)) {   // préférences des jeux → sauvegardes
        g_dossier_prefs = argv[i] + 14; if (g_dossier_prefs.back() != L'\\') g_dossier_prefs += L'\\'; SHCreateDirectoryExW(0, g_dossier_prefs.c_str(), 0); }
    SetProcessDPIAware();
    // journal : un projecteur lancé par une page (InterActual.Launch) tourne PENDANT le lecteur qui l'a lancé : fichier à part
    bool en_projecteur = false; for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--projecteur=", 13)) en_projecteur = true;
    // partagé en lecture : le launcher (et les essais) peuvent le lire pendant la session
    g_log = _wfsopen((ici + (en_projecteur ? L"lecteur_interactual_projecteur.log" : L"lecteur_interactual.log")).c_str(), L"w, ccs=UTF-8", _SH_DENYWR);
    AddVectoredExceptionHandler(1, exception_vue);
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--projecteur=", 13)) { g_releve = releve_registre(); return heberger_projecteur(argc, argv, ici); }
    if (argc < 3) return 1;
    g_racine = argv[1]; if (g_racine.back() != L'\\') g_racine += L'\\';
    std::wstring depart = argv[2];
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--film=", 7)) {
        std::wstring film = argv[i] + 7; depart = page_du_film(film, ici);
        // fichiers des Xtras du disque (FileIO…) : surcouche de sauvegarde ; par défaut « <lecteur>\sauvegardes\<dossier du film> »
        g_dossier_film = film.substr(0, film.find_last_of(L'\\') + 1);
        std::wstring nom = g_dossier_film.substr(0, g_dossier_film.size() - 1); nom = nom.substr(nom.find_last_of(L'\\') + 1);
        g_sauvegardes = ici + L"sauvegardes\\" + nom + L"\\";
    }
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--sauvegardes=", 14)) { g_sauvegardes = argv[i] + 14; if (g_sauvegardes.back() != L'\\') g_sauvegardes += L'\\'; g_sauvegardes_base = g_sauvegardes; }
    if (!g_dossier_film.empty()) journal(L"[film] fichiers écrits par ses Xtras -> %s", g_sauvegardes.c_str());
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--disque=", 9)) { g_disque = argv[i] + 9; if (g_disque.back() != L'\\') g_disque += L'\\'; }
    journal(L"disque : %s ; page de départ : %s", g_disque.c_str(), depart.c_str());
    g_releve = releve_registre();

    // RIEN NE SORT : WinInet (sur lequel reposent le moteur HTML et ses téléchargements) passe hors ligne pour CE processus
    // (réglage du processus seulement, rien n'est écrit dans Windows)
    { wchar_t v[4] = L""; GetEnvironmentVariableW(L"LECTEUR_EN_LIGNE", v, 4); g_hors_ligne = v[0] != L'1'; }
    if (g_hors_ligne) { INTERNET_CONNECTED_INFO ci = { INTERNET_STATE_DISCONNECTED_BY_USER, ISO_FORCE_DISCONNECTED };
      BOOL ok = InternetSetOptionW(0, INTERNET_OPTION_CONNECTED_STATE, &ci, sizeof(ci)); journal(L"WinInet hors ligne pour le processus -> %d", ok); }
    // le moteur HTML d'Internet Explorer et ses moteurs de script : seul leur COM est détourné (+ verrous réseau)
    for (auto m : { L"mshtml.dll", L"urlmon.dll", L"ieframe.dll", L"jscript.dll", L"jscript9.dll", L"vbscript.dll", L"shdocvw.dll", L"msxml3.dll" }) g_systeme.insert(m);
    preparer_isolation(argc, argv);
    classe_interne(CLSID_LECTEUR, creer_lecteur);
    classe_interne(CLSID_ONEVOICE, creer_onevoice);
    classe_interne(L"{166B1BCA-3F9C-11CF-8075-444553540000}", creer_hote_shockwave);   // Shockwave : notre hôte, qui héberge le vrai
    classe_interne(L"{233C1507-6A77-46A4-9443-F871F945D258}", creer_hote_shockwave);   // … et sa classe moderne (SWCtl.SWCtl = SWCtl.SWCtl.12, table ProgId du MSI)
    g_swdir = v_LoadLibraryW((g_racine + L"Director\\SwDir.dll").c_str());
    detourner_nouveaux();

    WNDCLASSW wc = {}; wc.lpfnWndProc = proc_fenetre; wc.hInstance = inst; wc.lpszClassName = L"LecteurInterActual"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&wc);
    // PLEIN ÉCRAN par défaut (l'écran où est la souris) ; --fenetre : 800 × 600 encadrée (essais) ; --taille=L,H : fenêtre
    // sans bord de cette taille en haut à gauche (essais d'une définition d'écran) ; --dessus : essais, au premier plan
    bool dessus = false, fenetre = false; int tl = 0, th = 0;
    for (int i = 3; i < argc; i++) { if (!wcscmp(argv[i], L"--dessus")) dessus = true; if (!wcscmp(argv[i], L"--fenetre")) fenetre = true; if (!wcsncmp(argv[i], L"--taille=", 9)) swscanf_s(argv[i] + 9, L"%d,%d", &tl, &th); }
    DWORD ex = dessus ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST : 0;
    if (fenetre) {
        RECT rc = { 0, 0, 800, 600 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
        g_fenetre = CreateWindowExW(ex, L"LecteurInterActual", L"Lecteur InterActual — Enhanced Collection",
                                    WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN, dessus ? 0 : CW_USEDEFAULT, dessus ? 0 : CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, 0, 0, inst, 0);
    } else {
        RECT ecr;
        if (tl > 0 && th > 0) ecr = { 0, 0, tl, th };
        else { POINT p; GetCursorPos(&p); MONITORINFO mi = { sizeof(mi) }; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY), &mi); ecr = mi.rcMonitor; g_plein_ecran = true; }
        g_fenetre = CreateWindowExW(ex, L"LecteurInterActual", L"Lecteur InterActual — Enhanced Collection",
                                    WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN, ecr.left, ecr.top, ecr.right - ecr.left, ecr.bottom - ecr.top, 0, 0, inst, 0);
        // au premier plan (le launcher qui nous lance l'autorise : AllowSetForegroundWindow) ; consigné s'il est refusé
        if (!dessus) { BOOL ok = SetForegroundWindow(g_fenetre); BringWindowToTop(g_fenetre); journal(L"[écran] premier plan -> %d", ok); }
    }
    g_taille_des_pages = !fenetre;
    for (int i = 3; i < argc; i++) if (!wcscmp(argv[i], L"--bords=noirs")) g_bords_ambiance = false;
    if (g_taille_des_pages) CreateThread(0, 0, [](LPVOID) -> DWORD {
        for (;;) { Sleep(50); if (!IsWindow(g_fenetre)) return 0; HDC dc = GetDCEx(g_fenetre, 0, DCX_CACHE | DCX_CLIPCHILDREN); if (dc) { peindre_bords(dc); ReleaseDC(g_fenetre, dc); } } }, 0, 0, 0);
    calculer_zone(g_fenetre);
    journal(L"[écran] fenêtre %s, pages × %.3f", fenetre ? L"800 × 600" : g_plein_ecran ? L"plein écran" : L"sans bord (essai)", g_facteur_pages);

    // commande vocale : grammaires du disque (cache propre à chaque disque), langue des pages
    g_voix.disque = g_disque; g_voix.fenetre = g_fenetre;
    // --langue : langue du launcher → grammaires de la commande vocale ET langue que voient les pages (langue_imposee)
    for (int i = 1; i < argc; i++) if (!wcsncmp(argv[i], L"--langue-launcher=", 18)) visionneuse_langue(argv[i] + 18);   // langue du launcher
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--langue=", 9)) { g_voix.langue = argv[i] + 9; g_locale = locale_de(g_voix.langue); }
    g_voix.cache = ici + L"voix_cache\\" + std::to_wstring(std::hash<std::wstring>()(minus(g_disque))) + L"\\";
    HRESULT hr = v_CoCreateInstance(CLSID_WebBrowser, 0, CLSCTX_INPROC_SERVER, IID_IOleObject, (void **)&g_hote.obj);
    journal(L"navigateur -> 0x%08X", hr); if (FAILED(hr)) return 3;
    g_hote.obj->SetClientSite(&g_hote);
    RECT r = g_zone;
    g_hote.obj->DoVerb(OLEIVERB_INPLACEACTIVATE, 0, &g_hote, 0, g_fenetre, &r);
    g_hote.obj->QueryInterface(IID_IWebBrowser2, (void **)&g_nav);
    { CComQIPtr<IConnectionPointContainer> cpc(g_nav); CComPtr<IConnectionPoint> cp; DWORD cookie;
      if (cpc && SUCCEEDED(cpc->FindConnectionPoint(DIID_DWebBrowserEvents2, &cp))) cp->Advise((IDispatch *)&g_hote, &cookie); }
    g_nav->put_Silent(VARIANT_TRUE);                 // pas de boîte d'erreur de script (consignées par ailleurs)
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--correctifs=", 13)) g_fichier_correctifs = argv[i] + 13;
    for (int i = 3; i < argc; i++) {
        if (!wcsncmp(argv[i], L"--video=", 8)) g_video = argv[i] + 8;
        else if (!wcsncmp(argv[i], L"--vlc=", 6)) g_vlc = argv[i] + 6;
        else if (!wcsncmp(argv[i], L"--iso=", 6)) g_iso = argv[i] + 6;
        else if (!wcsncmp(argv[i], L"--correctifs-video=", 19)) g_correctifs_video = argv[i] + 19;
    }
    { WNDCLASSW cz = {}; cz.lpfnWndProc = proc_zone_video; cz.hInstance = inst; cz.lpszClassName = L"LecteurZoneVideo"; cz.hCursor = LoadCursor(0, IDC_ARROW);
      cz.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&cz);
      g_zone_video = CreateWindowExW(0, L"LecteurZoneVideo", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 1, 1, g_fenetre, 0, inst, 0);
      journal(L"[vidéo] %s", video_disponible() ? (L"image du DVD : " + g_iso).c_str() : L"pas d'image du DVD : lecteur sans décodeur"); }
    { wchar_t e[MAX_PATH]; GetModuleFileNameW(0, e, MAX_PATH); std::wstring d = e; inscrire_correctifs(d.substr(0, d.find_last_of(L'\\') + 1)); }
    detourner_nouveaux();
    std::wstring u = depart.rfind(L"file:", 0) == 0 ? depart : url_de(depart);
    CComVariant vide; hr = g_nav->Navigate(CComBSTR(u.c_str()), &vide, &vide, &vide, &vide); journal(L"Navigate(%s) -> 0x%08X", u.c_str(), hr);

    bool scenario = false; DWORD derniere = 0;
    for (int i = 3; i < argc; i++) if (!wcscmp(argv[i], L"--coords=page")) g_coords_page = true;
    for (int i = 3; i < argc; i++) {
        Etape e = {};
        if (!wcsncmp(argv[i], L"--glisser=", 10)) {   // glisser x1,y1 -> x2,y2 : survol, enfoncé, 8 déplacements, relâché
            int x1, y1, x2, y2; DWORD t; swscanf_s(argv[i] + 10, L"%d,%d,%d,%d,%lu", &x1, &y1, &x2, &y2, &t);
            auto pas = [&](int ph, int x, int y, DWORD q) { Etape f = {}; f.phase = ph; f.x = x; f.y = y; f.quand = q; g_etapes.push_back(f); };
            pas(1, x1, y1, t); pas(2, x1, y1, t + 150);
            for (int k = 1; k <= 8; k++) pas(1, x1 + (x2 - x1) * k / 8, y1 + (y2 - y1) * k / 8, t + 150 + k * 120);
            pas(3, x2, y2, t + 150 + 9 * 120); scenario = true; derniere = max(derniere, t + 1500); continue;
        }
        if (!wcsncmp(argv[i], L"--clic=", 7) || !wcsncmp(argv[i], L"--survol=", 9) || !wcsncmp(argv[i], L"--clicdroit=", 12)) {   // clic = survol, enfoncé +150 ms, relâché +300 ms
            bool clic = !wcsncmp(argv[i], L"--clic=", 7), droit = !wcsncmp(argv[i], L"--clicdroit=", 12); swscanf_s(wcschr(argv[i], L'=') + 1, L"%d,%d,%lu", &e.x, &e.y, &e.quand);
            int ph_fin = clic ? 3 : droit ? 3 : 1;
            for (int ph = 1; ph <= ph_fin; ph++) { Etape f = e; f.phase = droit && ph > 1 ? ph + 2 : ph; f.quand = e.quand + (ph - 1) * 150; g_etapes.push_back(f); }
            scenario = true; derniere = max(derniere, e.quand + 300); continue;
        }
        else if (!wcsncmp(argv[i], L"--image=", 8)) { std::wstring a = argv[i] + 8; size_t v = a.rfind(L','); e.capture = a.substr(0, v); e.quand = _wtoi(a.substr(v + 1).c_str()); }
        else if (!wcsncmp(argv[i], L"--texte=", 8)) { std::wstring a = argv[i] + 8; size_t v = a.find(L','); e.quand = _wtoi(a.substr(0, v).c_str()); e.texte = a.substr(v + 1); }
        else if (!wcsncmp(argv[i], L"--script=", 9)) { std::wstring a = argv[i] + 9; size_t v = a.find(L','); e.quand = _wtoi(a.substr(0, v).c_str()); e.script = a.substr(v + 1); }
        else continue;
        g_etapes.push_back(e); scenario = true; derniere = max(derniere, e.quand);
    }
    for (int i = 3; i < argc; i++) if (!wcsncmp(argv[i], L"--pilote=", 9)) { g_pilote_fichier = argv[i] + 9; pilote_demarrer(); journal(L"[pilote] commandes lues dans %s", g_pilote_fichier.c_str()); }
    if (scenario || !g_pilote_fichier.empty()) {
        if (g_pilote_fichier.empty()) { Etape f = {}; f.fin = true; f.quand = derniere + 1500; g_etapes.push_back(f); }   // le pilote finit par « fin »
        g_debut = GetTickCount();
        // un fil à part réveille la fenêtre par un message ENVOYÉ (prioritaire sur WM_TIMER, que les animations de Shockwave
        // affament : mesuré, une étape prévue à 17 s partait à 42 s)
        CreateThread(0, 0, [](LPVOID) -> DWORD { for (;;) { Sleep(100); if (!IsWindow(g_fenetre)) return 0; PostMessageW(g_fenetre, WM_APP + 2, 0, 0); } }, 0, 0, 0);
    }
    lire_d_avance();
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) {
        // raccourcis clavier des contrôles (Tab, Entrée…) : d'abord au navigateur
        // Échap quitte le plein écran (= le lecteur ; le launcher reprend la main)
        if (message_visionneuse_pdf(&m)) continue;     // la visionneuse des imprimables traite ses messages (Échap la ferme)
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) {   // Échap dans une fenêtre de page montrée : elle se ferme (cachée)
            HWND r = GetAncestor(m.hwnd, GA_ROOT); wchar_t cl[32] = L""; if (r) GetClassNameW(r, cl, 32);
            if (!wcscmp(cl, L"LecteurFantome")) { SendMessageW(r, WM_SYSCOMMAND, SC_CLOSE, 0); continue; }
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && g_plein_ecran) { journal(L"[écran] Échap : fin du lecteur"); DestroyWindow(g_fenetre); continue; }
        if (touche_video(m)) continue;
        CComQIPtr<IOleInPlaceActiveObject> ao(g_nav);
        if (m.message >= WM_KEYFIRST && m.message <= WM_KEYLAST && ao && ao->TranslateAccelerator(&m) == S_OK) continue;
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    attendre_impressions(120000);                      // une impression en cours finit son document (sinon : travail bloqué dans le spouleur, mesuré)
    sentinelle_fin();
    journal(L"fin");
    // Sortie SANS démontage des modules : les films Shockwave restent vivants toute la session (fermer un film casse
    // parfois le chargeur, mesuré) et leur démontage à la sortie du processus (Shockwave + QuickTime) a bloqué plus de
    // 17 s après « fin » (mesuré 2026-11-23, HP3, 3 films). Rien n'est à écrire à la sortie (registre virtuel en mémoire,
    // rien ne sort vers Windows) : on vide le journal et on termine.
    if (g_log) fflush(g_log);
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}
