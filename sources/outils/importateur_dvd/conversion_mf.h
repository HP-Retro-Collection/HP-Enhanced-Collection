// conversion_mf.h — conversion d'une vidéo (AVI des visites IPIX : MPEG-4 v2 + PCM) en MP4 (H.264 + AAC) avec
// Media Foundation, le moteur multimédia DE WINDOWS (aucune dépendance : ni ffmpeg ni codec à installer).
// Lecteur de source (démultiplexage + décodage) -> rédacteur (encodeurs H.264 et AAC de Windows) -> MP4.
// L'encodeur AAC de Windows n'accepte que 44,1 ou 48 kHz : le son est rééchantillonné par le lecteur de source.
#pragma once
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
#include <string>
#include <functional>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

struct ResultatConversion { HRESULT hr = S_OK; std::wstring etape; LONGLONG duree100ns = 0; UINT32 largeur = 0, hauteur = 0, images = 0; };

template <class T> struct Ptr { T *p = nullptr; ~Ptr() { if (p) p->Release(); } T **operator&() { return &p; } T *operator->() { return p; } operator T *() { return p; } };

// avance(fraction 0..1) appelée régulièrement ; débit vidéo en bits/s
static ResultatConversion convertir_en_mp4(const std::wstring &entree, const std::wstring &sortie, UINT32 debit_video,
                                           std::function<void(double)> avance) {
    ResultatConversion r;
    auto echec = [&](HRESULT hr, const wchar_t *e) { r.hr = hr; r.etape = e; return r; };
    HRESULT hr = MFStartup(MF_VERSION, MFSTARTUP_LITE); if (FAILED(hr)) return echec(hr, L"MFStartup");
    struct Fin { ~Fin() { MFShutdown(); } } fin;

    // Le décodeur MPEG-4 v2 de Windows sort du YUY2 (mesuré : NV12 refusé sans le traitement vidéo « avancé »), que
    // l'encodeur H.264 accepte tel quel ; NV12 par le traitement avancé reste le repli
    Ptr<IMFAttributes> ar; MFCreateAttributes(&ar, 2);
    ar->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
    // Media Foundation résout des URL : pas de préfixe « \\?\ » (chemins longs : chemin_court, importateur_dvd.cpp)
    Ptr<IMFSourceReader> lect; hr = MFCreateSourceReaderFromURL(chemin_court(entree).c_str(), ar, &lect); if (FAILED(hr)) return echec(hr, L"ouverture de la source");
    PROPVARIANT pv; PropVariantInit(&pv);
    if (SUCCEEDED(lect->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &pv))) r.duree100ns = (LONGLONG)pv.uhVal.QuadPart;
    PropVariantClear(&pv);

    // sorties décodées demandées au lecteur : NV12 (vidéo), PCM 16 bits 44,1 kHz (son)
    Ptr<IMFMediaType> natv; hr = lect->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &natv); if (FAILED(hr)) return echec(hr, L"flux vidéo");
    UINT32 w = 0, h = 0, fn = 15, fd = 1; MFGetAttributeSize(natv, MF_MT_FRAME_SIZE, &w, &h); MFGetAttributeRatio(natv, MF_MT_FRAME_RATE, &fn, &fd);
    r.largeur = w; r.hauteur = h;
    Ptr<IMFMediaType> outv; MFCreateMediaType(&outv); outv->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); outv->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_YUY2);
    hr = lect->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, outv);
    if (FAILED(hr)) { outv->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); hr = lect->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, outv); }
    if (FAILED(hr)) return echec(hr, L"décodage vidéo");
    bool son = true;
    Ptr<IMFMediaType> outa; MFCreateMediaType(&outa); outa->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); outa->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    outa->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); outa->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 44100);
    UINT32 canaux = 2; { Ptr<IMFMediaType> nata; if (SUCCEEDED(lect->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &nata))) canaux = MFGetAttributeUINT32(nata, MF_MT_AUDIO_NUM_CHANNELS, 2); else son = false; }
    if (son) { outa->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, canaux); outa->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 2 * canaux); outa->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 44100 * 2 * canaux);
        hr = lect->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, outa); if (FAILED(hr)) return echec(hr, L"décodage du son (PCM 44,1 kHz)"); }
    lect->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
    lect->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, TRUE); if (son) lect->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    Ptr<IMFMediaType> curv; lect->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &curv);
    Ptr<IMFMediaType> cura; if (son) lect->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &cura);

    // rédacteur MP4 : H.264 (profil principal) + AAC 160 kb/s
    DeleteFileW(sortie.c_str());
    Ptr<IMFAttributes> aw; MFCreateAttributes(&aw, 1); aw->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
    Ptr<IMFSinkWriter> red; hr = MFCreateSinkWriterFromURL(chemin_court(sortie).c_str(), nullptr, aw, &red); if (FAILED(hr)) return echec(hr, L"création du MP4");
    Ptr<IMFMediaType> h264; MFCreateMediaType(&h264); h264->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); h264->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    h264->SetUINT32(MF_MT_AVG_BITRATE, debit_video); h264->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    h264->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_Main);
    MFSetAttributeSize(h264, MF_MT_FRAME_SIZE, w, h); MFSetAttributeRatio(h264, MF_MT_FRAME_RATE, fn, fd); MFSetAttributeRatio(h264, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    DWORD sv = 0, sa = 0; hr = red->AddStream(h264, &sv); if (FAILED(hr)) return echec(hr, L"flux H.264");
    hr = red->SetInputMediaType(sv, curv, nullptr); if (FAILED(hr)) return echec(hr, L"encodeur H.264 (entrée NV12)");
    if (son) {
        Ptr<IMFMediaType> aac; MFCreateMediaType(&aac); aac->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); aac->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
        aac->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); aac->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 44100); aac->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, canaux);
        aac->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 20000);                   // 160 kb/s
        hr = red->AddStream(aac, &sa); if (FAILED(hr)) return echec(hr, L"flux AAC");
        hr = red->SetInputMediaType(sa, cura, nullptr); if (FAILED(hr)) return echec(hr, L"encodeur AAC (entrée PCM)");
    }
    hr = red->BeginWriting(); if (FAILED(hr)) return echec(hr, L"début d'écriture");
    bool fin_v = false, fin_a = !son; LONGLONG dernier = 0;
    while (!fin_v || !fin_a) {
        DWORD idx, drap; LONGLONG ts; Ptr<IMFSample> ech;
        hr = lect->ReadSample((DWORD)MF_SOURCE_READER_ANY_STREAM, 0, &idx, &drap, &ts, &ech); if (FAILED(hr)) return echec(hr, L"lecture d'un échantillon");
        Ptr<IMFMediaType> tv; lect->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &tv);
        bool est_video = false; { Ptr<IMFMediaType> t; if (SUCCEEDED(lect->GetCurrentMediaType(idx, &t))) { GUID g; t->GetGUID(MF_MT_MAJOR_TYPE, &g); est_video = g == MFMediaType_Video; } }
        if (drap & MF_SOURCE_READERF_ENDOFSTREAM) { if (est_video) fin_v = true; else fin_a = true; continue; }
        if (!ech) continue;
        hr = red->WriteSample(est_video ? sv : sa, ech); if (FAILED(hr)) return echec(hr, est_video ? L"encodage vidéo" : L"encodage du son");
        if (est_video) { r.images++; if (ts > dernier) dernier = ts; if (avance && r.duree100ns > 0 && (r.images % 15) == 0) avance((double)dernier / r.duree100ns); }
    }
    hr = red->Finalize(); if (FAILED(hr)) return echec(hr, L"finalisation du MP4");
    if (avance) avance(1.0);
    return r;
}
