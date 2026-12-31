// visionneuse_pdf.cpp — la visionneuse des IMPRIMABLES des DVD (HP2 : coloriages, labyrinthes, mots croisés… en PDF).
// À l'origine, la page ouvrait une fenêtre de navigateur (window.open de shared/print/popwin.htm, 700 × 450 déclarés) qui
// affichait le PDF dans le module Acrobat, d'où l'on imprimait. Le moteur IE du lecteur ne sait pas afficher un PDF : la
// fenêtre fantôme qui reçoit le PDF passe la main ici. Même présentation que les programmes en fenêtre (Rappeltout) :
// une petite fenêtre AU PREMIER PLAN par-dessus le contenu en plein écran, à la taille déclarée par la page (× le facteur
// des pages), qu'on ferme pour revenir au contenu ; elle se ferme aussi quand la page referme sa fenêtre (windowClose).
// Rendu : Windows.Data.Pdf (le moteur PDF de Windows, aucune dépendance), décodage WIC ; impression : dialogue
// d'impression de Windows (demandé par l'utilisateur, comme dans Acrobat), pages ajustées à la zone imprimable.
// Compilé à part en C++20 (C++/WinRT) ; tout le travail WinRT se fait sur des fils à part (appartement multithread).
#define NOMINMAX
#include <windows.h>
#include <shcore.h>
#include <wincodec.h>
#include <commdlg.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <string>
#include <vector>
#include <cmath>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Data.Pdf.h>
#include <winrt/Windows.Graphics.Imaging.h>
#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "shcore.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "comdlg32.lib")
using namespace winrt;
using namespace winrt::Windows::Data::Pdf;
using namespace winrt::Windows::Storage::Streams;

typedef void (*Journal)(const wchar_t *);
static Journal g_j = nullptr;
static void jl(const wchar_t *f, ...) { if (!g_j) return; wchar_t b[2048]; va_list a; va_start(a, f); _vsnwprintf_s(b, 2048, _TRUNCATE, f, a); va_end(a); g_j(b); }

// TEXTES DE LA VISIONNEUSE dans la langue du LAUNCHER (2026-12-01) : --langue-launcher= du lecteur
static std::wstring g_lv = L"fr";
void visionneuse_langue(const wchar_t *l) { if (l && *l) g_lv = l; }
enum { T_IMPRIMER, T_FERMER, T_PREPARATION, T_PAGE, T_PAGES, T_ILLISIBLE, T_ENREGISTRE, T_IMPOSSIBLE, T_TITRE };
static const wchar_t *TXT[][9] = {
    /* fr */ { L"Imprimer", L"Fermer", L"Préparation du document…", L"%d page", L"%d pages", L"Document illisible",
               L"Enregistré sur le Bureau : %s", L"Enregistrement sur le Bureau impossible", L"Imprimable — " },
    /* en */ { L"Print", L"Close", L"Preparing the document…", L"%d page", L"%d pages", L"Unreadable document",
               L"Saved to the Desktop: %s", L"Could not save to the Desktop", L"Printable — " },
    /* it */ { L"Stampa", L"Chiudi", L"Preparazione del documento…", L"%d pagina", L"%d pagine", L"Documento illeggibile",
               L"Salvato sul Desktop: %s", L"Impossibile salvare sul Desktop", L"Stampabile — " },
    /* es */ { L"Imprimir", L"Cerrar", L"Preparando el documento…", L"%d página", L"%d páginas", L"Documento ilegible",
               L"Guardado en el Escritorio: %s", L"No se ha podido guardar en el Escritorio", L"Imprimible — " },
    /* de */ { L"Drucken", L"Schließen", L"Dokument wird vorbereitet…", L"%d Seite", L"%d Seiten", L"Dokument unlesbar",
               L"Auf dem Desktop gespeichert: %s", L"Speichern auf dem Desktop nicht möglich", L"Zum Ausdrucken — " },
    /* pt */ { L"Imprimir", L"Fechar", L"A preparar o documento…", L"%d página", L"%d páginas", L"Documento ilegível",
               L"Guardado no Ambiente de trabalho: %s", L"Não foi possível guardar no Ambiente de trabalho", L"Para imprimir — " },
    /* nl */ { L"Afdrukken", L"Sluiten", L"Document wordt voorbereid…", L"%d pagina", L"%d pagina's", L"Document onleesbaar",
               L"Opgeslagen op het bureaublad: %s", L"Opslaan op het bureaublad niet mogelijk", L"Om af te drukken — " },
    /* da */ { L"Udskriv", L"Luk", L"Klargør dokumentet…", L"%d side", L"%d sider", L"Dokumentet kan ikke læses",
               L"Gemt på skrivebordet: %s", L"Kunne ikke gemme på skrivebordet", L"Til udskrivning — " },
    /* sv */ { L"Skriv ut", L"Stäng", L"Förbereder dokumentet…", L"%d sida", L"%d sidor", L"Dokumentet kan inte läsas",
               L"Sparat på skrivbordet: %s", L"Kunde inte spara på skrivbordet", L"För utskrift — " },
    /* pl */ { L"Drukuj", L"Zamknij", L"Przygotowywanie dokumentu…", L"Strony: %d", L"Strony: %d", L"Nieczytelny dokument",
               L"Zapisano na pulpicie: %s", L"Nie udało się zapisać na pulpicie", L"Do druku — " },
    /* no */ { L"Skriv ut", L"Lukk", L"Klargjør dokumentet…", L"%d side", L"%d sider", L"Dokumentet kan ikke leses",
               L"Lagret på skrivebordet: %s", L"Kunne ikke lagre på skrivebordet", L"Til utskrift — " },
    /* ru */ { L"Печать", L"Закрыть", L"Подготовка документа…", L"Страниц: %d", L"Страниц: %d", L"Документ не читается",
               L"Сохранено на рабочем столе: %s", L"Не удалось сохранить на рабочем столе", L"Для печати — " } };
static const wchar_t *tx(int k) {
    static const wchar_t *L_[] = { L"fr", L"en", L"it", L"es", L"de", L"pt", L"nl", L"da", L"sv", L"pl", L"no", L"ru" };
    for (int i = 0; i < 12; i++) if (g_lv == L_[i]) return TXT[i][k];
    return TXT[1][k];                                            // autre langue : l'anglais (repli du launcher)
}
struct Page { HBITMAP bmp = 0; int w = 0, h = 0; };
struct Visionneuse {
    HWND fen = 0, pages = 0, b_imprimer = 0, b_fermer = 0, info = 0; HFONT police = 0;
    std::wstring chemin, titre; double f = 1.0; int barre = 0, marge = 0;
    std::vector<Page> rendu; int total = 0, defile = 0, nb_pages = 0; bool pret = false, impression = false;
    ~Visionneuse() { for (auto &p : rendu) if (p.bmp) DeleteObject(p.bmp); if (police) DeleteObject(police); }
};
enum { MSG_RENDU = WM_APP + 40, MSG_IMPRIME };

// ------------------------------------------------------------------ rendu d'une page en DIB 32 bits (fil MTA)
static HBITMAP page_en_dib(PdfPage const &p, UINT largeur, UINT hauteur, int &w, int &h) {
    InMemoryRandomAccessStream s; PdfPageRenderOptions o; o.DestinationWidth(largeur); o.DestinationHeight(hauteur);
    o.BitmapEncoderId(winrt::Windows::Graphics::Imaging::BitmapEncoder::BmpEncoderId());   // BMP : rien à compresser (PNG par défaut, lent)
    p.RenderToStreamAsync(s, o).get();
    s.Seek(0);
    com_ptr<IStream> is; check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(s), IID_PPV_ARGS(is.put())));
    com_ptr<IWICImagingFactory> wic; check_hresult(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(wic.put())));
    com_ptr<IWICBitmapDecoder> dec; check_hresult(wic->CreateDecoderFromStream(is.get(), 0, WICDecodeMetadataCacheOnDemand, dec.put()));
    com_ptr<IWICBitmapFrameDecode> fr; check_hresult(dec->GetFrame(0, fr.put()));
    com_ptr<IWICFormatConverter> cv; check_hresult(wic->CreateFormatConverter(cv.put()));
    check_hresult(cv->Initialize(fr.get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom));
    UINT W, H; cv->GetSize(&W, &H); w = (int)W; h = (int)H;
    BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), (LONG)W, -(LONG)H, 1, 32, BI_RGB }; void *px = 0;
    HBITMAP b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, &px, 0, 0); if (!b) return 0;
    // la page est opaque ; l'alpha éventuel est composé sur du blanc (papier)
    check_hresult(cv->CopyPixels(0, W * 4, W * 4 * H, (BYTE *)px));
    BYTE *q = (BYTE *)px; for (UINT i = 0; i < W * H; i++, q += 4) if (q[3] != 255) { UINT a = q[3]; for (int c = 0; c < 3; c++) q[c] = (BYTE)((q[c] * a + 255 * (255 - a)) / 255); q[3] = 255; }
    return b;
}
static PdfDocument ouvrir_document(const std::wstring &chemin) {
    IRandomAccessStream s{ nullptr };     // accès : lecture (FileAccessMode::Read = 0)
    check_hresult(CreateRandomAccessStreamOnFile(chemin.c_str(), 0, guid_of<IRandomAccessStream>(), put_abi(s)));
    return PdfDocument::LoadFromStreamAsync(s).get();
}

// ------------------------------------------------------------------ fil de rendu écran
struct TacheRendu { HWND fen; std::wstring chemin; int largeur; };
static DWORD WINAPI fil_rendu(LPVOID x) {
    auto *t = (TacheRendu *)x; auto *res = new std::vector<Page>;
    try {
        init_apartment(apartment_type::multi_threaded);
        PdfDocument doc = ouvrir_document(t->chemin);
        for (UINT i = 0; i < doc.PageCount(); i++) {
            PdfPage p = doc.GetPage(i); auto sz = p.Size();
            Page pg; pg.bmp = page_en_dib(p, (UINT)t->largeur, (UINT)std::lround(t->largeur * sz.Height / sz.Width), pg.w, pg.h); res->push_back(pg);
        }
    } catch (hresult_error const &e) { jl(L"[imprimable] rendu impossible : 0x%08X %s", (unsigned)e.code(), e.message().c_str()); }
    if (!PostMessageW(t->fen, MSG_RENDU, 0, (LPARAM)res)) { for (auto &p : *res) DeleteObject(p.bmp); delete res; }
    delete t; return 0;
}

// ------------------------------------------------------------------ impression (fil à part : la fenêtre reste vivante)
static volatile LONG g_impressions = 0;              // impressions en cours (la sortie du lecteur les attend)
void attendre_impressions(DWORD ms) {
    DWORD t0 = GetTickCount(); if (g_impressions) jl(L"[imprimable] sortie : attente de la fin de l'impression");
    while (g_impressions && GetTickCount() - t0 < ms) Sleep(50);
}
struct TacheImpression { HWND fen; std::wstring chemin, titre; HGLOBAL mode, noms; DWORD de, a; bool tout; std::wstring essai_imprimante, essai_sortie; };
static DWORD WINAPI fil_impression(LPVOID x) {
    auto *t = (TacheImpression *)x; int faites = 0; HDC dc = 0;
    try {
        init_apartment(apartment_type::multi_threaded);
        std::wstring imprimante = t->essai_imprimante;
        if (imprimante.empty()) {
            DEVNAMES *dn = (DEVNAMES *)GlobalLock(t->noms); DEVMODEW *dm = t->mode ? (DEVMODEW *)GlobalLock(t->mode) : 0;
            dc = CreateDCW((wchar_t *)dn + dn->wDriverOffset, (wchar_t *)dn + dn->wDeviceOffset, 0, dm);
            imprimante = (wchar_t *)dn + dn->wDeviceOffset;
            if (dm) GlobalUnlock(t->mode); GlobalUnlock(t->noms);
        } else dc = CreateDCW(L"WINSPOOL", imprimante.c_str(), 0, 0);
        if (!dc) throw hresult_error(HRESULT_FROM_WIN32(GetLastError()));
        PdfDocument doc = ouvrir_document(t->chemin);
        DOCINFOW di = { sizeof(di) }; di.lpszDocName = t->titre.c_str(); if (!t->essai_sortie.empty()) di.lpszOutput = t->essai_sortie.c_str();
        if (StartDocW(dc, &di) <= 0) throw hresult_error(HRESULT_FROM_WIN32(GetLastError()));
        int PW = GetDeviceCaps(dc, HORZRES), PH = GetDeviceCaps(dc, VERTRES), ppp = std::max(GetDeviceCaps(dc, LOGPIXELSX), 1);
        // les pages sont des images (photos des films, dessins) : 300 points par pouce suffisent ; au-delà, l'imprimante agrandit
        double reduit = std::min(1.0, 300.0 / ppp);
        SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0);
        for (UINT i = 0; i < doc.PageCount(); i++) {
            if (!t->tout && (i + 1 < t->de || i + 1 > t->a)) continue;
            PdfPage p = doc.GetPage(i); auto sz = p.Size();
            double k = std::min(PW / (double)sz.Width, PH / (double)sz.Height);          // ajustée à la zone imprimable
            int dw = (int)std::lround(sz.Width * k), dh = (int)std::lround(sz.Height * k);
            int w, h; HBITMAP b = page_en_dib(p, (UINT)std::lround(dw * reduit), (UINT)std::lround(dh * reduit), w, h);
            if (!b) continue;
            StartPage(dc);
            DIBSECTION ds; GetObjectW(b, sizeof(ds), &ds);
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
            StretchDIBits(dc, (PW - dw) / 2, (PH - dh) / 2, dw, dh, 0, 0, w, h, ds.dsBm.bmBits, &bi, DIB_RGB_COLORS, SRCCOPY);
            EndPage(dc); DeleteObject(b); faites++;
        }
        EndDoc(dc);
        jl(L"[imprimable] %d page(s) envoyée(s) à l'imprimante « %s »", faites, imprimante.c_str());
    } catch (hresult_error const &e) { if (dc) AbortDoc(dc); jl(L"[imprimable] impression impossible : 0x%08X %s", (unsigned)e.code(), e.message().c_str()); }
    if (dc) DeleteDC(dc);
    if (t->mode) GlobalFree(t->mode); if (t->noms) GlobalFree(t->noms);
    PostMessageW(t->fen, MSG_IMPRIME, faites, 0); delete t; InterlockedDecrement(&g_impressions); return 0;
}

// ------------------------------------------------------------------ fenêtres
static Visionneuse *de(HWND h) { return (Visionneuse *)GetWindowLongPtrW(h, GWLP_USERDATA); }
static void mettre_a_jour_defilement(Visionneuse *v) {
    RECT r; GetClientRect(v->pages, &r);
    int maxi = std::max(0, v->total - (int)r.bottom); v->defile = std::max(0, std::min(v->defile, maxi));
    SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL, 0, std::max(0, v->total - 1), (UINT)r.bottom, v->defile };
    SetScrollInfo(v->pages, SB_VERT, &si, TRUE); InvalidateRect(v->pages, 0, FALSE);
}
static void defiler(Visionneuse *v, int de) { v->defile += de; mettre_a_jour_defilement(v); }
static void afficher_info(Visionneuse *v, const wchar_t *texte) { SetWindowTextW(v->info, texte); }
// « IMPRIMER » (HPEC, 2026-12-08 : « le clic sur imprimer les enregistre en pdf sur le bureau, comme ça après
// l'utilisateur en fait ce qu'il en veut ») : le PDF du disque est COPIÉ sur le Bureau de l'utilisateur, sous un nom
// lisible (titre de l'imprimable), sans jamais écraser un fichier déjà là (« (2) », « (3) »…)
static void enregistrer_bureau(Visionneuse *v) {
    PWSTR b = nullptr; wchar_t info[600];
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, 0, &b))) { afficher_info(v, tx(T_IMPOSSIBLE)); return; }
    std::wstring bureau = b; CoTaskMemFree(b);
    std::wstring nom = v->titre;
    if (nom.empty()) { nom = v->chemin.substr(v->chemin.find_last_of(L"\\/") + 1); if (nom.size() > 4) nom.resize(nom.size() - 4); }
    if (nom.size() > 4 && !_wcsicmp(nom.c_str() + nom.size() - 4, L".pdf")) nom.resize(nom.size() - 4);
    for (auto &c : nom) if (wcschr(L"\\/:*?\"<>|", c) || c < 32) c = L'_';
    std::wstring cible = bureau + L"\\" + nom + L".pdf";
    for (int k = 2; GetFileAttributesW(cible.c_str()) != INVALID_FILE_ATTRIBUTES; k++) cible = bureau + L"\\" + nom + L" (" + std::to_wstring(k) + L").pdf";
    if (!CopyFileW(v->chemin.c_str(), cible.c_str(), TRUE)) { jl(L"[imprimable] enregistrement impossible : %s", cible.c_str()); afficher_info(v, tx(T_IMPOSSIBLE)); return; }
    jl(L"[imprimable] enregistré sur le Bureau : %s", cible.c_str());
    swprintf(info, 600, tx(T_ENREGISTRE), cible.substr(cible.find_last_of(L'\\') + 1).c_str()); afficher_info(v, info);
}
static void imprimer(Visionneuse *v) {
    if (v->impression || !v->pret) return;
    if (!GetEnvironmentVariableW(L"LECTEUR_ESSAI_IMPRESSION", 0, 0)) { enregistrer_bureau(v); return; }
    // ESSAIS SEULEMENT : LECTEUR_ESSAI_IMPRESSION=<imprimante>|<fichier> imprime sans dialogue (ex. « Microsoft Print to PDF »)
    { wchar_t e[1024] = L""; GetEnvironmentVariableW(L"LECTEUR_ESSAI_IMPRESSION", e, 1024); std::wstring s = e; size_t b = s.find(L'|');
      if (b != std::wstring::npos) { auto *t = new TacheImpression{ v->fen, v->chemin, v->titre, 0, 0, 1, 0, true, s.substr(0, b), s.substr(b + 1) };
        jl(L"[imprimable] essai : impression sans dialogue vers « %s » -> %s", t->essai_imprimante.c_str(), t->essai_sortie.c_str());
        v->impression = true; EnableWindow(v->b_imprimer, FALSE); afficher_info(v, L"Impression en cours…"); InterlockedIncrement(&g_impressions); CreateThread(0, 0, fil_impression, t, 0, 0); return; } }
    PRINTDLGEXW pd = { sizeof(pd) }; PRINTPAGERANGE pr = { 1, (DWORD)std::max(1, v->nb_pages) };
    pd.hwndOwner = v->fen; pd.Flags = PD_RETURNDC | PD_NOSELECTION | PD_NOCURRENTPAGE | PD_USEDEVMODECOPIESANDCOLLATE;
    pd.nPageRanges = 0; pd.nMaxPageRanges = 1; pd.lpPageRanges = &pr; pd.nMinPage = 1; pd.nMaxPage = std::max(1, v->nb_pages); pd.nStartPage = START_PAGE_GENERAL; pd.nCopies = 1;
    jl(L"[imprimable] dialogue d'impression (demandé par l'utilisateur)");
    HRESULT hr = PrintDlgExW(&pd);
    if (pd.hDC) DeleteDC(pd.hDC);
    if (FAILED(hr) || pd.dwResultAction != PD_RESULT_PRINT) { jl(L"[imprimable] impression annulée"); if (pd.hDevMode) GlobalFree(pd.hDevMode); if (pd.hDevNames) GlobalFree(pd.hDevNames); return; }
    auto *t = new TacheImpression{ v->fen, v->chemin, v->titre, pd.hDevMode, pd.hDevNames, pr.nFromPage, pr.nToPage, !(pd.Flags & PD_PAGENUMS) };
    v->impression = true; EnableWindow(v->b_imprimer, FALSE); afficher_info(v, L"Impression en cours…");
    InterlockedIncrement(&g_impressions); CreateThread(0, 0, fil_impression, t, 0, 0);
}
static LRESULT CALLBACK proc_pages(HWND h, UINT m, WPARAM w, LPARAM l) {
    Visionneuse *v = de(GetParent(h));
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        HDC mem = CreateCompatibleDC(dc); HBITMAP tampon = CreateCompatibleBitmap(dc, r.right, r.bottom); HGDIOBJ vieux = SelectObject(mem, tampon);
        HBRUSH fond = CreateSolidBrush(RGB(64, 64, 64)); FillRect(mem, &r, fond); DeleteObject(fond);
        if (v && v->pret) {
            int y = v->marge - v->defile; HDC src = CreateCompatibleDC(dc);
            for (auto &p : v->rendu) {
                if (y + p.h > 0 && y < r.bottom && p.bmp) { HGDIOBJ o = SelectObject(src, p.bmp); BitBlt(mem, (r.right - p.w) / 2, y, p.w, p.h, src, 0, 0, SRCCOPY); SelectObject(src, o); }
                y += p.h + v->marge;
            }
            DeleteDC(src);
        } else if (v) {
            SetBkMode(mem, TRANSPARENT); SetTextColor(mem, RGB(230, 230, 230)); HGDIOBJ o = SelectObject(mem, v->police);
            DrawTextW(mem, tx(T_PREPARATION), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); SelectObject(mem, o);
        }
        BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, vieux); DeleteObject(tampon); DeleteDC(mem); EndPaint(h, &ps); return 0;
    }
    case WM_VSCROLL: if (v) {
        RECT r; GetClientRect(h, &r); SCROLLINFO si = { sizeof(si), SIF_TRACKPOS }; GetScrollInfo(h, SB_VERT, &si);
        switch (LOWORD(w)) { case SB_LINEUP: defiler(v, -v->marge * 4); break; case SB_LINEDOWN: defiler(v, v->marge * 4); break;
            case SB_PAGEUP: defiler(v, -(int)r.bottom); break; case SB_PAGEDOWN: defiler(v, (int)r.bottom); break;
            case SB_THUMBTRACK: case SB_THUMBPOSITION: v->defile = si.nTrackPos; mettre_a_jour_defilement(v); break;
            case SB_TOP: v->defile = 0; mettre_a_jour_defilement(v); break; case SB_BOTTOM: v->defile = v->total; mettre_a_jour_defilement(v); break; }
        return 0; }
    case WM_MOUSEWHEEL: if (v) defiler(v, -GET_WHEEL_DELTA_WPARAM(w) * v->marge * 6 / WHEEL_DELTA); return 0;
    case WM_LBUTTONDOWN: SetFocus(h); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static LRESULT CALLBACK proc_visionneuse(HWND h, UINT m, WPARAM w, LPARAM l) {
    Visionneuse *v = de(h);
    switch (m) {
    case WM_COMMAND: if (!v) break;
        if ((HWND)l == v->b_imprimer) imprimer(v); else if ((HWND)l == v->b_fermer) DestroyWindow(h);
        return 0;
    case WM_CTLCOLORSTATIC: SetBkColor((HDC)w, GetSysColor(COLOR_BTNFACE)); return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_MOUSEWHEEL: if (v) SendMessageW(v->pages, m, w, l); return 0;
    case MSG_RENDU: {
        auto *res = (std::vector<Page> *)l; if (!v) { for (auto &p : *res) DeleteObject(p.bmp); delete res; return 0; }
        v->rendu = std::move(*res); delete res; v->pret = true; v->nb_pages = (int)v->rendu.size();
        v->total = v->marge; for (auto &p : v->rendu) v->total += p.h + v->marge;
        wchar_t t[128]; swprintf(t, 128, v->nb_pages > 1 ? tx(T_PAGES) : tx(T_PAGE), v->nb_pages); afficher_info(v, v->nb_pages ? t : tx(T_ILLISIBLE));
        EnableWindow(v->b_imprimer, v->nb_pages > 0); mettre_a_jour_defilement(v);
        if (v->nb_pages && GetEnvironmentVariableW(L"LECTEUR_ESSAI_IMPRESSION", 0, 0)) imprimer(v);      // essais seulement
        jl(L"[imprimable] %s : %d page(s) affichée(s)", v->titre.c_str(), v->nb_pages); return 0;
    }
    case MSG_IMPRIME: if (v) { v->impression = false; EnableWindow(v->b_imprimer, TRUE); afficher_info(v, w ? L"Envoyé à l'imprimante" : L"Impression impossible"); } return 0;
    case WM_DESTROY: if (v) { jl(L"[imprimable] %s : fermé", v->titre.c_str()); SetWindowLongPtrW(h, GWLP_USERDATA, 0); delete v; } return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// Ouvre la visionneuse. largeur × hauteur : taille LOGIQUE déclarée par la page (× facteur des pages) ; centrée sur l'écran
// de la fenêtre propriétaire ; au premier plan.
HWND ouvrir_visionneuse_pdf(const wchar_t *chemin, HWND proprietaire, int largeur, int hauteur, double facteur, Journal j) {
    g_j = j;
    static bool classes = false;
    if (!classes) {
        WNDCLASSW wc = {}; wc.hInstance = GetModuleHandleW(0); wc.hCursor = LoadCursorW(0, IDC_ARROW);
        wc.lpfnWndProc = proc_visionneuse; wc.lpszClassName = L"VisionneusePdf"; wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE); RegisterClassW(&wc);
        wc.lpfnWndProc = proc_pages; wc.lpszClassName = L"VisionneusePdfPages"; wc.hbrBackground = 0; RegisterClassW(&wc);
        classes = true;
    }
    auto *v = new Visionneuse; v->chemin = chemin; v->f = facteur > 0 ? facteur : 1.0;
    v->titre = v->chemin.substr(v->chemin.find_last_of(L"\\/") + 1);
    auto px = [&](double x) { return (int)std::lround(x * v->f); };
    v->barre = px(36); v->marge = px(8);
    NONCLIENTMETRICSW nm = { sizeof(nm) }; SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0);
    nm.lfMessageFont.lfHeight = -px(13); v->police = CreateFontIndirectW(&nm.lfMessageFont);
    RECT rc = { 0, 0, px(largeur), px(hauteur) };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, ex = WS_EX_TOPMOST | WS_EX_DLGMODALFRAME;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    MONITORINFO mi = { sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(proprietaire, MONITOR_DEFAULTTOPRIMARY), &mi);
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    int X = (mi.rcMonitor.left + mi.rcMonitor.right - W) / 2, Y = (mi.rcMonitor.top + mi.rcMonitor.bottom - H) / 2;
    std::wstring titre = tx(T_TITRE) + v->titre;
    v->fen = CreateWindowExW(ex, L"VisionneusePdf", titre.c_str(), style, X, Y, W, H, proprietaire, 0, GetModuleHandleW(0), 0);
    if (!v->fen) { delete v; return 0; }
    SetWindowLongPtrW(v->fen, GWLP_USERDATA, (LONG_PTR)v);
    RECT c; GetClientRect(v->fen, &c);
    int bh = px(26), by = (v->barre - bh) / 2;
    v->b_imprimer = CreateWindowExW(0, L"BUTTON", tx(T_IMPRIMER), WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_DISABLED, px(8), by, px(100), bh, v->fen, 0, 0, 0);
    v->info = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, px(118), by, c.right - px(236), bh, v->fen, 0, 0, 0);
    v->b_fermer = CreateWindowExW(0, L"BUTTON", tx(T_FERMER), WS_CHILD | WS_VISIBLE | WS_TABSTOP, c.right - px(108), by, px(100), bh, v->fen, 0, 0, 0);
    for (HWND b : { v->b_imprimer, v->info, v->b_fermer }) SendMessageW(b, WM_SETFONT, (WPARAM)v->police, TRUE);
    v->pages = CreateWindowExW(0, L"VisionneusePdfPages", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL, 0, v->barre, c.right, c.bottom - v->barre, v->fen, 0, 0, 0);
    ShowWindow(v->fen, SW_SHOW); SetForegroundWindow(v->fen); SetFocus(v->pages);
    // largeur de rendu : celle de la zone des pages, moins les marges et la barre de défilement
    RECT rp; GetClientRect(v->pages, &rp);
    auto *t = new TacheRendu{ v->fen, v->chemin, std::max(64, (int)rp.right - 2 * v->marge) };
    CreateThread(0, 0, fil_rendu, t, 0, 0);
    jl(L"[imprimable] %s : visionneuse %d × %d (logique %d × %d × %.3f)", v->titre.c_str(), (int)c.right, (int)c.bottom, largeur, hauteur, v->f);
    return v->fen;
}
// À appeler par la boucle de messages AVANT ses propres raccourcis : les messages de la visionneuse lui reviennent
// (Échap la ferme au lieu de quitter le lecteur ; défilement au clavier). Rend vrai si le message est traité.
bool message_visionneuse_pdf(MSG *m) {
    HWND racine = GetAncestor(m->hwnd, GA_ROOT); wchar_t cl[64] = L""; if (racine) GetClassNameW(racine, cl, 64);
    if (wcscmp(cl, L"VisionneusePdf")) return false;
    Visionneuse *v = de(racine);
    if (m->message == WM_KEYDOWN && v) {
        RECT r; GetClientRect(v->pages, &r);
        switch (m->wParam) {
        case VK_ESCAPE: DestroyWindow(racine); return true;
        case VK_PRIOR: defiler(v, -(int)r.bottom); return true; case VK_NEXT: defiler(v, (int)r.bottom); return true;
        case VK_UP: defiler(v, -v->marge * 4); return true; case VK_DOWN: defiler(v, v->marge * 4); return true;
        case VK_HOME: v->defile = 0; mettre_a_jour_defilement(v); return true; case VK_END: v->defile = v->total; mettre_a_jour_defilement(v); return true;
        }
        if (m->wParam == 'P' && (GetKeyState(VK_CONTROL) & 0x8000)) { imprimer(v); return true; }
    }
    if (IsDialogMessageW(racine, m)) return true;
    TranslateMessage(m); DispatchMessageW(m); return true;
}
