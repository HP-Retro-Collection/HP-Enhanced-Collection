// voix.h — la commande vocale des DVD-ROM InterActual (OneVoice), RESTAURÉE avec la reconnaissance vocale de Windows
// (SAPI 5, moteur de bureau HORS LIGNE : rien ne sort) et les grammaires D'ORIGINE du disque (2026-11-23).
//  - grammaires : fichiers .jsg (JSGF) de l'archive ovlan<langue>.cab du disque (win\setup\cabinets), extraits une fois
//    dans un cache du lecteur ; chaque phrase y donne un mot-clé (« Continuez » → "continue") ;
//  - les pages pilotent comme avant : SetGrammarDirectory("HP2"), SetGlobalGrammar("Overall.jsg"), SetGrammar(…),
//    MicrophoneActive, Mute ; on écoute seulement quand le micro est « allumé » et non muet ;
//  - une phrase reconnue est rendue à la page par l'événement SpeechToText(mot-clé), comme OneVoice.
#pragma once
#include <sapi.h>
#include <sphelper.h>
#include <setupapi.h>
#include <regex>
#pragma comment(lib, "sapi.lib")
#pragma comment(lib, "setupapi.lib")

#define WM_VOIX (WM_APP + 5)
static void declencher(const std::wstring &clsid, const std::wstring &evenement, const std::wstring &args);

class Voix {
public:
    std::wstring disque, langue = L"fr", cache, repertoire = L"HP2", globale, courante;
    bool micro = false, muet = false, prete = false, impossible = false;
    HWND fenetre = 0;
    CComPtr<ISpRecognizer> reco; CComPtr<ISpRecoContext> ctx; CComPtr<ISpRecoGrammar> grammaire;
    std::map<std::wstring, std::vector<std::pair<std::wstring, std::wstring>>> lues;   // fichier -> (phrase, mot-clé)

    // l'archive des grammaires de la langue (ovlanfr.cab, ovlaneng.cab, ovlannl.cab…), extraite une fois dans le cache
    bool extraire() {
        static const std::map<std::wstring, std::wstring> suffixe = { { L"fr", L"fr" }, { L"en", L"eng" }, { L"nl", L"nl" }, { L"de", L"de" }, { L"es", L"es" }, { L"it", L"it" } };
        auto s = suffixe.find(langue); if (s == suffixe.end()) return false;
        std::wstring cab = disque + L"win\\setup\\cabinets\\ovlan" + s->second + L".cab";
        if (GetFileAttributesW(cab.c_str()) == INVALID_FILE_ATTRIBUTES) { journal(L"[voix] pas de grammaires pour « %s » sur ce disque (%s)", langue.c_str(), cab.c_str()); return false; }
        if (GetFileAttributesW((cache + L"fait").c_str()) != INVALID_FILE_ATTRIBUTES) return true;
        SHCreateDirectoryExW(0, cache.c_str(), 0);
        struct Ctx { std::wstring cache; int n = 0; } c{ cache };
        BOOL ok = SetupIterateCabinetW(cab.c_str(), 0, [](PVOID p, UINT note, UINT_PTR a, UINT_PTR) -> UINT {
            auto *c = (Ctx *)p;
            if (note == SPFILENOTIFY_FILEINCABINET) {
                auto *info = (FILE_IN_CABINET_INFO_W *)a; std::wstring nom = info->NameInCabinet, m = minus(nom);
                if (m.size() < 4 || m.compare(m.size() - 4, 4, L".jsg")) return FILEOP_SKIP;
                std::wstring court = nom; size_t k = minus(nom).find(L"reco engine\\"); if (k != std::wstring::npos) court = nom.substr(k + 12);
                std::wstring cible = c->cache + court; SHCreateDirectoryExW(0, cible.substr(0, cible.find_last_of(L'\\')).c_str(), 0);
                wcscpy_s(info->FullTargetName, MAX_PATH, cible.c_str()); c->n++; return FILEOP_DOIT;
            }
            return NO_ERROR;
        }, &c);
        journal(L"[voix] %d grammaires extraites de %s -> %d", c.n, cab.c_str(), ok);
        if (ok && c.n) { HANDLE f = CreateFileW((cache + L"fait").c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); CloseHandle(f); }
        return ok && c.n;
    }
    // une grammaire JSGF : toutes les paires "phrase" {… responseType = "mot-clé" …}
    const std::vector<std::pair<std::wstring, std::wstring>> &lire(const std::wstring &fichier) {
        auto it = lues.find(minus(fichier)); if (it != lues.end()) return it->second;
        auto &v = lues[minus(fichier)];
        std::wstring chemin = cache + repertoire + L"\\" + fichier;
        FILE *f; if (_wfopen_s(&f, chemin.c_str(), L"rb")) { journal(L"[voix] grammaire introuvable : %s", chemin.c_str()); return v; }
        std::string o; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) o.append(b, n); fclose(f);
        int lg = MultiByteToWideChar(1252, 0, o.data(), (int)o.size(), 0, 0); std::wstring t(lg, 0); MultiByteToWideChar(1252, 0, o.data(), (int)o.size(), &t[0], lg);
        std::wregex re(L"\"([^\"]+)\"\\s*\\{[^}]*responseType\\s*=\\s*\"([^\"]*)\"");
        for (std::wsregex_iterator i(t.begin(), t.end(), re), fin; i != fin; ++i) v.push_back({ (*i)[1].str(), (*i)[2].str() });
        journal(L"[voix] %s : %u phrases", fichier.c_str(), (unsigned)v.size());
        return v;
    }
    bool demarrer() {                                         // à la première demande des pages
        if (prete || impossible) return prete;
        if (!extraire()) { impossible = true; return false; }
        static const std::map<std::wstring, std::wstring> lcid = { { L"fr", L"40C" }, { L"en", L"409" }, { L"nl", L"413" }, { L"de", L"407" }, { L"es", L"C0A" }, { L"it", L"410" } };
        HRESULT h = reco.CoCreateInstance(CLSID_SpInprocRecognizer);
        CComPtr<ISpObjectToken> moteur; if (SUCCEEDED(h)) h = SpFindBestToken(SPCAT_RECOGNIZERS, (L"Language=" + lcid.at(langue)).c_str(), 0, &moteur);
        if (SUCCEEDED(h)) h = reco->SetRecognizer(moteur);
        if (FAILED(h)) { journal(L"[voix] pas de reconnaissance vocale Windows pour « %s » (0x%08X) : commande vocale indisponible", langue.c_str(), h); impossible = true; return false; }
        wchar_t essai[MAX_PATH] = L""; GetEnvironmentVariableW(L"LECTEUR_VOIX_FICHIER", essai, MAX_PATH);   // ESSAI : un .wav au lieu du micro
        if (essai[0]) { CComPtr<ISpStream> flux; h = SPBindToFile(essai, SPFM_OPEN_READONLY, &flux); if (SUCCEEDED(h)) h = reco->SetInput(flux, TRUE); journal(L"[voix] essai : écoute du fichier %s (0x%08X)", essai, h); }
        else {
        CComPtr<ISpObjectToken> micro_tok; h = SpGetDefaultTokenFromCategoryId(SPCAT_AUDIOIN, &micro_tok);
        if (SUCCEEDED(h)) h = reco->SetInput(micro_tok, TRUE);
        }
        if (FAILED(h)) { journal(L"[voix] pas de micro utilisable (0x%08X) : commande vocale indisponible", h); impossible = true; return false; }
        h = reco->CreateRecoContext(&ctx);
        if (SUCCEEDED(h)) h = ctx->SetNotifyWindowMessage(fenetre, WM_VOIX, 0, 0);
        if (SUCCEEDED(h)) h = ctx->SetInterest(SPFEI(SPEI_RECOGNITION), SPFEI(SPEI_RECOGNITION));
        if (SUCCEEDED(h)) h = ctx->CreateGrammar(1, &grammaire);
        if (FAILED(h)) { journal(L"[voix] reconnaissance non préparée (0x%08X)", h); impossible = true; return false; }
        CSpDynamicString nom; moteur->GetStringValue(0, &nom);
        journal(L"[voix] prête : %s, micro par défaut", nom ? (LPWSTR)nom : L"?");
        prete = true; return true;
    }
    // la grammaire active = la globale + celle de la page ; écoute seulement micro allumé et non muet
    // RÉGLAGES REGROUPÉS (2026-12-19) : les pages les changent par rafales (mesuré, HP2 : douze fois en deux secondes, chaque
    // fois le moteur de reconnaissance arrête tout le monde 60 ms, et plus d'une seconde la première) → un seul réglage,
    // 1,2 s après le dernier changement, et jamais pendant qu'un film s'ouvre (lecteur_interactual.cpp, minuterie 92)
    void appliquer() { if (fenetre) SetTimer(fenetre, 92, 1200, 0); else appliquer_maintenant(); }
    void appliquer_maintenant() {
        if (!demarrer()) return;
        SPSTATEHANDLE regle; grammaire->GetRule(L"commandes", 0, SPRAF_TopLevel | SPRAF_Active | SPRAF_Dynamic, TRUE, &regle);
        grammaire->ClearRule(regle);
        int n = 0;
        for (auto *g : { &globale, &courante }) if (!g->empty()) for (auto &pv : lire(*g)) {
            std::wstring phrase = minus(pv.first); for (auto &c : phrase) if (c == L'-') c = L' ';
            SPPROPERTYINFO pi = {}; pi.pszName = L"mot"; pi.pszValue = pv.second.c_str();
            if (SUCCEEDED(grammaire->AddWordTransition(regle, 0, phrase.c_str(), L" ", SPWT_LEXICAL, 1.0f, &pi))) n++;
        }
        HRESULT h = grammaire->Commit(0);
        bool ecoute = micro && !muet && n > 0;
        // ESSAI : LECTEUR_VOIX_RETARD=<ms> — le fichier d'essai n'est écouté qu'à partir de ce moment (un fichier est lu
        // d'un trait, pas en temps réel)
        { static DWORD t0 = GetTickCount(); wchar_t e[16] = L""; GetEnvironmentVariableW(L"LECTEUR_VOIX_RETARD", e, 16);
          if (e[0] && GetTickCount() - t0 < (DWORD)_wtoi(e)) { ecoute = false; SetTimer(fenetre, 91, _wtoi(e) - (GetTickCount() - t0) + 50, 0); } }
        grammaire->SetRuleState(0, 0, ecoute ? SPRS_ACTIVE : SPRS_INACTIVE);
        reco->SetRecoState(ecoute ? SPRST_ACTIVE : SPRST_INACTIVE);
        journal(L"[voix] %d phrases (%s + %s), %s (0x%08X)", n, globale.c_str(), courante.c_str(), ecoute ? L"À L'ÉCOUTE" : L"micro coupé", h);
    }
    void reconnu() {                                          // WM_VOIX : phrases reconnues → SpeechToText(mot-clé)
        if (!ctx) return;
        CSpEvent ev;
        while (ev.GetFrom(ctx) == S_OK) {
            if (ev.eEventId != SPEI_RECOGNITION) continue;
            ISpRecoResult *r = ev.RecoResult(); SPPHRASE *ph = 0; if (!r || FAILED(r->GetPhrase(&ph)) || !ph) continue;
            std::wstring mot; for (const SPPHRASEPROPERTY *p = ph->pProperties; p; p = p->pNextSibling) if (p->pszName && !wcscmp(p->pszName, L"mot") && p->pszValue) mot = p->pszValue;
            CSpDynamicString texte; r->GetText(SP_GETWHOLEPHRASE, SP_GETWHOLEPHRASE, TRUE, &texte, 0);
            journal(L"[voix] entendu « %s » -> %s (confiance %d)", texte ? (LPWSTR)texte : L"?", mot.c_str(), (int)ph->Rule.Confidence);
            CoTaskMemFree(ph);
            if (mot.empty()) continue;
            std::wstring arg; for (auto c : mot) { if (c == L'\'' || c == L'\\') arg += L'\\'; arg += c; }
            declencher(L"{00C00B36-69FC-453A-BD54-52C4CFECD868}", L"SpeechToText", L"'" + arg + L"'");
        }
    }
};
static Voix g_voix;
static bool vrai_de(const VARIANT &v) {                       // 1, true, "True", "1"…
    CComVariant x; if (FAILED(x.ChangeType(VT_BSTR, &v)) || !x.bstrVal) return false;
    std::wstring s = minus(x.bstrVal); return s == L"1" || s == L"true" || s == L"-1" || s == L"vrai";
}
