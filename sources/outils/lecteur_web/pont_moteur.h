// pont_moteur.h — PONT PAGE ↔ MOTEUR, commun à la fenêtre du launcher et au lecteur web des DVD (étape 7, 2026-12-07).
// Les pages sont chargées sous l'adresse interne https://hpec.interface/ ; chaque requête y est interceptée
// (WebResourceRequested) :
//   - fichier présent dans la CARTE DES DOSSIERS (préfixe → dossier, donnée par le moteur) → lu ici, directement sur le
//     disque, avec les plages d'octets (vidéos) ;
//   - sinon → passée au MOTEUR (Python embarqué) par son TUBE NOMMÉ PRIVÉ, en mode message : une requête HTTP complète
//     aller, une réponse HTTP complète retour. Aucun port réseau.
// Le travail sur le tube se fait dans un fil à part (la fenêtre ne se fige jamais) ; la réponse est rendue à WebView2
// sur le fil de la fenêtre (objets COM à appartement unique).
#pragma once
#include <windows.h>
#include <shlwapi.h>
#include <wrl.h>
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <algorithm>
#include "WebView2.h"
#pragma comment(lib, "shlwapi.lib")
using Microsoft::WRL::ComPtr;

namespace pont {

static const wchar_t ORIGINE[] = L"https://hpec.interface";
static std::wstring g_tube;                                   // \\.\pipe\<nom>
static std::vector<std::pair<std::wstring, std::wstring>> g_carte;   // préfixe → dossier (le plus long d'abord)
static HWND g_fenetre_ui = nullptr;
static UINT g_msg_reponse = WM_APP + 40;
static DWORD g_pid_moteur = 0;                                // le moteur peut passer devant (fenêtres « Ouvrir » d'Accio, jeux)

inline std::string utf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0'); if (n) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr); return s;
}
inline std::wstring large(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0'); if (n) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n); return w;
}
inline std::wstring decoder_url(const std::wstring& s) {      // %xx (UTF-8) → texte
    std::string o; std::string u = utf8(s);
    for (size_t i = 0; i < u.size(); i++) {
        if (u[i] == '%' && i + 2 < u.size() && isxdigit((unsigned char)u[i + 1]) && isxdigit((unsigned char)u[i + 2])) {
            o += (char)strtol(u.substr(i + 1, 2).c_str(), nullptr, 16); i += 2;
        } else o += u[i];
    }
    return large(o);
}

// ---------------------------------------------------------------- le tube du moteur
// une requête = un message ; réponse = un message (lu en entier, ERROR_MORE_DATA compris)
inline bool echanger(const std::string& requete, std::string& reponse, DWORD attente_ms = 15000) {
    HANDLE h = INVALID_HANDLE_VALUE; DWORD debut = GetTickCount();
    for (;;) {
        h = CreateFileW(g_tube.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) break;
        DWORD e = GetLastError();
        if (GetTickCount() - debut > attente_ms) return false;
        if (e == ERROR_PIPE_BUSY) WaitNamedPipeW(g_tube.c_str(), 500); else Sleep(50);
    }
    DWORD mode = PIPE_READMODE_MESSAGE; SetNamedPipeHandleState(h, &mode, nullptr, nullptr);
    DWORD n = 0;
    if (!WriteFile(h, requete.data(), (DWORD)requete.size(), &n, nullptr)) { CloseHandle(h); return false; }
    reponse.clear(); std::vector<char> b(1 << 16);
    for (;;) {
        BOOL ok = ReadFile(h, b.data(), (DWORD)b.size(), &n, nullptr);
        if (n) reponse.append(b.data(), n);
        if (ok) break;
        if (GetLastError() != ERROR_MORE_DATA) { CloseHandle(h); return !reponse.empty(); }
    }
    CloseHandle(h); return true;
}

// carte des dossiers : réponse JSON {"ok":true,"carte":{"/logos/":"C:\\…",…}} — lecture d'un objet de chaînes
inline void lire_carte(const std::string& json) {
    g_carte.clear();
    size_t p = json.find("\"carte\""); if (p == std::string::npos) return;
    p = json.find('{', p); if (p == std::string::npos) return;
    auto chaine = [&](size_t& i) {                             // i sur le guillemet ouvrant
        std::string o; i++;
        while (i < json.size() && json[i] != '"') {
            if (json[i] == '\\' && i + 1 < json.size()) {
                char c = json[++i];
                if (c == 'u' && i + 4 < json.size()) { o += (char)strtol(json.substr(i + 1, 4).c_str(), nullptr, 16); i += 4; }
                else o += (c == 'n' ? '\n' : c == 't' ? '\t' : c);
            } else o += json[i];
            i++;
        }
        i++; return large(o);
    };
    size_t i = p + 1;
    while (i < json.size() && json[i] != '}') {
        while (i < json.size() && json[i] != '"' && json[i] != '}') i++;
        if (i >= json.size() || json[i] == '}') break;
        std::wstring cle = chaine(i);
        while (i < json.size() && json[i] != '"') i++;
        std::wstring val = chaine(i);
        g_carte.push_back({ cle, val });
    }
    std::sort(g_carte.begin(), g_carte.end(), [](auto& a, auto& b) { return a.first.size() > b.first.size(); });
}

// ---------------------------------------------------------------- fichiers servis directement
inline const wchar_t* type_mime(const std::wstring& f) {
    const wchar_t* e = PathFindExtensionW(f.c_str());
    static const std::map<std::wstring, const wchar_t*> T = {
        {L".html", L"text/html; charset=utf-8"}, {L".htm", L"text/html; charset=utf-8"}, {L".js", L"text/javascript; charset=utf-8"},
        {L".css", L"text/css; charset=utf-8"}, {L".json", L"application/json; charset=utf-8"}, {L".png", L"image/png"},
        {L".jpg", L"image/jpeg"}, {L".jpeg", L"image/jpeg"}, {L".gif", L"image/gif"}, {L".webp", L"image/webp"}, {L".svg", L"image/svg+xml"},
        {L".ico", L"image/x-icon"}, {L".mp4", L"video/mp4"}, {L".webm", L"video/webm"}, {L".m4v", L"video/mp4"}, {L".mp3", L"audio/mpeg"},
        {L".flac", L"audio/flac"}, {L".ogg", L"audio/ogg"}, {L".wav", L"audio/wav"}, {L".swf", L"application/x-shockwave-flash"},
        {L".wasm", L"application/wasm"}, {L".txt", L"text/plain; charset=utf-8"}, {L".woff2", L"font/woff2"}, {L".ttf", L"font/ttf"} };
    std::wstring x = e ? e : L""; std::transform(x.begin(), x.end(), x.begin(), ::towlower);
    auto it = T.find(x); return it == T.end() ? L"application/octet-stream" : it->second;
}
inline std::wstring fichier_de(const std::wstring& chemin) {   // chemin d'adresse décodé → fichier existant, ou ""
    if (chemin.find(L"..") != std::wstring::npos) return L"";
    for (auto& c : g_carte) {
        if (chemin.compare(0, c.first.size(), c.first) != 0) continue;
        std::wstring reste = chemin.substr(c.first.size());
        std::replace(reste.begin(), reste.end(), L'/', L'\\');
        std::wstring f = c.second + L"\\" + reste;
        if (reste.empty() || f.back() == L'\\') f += L"index.html";
        DWORD a = GetFileAttributesW(f.c_str());
        if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) return f;
    }
    return L"";
}

// flux sur une PLAGE d'un fichier (réponses 206 des vidéos) : lecture à la demande, jamais tout en mémoire
class FluxPlage : public IStream {
    LONG ref = 1; HANDLE h; ULONGLONG debut, taille, pos = 0;
public:
    FluxPlage(HANDLE f, ULONGLONG d, ULONGLONG t) : h(f), debut(d), taille(t) {}
    ~FluxPlage() { CloseHandle(h); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** o) override {
        if (r == IID_IUnknown || r == IID_IStream || r == IID_ISequentialStream) { *o = this; AddRef(); return S_OK; } *o = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref); }
    ULONG STDMETHODCALLTYPE Release() override { LONG r = InterlockedDecrement(&ref); if (!r) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Read(void* b, ULONG n, ULONG* lu) override {
        ULONGLONG reste = taille - pos; ULONG a = (ULONG)min((ULONGLONG)n, reste); DWORD k = 0;
        LARGE_INTEGER o; o.QuadPart = (LONGLONG)(debut + pos); SetFilePointerEx(h, o, nullptr, FILE_BEGIN);
        if (a && !ReadFile(h, b, a, &k, nullptr)) return E_FAIL;
        pos += k; if (lu) *lu = k; return k < n ? S_FALSE : S_OK; }
    HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER d, DWORD org, ULARGE_INTEGER* np) override {
        LONGLONG base = org == STREAM_SEEK_SET ? 0 : org == STREAM_SEEK_CUR ? (LONGLONG)pos : (LONGLONG)taille;
        LONGLONG p = base + d.QuadPart; if (p < 0) return STG_E_INVALIDFUNCTION; pos = (ULONGLONG)p;
        if (np) np->QuadPart = pos; return S_OK; }
    HRESULT STDMETHODCALLTYPE Stat(STATSTG* s, DWORD) override { ZeroMemory(s, sizeof *s); s->type = STGTY_STREAM; s->cbSize.QuadPart = taille; return S_OK; }
    HRESULT STDMETHODCALLTYPE Write(const void*, ULONG, ULONG*) override { return STG_E_ACCESSDENIED; }
    HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Commit(DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Revert() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Clone(IStream**) override { return E_NOTIMPL; }
};

inline bool servir_fichier(ICoreWebView2Environment* env, const std::wstring& f, const std::wstring& plage,
                           ICoreWebView2WebResourceResponse** rep) {
    HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER t; GetFileSizeEx(h, &t); ULONGLONG taille = (ULONGLONG)t.QuadPart, a = 0, b = taille ? taille - 1 : 0;
    bool partiel = false;
    if (plage.rfind(L"bytes=", 0) == 0 && taille) {            // « bytes=a-b », « bytes=a- », « bytes=-n »
        std::wstring r = plage.substr(6); size_t tiret = r.find(L'-');
        if (tiret != std::wstring::npos) {
            std::wstring x = r.substr(0, tiret), y = r.substr(tiret + 1);
            if (x.empty() && !y.empty()) { ULONGLONG n = _wcstoui64(y.c_str(), nullptr, 10); a = n >= taille ? 0 : taille - n; }
            else { a = _wcstoui64(x.c_str(), nullptr, 10); if (!y.empty()) b = min(_wcstoui64(y.c_str(), nullptr, 10), taille - 1); }
            if (a <= b && a < taille) partiel = true; else { a = 0; b = taille - 1; }
        }
    }
    ULONGLONG n = taille ? b - a + 1 : 0;
    ComPtr<IStream> flux; flux.Attach(new FluxPlage(h, a, n));
    std::wstring entetes = std::wstring(L"Content-Type: ") + type_mime(f) + L"\r\nAccept-Ranges: bytes\r\nCache-Control: no-store\r\nContent-Length: " + std::to_wstring(n);
    if (partiel) entetes += L"\r\nContent-Range: bytes " + std::to_wstring(a) + L"-" + std::to_wstring(b) + L"/" + std::to_wstring(taille);
    return SUCCEEDED(env->CreateWebResourceResponse(flux.Get(), partiel ? 206 : 200, partiel ? L"Partial Content" : L"OK", entetes.c_str(), rep));
}

// ---------------------------------------------------------------- requêtes passées au moteur
struct Attente {                                               // une requête en cours de traitement par le moteur
    ComPtr<ICoreWebView2WebResourceRequestedEventArgs> args;
    ComPtr<ICoreWebView2Deferral> report;
    ComPtr<ICoreWebView2Environment> env;
    std::string reponse; bool ok = false;
};
inline std::string lire_flux(IStream* s) {
    std::string o; if (!s) return o; char b[65536]; ULONG n = 0;
    LARGE_INTEGER z = {}; s->Seek(z, STREAM_SEEK_SET, nullptr);
    while (SUCCEEDED(s->Read(b, sizeof b, &n)) && n) o.append(b, n);
    return o;
}
// appelé sur le fil de la fenêtre quand le moteur a répondu (message g_msg_reponse, lParam = Attente*)
inline void rendre(Attente* a) {
    std::string& r = a->reponse; int statut = 502; std::wstring raison = L"Moteur", entetes; std::string corps;
    if (a->ok) {
        size_t fin = r.find("\r\n\r\n");
        std::string tete = fin == std::string::npos ? r : r.substr(0, fin);
        corps = fin == std::string::npos ? std::string() : r.substr(fin + 4);
        size_t l1 = tete.find("\r\n"); std::string ligne = tete.substr(0, l1);
        size_t e1 = ligne.find(' '), e2 = ligne.find(' ', e1 + 1);
        if (e1 != std::string::npos) { statut = atoi(ligne.substr(e1 + 1, e2 - e1 - 1).c_str()); raison = large(e2 == std::string::npos ? "" : ligne.substr(e2 + 1)); }
        std::string reste = l1 == std::string::npos ? "" : tete.substr(l1 + 2), propres;
        size_t i = 0;
        while (i < reste.size()) {                             // on garde les en-têtes, sauf Content-Length (recalculé)
            size_t j = reste.find("\r\n", i); std::string h = reste.substr(i, j == std::string::npos ? std::string::npos : j - i);
            if (_strnicmp(h.c_str(), "content-length:", 15) && _strnicmp(h.c_str(), "connection:", 11) && !h.empty()) propres += h + "\r\n";
            if (j == std::string::npos) break; i = j + 2;
        }
        propres += "Content-Length: " + std::to_string(corps.size());
        entetes = large(propres);
    }
    ComPtr<IStream> flux; flux.Attach(SHCreateMemStream((const BYTE*)corps.data(), (UINT)corps.size()));
    ComPtr<ICoreWebView2WebResourceResponse> rep;
    if (SUCCEEDED(a->env->CreateWebResourceResponse(flux.Get(), statut, raison.c_str(), entetes.c_str(), &rep))) a->args->put_Response(rep.Get());
    a->report->Complete(); delete a;
}

// le gestionnaire WebResourceRequested : fichiers servis ici, le reste au moteur
inline HRESULT sur_requete(ICoreWebView2Environment* env, ICoreWebView2WebResourceRequestedEventArgs* args) {
    ComPtr<ICoreWebView2WebResourceRequest> req; args->get_Request(&req);
    LPWSTR u = nullptr, m = nullptr; req->get_Uri(&u); req->get_Method(&m);
    std::wstring uri = u ? u : L"", methode = m ? m : L"GET"; CoTaskMemFree(u); CoTaskMemFree(m);
    if (uri.rfind(ORIGINE, 0) != 0) return S_OK;
    std::wstring chemin_req = uri.substr(wcslen(ORIGINE)); if (chemin_req.empty()) chemin_req = L"/";
    size_t q = chemin_req.find_first_of(L"?#"); std::wstring chemin = decoder_url(chemin_req.substr(0, q));
    ComPtr<ICoreWebView2HttpRequestHeaders> en; req->get_Headers(&en);
    std::wstring plage; { LPWSTR v = nullptr; if (en && SUCCEEDED(en->GetHeader(L"Range", &v)) && v) { plage = v; CoTaskMemFree(v); } }
    if (methode == L"GET" && chemin.rfind(L"/api/", 0) != 0) {
        std::wstring f = fichier_de(chemin);
        if (!f.empty()) { ComPtr<ICoreWebView2WebResourceResponse> rep; if (servir_fichier(env, f, plage, &rep)) args->put_Response(rep.Get()); return S_OK; }
    }
    // → moteur : requête HTTP/1.0 complète (méthode, chemin et paramètres d'origine, en-têtes utiles, corps)
    std::string r = utf8(methode) + " " + utf8(chemin_req.substr(0, chemin_req.find(L'#'))) + " HTTP/1.0\r\nHost: hpec.interface\r\n";
    ComPtr<ICoreWebView2HttpHeadersCollectionIterator> it;
    if (en && SUCCEEDED(en->GetIterator(&it))) {
        BOOL a = FALSE; it->get_HasCurrentHeader(&a);
        while (a) { LPWSTR n = nullptr, v = nullptr; it->GetCurrentHeader(&n, &v);
            std::wstring nn = n ? n : L""; if (_wcsicmp(nn.c_str(), L"Host") && _wcsicmp(nn.c_str(), L"Content-Length")) r += utf8(nn) + ": " + utf8(v ? v : L"") + "\r\n";
            CoTaskMemFree(n); CoTaskMemFree(v); BOOL s = FALSE; it->MoveNext(&s); it->get_HasCurrentHeader(&a); }
    }
    ComPtr<IStream> contenu; req->get_Content(&contenu); std::string corps = lire_flux(contenu.Get());
    r += "Content-Length: " + std::to_string(corps.size()) + "\r\n\r\n" + corps;
    // la page vient d'agir (clic) : le moteur reçoit le droit de mettre SA fenêtre au premier plan (boîte « Ouvrir » de
    // Windows ouverte par Accio, émulateur lancé) — sans lui, Windows la laisserait derrière le launcher
    if (g_pid_moteur) AllowSetForegroundWindow(g_pid_moteur);
    auto* a = new Attente(); a->args = args; a->env = env; args->GetDeferral(&a->report);
    std::thread([a, r] { a->ok = echanger(r, a->reponse); PostMessageW(g_fenetre_ui, g_msg_reponse, 0, (LPARAM)a); }).detach();
    return S_OK;
}

// à appeler une fois la vue créée
inline void brancher(ICoreWebView2* vue, ICoreWebView2Environment* env, HWND fenetre) {
    g_fenetre_ui = fenetre;
    vue->AddWebResourceRequestedFilter((std::wstring(ORIGINE) + L"/*").c_str(), COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
    ComPtr<ICoreWebView2Environment> e(env); EventRegistrationToken t;
    vue->add_WebResourceRequested(Microsoft::WRL::Callback<ICoreWebView2WebResourceRequestedEventHandler>(
        [e](ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs* args) -> HRESULT { return sur_requete(e.Get(), args); }).Get(), &t);
}

}  // namespace pont
