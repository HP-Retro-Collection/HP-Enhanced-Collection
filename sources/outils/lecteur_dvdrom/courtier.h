// courtier.h — imitation EN PROCESSUS du courtier SwHelper d'Adobe (SwHelper_1235205.exe, CLSID {1F3CB77D-…}).
// Le vrai courtier est un serveur COM hors processus, enregistré dans Windows à l'installation de Shockwave : on ne
// l'installe pas. Interfaces et ordre des méthodes relus dans SA bibliothèque de types (ISwHelper/2/3, IFlashBroker/2/3).
// Chaque appel est consigné ; le banc dira lesquels Control.dll utilise vraiment (mesurer, pas deviner).
#pragma once
#include <windows.h>
#include <oaidl.h>

static const CLSID CLSID_SwHelper = { 0x1F3CB77D, 0xD339, 0x49E0, { 0xB8, 0xE4, 0xFE, 0xCD, 0x6D, 0x6F, 0x8C, 0xB8 } };
static const IID IID_ISwHelper  = { 0x1b367878, 0xc7c3, 0x4204, { 0xad, 0xf5, 0xb9, 0xe0, 0x91, 0xe3, 0x73, 0x36 } };
static const IID IID_ISwHelper2 = { 0xf251af8d, 0x29b2, 0x4d35, { 0x9b, 0xa0, 0xfe, 0x22, 0x4c, 0x2e, 0x85, 0xf2 } };
static const IID IID_ISwHelper3 = { 0x5167a27a, 0x8594, 0x44f4, { 0x86, 0xd3, 0xd3, 0x94, 0x6d, 0xb2, 0x20, 0x0e } };
static const IID IID_IFlashBroker  = { 0x2e4bb6be, 0xa75f, 0x4dc0, { 0x95, 0x00, 0x68, 0x20, 0x36, 0x55, 0xa2, 0xc4 } };
static const IID IID_IFlashBroker2 = { 0xddf4ce26, 0x4bda, 0x42bc, { 0xb0, 0xf0, 0x0e, 0x75, 0x24, 0x3a, 0xd2, 0x85 } };
static const IID IID_IFlashBroker3 = { 0x1d4c8a81, 0xb7ac, 0x460a, { 0x8c, 0x23, 0x98, 0x71, 0x3c, 0x41, 0xd6, 0xb3 } };

static void journal(const wchar_t *fmt, ...);
static std::wstring guid(REFCLSID c);

#define DISP_MIN \
    STDMETHOD(GetTypeInfoCount)(UINT *n) { *n = 0; return S_OK; } \
    STDMETHOD(GetTypeInfo)(UINT, LCID, ITypeInfo **t) { *t = 0; return E_NOTIMPL; } \
    STDMETHOD(GetIDsOfNames)(REFIID, LPOLESTR *, UINT, LCID, DISPID *) { return E_NOTIMPL; } \
    STDMETHOD(Invoke)(DISPID, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *, EXCEPINFO *, UINT *) { return E_NOTIMPL; }

class FauxBroker;
class FauxCourtier : public IDispatch {                     // ISwHelper3 (préfixe compatible ISwHelper / ISwHelper2)
public:
    FauxBroker *broker;
    STDMETHOD(QueryInterface)(REFIID r, void **p);
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }
    DISP_MIN
    STDMETHOD(Startup)(LONG a, BSTR b, LONG c, LONG d) { journal(L"[courtier] Startup(%ld, %s, %ld, %ld)", a, b ? b : L"", c, d); return S_OK; }
    STDMETHOD(Upgrade)() { journal(L"[courtier] Upgrade : refusé (hors ligne)"); return E_NOTIMPL; }
    STDMETHOD(FallBackInstall)(BSTR b) { journal(L"[courtier] FallBackInstall(%s) : refusé (hors ligne)", b ? b : L""); return E_NOTIMPL; }
    STDMETHOD(DoOperation)(int choix, IUnknown *) { journal(L"[courtier] DoOperation(%d) : accepté sans rien faire", choix); return S_OK; }
    STDMETHOD(BrokerGetAsyncKeyState)(int vk, SHORT *o) { if (o) *o = GetAsyncKeyState(vk); return S_OK; }
};

#define B(nom, ...) STDMETHOD(nom)(__VA_ARGS__) { journal(L"[courtier] IFlashBroker::" L#nom L" (non fourni)"); return E_NOTIMPL; }
class FauxBroker : public IDispatch {                       // IFlashBroker3 (préfixe compatible 1 et 2)
public:
    FauxCourtier *courtier;
    STDMETHOD(QueryInterface)(REFIID r, void **p) { return courtier->QueryInterface(r, p); }
    STDMETHOD_(ULONG, AddRef)() { return 2; } STDMETHOD_(ULONG, Release)() { return 1; }
    DISP_MIN
    B(BrokerCreateFile, BSTR, LONG, LONG, ULONG *) B(BrokerCloseHandle, ULONG) B(BrokerSetFilePointer, ULONG, LONG, ULONG, ULONG *)
    B(BrokerReadFile, ULONG, ULONG, ULONG *, void *) B(BrokerWriteFile, ULONG, SAFEARRAY *, ULONG *) B(BrokerDeleteFile, BSTR)
    B(BrokerRemoveDirectory, BSTR) B(BrokerMoveFileEx, BSTR, BSTR, LONG) B(BrokerCreateDirectory, BSTR)
    B(BrokerGetFileAttributesEx, BSTR, void *, void *, void *, void *, void *, void *, void *, void *, void *)
    B(BrokerFindFirstFile, BSTR, void *, void *, void *) B(BrokerFindNextFile, ULONG, void *, void *) B(BrokerFindClose, ULONG)
    B(BrokerLcdLock, void *) B(BrokerLcdUnlock, void *) B(BrokerLcdLockTime, void *) B(BrokerLcdFindConnectionFormat, BSTR, ULONG, void *)
    B(BrokerLcdRemoveConnection, BSTR, ULONG) B(BrokerLcdTryAddConnection, BSTR, ULONG, ULONG, LONG) B(BrokerLcdGetMessageTarget, void *)
    B(BrokerLcdDispatchMessage, SAFEARRAY *, ULONG, ULONG, ULONG) B(BrokerLcdClearMessage) B(BrokerLcdPruneDeadMessage)
    B(BrokerLcdGetMessageData, void *) B(BrokerPrefGetAndDeleteFlashPlayerVersion, void *) B(BrokerPrefMarkAutoUpdaterForRun, BSTR)
    B(BrokerPrefGetExceptionDialogSize, void *, void *) B(BrokerPrefSetExceptionDialogSize, ULONG, ULONG)
    B(BrokerLMOpenDownload, BSTR, void *) B(BrokerLMUpdateDownload, ULONG, void *, void *) B(BrokerLMCloseDownload, ULONG, BSTR, void *)
    B(BrokerLMLaunch, BSTR) B(BrokerLMGetVersion, BSTR, void *, void *) B(BrokerLMIsRunning, BSTR)
    STDMETHOD(BrokerDelayScreensaver)() { return S_OK; }
    B(BrokerPrefGetFlashPlayerVersion, void *) B(BrokerPrefDeleteFlashPlayerVersion) B(BrokerSaveDialog, void *, LPWSTR, void *, void *)
};
#undef B

inline STDMETHODIMP FauxCourtier::QueryInterface(REFIID r, void **p) {
    if (r == IID_IUnknown || r == IID_IDispatch || r == IID_ISwHelper || r == IID_ISwHelper2 || r == IID_ISwHelper3) { *p = (IDispatch *)this; journal(L"[courtier] QI %s : fourni", guid(r).c_str()); return S_OK; }
    if (r == IID_IFlashBroker || r == IID_IFlashBroker2 || r == IID_IFlashBroker3) { *p = (IDispatch *)broker; journal(L"[courtier] QI %s : IFlashBroker fourni", guid(r).c_str()); return S_OK; }
    *p = 0; journal(L"[courtier] QI %s : NON fourni", guid(r).c_str()); return E_NOINTERFACE;
}
static const CLSID CLSID_SwHelperAttributes = { 0x0103a448, 0x2934, 0x4b3d, { 0xa5, 0x4e, 0xfe, 0xd7, 0x61, 0xd4, 0x72, 0xe0 } };
static const IID IID_ISwHelperAttributes = { 0xaea4497f, 0xc7dc, 0x44ac, { 0xb8, 0x1c, 0xdf, 0xf4, 0x1a, 0xb6, 0x96, 0xb9 } };
class FauxAttributs : public IDispatch {                    // ISwHelperAttributes : un simple dictionnaire clé → VARIANT
public:
    std::map<std::wstring, VARIANT> v;
    LONG refs = 1;
    STDMETHOD(QueryInterface)(REFIID r, void **p) {
        if (r == IID_IUnknown || r == IID_IDispatch || r == IID_ISwHelperAttributes) { *p = this; AddRef(); return S_OK; }
        *p = 0; journal(L"[attributs] QI %s : NON fourni", guid(r).c_str()); return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() { return InterlockedIncrement(&refs); }
    STDMETHOD_(ULONG, Release)() { LONG n = InterlockedDecrement(&refs); if (!n) { for (auto &x : v) VariantClear(&x.second); delete this; } return n; }
    DISP_MIN
    STDMETHOD(SetAttribute)(BSTR k, VARIANT val) {
        VARIANT c; VariantInit(&c); VariantCopy(&c, &val); VARIANT s; VariantInit(&s); VariantChangeType(&s, &c, 0, VT_BSTR);
        journal(L"[attributs] Set %s = %s (type %d)", k ? k : L"", s.vt == VT_BSTR && s.bstrVal ? s.bstrVal : L"?", val.vt); VariantClear(&s);
        auto &e = v[k ? k : L""]; VariantClear(&e); e = c; return S_OK;
    }
    STDMETHOD(GetAttribute)(BSTR k, VARIANT *r) {
        auto it = v.find(k ? k : L""); journal(L"[attributs] Get %s%s", k ? k : L"", it == v.end() ? L" (absent)" : L"");
        VariantInit(r); if (it == v.end()) return S_OK; return VariantCopy(r, &it->second);
    }
};
static FauxBroker g_broker; static FauxCourtier g_courtier;
static void *courtier_pour(REFIID r) { g_courtier.broker = &g_broker; g_broker.courtier = &g_courtier; void *p = 0; g_courtier.QueryInterface(r, &p); return p; }
