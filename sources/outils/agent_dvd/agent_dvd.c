/* agent_dvd.exe : agent réseau EN LECTURE SEULE pour le PC sous Windows 7 qui porte le lecteur DVD.
 *
 * Même principe que agent_usb.dol de la Wii : un serveur TCP (port 4322) qui exécute des ordres simples
 * envoyés depuis le PC du projet. AUCUNE commande n'écrit, ne modifie ou ne supprime quoi que ce soit
 * sur cette machine. Seules les connexions venant du réseau local privé sont acceptées.
 * Chaque ordre reçu est affiché dans la fenêtre, pour que HPEC voie ce qui se passe.
 *
 * Ordres (une ligne, chemins en UTF-8) :
 *   PING                      -> OK <nom du PC> <version>
 *   DRIVES                    -> une ligne par lecteur, puis "."
 *   INFO X                    -> état du disque dans le lecteur X (présence, taille, protection, région), puis "."
 *   LIST <chemin>             -> contenu d'un dossier (D/F taille nom), puis "."
 *   TREE <chemin>             -> arborescence complète (taille chemin relatif), puis "."
 *   GET <chemin> [début [n]]  -> OK <n> puis n octets du fichier
 *   SECT X <lba> <nombre>     -> OK <n> puis les secteurs bruts de 2048 octets (ERR si illisibles)
 *   CSSOPEN X                 -> ouvre le DVD vidéo par libdvdcss (authentification CSS du lecteur) : OK brouille=0|1
 *   CSSSECT <lba> <n> <clé>   -> OK <n> puis n secteurs DÉCHIFFRÉS ; clé=1 : (re)lire la clé de titre à cette adresse
 *                                (début d'un VOB), clé=0 : garder la clé courante
 *   CSSCLOSE                  -> referme
 *   EJECT X / LOAD X          -> ouvre / ferme le tiroir
 *   TOC X                     -> table des matières d'un CD : « T <piste> <contrôle> <lba> » par piste, « L <lba fin> », "."
 *   RAW X <lba> <n> <q>       -> OK <octets> puis n secteurs BRUTS de 2352 octets (synchro, en-tête, données, EDC/ECC),
 *                                suivis chacun de 16 octets de sous-canal Q si q=1 (LibCrypt) ; ERR si illisibles
 *   LIRE <mode> X <lba> <n> [clé] -> LECTURE CONTINUE (2026-11-26) : le disque est lu EN AVANCE sur un fil séparé pendant
 *                                que le bloc précédent part sur le réseau. mode = SECT (2048), RAW (2352), RAWQ (2368),
 *                                CSS (déchiffré, CSSOPEN d'abord ; clé=1 : clé de titre lue au premier secteur).
 *                                Réponse : blocs « B <lba> <k> <octets> » + données, ou « E <lba> <k> » (illisible :
 *                                au client de reprendre secteur par secteur), puis "."
 *   VITESSE X [ko/s]          -> demande au lecteur sa vitesse de LECTURE maximale (ou celle donnée) : SET CD SPEED, et
 *                                SET STREAMING en repli ; « OK speed=… streaming=… » (ce que le lecteur a accepté)
 *   DA X <lba> <n>            -> OK <octets> puis n × 2352 octets lus en MODE AUDIO (READ CD, type CD-DA) : le lecteur rend
 *                                les octets tels que gravés, BROUILLÉS et sans contrôle EDC/ECC — pour les secteurs que la
 *                                lecture brute refuse (protections gravées avec erreur) ; décodés par le launcher
 *   C2 X <lba> <n>            -> OK <octets> puis n × (2352 + 294) : lecture brute avec indicateurs d'erreur C2 (certains
 *                                lecteurs rendent alors le secteur au lieu de le refuser)
 *   BYE                       -> ferme la connexion ; QUIT -> arrête l'agent
 *
 * Version 2.4 (2026-11-26) : INFO donne le modèle du lecteur (INQUIRY) ; C2 = lecture AUDIO + indicateurs C2 (mesuré : en mode
 *   audio, le lecteur MASQUE les erreurs C2 des secteurs protégés par interpolation — ~20 % des échantillons).
 * Version 2.3 (2026-11-26) : DA et C2 (mesuré : sur un CD PC protégé, ~6 % des secteurs d'une zone sont REFUSÉS par la
 * lecture brute, alors que Redump les a, tels que gravés).
 * Version 2.2 (2026-11-26) : VITESSE (mesuré : lecture brute d'un CD PS1 à 0,55 Mo/s seulement, sans doute bridée par le
 * lecteur) et commandes READ CD de 64 secteurs quand le lecteur les accepte (sinon 26, comme avant).
 * Version 2.1 (2026-11-26) : lecture BRUTE des CD (commande READ CD du matériel, par le passage SCSI de Windows — seules
 * des commandes de LECTURE sont envoyées au lecteur) pour les images .bin de Redump (PS1, PS2 sur CD, PC), sous-canal Q
 * pour LibCrypt, et lecture continue (accélération : le lecteur et le réseau travaillent en même temps).
 *
 * Construction : x86_64-w64-mingw32 (msys64/mingw64), lien statique, cible Windows 7 (voir batir.sh).
 * Version 2.0 (2026-11-22) : libdvdcss 1.4.3 (VideoLAN, GPL v2+, sources dans libdvdcss-1.4.3/) compilée dedans,
 * pour la sauvegarde des DVD collectors de HPEC (décision du 2026-11-13). Le cache de clés de libdvdcss est
 * COUPÉ (DVDCSS_CACHE=off) : l'agent n'écrit toujours rien sur ce PC.
 */
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winioctl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dvdcss/dvdcss.h"

#define VERSION "2.4"
#define PORT 4322
#define MAX_SECT 512

/* ntddcdvd.h, recopié pour ne dépendre d'aucun en-tête du DDK */
#define IOCTL_DVD_READ_STRUCTURE_A CTL_CODE(FILE_DEVICE_DVD, 0x0450, METHOD_BUFFERED, FILE_READ_ACCESS)
typedef struct { LARGE_INTEGER BlockByteOffset; int Format; ULONG SessionId; UCHAR LayerNumber; } DVD_READ_STRUCTURE_A;
#ifndef IOCTL_DISK_GET_LENGTH_INFO
#define IOCTL_DISK_GET_LENGTH_INFO CTL_CODE(IOCTL_DISK_BASE, 0x0017, METHOD_BUFFERED, FILE_READ_ACCESS)
#endif

static SOCKET g_client = INVALID_SOCKET;

static void journal(const char *fmt, ...)
{
    SYSTEMTIME t; va_list a;
    GetLocalTime(&t);
    printf("[%02d:%02d:%02d] ", t.wHour, t.wMinute, t.wSecond);
    va_start(a, fmt); vprintf(fmt, a); va_end(a);
    printf("\n");
    fflush(stdout);
}

static int envoyer(const void *p, int n)
{
    const char *c = (const char *)p;
    while (n > 0) {
        int k = send(g_client, c, n, 0);
        if (k <= 0) return 0;
        c += k; n -= k;
    }
    return 1;
}

static void ecrire(const char *fmt, ...)
{
    char b[4096]; va_list a; int n;
    va_start(a, fmt); n = vsnprintf(b, sizeof(b) - 2, fmt, a); va_end(a);
    if (n < 0) n = 0;
    if (n > (int)sizeof(b) - 2) n = sizeof(b) - 2;
    b[n++] = '\n';
    envoyer(b, n);
}

static void vers_large(const char *u, WCHAR *w, int nw) { MultiByteToWideChar(CP_UTF8, 0, u, -1, w, nw); }
static void vers_utf8(const WCHAR *w, char *u, int nu) { WideCharToMultiByte(CP_UTF8, 0, w, -1, u, nu, NULL, NULL); }

static HANDLE ouvrir_lecteur(char x)
{
    WCHAR p[16];
    swprintf(p, 16, L"\\\\.\\%c:", x);
    return CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
}

/* ------------------------------------------------------------------ ordres */
static void cmd_drives(void)
{
    DWORD m = GetLogicalDrives();
    for (int i = 0; i < 26; i++) {
        if (!(m & (1u << i))) continue;
        WCHAR racine[8], nom[MAX_PATH + 1] = L"", fs[64] = L"";
        char unom[3 * MAX_PATH], ufs[128];
        static const char *types[] = {"inconnu", "aucun", "amovible", "fixe", "reseau", "cdrom", "ramdisk"};
        swprintf(racine, 8, L"%c:\\", 'A' + i);
        UINT t = GetDriveTypeW(racine);
        UINT ancien = SetErrorMode(SEM_FAILCRITICALERRORS);
        BOOL ok = GetVolumeInformationW(racine, nom, MAX_PATH + 1, NULL, NULL, NULL, fs, 64);
        SetErrorMode(ancien);
        vers_utf8(nom, unom, sizeof(unom)); vers_utf8(fs, ufs, sizeof(ufs));
        ecrire("%c: type=%s media=%d fs=%s label=%s", 'A' + i, t < 7 ? types[t] : "?", ok ? 1 : 0, ok ? ufs : "-", ok ? unom : "");
    }
    ecrire(".");
}

static int scsi(HANDLE h, const UCHAR *cdb, int lcdb, void *donnees, ULONG taille, int entree);
static void cmd_info(char x)
{
    HANDLE h = ouvrir_lecteur(x);
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR ouverture %c: (%lu)", x, GetLastError()); return; }
    DWORD r;
    {   /* 2.4 : modèle du lecteur (INQUIRY, commande d'IDENTIFICATION) — la lecture des secteurs protégés en dépend */
        WCHAR p[16]; swprintf(p, 16, L"\\\\.\\%c:", x);
        HANDLE h2 = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        static UCHAR iq[96]; memset(iq, 0, sizeof(iq));
        UCHAR c[6] = { 0x12, 0, 0, 0, 96, 0 };
        if (h2 != INVALID_HANDLE_VALUE) {
            if (scsi(h2, c, 6, iq, 96, 1)) {
                char v[9], m[17], rv[5]; memcpy(v, iq + 8, 8); v[8] = 0; memcpy(m, iq + 16, 16); m[16] = 0; memcpy(rv, iq + 32, 4); rv[4] = 0;
                for (char *q = v; *q; q++) if (*q < 32 || *q > 126) *q = ' ';
                for (char *q = m; *q; q++) if (*q < 32 || *q > 126) *q = ' ';
                for (char *q = rv; *q; q++) if (*q < 32 || *q > 126) *q = ' ';
                ecrire("lecteur=%s|%s|%s", v, m, rv);
            }
            CloseHandle(h2);
        }
    }
    BOOL present = DeviceIoControl(h, IOCTL_STORAGE_CHECK_VERIFY, NULL, 0, NULL, 0, &r, NULL);
    ecrire("media=%d", present ? 1 : 0);
    GET_LENGTH_INFORMATION li;
    if (present && DeviceIoControl(h, IOCTL_DISK_GET_LENGTH_INFO, NULL, 0, &li, sizeof(li), &r, NULL))
        ecrire("octets=%lld secteurs=%lld", (long long)li.Length.QuadPart, (long long)(li.Length.QuadPart / 2048));
    if (present) {
        DVD_READ_STRUCTURE_A q; unsigned char out[64];
        memset(&q, 0, sizeof(q)); memset(out, 0, sizeof(out));
        q.Format = 1; /* DvdCopyrightDescriptor */
        if (DeviceIoControl(h, IOCTL_DVD_READ_STRUCTURE_A, &q, sizeof(q), out, sizeof(out), &r, NULL)) {
            /* en-tête de 4 octets, puis type de protection (0 aucune, 1 CSS/CPPM, 2 CPRM) et masque de régions */
            ecrire("protection=%u regions_interdites_masque=0x%02X", out[4], out[5]);
        } else
            ecrire("protection=? (%lu, pas un DVD ?)", GetLastError());
        q.Format = 0; /* DvdPhysicalDescriptor : nombre de couches */
        memset(out, 0, sizeof(out));
        if (DeviceIoControl(h, IOCTL_DVD_READ_STRUCTURE_A, &q, sizeof(q), out, sizeof(out), &r, NULL))
            ecrire("couches=%u type_disque=%u", ((out[6] >> 5) & 3) + 1, out[4] >> 4);
    }
    CloseHandle(h);
    ecrire(".");
}

static void cmd_list(const char *chemin, int recursif, const WCHAR *base, int lbase)
{
    WCHAR w[2048], motif[2100];
    vers_large(chemin, w, 2048);
    swprintf(motif, 2100, L"%ls\\*", w);
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileW(motif, &d);
    if (f == INVALID_HANDLE_VALUE) { if (!base) ecrire("ERR %lu", GetLastError()); else return; }
    else {
        do {
            if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..")) continue;
            char un[3 * MAX_PATH];
            unsigned long long t = ((unsigned long long)d.nFileSizeHigh << 32) | d.nFileSizeLow;
            int dossier = (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            WCHAR plein[2400]; char uplein[7200];
            swprintf(plein, 2400, L"%ls\\%ls", w, d.cFileName);
            if (!recursif) {
                vers_utf8(d.cFileName, un, sizeof(un));
                ecrire("%c %llu %s", dossier ? 'D' : 'F', t, un);
            } else if (dossier) {
                vers_utf8(plein, uplein, sizeof(uplein));
                cmd_list(uplein, 1, base ? base : w, lbase);
            } else {
                vers_utf8(plein + lbase, uplein, sizeof(uplein));
                ecrire("F %llu %s", t, uplein);
            }
        } while (FindNextFileW(f, &d));
        FindClose(f);
    }
    if (!base) ecrire(".");
}

static struct { HANDLE h; unsigned long long reste; unsigned char *b[2]; DWORD n[2]; HANDLE libre[2], pret[2]; volatile int arret; } g_get;
static DWORD WINAPI fil_get(LPVOID z)
{
    unsigned long long reste = g_get.reste; int i = 0, zeros = 0; (void)z;
    while (reste && !g_get.arret) {
        WaitForSingleObject(g_get.libre[i], INFINITE);
        if (g_get.arret) break;
        DWORD k = reste > (1 << 20) ? (1 << 20) : (DWORD)reste, lu = 0;
        if (!zeros && (!ReadFile(g_get.h, g_get.b[i], k, &lu, NULL) || lu == 0)) {
            /* lecture refusée (secteur protégé ou abîmé) : on complète par des zéros pour garder le flux aligné */
            journal("   ! lecture interrompue (%lu), %llu octets remplacés par des zéros", GetLastError(), reste); zeros = 1;
        }
        if (zeros) { memset(g_get.b[i], 0, k); lu = k; }
        g_get.n[i] = lu; reste -= lu;
        ReleaseSemaphore(g_get.pret[i], 1, NULL); i ^= 1;
    }
    return 0;
}
static void cmd_get(const char *chemin, unsigned long long debut, long long n)
{
    WCHAR w[2048];
    vers_large(chemin, w, 2048);
    HANDLE h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR %lu", GetLastError()); return; }
    LARGE_INTEGER t; GetFileSizeEx(h, &t);
    unsigned long long reste = debut < (unsigned long long)t.QuadPart ? t.QuadPart - debut : 0;
    if (n >= 0 && (unsigned long long)n < reste) reste = n;
    LARGE_INTEGER p; p.QuadPart = debut; SetFilePointerEx(h, p, NULL, FILE_BEGIN);
    ecrire("OK %llu", reste);
    /* 2.1 : LECTURE ANTICIPÉE — un fil lit le Mo suivant pendant que le précédent part sur le réseau (double tampon) */
    g_get.h = h; g_get.reste = reste; g_get.arret = 0;
    for (int i = 0; i < 2; i++) {
        if (!g_get.b[i]) g_get.b[i] = VirtualAlloc(NULL, 1 << 20, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (g_get.libre[i]) CloseHandle(g_get.libre[i]);
        if (g_get.pret[i]) CloseHandle(g_get.pret[i]);
        g_get.libre[i] = CreateSemaphoreW(NULL, 1, 1, NULL); g_get.pret[i] = CreateSemaphoreW(NULL, 0, 1, NULL);
    }
    HANDLE fil = CreateThread(NULL, 0, fil_get, NULL, 0, NULL); int i = 0, coupe = 0;
    while (reste) {
        WaitForSingleObject(g_get.pret[i], INFINITE);
        if (!coupe && !envoyer(g_get.b[i], (int)g_get.n[i])) coupe = 1;
        reste -= g_get.n[i];
        ReleaseSemaphore(g_get.libre[i], 1, NULL); i ^= 1;
        if (coupe) break;
    }
    g_get.arret = 1; ReleaseSemaphore(g_get.libre[0], 1, NULL); ReleaseSemaphore(g_get.libre[1], 1, NULL);
    WaitForSingleObject(fil, 30000); CloseHandle(fil);
    CloseHandle(h);
}

static void cmd_sect(char x, unsigned long long lba, unsigned n)
{
    if (n == 0 || n > MAX_SECT) { ecrire("ERR nombre de secteurs entre 1 et %d", MAX_SECT); return; }
    HANDLE h = ouvrir_lecteur(x);
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR ouverture %c: (%lu)", x, GetLastError()); return; }
    static char tampon[MAX_SECT * 2048];
    LARGE_INTEGER p; p.QuadPart = (LONGLONG)lba * 2048;
    DWORD lu = 0;
    if (!SetFilePointerEx(h, p, NULL, FILE_BEGIN) || !ReadFile(h, tampon, n * 2048, &lu, NULL) || lu != n * 2048)
        ecrire("ERR lecture lba %llu (%lu)", lba, GetLastError());
    else {
        ecrire("OK %lu", lu);
        envoyer(tampon, lu);
    }
    CloseHandle(h);
}

/* ------------------------------------------------------------------ CSS (libdvdcss) */
static dvdcss_t g_css = NULL;
static void cmd_cssclose(void) { if (g_css) dvdcss_close(g_css); g_css = NULL; }
static void cmd_cssopen(char x)
{
    char cible[8];
    cmd_cssclose();
    snprintf(cible, sizeof(cible), "%c:", x);
    g_css = dvdcss_open(cible);
    if (!g_css) { ecrire("ERR dvdcss_open %s", cible); return; }
    ecrire("OK brouille=%d", dvdcss_is_scrambled(g_css));
}
static void cmd_csssect(unsigned long long lba, unsigned n, int cle)
{
    static unsigned char tampon[MAX_SECT * 2048];
    if (!g_css) { ecrire("ERR CSSOPEN d'abord"); return; }
    if (n == 0 || n > MAX_SECT) { ecrire("ERR nombre de secteurs entre 1 et %d", MAX_SECT); return; }
    int r = dvdcss_seek(g_css, (int)lba, cle ? DVDCSS_SEEK_KEY : DVDCSS_SEEK_MPEG);
    if (r != (int)lba) { ecrire("ERR seek lba %llu", lba); return; }
    r = dvdcss_read(g_css, tampon, (int)n, DVDCSS_READ_DECRYPT);
    if (r != (int)n) { ecrire("ERR lecture lba %llu (%d/%u)", lba, r, n); return; }
    ecrire("OK %u", n * 2048);
    envoyer(tampon, n * 2048);
}

/* ------------------------------------------------------------------ CD : table des matières, lecture brute */
#define IOCTL_CDROM_READ_TOC_ 0x00024000
#define IOCTL_CDROM_RAW_READ_ 0x0002403E
#define IOCTL_SCSI_PASS_THROUGH_DIRECT_ 0x0004D014
typedef struct { UCHAR Reserved; UCHAR CtrlAdr; UCHAR TrackNumber; UCHAR Reserved1; UCHAR Address[4]; } PISTE_TOC;
typedef struct { UCHAR Length[2]; UCHAR FirstTrack, LastTrack; PISTE_TOC Pistes[100]; } TOC_CD;
typedef struct { USHORT Length; UCHAR ScsiStatus, PathId, TargetId, Lun, CdbLength, SenseInfoLength, DataIn;
                 ULONG DataTransferLength, TimeOutValue; PVOID DataBuffer; ULONG SenseInfoOffset; UCHAR Cdb[16]; } SPTD;
typedef struct { SPTD s; ULONG pad; UCHAR sense[32]; } SPTDS;
typedef struct { LARGE_INTEGER DiskOffset; ULONG SectorCount; int TrackMode; } LECTURE_BRUTE;
#define RAW_MAX 64                     /* secteurs par commande READ CD, si le lecteur et le contrôleur l'acceptent... */
#define RAW_SUR 26                     /* ...sinon 26 (26 × 2368 = 61 568 octets, sous la limite historique de 64 Ko) */
static unsigned g_raw_max = RAW_MAX;

static void cmd_toc(char x)
{
    HANDLE h = ouvrir_lecteur(x); TOC_CD t; DWORD r;
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR ouverture %c: (%lu)", x, GetLastError()); return; }
    memset(&t, 0, sizeof(t));
    if (!DeviceIoControl(h, IOCTL_CDROM_READ_TOC_, NULL, 0, &t, sizeof(t), &r, NULL)) { ecrire("ERR TOC (%lu)", GetLastError()); CloseHandle(h); return; }
    CloseHandle(h);
    for (int i = 0; i <= t.LastTrack - t.FirstTrack + 1 && i < 100; i++) {
        PISTE_TOC *p = &t.Pistes[i];
        long lba = ((long)p->Address[1] * 60 + p->Address[2]) * 75 + p->Address[3] - 150;     /* adresse MSF → LBA */
        if (p->TrackNumber == 0xAA) ecrire("L %ld", lba); else ecrire("T %u %u %ld", p->TrackNumber, p->CtrlAdr >> 4, lba);
    }
    ecrire(".");
}

/* n secteurs bruts (2352 octets, + 16 de sous-canal Q si q) à partir de lba ; 1 si lu. READ CD (0xBE) par le passage SCSI
   (poignée en lecture-écriture, exigée par Windows pour le passage SCSI : la commande envoyée est une LECTURE) ; à défaut,
   IOCTL_CDROM_RAW_READ (mode XA, sans sous-canal). */
static int lire_brut(char x, unsigned long long lba, unsigned n, int q, unsigned char *dest)
{
    static unsigned char *tampon = NULL; static HANDLE h = INVALID_HANDLE_VALUE, hl = INVALID_HANDLE_VALUE; static char hx = 0;
    unsigned taille = 2352 + (q ? 16 : 0);
    if (!tampon) tampon = VirtualAlloc(NULL, RAW_MAX * 2368, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (hx != x) {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h); if (hl != INVALID_HANDLE_VALUE) CloseHandle(hl);
        WCHAR p[16]; swprintf(p, 16, L"\\\\.\\%c:", x);
        h = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        hl = ouvrir_lecteur(x); hx = x;
    }
    while (n) {
        unsigned k = n > g_raw_max ? g_raw_max : n; int ok = 0;
        if (h != INVALID_HANDLE_VALUE) {
            SPTDS s; DWORD r; memset(&s, 0, sizeof(s));
            s.s.Length = sizeof(SPTD); s.s.CdbLength = 12; s.s.SenseInfoLength = 32; s.s.DataIn = 1;   /* SCSI_IOCTL_DATA_IN */
            s.s.DataTransferLength = k * taille; s.s.TimeOutValue = 60; s.s.DataBuffer = tampon; s.s.SenseInfoOffset = offsetof(SPTDS, sense);
            s.s.Cdb[0] = 0xBE; s.s.Cdb[1] = 0;                                   /* READ CD, tout type de secteur */
            s.s.Cdb[2] = (UCHAR)(lba >> 24); s.s.Cdb[3] = (UCHAR)(lba >> 16); s.s.Cdb[4] = (UCHAR)(lba >> 8); s.s.Cdb[5] = (UCHAR)lba;
            s.s.Cdb[6] = (UCHAR)(k >> 16); s.s.Cdb[7] = (UCHAR)(k >> 8); s.s.Cdb[8] = (UCHAR)k;
            s.s.Cdb[9] = 0xF8;                                                   /* synchro + en-têtes + données + EDC/ECC */
            s.s.Cdb[10] = q ? 2 : 0;                                             /* sous-canal Q formaté (16 octets) */
            ok = DeviceIoControl(h, IOCTL_SCSI_PASS_THROUGH_DIRECT_, &s, sizeof(s), &s, sizeof(s), &r, NULL) && s.s.ScsiStatus == 0;
            if (!ok && k > RAW_SUR) {                                            /* transfert trop grand : 26 désormais */
                journal("   lecture brute : commandes de %u secteurs refusées, retour à %u", k, RAW_SUR);
                g_raw_max = RAW_SUR; continue;
            }
        }
        if (!ok && !q && hl != INVALID_HANDLE_VALUE) {
            LECTURE_BRUTE l; DWORD r; l.DiskOffset.QuadPart = (LONGLONG)lba * 2048; l.SectorCount = k; l.TrackMode = 1;   /* XAForm2 */
            ok = DeviceIoControl(hl, IOCTL_CDROM_RAW_READ_, &l, sizeof(l), tampon, k * 2352, &r, NULL) && r == k * 2352;
        }
        if (!ok) return 0;
        memcpy(dest, tampon, (size_t)k * taille); dest += (size_t)k * taille; lba += k; n -= k;
    }
    return 1;
}
/* VITESSE : SET CD SPEED (0xBB, vitesse de lecture en Ko/s, 0xFFFF = la plus grande) puis SET STREAMING (0xB6, descripteur
   de performance : « lire beaucoup par seconde ») — des commandes de RÉGLAGE du lecteur, sans rien écrire sur le disque */
static int scsi(HANDLE h, const UCHAR *cdb, int lcdb, void *donnees, ULONG taille, int entree)
{
    SPTDS s; DWORD r; memset(&s, 0, sizeof(s));
    s.s.Length = sizeof(SPTD); s.s.CdbLength = (UCHAR)lcdb; s.s.SenseInfoLength = 32; s.s.DataIn = entree ? 1 : (taille ? 0 : 2);
    s.s.DataTransferLength = taille; s.s.TimeOutValue = 30; s.s.DataBuffer = donnees; s.s.SenseInfoOffset = offsetof(SPTDS, sense);
    memcpy(s.s.Cdb, cdb, lcdb);
    return DeviceIoControl(h, IOCTL_SCSI_PASS_THROUGH_DIRECT_, &s, sizeof(s), &s, sizeof(s), &r, NULL) && s.s.ScsiStatus == 0;
}
static void cmd_vitesse(char x, unsigned kos)
{
    WCHAR p[16]; swprintf(p, 16, L"\\\\.\\%c:", x);
    HANDLE h = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR ouverture %c: (%lu)", x, GetLastError()); return; }
    unsigned v = kos ? kos : 0xFFFF;
    UCHAR c1[12] = { 0xBB, 0, (UCHAR)(v >> 8), (UCHAR)v, 0xFF, 0xFF };
    int speed = scsi(h, c1, 12, NULL, 0, 0);
    static UCHAR desc[28]; memset(desc, 0, sizeof(desc));
    desc[8] = desc[9] = desc[10] = desc[11] = 0xFF;                            /* jusqu'au dernier secteur */
    unsigned lu = kos ? kos : 0x7FFFFFFF;                                       /* Ko lus... */
    desc[12] = (UCHAR)(lu >> 24); desc[13] = (UCHAR)(lu >> 16); desc[14] = (UCHAR)(lu >> 8); desc[15] = (UCHAR)lu;
    desc[19] = 0xE8; desc[18] = 0x03;                                          /* ...par 1000 ms */
    desc[20] = desc[12]; desc[21] = desc[13]; desc[22] = desc[14]; desc[23] = desc[15]; desc[26] = 0x03; desc[27] = 0xE8;
    UCHAR c2[12] = { 0xB6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 28, 0 };
    int streaming = scsi(h, c2, 12, desc, 28, 0);
    CloseHandle(h);
    journal("   vitesse de lecture demandée : %s ; SET CD SPEED %s, SET STREAMING %s", kos ? "donnée" : "maximale", speed ? "accepté" : "refusé", streaming ? "accepté" : "refusé");
    ecrire("OK speed=%d streaming=%d", speed, streaming);
}
/* READ CD générique, secteur par secteur de commande (k ≤ 26) : type (octet 1), champs (octet 9), taille rendue par secteur */
static int read_cd(char x, unsigned long long lba, unsigned n, UCHAR type, UCHAR champs, unsigned taille, unsigned char *dest)
{
    static unsigned char *t = NULL;
    if (!t) t = VirtualAlloc(NULL, RAW_SUR * 2648, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    WCHAR p[16]; swprintf(p, 16, L"\\\\.\\%c:", x);
    HANDLE h = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int ok = 1;
    while (n && ok) {
        unsigned k = n > RAW_SUR ? RAW_SUR : n;
        UCHAR c[12] = { 0xBE, type, (UCHAR)(lba >> 24), (UCHAR)(lba >> 16), (UCHAR)(lba >> 8), (UCHAR)lba,
                        (UCHAR)(k >> 16), (UCHAR)(k >> 8), (UCHAR)k, champs, 0, 0 };
        ok = scsi(h, c, 12, t, k * taille, 1);
        if (ok) { memcpy(dest, t, (size_t)k * taille); dest += (size_t)k * taille; lba += k; n -= k; }
    }
    CloseHandle(h);
    return ok;
}
static void cmd_lecture_speciale(char x, unsigned long long lba, unsigned n, int c2)
{
    static unsigned char tampon[64 * 2648];
    unsigned taille = c2 ? 2352 + 294 : 2352;
    if (n == 0 || n > 64) { ecrire("ERR nombre de secteurs entre 1 et 64"); return; }
    /* CD-DA : type 001b (octet 1 = 0x04), champ « données utilisateur » seul (0x10) = les 2352 octets ;
       C2 (2.4) : MÊME lecture audio + les 294 octets d'indicateurs d'erreur C2 (0x10 | 0x02 : un bit par octet lu) — mesuré
       2026-11-26 : la lecture brute de tout type (2.3) est refusée sur les secteurs protégés, comme READ CD ordinaire */
    if (!read_cd(x, lba, n, 0x04, c2 ? 0x12 : 0x10, taille, tampon)) { ecrire("ERR lecture %s lba %llu (%lu)", c2 ? "C2" : "audio", lba, GetLastError()); return; }
    ecrire("OK %u", n * taille);
    envoyer(tampon, (int)(n * taille));
}
static void cmd_raw(char x, unsigned long long lba, unsigned n, int q)
{
    static unsigned char tampon[MAX_SECT * 2368];
    if (n == 0 || n > MAX_SECT) { ecrire("ERR nombre de secteurs entre 1 et %d", MAX_SECT); return; }
    if (!lire_brut(x, lba, n, q, tampon)) { ecrire("ERR lecture brute lba %llu (%lu)", lba, GetLastError()); return; }
    ecrire("OK %u", n * (2352 + (q ? 16 : 0)));
    envoyer(tampon, n * (2352 + (q ? 16 : 0)));
}

/* ------------------------------------------------------------------ lecture continue (double tampon, fil de lecture) */
#define BLOC_LIRE 512
typedef struct { unsigned long long lba; unsigned n; int ok; unsigned octets; unsigned char *d; } BLOC;
static struct { int mode; char x; unsigned long long lba, fin; int cle; BLOC b[2]; HANDLE libre[2], pret[2]; volatile int arret; } g_lc;
static int lire_mode(int mode, char x, unsigned long long lba, unsigned n, int cle, unsigned char *d)
{
    if (mode == 1 || mode == 2) return lire_brut(x, lba, n, mode == 2, d);
    if (mode == 3) {
        if (!g_css) return 0;
        if (cle && dvdcss_seek(g_css, (int)lba, DVDCSS_SEEK_KEY) != (int)lba) return 0;
        if (!cle && dvdcss_seek(g_css, (int)lba, DVDCSS_SEEK_MPEG) != (int)lba) return 0;
        return dvdcss_read(g_css, d, (int)n, DVDCSS_READ_DECRYPT) == (int)n;
    }
    HANDLE h = ouvrir_lecteur(x); LARGE_INTEGER p; DWORD lu = 0; int ok;
    if (h == INVALID_HANDLE_VALUE) return 0;
    p.QuadPart = (LONGLONG)lba * 2048;
    ok = SetFilePointerEx(h, p, NULL, FILE_BEGIN) && ReadFile(h, d, n * 2048, &lu, NULL) && lu == n * 2048;
    CloseHandle(h); return ok;
}
static DWORD WINAPI fil_lecture(LPVOID z)
{
    unsigned taille = g_lc.mode == 0 || g_lc.mode == 3 ? 2048 : g_lc.mode == 1 ? 2352 : 2368; int i = 0, premier = 1;
    (void)z;
    for (unsigned long long lba = g_lc.lba; lba < g_lc.fin && !g_lc.arret; lba += BLOC_LIRE, i ^= 1) {
        WaitForSingleObject(g_lc.libre[i], INFINITE);
        if (g_lc.arret) break;
        BLOC *b = &g_lc.b[i]; b->lba = lba; b->n = (unsigned)(g_lc.fin - lba < BLOC_LIRE ? g_lc.fin - lba : BLOC_LIRE);
        b->ok = lire_mode(g_lc.mode, g_lc.x, lba, b->n, premier && g_lc.cle, b->d); b->octets = b->n * taille; premier = 0;
        ReleaseSemaphore(g_lc.pret[i], 1, NULL);
    }
    return 0;
}
static void cmd_lire(const char *mode, char x, unsigned long long lba, unsigned long long n, int cle)
{
    int m = !strcmp(mode, "SECT") ? 0 : !strcmp(mode, "RAW") ? 1 : !strcmp(mode, "RAWQ") ? 2 : !strcmp(mode, "CSS") ? 3 : -1;
    if (m < 0 || n == 0) { ecrire("ERR mode SECT|RAW|RAWQ|CSS et nombre de secteurs > 0"); return; }
    if (m == 3 && !g_css) { ecrire("ERR CSSOPEN d'abord"); return; }
    for (int i = 0; i < 2; i++) {
        if (!g_lc.b[i].d) g_lc.b[i].d = VirtualAlloc(NULL, BLOC_LIRE * 2368, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (g_lc.libre[i]) CloseHandle(g_lc.libre[i]); if (g_lc.pret[i]) CloseHandle(g_lc.pret[i]);
        g_lc.libre[i] = CreateSemaphoreW(NULL, 1, 1, NULL); g_lc.pret[i] = CreateSemaphoreW(NULL, 0, 1, NULL);
    }
    g_lc.mode = m; g_lc.x = x; g_lc.lba = lba; g_lc.fin = lba + n; g_lc.cle = cle; g_lc.arret = 0;
    HANDLE t = CreateThread(NULL, 0, fil_lecture, NULL, 0, NULL); int i = 0, coupe = 0;
    for (unsigned long long fait = 0; fait < n; fait += g_lc.b[i ^ 1].n) {
        WaitForSingleObject(g_lc.pret[i], INFINITE);
        BLOC *b = &g_lc.b[i]; char tete[96];
        if (b->ok) { int l = snprintf(tete, sizeof(tete), "B %llu %u %u\n", b->lba, b->n, b->octets);
                     if (!envoyer(tete, l) || !envoyer(b->d, (int)b->octets)) coupe = 1; }
        else { int l = snprintf(tete, sizeof(tete), "E %llu %u\n", b->lba, b->n); if (!envoyer(tete, l)) coupe = 1; }
        ReleaseSemaphore(g_lc.libre[i], 1, NULL); i ^= 1;
        if (coupe) break;
    }
    g_lc.arret = 1; ReleaseSemaphore(g_lc.libre[0], 1, NULL); ReleaseSemaphore(g_lc.libre[1], 1, NULL);
    WaitForSingleObject(t, 30000); CloseHandle(t);
    if (!coupe) ecrire(".");
}

static void cmd_tiroir(char x, int ouvrir)
{
    HANDLE h = ouvrir_lecteur(x);
    DWORD r;
    if (h == INVALID_HANDLE_VALUE) { ecrire("ERR ouverture %c: (%lu)", x, GetLastError()); return; }
    if (DeviceIoControl(h, ouvrir ? IOCTL_STORAGE_EJECT_MEDIA : IOCTL_STORAGE_LOAD_MEDIA, NULL, 0, NULL, 0, &r, NULL)) ecrire("OK");
    else ecrire("ERR %lu", GetLastError());
    CloseHandle(h);
}

/* ------------------------------------------------------------------ boucle */
static int lire_ligne(char *b, int max)
{
    int n = 0;
    while (n < max - 1) {
        char c; int k = recv(g_client, &c, 1, 0);
        if (k <= 0) return -1;
        if (c == '\n') break;
        if (c != '\r') b[n++] = c;
    }
    b[n] = 0;
    return n;
}

static int adresse_privee(const struct sockaddr_in *a)
{
    unsigned long ip = ntohl(a->sin_addr.s_addr);
    return (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8 || (ip >> 24) == 127;
}

int main(int argc, char **argv)
{
    int local = argc > 1 && !strcmp(argv[1], "--local"); /* essai sur le PC du projet : 127.0.0.1 seulement */
    SetConsoleOutputCP(CP_UTF8);
    _putenv("DVDCSS_CACHE=off");    /* libdvdcss ne doit rien écrire sur ce PC */
    _putenv("DVDCSS_VERBOSE=1");    /* ses messages s'affichent dans la fenêtre */
    SetConsoleTitleW(L"Agent DVD - HP Enhanced Collection (lecture seule)");
    WSADATA wd;
    if (WSAStartup(MAKEWORD(2, 2), &wd)) { printf("Winsock indisponible\n"); return 1; }
    char nom[256] = "?"; gethostname(nom, sizeof(nom));

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int oui = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (char *)&oui, sizeof(oui));
    struct sockaddr_in a; memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = local ? htonl(INADDR_LOOPBACK) : INADDR_ANY;
    if (bind(s, (struct sockaddr *)&a, sizeof(a)) || listen(s, 1)) { printf("Port %d occupé\n", PORT); return 1; }

    printf("Agent DVD %s sur %s, port %d. Lecture seule : rien n'est jamais écrit ni supprimé sur ce PC.\n", VERSION, nom, PORT);
    printf("Adresses de ce PC :");
    struct addrinfo *ai = NULL, h; memset(&h, 0, sizeof(h)); h.ai_family = AF_INET;
    if (!getaddrinfo(nom, NULL, &h, &ai)) for (struct addrinfo *p = ai; p; p = p->ai_next) printf(" %s", inet_ntoa(((struct sockaddr_in *)p->ai_addr)->sin_addr));
    printf("\nEn attente du PC du projet... (fermer cette fenêtre arrête l'agent)\n\n");
    fflush(stdout);

    int fin = 0;
    while (!fin) {
        struct sockaddr_in c; int lc = sizeof(c);
        g_client = accept(s, (struct sockaddr *)&c, &lc);
        if (g_client == INVALID_SOCKET) continue;
        if (!adresse_privee(&c)) { journal("connexion REFUSÉE de %s (hors réseau local)", inet_ntoa(c.sin_addr)); closesocket(g_client); continue; }
        journal("connexion de %s", inet_ntoa(c.sin_addr));
        char l[2300];
        while (lire_ligne(l, sizeof(l)) >= 0) {
            journal("> %s", l);
            char x; unsigned long long u1 = 0; long long n1 = -1; unsigned n2 = 0; char chemin[2100];
            if (!strcmp(l, "PING")) ecrire("OK %s %s", nom, VERSION);
            else if (!strcmp(l, "DRIVES")) cmd_drives();
            else if (sscanf(l, "INFO %c", &x) == 1) cmd_info(x);
            else if (!strncmp(l, "LIST ", 5)) cmd_list(l + 5, 0, NULL, 0);
            else if (!strncmp(l, "TREE ", 5)) { WCHAR w[2048]; vers_large(l + 5, w, 2048); cmd_list(l + 5, 1, NULL, (int)wcslen(w) + 1); }
            else if (!strncmp(l, "GET ", 4)) {
                /* GET <chemin>|<début>|<n> ou GET <chemin> : le séparateur | évite les ennuis avec les espaces des noms */
                char *b1 = strchr(l + 4, '|');
                strncpy(chemin, l + 4, sizeof(chemin) - 1); chemin[sizeof(chemin) - 1] = 0;
                if (b1) { chemin[b1 - (l + 4)] = 0; sscanf(b1 + 1, "%llu|%lld", &u1, &n1); }
                cmd_get(chemin, u1, n1);
            }
            else if (sscanf(l, "SECT %c %llu %u", &x, &u1, &n2) == 3) cmd_sect(x, u1, n2);
            else if (sscanf(l, "CSSOPEN %c", &x) == 1) cmd_cssopen(x);
            else if (sscanf(l, "CSSSECT %llu %u %lld", &u1, &n2, &n1) == 3) cmd_csssect(u1, n2, (int)n1);
            else if (!strcmp(l, "CSSCLOSE")) { cmd_cssclose(); ecrire("OK"); }
            else if (sscanf(l, "TOC %c", &x) == 1) cmd_toc(x);
            else if (sscanf(l, "DA %c %llu %u", &x, &u1, &n2) == 3) cmd_lecture_speciale(x, u1, n2, 0);
            else if (sscanf(l, "C2 %c %llu %u", &x, &u1, &n2) == 3) cmd_lecture_speciale(x, u1, n2, 1);
            else if (!strncmp(l, "VITESSE ", 8) && sscanf(l, "VITESSE %c %u", &x, &n2) >= 1) { if (sscanf(l, "VITESSE %c %u", &x, &n2) < 2) n2 = 0; cmd_vitesse(x, n2); }
            else if (!strncmp(l, "RAW ", 4) && sscanf(l, "RAW %c %llu %u %lld", &x, &u1, &n2, &n1) >= 3) cmd_raw(x, u1, n2, n1 == 1);
            else if (!strncmp(l, "LIRE ", 5)) {
                char mode[8] = ""; unsigned long long n = 0; long long cle = 0;
                if (sscanf(l, "LIRE %7s %c %llu %llu %lld", mode, &x, &u1, &n, &cle) >= 4) cmd_lire(mode, x, u1, n, cle == 1);
                else ecrire("ERR LIRE <mode> <lecteur> <lba> <n> [clé]");
            }
            else if (sscanf(l, "EJECT %c", &x) == 1) cmd_tiroir(x, 1);
            else if (sscanf(l, "LOAD %c", &x) == 1) cmd_tiroir(x, 0);
            else if (!strcmp(l, "BYE")) break;
            else if (!strcmp(l, "QUIT")) { ecrire("OK au revoir"); fin = 1; break; }
            else ecrire("ERR ordre inconnu");
        }
        closesocket(g_client);
        journal("connexion fermée");
    }
    closesocket(s);
    WSACleanup();
    return 0;
}
