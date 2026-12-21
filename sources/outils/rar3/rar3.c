/* rar3.c — décompresseur RAR 3.x (format « 2.9 », en-têtes 0x73/0x74/0x7B), outil maison (2026-11-26).

   Implémentation propre, écrite d'après la sémantique publique du format (technote RAR, sources publiques
   d'unrar / libarchive / 7-Zip lues pour vérifier constantes et comportements) ; aucune bibliothèque tierce liée.

   Couvert : méthodes 0x31..0x35 de version 29 (LZ à tables de Huffman + répétitions + distances basses répétées,
   blocs PPMd variante H avec SON allocateur à unités de 12 octets — redémarrage du modèle sur épuisement mémoire
   au même point qu'unrar —, filtres RarVM standard E8, E8E9, ITANIUM, DELTA, RGB, AUDIO reconnus par leur CRC ;
   un programme RarVM inconnu = erreur explicite).
   La méthode 0x30 (stocké) est traitée par rar.py sans passer par ce programme.

   Interface (un fichier par processus) :
     rar3.exe <taille_depliee> <taille_dico> [-o FICHIER | -c | -n]
       entrée  : les données compressées du fichier (parties de tous les volumes mises bout à bout) sur stdin ;
       -c      : octets dépliés sur stdout (défaut) ; -o F : écrits dans F ; -n : rien écrit (vérification seule) ;
       stderr  : dernière ligne « RAR3 OK crc=XXXXXXXX taille=N ... » ou « RAR3 ERREUR ... » ;
       code    : 0 = dépliage mené à son terme (la CRC est contrôlée par l'appelant), 2 = erreur.
   La CRC32 de la sortie est toujours calculée ici (sur exactement <taille_depliee> octets).

   Positions de fenêtre absolues (64 bits) : les filtres sont rangés par position absolue dans le flux déplié,
   ce qui équivaut au jeu « NextWindow » d'unrar pour toute fenêtre au moins aussi grande que le dictionnaire.
*/
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

static void meurt(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    fprintf(stderr, "RAR3 ERREUR ");
    vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    va_end(a);
    fflush(stderr);
    exit(2);
}

static inline u32 lit32le(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static inline void ecr32le(u8 *p, u32 v) { memcpy(p, &v, 4); }
static inline u16 lit16le(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static inline void ecr16le(u8 *p, u16 v) { memcpy(p, &v, 2); }
static inline u32 lit32be(const u8 *p)
{
#if defined(_MSC_VER)
    return _byteswap_ulong(lit32le(p));
#else
    return __builtin_bswap32(lit32le(p));
#endif
}

/* ================================================================== CRC32 (polynôme 0xEDB88320, tranches de 8) */
static u32 TCRC[8][256];
static void crc_init(void)
{
    for (u32 i = 0; i < 256; i++) {
        u32 c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        TCRC[0][i] = c;
    }
    for (u32 i = 0; i < 256; i++)
        for (int t = 1; t < 8; t++) TCRC[t][i] = (TCRC[t - 1][i] >> 8) ^ TCRC[0][TCRC[t - 1][i] & 0xFF];
}
static u32 crc_maj(u32 crc, const u8 *p, size_t n)
{
    crc = ~crc;
    while (n >= 8) {
        u32 a = lit32le(p) ^ crc, b = lit32le(p + 4);
        crc = TCRC[7][a & 0xFF] ^ TCRC[6][(a >> 8) & 0xFF] ^ TCRC[5][(a >> 16) & 0xFF] ^ TCRC[4][a >> 24] ^
              TCRC[3][b & 0xFF] ^ TCRC[2][(b >> 8) & 0xFF] ^ TCRC[1][(b >> 16) & 0xFF] ^ TCRC[0][b >> 24];
        p += 8; n -= 8;
    }
    while (n--) crc = TCRC[0][(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

/* ================================================================== entrée (flux compressé, lecture par octets/bits) */
#define ENT_TAILLE (4u << 20)
#define ENT_MARGE 8192
static u8 *ent;               /* tampon d'entrée (+ marge de zéros) */
static size_t ent_pos;        /* InAddr */
static u32 ent_bit;           /* InBit */
static size_t ent_haut;       /* fin des octets valides */
static size_t ent_bord;       /* au-delà : recharger (ou flux épuisé) */
static int ent_fin;           /* stdin à la fin */
static u64 ent_base;          /* octets déjà jetés devant le tampon */
static int ent_epuise;        /* lecture au-delà de la fin réelle */
#ifdef _WIN32
static HANDLE h_in, h_out;
#endif

static size_t lire_brut(u8 *dst, size_t n)
{
#ifdef _WIN32
    DWORD lu = 0;
    if (!ReadFile(h_in, dst, (DWORD)n, &lu, NULL)) return 0;
    return lu;
#else
    ssize_t r = read(0, dst, n);
    return r > 0 ? (size_t)r : 0;
#endif
}

static void ent_remplir(void)
{
    if (!ent_fin) {
        size_t reste = ent_haut - ent_pos;
        memmove(ent, ent + ent_pos, reste);
        ent_base += ent_pos;
        ent_haut = reste;
        ent_pos = 0;
        while (ent_haut < ENT_TAILLE) {
            size_t n = lire_brut(ent + ent_haut, ENT_TAILLE - ent_haut);
            if (!n) { ent_fin = 1; break; }
            ent_haut += n;
        }
        memset(ent + ent_haut, 0, ENT_MARGE);
    }
    ent_bord = ent_fin ? ent_haut + 64 : ent_haut - 256;
    if (ent_fin && ent_pos > ent_bord) ent_epuise = 1;
}
static inline void ent_assure(void) { if (ent_pos > ent_bord) ent_remplir(); }

static inline u32 getbits(void) { return (lit32be(ent + ent_pos) << ent_bit) >> 16; }
static inline void addbits(u32 n) { n += ent_bit; ent_pos += n >> 3; ent_bit = n & 7; }

/* octet pour le codeur d'intervalle (InBit vaut 0 dans les blocs PPM) */
static inline u32 ent_octet(void)
{
    if (ent_pos > ent_bord) {
        ent_remplir();
        if (ent_pos >= ent_haut + ENT_MARGE - 16) { ent_epuise = 1; return 0; }
    }
    return ent[ent_pos++];
}

/* ================================================================== fenêtre et sortie */
static u8 *fen;
static u32 fen_taille, fen_masque;
static u64 unp;        /* position absolue de décodage (UnpPtr) */
static u64 wr;         /* position absolue jusqu'où la fenêtre est écrite (WrPtr) */
static u64 ecrit;      /* octets sortis, sans plafond (WrittenFileSize) */
static u64 taille_dest;
static u64 seuil;      /* prochain vidage quand unp atteint ce point */
static u32 crc_sortie;
static int mode_sortie; /* 0 rien, 1 stdout / fichier */
static FILE *f_sortie;

static void sortie(const u8 *p, size_t n)
{
    if (ecrit < taille_dest) {
        u64 m = taille_dest - ecrit;
        size_t k = n < m ? n : (size_t)m;
        crc_sortie = crc_maj(crc_sortie, p, k);
        if (mode_sortie) {
#ifdef _WIN32
            if (f_sortie == NULL) {
                size_t fait = 0;
                while (fait < k) {
                    DWORD e = 0, morceau = (DWORD)((k - fait) > (1u << 24) ? (1u << 24) : (k - fait));
                    if (!WriteFile(h_out, p + fait, morceau, &e, NULL) || e == 0) meurt("écriture de la sortie impossible");
                    fait += e;
                }
            } else
#endif
            if (fwrite(p, 1, k, f_sortie) != k) meurt("écriture de la sortie impossible");
        }
    }
    ecrit += n;
}

static void ecrire_fen(u64 a, u64 b)
{
    while (a < b) {
        u32 i = (u32)a & fen_masque;
        u64 n = b - a;
        if (n > fen_taille - i) n = fen_taille - i;
        sortie(fen + i, (size_t)n);
        a += n;
    }
}

static inline void copier(u32 len, u32 dist)
{
    u32 d = (u32)unp & fen_masque, s = (d - dist) & fen_masque;
    unp += len;
    if (d + len + 8 <= fen_taille && s + len + 8 <= fen_taille) {
        u8 *o = fen + d;
        const u8 *i = fen + s;
        if (dist >= 8) {
            u32 k = 0;
            do { memcpy(o + k, i + k, 8); k += 8; } while (k < len);
        } else if (dist == 1) {
            memset(o, i[0], len);
        } else {
            for (u32 k = 0; k < len; k++) o[k] = i[k];
        }
    } else {
        while (len--) { fen[d] = fen[s]; d = (d + 1) & fen_masque; s = (s + 1) & fen_masque; }
    }
}

/* ================================================================== tables de Huffman (sémantique MakeDecodeTables) */
#define NC 299
#define DC 60
#define LDC 17
#define RC 28
#define BC 20
#define HUFF_TABLE_SIZE (NC + DC + LDC + RC)

typedef struct {
    u32 maxnum;
    u32 declen[16];
    u32 decpos[16];
    u32 quickbits;
    u8 quicklen[1 << 10];
    u16 quicknum[1 << 10];
    u16 decnum[NC];
} Huff;

static void faire_tables(const u8 *lng, Huff *d, u32 taille)
{
    u32 compte[16];
    memset(compte, 0, sizeof compte);
    d->maxnum = taille;
    for (u32 i = 0; i < taille; i++) compte[lng[i] & 15]++;
    compte[0] = 0;
    memset(d->decnum, 0, taille * sizeof(u16));
    d->decpos[0] = 0;
    d->declen[0] = 0;
    u32 limite = 0;
    for (u32 i = 1; i < 16; i++) {
        limite += compte[i];
        d->declen[i] = limite << (16 - i);
        limite *= 2;
        d->decpos[i] = d->decpos[i - 1] + compte[i - 1];
    }
    u32 copie[16];
    memcpy(copie, d->decpos, sizeof copie);
    for (u32 i = 0; i < taille; i++) {
        u32 l = lng[i] & 15;
        if (l) d->decnum[copie[l]++] = (u16)i;
    }
    d->quickbits = (taille == NC) ? 10 : 7;
    u32 nq = 1u << d->quickbits, l = 1;
    for (u32 c = 0; c < nq; c++) {
        u32 bf = c << (16 - d->quickbits);
        while (l < 16 && bf >= d->declen[l]) l++;
        d->quicklen[c] = (u8)l;
        u32 dist = (bf - d->declen[l - 1]) >> (16 - l);
        u32 pos;
        if (l < 16 && (pos = d->decpos[l] + dist) < taille) d->quicknum[c] = d->decnum[pos];
        else d->quicknum[c] = 0;
    }
}

static inline u32 decoder_num(const Huff *d)
{
    u32 bf = getbits() & 0xFFFE;
    if (bf < d->declen[d->quickbits]) {
        u32 c = bf >> (16 - d->quickbits);
        addbits(d->quicklen[c]);
        return d->quicknum[c];
    }
    u32 bits = 15;
    for (u32 i = d->quickbits + 1; i < 15; i++)
        if (bf < d->declen[i]) { bits = i; break; }
    addbits(bits);
    u32 dist = (bf - d->declen[bits - 1]) >> (16 - bits);
    u32 pos = d->decpos[bits] + dist;
    if (pos >= d->maxnum) pos = 0;
    return d->decnum[pos];
}

/* ================================================================== PPMd variante H (modèle + allocateur d'unités de 12 octets) */
#define MAX_O 64
#define INT_BITS 7
#define PERIOD_BITS 7
#define TOT_BITS (INT_BITS + PERIOD_BITS)
#define INTERVAL (1 << INT_BITS)
#define BIN_SCALE (1 << TOT_BITS)
#define MAX_FREQ 124
#define UNIT 12
#define N1 4
#define N2 4
#define N3 4
#define N4 ((128 + 3 - 1 * N1 - 2 * N2 - 3 * N3) / 4)
#define N_INDEXES (N1 + N2 + N3 + N4)
#define TOP (1u << 24)
#define BOT (1u << 15)

/* Disposition mémoire = celle d'origine 32 bits (décalages de 32 bits dans le tas H) :
   contexte (12 o) : NumStats u16 @0 | SummFreq u16 @2 | Stats u32 @4 | Suffix u32 @8 ; OneState = 6 o @2
   état (6 o)      : Symbol u8 @0 | Freq u8 @1 | Successor u32 @2
   bloc libre      : Stamp u16 @0 | NU u16 @2 | next u32 @4 | prev u32 @8 ; maillon de liste libre : next u32 @0
   Le décalage 0 = NULL ; il sert aussi de sentinelle « s0 » de GlueFreeBlocks. */
static u8 *H;
static u32 sa_taille;          /* SubAllocatorSize (0 = rien d'alloué) */
static u32 HeapStart, HeapEnd, pText, UnitsStart, LoUnit, HiUnit;
static u32 FreeList[N_INDEXES];
static u8 Indx2Units[N_INDEXES], Units2Indx[128];
static int GlueCount;

#define CNS(c) lit16le(H + (c))
#define CSF(c) lit16le(H + (c) + 2)
#define CST(c) lit32le(H + (c) + 4)
#define CSUF(c) lit32le(H + (c) + 8)
#define SET_NS(c, v) ecr16le(H + (c), (u16)(v))
#define SET_SF(c, v) ecr16le(H + (c) + 2, (u16)(v))
#define SET_ST(c, v) ecr32le(H + (c) + 4, (v))
#define SET_SUF(c, v) ecr32le(H + (c) + 8, (v))
#define SSYM(s) H[(s)]
#define SFRQ(s) H[(s) + 1]
#define SSUC(s) lit32le(H + (s) + 2)
#define SET_SUC(s, v) ecr32le(H + (s) + 2, (v))
#define U2B(n) ((u32)(n) * UNIT)

static inline void echanger6(u32 a, u32 b) { u8 t[6]; memcpy(t, H + a, 6); memcpy(H + a, H + b, 6); memcpy(H + b, t, 6); }

static inline void inserer_noeud(u32 p, int indx) { ecr32le(H + p, FreeList[indx]); FreeList[indx] = p; }
static inline u32 retirer_noeud(int indx) { u32 r = FreeList[indx]; FreeList[indx] = lit32le(H + r); return r; }

/* listes doublement chaînées de GlueFreeBlocks */
#define BSTAMP(p) lit16le(H + (p))
#define BNU(p) lit16le(H + (p) + 2)
#define BNEXT(p) lit32le(H + (p) + 4)
#define BPREV(p) lit32le(H + (p) + 8)
static inline void blk_inserer_apres(u32 b, u32 p)
{   /* insertAt(p) : prev=p ; next=p->next ; p->next = next->prev = b */
    u32 n = BNEXT(p);
    ecr32le(H + b + 8, p);
    ecr32le(H + b + 4, n);
    ecr32le(H + p + 4, b);
    ecr32le(H + n + 8, b);
}
static inline void blk_retirer(u32 b)
{
    u32 n = BNEXT(b), p = BPREV(b);
    ecr32le(H + p + 4, n);
    ecr32le(H + n + 8, p);
}

static void sa_init(void)
{
    memset(FreeList, 0, sizeof FreeList);
    pText = HeapStart;
    u32 Size2 = UNIT * (sa_taille / 8 / UNIT * 7);
    u32 Size1 = sa_taille - Size2;
    LoUnit = UnitsStart = HeapStart + Size1;
    HiUnit = LoUnit + Size2;
    int i, k;
    for (i = 0, k = 1; i < N1; i++, k += 1) Indx2Units[i] = (u8)k;
    for (k++; i < N1 + N2; i++, k += 2) Indx2Units[i] = (u8)k;
    for (k++; i < N1 + N2 + N3; i++, k += 3) Indx2Units[i] = (u8)k;
    for (k++; i < N1 + N2 + N3 + N4; i++, k += 4) Indx2Units[i] = (u8)k;
    for (GlueCount = k = i = 0; k < 128; k++) {
        i += (Indx2Units[i] < k + 1);
        Units2Indx[k] = (u8)i;
    }
}

static void sa_demarrer(u32 mo)
{
    u32 t = mo << 20;
    if (sa_taille == t) return;
    free(H);
    u32 alloc = t / UNIT * UNIT + UNIT;
    H = (u8 *)calloc((size_t)alloc + 2 * UNIT + 64, 1);
    if (!H) meurt("mémoire insuffisante pour le modèle PPM (%u Mo)", mo);
    HeapStart = UNIT;                   /* [0,12) = sentinelle */
    HeapEnd = HeapStart + alloc - UNIT;
    sa_taille = t;
}

static void coller_blocs_libres(void)
{
    const u32 s0 = 0;
    int i, k, sz;
    u32 p, p1;
    if (LoUnit != HiUnit) H[LoUnit] = 0;
    ecr32le(H + s0 + 4, s0);
    ecr32le(H + s0 + 8, s0);
    for (i = 0; i < N_INDEXES; i++)
        while (FreeList[i]) {
            p = retirer_noeud(i);
            blk_inserer_apres(p, s0);
            ecr16le(H + p, 0xFFFF);
            ecr16le(H + p + 2, Indx2Units[i]);
        }
    for (p = BNEXT(s0); p != s0; p = BNEXT(p))
        while (BSTAMP(p1 = p + U2B(BNU(p))) == 0xFFFF && (int)BNU(p) + BNU(p1) < 0x10000) {
            blk_retirer(p1);
            ecr16le(H + p + 2, (u16)(BNU(p) + BNU(p1)));
        }
    while ((p = BNEXT(s0)) != s0) {
        blk_retirer(p);
        for (sz = BNU(p); sz > 128; sz -= 128, p += U2B(128)) inserer_noeud(p, N_INDEXES - 1);
        if (Indx2Units[i = Units2Indx[sz - 1]] != sz) {
            k = sz - Indx2Units[--i];
            inserer_noeud(p + U2B(sz - k), k - 1);
        }
        inserer_noeud(p, i);
    }
}

static void decouper_bloc(u32 p, int ancien, int nouveau)
{
    int i, ud = Indx2Units[ancien] - Indx2Units[nouveau];
    p += U2B(Indx2Units[nouveau]);
    if (Indx2Units[i = Units2Indx[ud - 1]] != ud) {
        inserer_noeud(p, --i);
        p += U2B(i = Indx2Units[i]);
        ud -= i;
    }
    inserer_noeud(p, Units2Indx[ud - 1]);
}

static u32 alloc_unites_rare(int indx)
{
    if (!GlueCount) {
        GlueCount = 255;
        coller_blocs_libres();
        if (FreeList[indx]) return retirer_noeud(indx);
    }
    int i = indx;
    do {
        if (++i == N_INDEXES) {
            GlueCount--;
            u32 n = U2B(Indx2Units[indx]);
            if (UnitsStart - pText > n) {
                UnitsStart -= n;
                return UnitsStart;
            }
            return 0;
        }
    } while (!FreeList[i]);
    u32 r = retirer_noeud(i);
    decouper_bloc(r, i, indx);
    return r;
}

static u32 alloc_unites(int nu)
{
    int indx = Units2Indx[nu - 1];
    if (FreeList[indx]) return retirer_noeud(indx);
    u32 r = LoUnit;
    LoUnit += U2B(Indx2Units[indx]);
    if (LoUnit <= HiUnit) return r;
    LoUnit -= U2B(Indx2Units[indx]);
    return alloc_unites_rare(indx);
}

static u32 alloc_contexte(void)
{
    if (HiUnit != LoUnit) return (HiUnit -= UNIT);
    if (FreeList[0]) return retirer_noeud(0);
    return alloc_unites_rare(0);
}

static u32 agrandir_unites(u32 ancien, int anu)
{
    int i0 = Units2Indx[anu - 1], i1 = Units2Indx[anu - 1 + 1];
    if (i0 == i1) return ancien;
    u32 p = alloc_unites(anu + 1);
    if (p) {
        memcpy(H + p, H + ancien, U2B(anu));
        inserer_noeud(ancien, i0);
    }
    return p;
}

static u32 reduire_unites(u32 ancien, int anu, int nnu)
{
    int i0 = Units2Indx[anu - 1], i1 = Units2Indx[nnu - 1];
    if (i0 == i1) return ancien;
    if (FreeList[i1]) {
        u32 p = retirer_noeud(i1);
        memcpy(H + p, H + ancien, U2B(nnu));
        inserer_noeud(ancien, i0);
        return p;
    }
    decouper_bloc(ancien, i0, i1);
    return ancien;
}

static inline void liberer_unites(u32 p, int anu) { inserer_noeud(p, Units2Indx[anu - 1]); }

/* ---------------------------------------------------------------- modèle */
typedef struct { u16 summ; u8 shift, count; } See2;
static See2 SEE2Cont[25][16], DummySEE2Cont;
static u32 MinContext, MaxContext, FoundState;
static int NumMasked, InitEsc, OrderFall, MaxOrder, RunLength, InitRL;
static u8 CharMask[256], NS2Indx[256], NS2BSIndx[256], HB2Flag[256];
static u8 EscCount, PrevSuccess, HiBitsFlag;
static u16 BinSumm[128][64];
static u32 rc_low, rc_code, rc_range, rc_lowcount, rc_highcount, rc_scale;

static const u8 ExpEscape[16] = {25, 14, 9, 7, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 2};

static inline void see2_init(See2 *s, int v) { s->shift = PERIOD_BITS - 4; s->summ = (u16)(v << s->shift); s->count = 4; }
static inline u32 see2_moyenne(See2 *s)
{
    u32 r = (u32)s->summ >> s->shift;
    s->summ = (u16)(s->summ - r);
    return r + (r == 0);
}
static inline void see2_maj(See2 *s)
{
    if (s->shift < PERIOD_BITS && --s->count == 0) {
        s->summ = (u16)(s->summ + s->summ);
        s->count = (u8)(3 << s->shift++);
    }
}

static void redemarrer_modele(void)
{
    static const u16 InitBinEsc[8] = {0x3CDD, 0x1F3F, 0x59BF, 0x48F3, 0x64A1, 0x5ABC, 0x6632, 0x6051};
    int i, k, m;
    memset(CharMask, 0, sizeof CharMask);
    sa_init();
    InitRL = -(MaxOrder < 12 ? MaxOrder : 12) - 1;
    MinContext = MaxContext = alloc_contexte();
    if (!MinContext) meurt("PPM : allocation du contexte racine impossible");
    SET_SUF(MinContext, 0);
    OrderFall = MaxOrder;
    SET_NS(MinContext, 256);
    SET_SF(MinContext, 257);
    FoundState = alloc_unites(256 / 2);
    if (!FoundState) meurt("PPM : allocation des états racine impossible");
    SET_ST(MinContext, FoundState);
    for (RunLength = InitRL, PrevSuccess = 0, i = 0; i < 256; i++) {
        u32 s = FoundState + 6 * i;
        H[s] = (u8)i;
        H[s + 1] = 1;
        SET_SUC(s, 0);
    }
    for (i = 0; i < 128; i++)
        for (k = 0; k < 8; k++)
            for (m = 0; m < 64; m += 8) BinSumm[i][k + m] = (u16)(BIN_SCALE - InitBinEsc[k] / (i + 2));
    for (i = 0; i < 25; i++)
        for (k = 0; k < 16; k++) see2_init(&SEE2Cont[i][k], 5 * i + 10);
}

static void demarrer_modele(int ordre)
{
    int i, k, m, pas;
    EscCount = 1;
    MaxOrder = ordre;
    redemarrer_modele();
    NS2BSIndx[0] = 2 * 0;
    NS2BSIndx[1] = 2 * 1;
    memset(NS2BSIndx + 2, 2 * 2, 9);
    memset(NS2BSIndx + 11, 2 * 3, 256 - 11);
    for (i = 0; i < 3; i++) NS2Indx[i] = (u8)i;
    for (m = i, k = pas = 1; i < 256; i++) {
        NS2Indx[i] = (u8)m;
        if (!--k) { k = ++pas; m++; }
    }
    memset(HB2Flag, 0, 0x40);
    memset(HB2Flag + 0x40, 0x08, 0x100 - 0x40);
    DummySEE2Cont.shift = PERIOD_BITS;
    DummySEE2Cont.summ = 0;
    DummySEE2Cont.count = 0;
}

static void retailler(u32 ctx)  /* rescale */
{
    int OldNS = CNS(ctx), i = OldNS - 1, Adder, EscFreq, NS;
    u32 st = CST(ctx), p, p1;
    u32 sf;
    for (p = FoundState; p != st; p -= 6) echanger6(p, p - 6);
    H[st + 1] = (u8)(H[st + 1] + 4);
    sf = (u16)(CSF(ctx) + 4);
    EscFreq = (int)sf - H[p + 1];
    Adder = (OrderFall != 0);
    H[p + 1] = (u8)((H[p + 1] + Adder) >> 1);
    sf = H[p + 1];
    do {
        p += 6;
        EscFreq -= H[p + 1];
        H[p + 1] = (u8)((H[p + 1] + Adder) >> 1);
        sf += H[p + 1];
        if (H[p + 1] > H[p - 6 + 1]) {
            u8 t[6];
            memcpy(t, H + p, 6);
            p1 = p;
            do { memcpy(H + p1, H + p1 - 6, 6); p1 -= 6; } while (p1 != st && t[1] > H[p1 - 6 + 1]);
            memcpy(H + p1, t, 6);
        }
    } while (--i);
    NS = OldNS;
    if (H[p + 1] == 0) {
        do { i++; p -= 6; } while (H[p + 1] == 0);
        EscFreq += i;
        NS = OldNS - i;
        SET_NS(ctx, NS);
        if (NS == 1) {
            u8 t[6];
            memcpy(t, H + st, 6);
            do { t[1] = (u8)(t[1] - (t[1] >> 1)); EscFreq >>= 1; } while (EscFreq > 1);
            liberer_unites(st, (OldNS + 1) >> 1);
            FoundState = ctx + 2;
            memcpy(H + FoundState, t, 6);
            return;
        }
    }
    EscFreq -= (EscFreq >> 1);
    sf += EscFreq;
    SET_SF(ctx, sf);
    int n0 = (OldNS + 1) >> 1, n1 = (NS + 1) >> 1;
    if (n0 != n1) SET_ST(ctx, reduire_unites(st, n0, n1));
    FoundState = CST(ctx);
}

static u32 creer_successeurs(int Skip, u32 p1)
{
    u8 up[6];
    u32 pc = MinContext, UpBranch = SSUC(FoundState);
    u32 p, ps[MAX_O];
    int n = 0;
    u8 fsym = H[FoundState];
    if (!Skip) {
        ps[n++] = FoundState;
        if (!CSUF(pc)) goto PAS_DE_BOUCLE;
    }
    if (p1) {
        p = p1;
        pc = CSUF(pc);
        goto ENTREE;
    }
    do {
        pc = CSUF(pc);
        if (CNS(pc) != 1) {
            p = CST(pc);
            if (H[p] != fsym) do { p += 6; } while (H[p] != fsym);
        } else
            p = pc + 2;
    ENTREE:
        if (SSUC(p) != UpBranch) {
            pc = SSUC(p);
            break;
        }
        if (n >= MAX_O) return 0;   /* comme unrar : redémarrage plutôt que débordement */
        ps[n++] = p;
    } while (CSUF(pc));
PAS_DE_BOUCLE:
    if (n == 0) return pc;
    up[0] = H[UpBranch];
    ecr32le(up + 2, UpBranch + 1);
    if (CNS(pc) != 1) {
        if (pc <= pText) return 0;
        p = CST(pc);
        if (H[p] != up[0]) do { p += 6; } while (H[p] != up[0]);
        u32 cf = (u32)H[p + 1] - 1;
        u32 s0 = (u32)CSF(pc) - CNS(pc) - cf;
        if (2 * cf <= s0) up[1] = (u8)(1 + (5 * cf > s0));
        else if (s0 == 0) return 0;   /* division par zéro : modèle incohérent (données corrompues) */
        else up[1] = (u8)(1 + (2 * cf + 3 * s0 - 1) / (2 * s0));
    } else
        up[1] = H[pc + 3];
    do {
        u32 c = alloc_contexte();
        if (!c) return 0;
        SET_NS(c, 1);
        memcpy(H + c + 2, up, 6);
        SET_SUF(c, pc);
        SET_SUC(ps[--n], c);
        pc = c;
    } while (n);
    return pc;
}

static void maj_modele(void)
{
    u8 fs[6];
    memcpy(fs, H + FoundState, 6);
    u32 fsym = fs[0], ffreq = fs[1], fsucc = lit32le(fs + 2);
    u32 p = 0, pc, Successor;
    u32 ns1, ns, cf, sf, s0;
    if (ffreq < MAX_FREQ / 4 && (pc = CSUF(MinContext)) != 0) {
        if (CNS(pc) != 1) {
            if (H[p = CST(pc)] != fsym) {
                do { p += 6; } while (H[p] != fsym);
                if (H[p + 1] >= H[p - 6 + 1]) { echanger6(p, p - 6); p -= 6; }
            }
            if (H[p + 1] < MAX_FREQ - 9) {
                H[p + 1] = (u8)(H[p + 1] + 2);
                SET_SF(pc, CSF(pc) + 2);
            }
        } else {
            p = pc + 2;
            H[p + 1] = (u8)(H[p + 1] + (H[p + 1] < 32));
        }
    }
    if (!OrderFall) {
        u32 r = creer_successeurs(1, p);
        SET_SUC(FoundState, r);
        MinContext = MaxContext = r;
        if (!r) goto REDEMARRER;
        return;
    }
    H[pText++] = (u8)fsym;
    Successor = pText;
    if (pText >= UnitsStart) goto REDEMARRER;
    if (fsucc) {
        if (fsucc <= pText && (fsucc = creer_successeurs(0, p)) == 0) goto REDEMARRER;
        if (!--OrderFall) {
            Successor = fsucc;
            pText -= (MaxContext != MinContext);
        }
    } else {
        SET_SUC(FoundState, Successor);
        fsucc = MinContext;
    }
    s0 = (u32)CSF(MinContext) - (ns = CNS(MinContext)) - (ffreq - 1);
    for (pc = MaxContext; pc != MinContext; pc = CSUF(pc)) {
        if ((ns1 = CNS(pc)) != 1) {
            if ((ns1 & 1) == 0) {
                u32 st = agrandir_unites(CST(pc), ns1 >> 1);
                SET_ST(pc, st);
                if (!st) goto REDEMARRER;
            }
            SET_SF(pc, CSF(pc) + (2 * ns1 < ns) + 2 * ((4 * ns1 <= ns) & (CSF(pc) <= 8 * ns1)));
        } else {
            p = alloc_unites(1);
            if (!p) goto REDEMARRER;
            memcpy(H + p, H + pc + 2, 6);
            SET_ST(pc, p);
            if (H[p + 1] < MAX_FREQ / 4 - 1) H[p + 1] = (u8)(H[p + 1] + H[p + 1]);
            else H[p + 1] = MAX_FREQ - 4;
            SET_SF(pc, H[p + 1] + InitEsc + (ns > 3));
        }
        cf = 2 * ffreq * (CSF(pc) + 6);
        sf = s0 + CSF(pc);
        if (cf < 6 * sf) {
            cf = 1 + (cf > sf) + (cf >= 4 * sf);
            SET_SF(pc, CSF(pc) + 3);
        } else {
            cf = 4 + (cf >= 9 * sf) + (cf >= 12 * sf) + (cf >= 15 * sf);
            SET_SF(pc, CSF(pc) + cf);
        }
        p = CST(pc) + ns1 * 6;
        SET_SUC(p, Successor);
        H[p] = (u8)fsym;
        H[p + 1] = (u8)cf;
        SET_NS(pc, ++ns1);
    }
    MaxContext = MinContext = fsucc;
    return;
REDEMARRER:
    redemarrer_modele();
    EscCount = 0;
}

/* ---------------------------------------------------------------- codeur d'intervalle (Subbotin, variante RAR) */
static inline void rc_normaliser(void)
{
    while ((rc_low ^ (rc_low + rc_range)) < TOP || (rc_range < BOT && ((rc_range = (0u - rc_low) & (BOT - 1)), 1))) {
        rc_code = (rc_code << 8) | ent_octet();
        rc_range <<= 8;
        rc_low <<= 8;
    }
}
static inline void rc_decoder(void)
{
    rc_low += rc_range * rc_lowcount;
    rc_range *= rc_highcount - rc_lowcount;
}
static inline u32 rc_compte(void) { return (rc_code - rc_low) / (rc_range /= rc_scale); }
static inline u32 rc_compte_dec(u32 s) { return (rc_code - rc_low) / (rc_range >>= s); }

static void symbole_binaire(u32 ctx)
{
    u32 rs = ctx + 2;
    HiBitsFlag = HB2Flag[H[FoundState]];
    u16 *bs = &BinSumm[H[rs + 1] - 1][PrevSuccess + NS2BSIndx[CNS(CSUF(ctx)) - 1] + HiBitsFlag + 2 * HB2Flag[H[rs]] +
                                       ((RunLength >> 26) & 0x20)];
    if (rc_compte_dec(TOT_BITS) < *bs) {
        FoundState = rs;
        H[rs + 1] = (u8)(H[rs + 1] + (H[rs + 1] < 128));
        rc_lowcount = 0;
        rc_highcount = *bs;
        *bs = (u16)(*bs + INTERVAL - ((*bs + (1 << (PERIOD_BITS - 2))) >> PERIOD_BITS));
        PrevSuccess = 1;
        RunLength++;
    } else {
        rc_lowcount = *bs;
        *bs = (u16)(*bs - ((*bs + (1 << (PERIOD_BITS - 2))) >> PERIOD_BITS));
        rc_highcount = BIN_SCALE;
        InitEsc = ExpEscape[*bs >> 10];
        NumMasked = 1;
        CharMask[H[rs]] = EscCount;
        PrevSuccess = 0;
        FoundState = 0;
    }
}

static int symbole1(u32 ctx)
{
    rc_scale = CSF(ctx);
    u32 p = CST(ctx);
    int i, HiCnt;
    int count = (int)rc_compte();
    if (count >= (int)rc_scale) return 0;
    if (count < (HiCnt = H[p + 1])) {
        PrevSuccess = (u8)(2 * (u32)(rc_highcount = HiCnt) > rc_scale);
        RunLength += PrevSuccess;
        FoundState = p;
        HiCnt += 4;
        H[p + 1] = (u8)HiCnt;
        SET_SF(ctx, CSF(ctx) + 4);
        if (HiCnt > MAX_FREQ) retailler(ctx);
        rc_lowcount = 0;
        return 1;
    } else if (FoundState == 0)
        return 0;
    PrevSuccess = 0;
    i = CNS(ctx) - 1;
    while ((HiCnt += H[(p += 6) + 1]) <= count)
        if (--i == 0) {
            HiBitsFlag = HB2Flag[H[FoundState]];
            rc_lowcount = HiCnt;
            CharMask[H[p]] = EscCount;
            i = (NumMasked = CNS(ctx)) - 1;
            FoundState = 0;
            do { p -= 6; CharMask[H[p]] = EscCount; } while (--i);
            rc_highcount = rc_scale;
            return 1;
        }
    rc_lowcount = (rc_highcount = HiCnt) - H[p + 1];
    /* update1 */
    FoundState = p;
    H[p + 1] = (u8)(H[p + 1] + 4);
    SET_SF(ctx, CSF(ctx) + 4);
    if (H[p + 1] > H[p - 6 + 1]) {
        echanger6(p, p - 6);
        FoundState = p -= 6;
        if (H[p + 1] > MAX_FREQ) retailler(ctx);
    }
    return 1;
}

static int symbole2(u32 ctx)
{
    if (NumMasked > (int)CNS(ctx)) return 0;
    int count, HiCnt, i = CNS(ctx) - NumMasked;
    See2 *psee;
    int ns = CNS(ctx);
    if (ns != 256) {
        psee = &SEE2Cont[NS2Indx[i - 1]][0] + (i < (int)CNS(CSUF(ctx)) - ns) + 2 * (CSF(ctx) < 11 * ns) +
               4 * (NumMasked > i) + HiBitsFlag;
        rc_scale = see2_moyenne(psee);
    } else {
        psee = &DummySEE2Cont;
        rc_scale = 1;
    }
    u32 ps[256], p = CST(ctx) - 6, fin = CST(ctx) + 6 * (u32)ns;
    int n = 0;
    HiCnt = 0;
    do {
        do { p += 6; if (p >= fin) return 0; } while (CharMask[H[p]] == EscCount);
        HiCnt += H[p + 1];
        if (n >= 256) return 0;
        ps[n++] = p;
    } while (--i);
    rc_scale += HiCnt;
    count = (int)rc_compte();
    if (count >= (int)rc_scale) return 0;
    int k = 0;
    p = ps[0];
    if (count < HiCnt) {
        HiCnt = 0;
        while ((HiCnt += H[p + 1]) <= count) {
            if (++k >= n) return 0;
            p = ps[k];
        }
        rc_lowcount = (rc_highcount = HiCnt) - H[p + 1];
        see2_maj(psee);
        /* update2 */
        FoundState = p;
        H[p + 1] = (u8)(H[p + 1] + 4);
        SET_SF(ctx, CSF(ctx) + 4);
        if (H[p + 1] > MAX_FREQ) retailler(ctx);
        EscCount++;
        RunLength = InitRL;
    } else {
        rc_lowcount = HiCnt;
        rc_highcount = rc_scale;
        i = CNS(ctx) - NumMasked;
        k = -1;
        do { k++; CharMask[H[ps[k]]] = EscCount; } while (--i);
        psee->summ = (u16)(psee->summ + rc_scale);
        NumMasked = CNS(ctx);
    }
    return 1;
}

static int ppm_car(void)
{
    if (MinContext <= pText || MinContext > HeapEnd) return -1;
    if (CNS(MinContext) != 1) {
        u32 st = CST(MinContext);
        if (st <= pText || st > HeapEnd) return -1;
        if (!symbole1(MinContext)) return -1;
    } else
        symbole_binaire(MinContext);
    rc_decoder();
    while (!FoundState) {
        rc_normaliser();
        do {
            OrderFall++;
            MinContext = CSUF(MinContext);
            if (MinContext <= pText || MinContext > HeapEnd) return -1;
        } while (CNS(MinContext) == NumMasked);
        if (!symbole2(MinContext)) return -1;
        rc_decoder();
    }
    int sym = H[FoundState];
    if (!OrderFall && SSUC(FoundState) > pText)
        MinContext = MaxContext = SSUC(FoundState);
    else {
        maj_modele();
        if (EscCount == 0) {
            EscCount = 1;
            memset(CharMask, 0, sizeof CharMask);
        }
    }
    rc_normaliser();
    if (ent_epuise) return -1;
    return sym;
}

static int ppm_init(int *esc)
{
    int ordre = (int)ent_octet();
    int reset = (ordre & 0x20) != 0;
    int mo = 0;
    if (reset) mo = (int)ent_octet();
    else if (sa_taille == 0) return 0;
    if (ordre & 0x40) *esc = (int)ent_octet();
    rc_low = rc_code = 0;
    rc_range = 0xFFFFFFFFu;
    for (int i = 0; i < 4; i++) rc_code = (rc_code << 8) | ent_octet();
    if (reset) {
        ordre = (ordre & 0x1F) + 1;
        if (ordre > 16) ordre = 16 + (ordre - 16) * 3;
        if (ordre == 1) { free(H); H = NULL; sa_taille = 0; return 0; }
        sa_demarrer((u32)mo + 1);
        demarrer_modele(ordre);
    }
    return MinContext != 0;
}

/* ================================================================== filtres RarVM standard */
#define VM_MEMSIZE 0x40000
#define VM_MEMMASK (VM_MEMSIZE - 1)
#define VM_GLOBALADDR 0x3C000
#define VM_GLOBALSIZE 0x2000
#define VM_FIXEDGLOBALSIZE 0x40
#define MAX_FILTRES 8192
enum { F_AUCUN, F_E8, F_E8E9, F_ITANIUM, F_DELTA, F_RGB, F_AUDIO, F_NB };
static const char *NOM_FILTRE[F_NB] = {"?", "E8", "E8E9", "ITANIUM", "DELTA", "RGB", "AUDIO"};

typedef struct { int type; u32 exec; } FiltreDef;
typedef struct { int actif, type; u64 debut; u32 longueur; u32 R[7]; } FiltreInst;
static FiltreDef *defs;
static u32 nb_defs;
static u32 *anc_long;
static u32 nb_anc;
static FiltreInst *pile;
static u32 nb_pile;
static u32 dernier_filtre;
static u8 *vm;
static u64 stat_filtres[F_NB];
static u64 stat_ppm_blocs, stat_lz_tables;

typedef struct { const u8 *b; u32 pos, bit, taille; } BitsVM;
static inline u32 bv_get(BitsVM *v) { return (lit32be(v->b + v->pos) << v->bit) >> 16; }
static inline void bv_add(BitsVM *v, u32 n) { n += v->bit; v->pos += n >> 3; v->bit = n & 7; }
static u32 lire_donnee(BitsVM *v)  /* RarVM::ReadData */
{
    u32 d = bv_get(v);
    switch (d & 0xC000) {
    case 0:
        bv_add(v, 6);
        return (d >> 10) & 0xF;
    case 0x4000:
        if ((d & 0x3C00) == 0) { d = 0xFFFFFF00u | ((d >> 2) & 0xFF); bv_add(v, 14); }
        else { d = (d >> 6) & 0xFF; bv_add(v, 10); }
        return d;
    case 0x8000:
        bv_add(v, 2);
        d = bv_get(v);
        bv_add(v, 16);
        return d;
    default:
        bv_add(v, 2);
        d = bv_get(v) << 16;
        bv_add(v, 16);
        d |= bv_get(v);
        bv_add(v, 16);
        return d;
    }
}

static void reinit_filtres(int solide)
{
    if (!solide) { nb_anc = 0; dernier_filtre = 0; nb_defs = 0; }
    nb_pile = 0;
}

static int type_standard(const u8 *code, u32 n)
{
    static const struct { u32 lng, crc; int type; } L[] = {
        {53, 0xAD576887u, F_E8},   {57, 0x3CD7E57Eu, F_E8E9}, {120, 0x3769893Fu, F_ITANIUM},
        {29, 0x0E06077Du, F_DELTA}, {149, 0x1C2C5DC8u, F_RGB}, {216, 0xBC85E701u, F_AUDIO}};
    u8 x = 0;
    for (u32 i = 1; i < n; i++) x ^= code[i];
    u32 c = crc_maj(0, code, n);
    if (x == code[0])
        for (unsigned i = 0; i < sizeof L / sizeof L[0]; i++)
            if (L[i].lng == n && L[i].crc == c) return L[i].type;
    meurt("programme RarVM non standard (taille %u, crc %08X, somme %s) : filtre inconnu, non pris en charge", n, c,
          x == code[0] ? "juste" : "fausse");
    return F_AUCUN;
}

static int ajouter_filtre(u32 premier, const u8 *code, u32 lng)
{
    u8 *tamp = (u8 *)calloc(lng + 16, 1);
    if (!tamp) meurt("mémoire");
    memcpy(tamp, code, lng);
    BitsVM v = {tamp, 0, 0, lng};
    u32 pos;
    int ok = 0;
    if (premier & 0x80) {
        pos = lire_donnee(&v);
        if (pos == 0) reinit_filtres(0);
        else pos--;
    } else
        pos = dernier_filtre;
    if (pos > nb_defs || pos > nb_anc) goto fin;
    dernier_filtre = pos;
    int nouveau = (pos == nb_defs);
    FiltreDef *def;
    if (nouveau) {
        if (pos > MAX_FILTRES) goto fin;
        def = &defs[nb_defs++];
        def->type = F_AUCUN;
        def->exec = 0;
        anc_long[nb_anc++] = 0;
    } else {
        def = &defs[pos];
        def->exec++;
    }
    /* compacter la pile (les cases vides vont à la fin), puis prendre la première case vide */
    u32 vides = 0;
    for (u32 i = 0; i < nb_pile; i++) {
        pile[i - vides] = pile[i];
        if (!pile[i].actif) vides++;
        if (vides > 0) pile[i].actif = 0;
    }
    if (vides == 0) {
        if (nb_pile > MAX_FILTRES) goto fin;
        nb_pile++;
        vides = 1;
    }
    FiltreInst *f = &pile[nb_pile - vides];
    memset(f, 0, sizeof *f);
    u32 debut = lire_donnee(&v);
    if (premier & 0x40) debut += 258;
    f->debut = unp + debut;
    if (premier & 0x20) {
        f->longueur = lire_donnee(&v);
        anc_long[pos] = f->longueur;
    } else
        f->longueur = pos < nb_anc ? anc_long[pos] : 0;
    f->R[3] = VM_GLOBALADDR;
    f->R[4] = f->longueur;
    f->R[5] = def->exec;
    if (premier & 0x10) {
        u32 masque = bv_get(&v) >> 9;
        bv_add(&v, 7);
        for (int i = 0; i < 7; i++)
            if (masque & (1u << i)) f->R[i] = lire_donnee(&v);
    }
    if (nouveau) {
        u32 n = lire_donnee(&v);
        if (n >= 0x10000 || n == 0 || v.pos + n > lng) goto fin;
        u8 *prog = (u8 *)malloc(n);
        if (!prog) meurt("mémoire");
        for (u32 i = 0; i < n; i++) { prog[i] = (u8)(bv_get(&v) >> 8); bv_add(&v, 8); }
        def->type = type_standard(prog, n);
        free(prog);
    }
    f->type = def->type;
    if (premier & 8) {
        u32 n = lire_donnee(&v);
        if (n > VM_GLOBALSIZE - VM_FIXEDGLOBALSIZE) goto fin;
        /* données globales passées au programme : inutiles aux filtres standard */
    }
    f->actif = 1;
    ok = 1;
fin:
    free(tamp);
    return ok;
}

static inline u32 itan_get(const u8 *d, u32 pos, u32 n)
{
    u32 a = pos / 8, b = pos & 7;
    u32 v = d[a] | (u32)d[a + 1] << 8 | (u32)d[a + 2] << 16 | (u32)d[a + 3] << 24;
    return (v >> b) & (0xFFFFFFFFu >> (32 - n));
}
static inline void itan_set(u8 *d, u32 v, u32 pos, u32 n)
{
    u32 a = pos / 8, b = pos & 7;
    u32 et = ~((0xFFFFFFFFu >> (32 - n)) << b);
    v <<= b;
    for (int i = 0; i < 4; i++) {
        d[a + i] &= (u8)et;
        d[a + i] |= (u8)v;
        et = (et >> 8) | 0xFF000000u;
        v >>= 8;
    }
}

/* exécute le filtre sur vm[] ; renvoie l'adresse et la taille des données filtrées */
static void executer(const FiltreInst *f, u8 **res, u32 *rn)
{
    u32 R[7];
    memcpy(R, f->R, sizeof R);
    R[6] = (u32)ecrit;
    int ok = 1;
    u8 *Mem = vm;
    stat_filtres[f->type]++;
    switch (f->type) {
    case F_E8:
    case F_E8E9: {
        u32 n = R[4], decal = R[6];
        if (n > VM_MEMSIZE || n < 4) { ok = 0; break; }
        const u32 FS = 0x1000000;
        u8 cmp2 = f->type == F_E8E9 ? 0xE9 : 0xE8;
        u8 *d = Mem;
        for (u32 cur = 0; cur < n - 4;) {
            u8 c = *d++;
            cur++;
            if (c == 0xE8 || c == cmp2) {
                u32 off = cur + decal;
                u32 adr = lit32le(d);
                if (adr & 0x80000000u) {
                    if (((adr + off) & 0x80000000u) == 0) ecr32le(d, adr + FS);
                } else if ((adr - FS) & 0x80000000u)
                    ecr32le(d, adr - off);
                d += 4;
                cur += 4;
            }
        }
        break;
    }
    case F_ITANIUM: {
        u32 n = R[4], decal = R[6];
        if (n > VM_MEMSIZE || n < 21) { ok = 0; break; }
        static const u8 Masques[16] = {4, 4, 6, 6, 0, 0, 7, 7, 4, 4, 0, 0, 4, 4, 0, 0};
        u8 *d = Mem;
        u32 cur = 0;
        decal >>= 4;
        while (cur < n - 21) {
            int b = (d[0] & 0x1F) - 0x10;
            if (b >= 0) {
                u8 m = Masques[b];
                if (m)
                    for (u32 i = 0; i <= 2; i++)
                        if (m & (1u << i)) {
                            u32 sp = i * 41 + 5;
                            if (itan_get(d, sp + 37, 4) == 5) {
                                u32 o = itan_get(d, sp + 13, 20);
                                itan_set(d, (o - decal) & 0xFFFFF, sp + 13, 20);
                            }
                        }
            }
            d += 16;
            cur += 16;
            decal++;
        }
        break;
    }
    case F_DELTA: {
        u32 n = R[4], canaux = R[0], src = 0, bord = n * 2;
        if (n > VM_MEMSIZE / 2 || canaux > 1024 || canaux == 0) { ok = 0; break; }
        for (u32 c = 0; c < canaux; c++) {
            u8 prec = 0;
            for (u32 d = n + c; d < bord; d += canaux) Mem[d] = (prec = (u8)(prec - Mem[src++]));
        }
        break;
    }
    case F_RGB: {
        u32 n = R[4], larg = R[0] - 3, posR = R[1];
        if (n > VM_MEMSIZE / 2 || n < 3 || larg > n || posR > 2) { ok = 0; break; }
        u8 *src = Mem, *dst = Mem + n;
        for (u32 c = 0; c < 3; c++) {
            u32 prec = 0;
            for (u32 i = c; i < n; i += 3) {
                u32 pred;
                if (i >= larg + 3) {
                    u8 *haut = dst + i - larg;
                    u32 h = *haut, hg = *(haut - 3);
                    pred = prec + h - hg;
                    int pa = abs((int)(pred - prec)), pb = abs((int)(pred - h)), pcc = abs((int)(pred - hg));
                    if (pa <= pb && pa <= pcc) pred = prec;
                    else if (pb <= pcc) pred = h;
                    else pred = hg;
                } else
                    pred = prec;
                dst[i] = (u8)(prec = (u8)(pred - *src++));
            }
        }
        for (u32 i = posR, b = n - 2; i < b; i += 3) {
            u8 g = dst[i + 1];
            dst[i] = (u8)(dst[i] + g);
            dst[i + 2] = (u8)(dst[i + 2] + g);
        }
        break;
    }
    case F_AUDIO: {
        u32 n = R[4], canaux = R[0];
        if (n > VM_MEMSIZE / 2 || canaux > 128 || canaux == 0) { ok = 0; break; }
        u8 *src = Mem, *dst = Mem + n;
        for (u32 c = 0; c < canaux; c++) {
            u32 prec = 0, dif[7];
            int precd = 0, D1 = 0, D2 = 0, D3, K1 = 0, K2 = 0, K3 = 0;
            memset(dif, 0, sizeof dif);
            for (u32 i = c, nb = 0; i < n; i += canaux, nb++) {
                D3 = D2;
                D2 = precd - D1;
                D1 = precd;
                u32 pred = 8 * prec + K1 * D1 + K2 * D2 + K3 * D3;
                pred = (pred >> 3) & 0xFF;
                u32 cur = *src++;
                pred -= cur;
                dst[i] = (u8)pred;
                precd = (int)(signed char)(pred - prec);
                prec = pred & 0xFF;   /* PrevByte reçoit un octet (DestData[i]) */
                int D = ((signed char)cur) * 8;
                dif[0] += abs(D);
                dif[1] += abs(D - D1);
                dif[2] += abs(D + D1);
                dif[3] += abs(D - D2);
                dif[4] += abs(D + D2);
                dif[5] += abs(D - D3);
                dif[6] += abs(D + D3);
                if ((nb & 0x1F) == 0) {
                    u32 mind = dif[0], num = 0;
                    dif[0] = 0;
                    for (u32 j = 1; j < 7; j++) {
                        if (dif[j] < mind) { mind = dif[j]; num = j; }
                        dif[j] = 0;
                    }
                    switch (num) {
                    case 1: if (K1 >= -16) K1--; break;
                    case 2: if (K1 < 16) K1++; break;
                    case 3: if (K2 >= -16) K2--; break;
                    case 4: if (K2 < 16) K2++; break;
                    case 5: if (K3 >= -16) K3--; break;
                    case 6: if (K3 < 16) K3++; break;
                    }
                }
            }
        }
        break;
    }
    default:
        meurt("filtre de type inconnu");
    }
    u32 bs = R[4] & VM_MEMMASK;
    *rn = bs;
    if (f->type == F_DELTA || f->type == F_RGB || f->type == F_AUDIO)
        *res = (2 * bs > VM_MEMSIZE || !ok) ? Mem : Mem + bs;
    else
        *res = Mem;
}

static void vm_charger(u32 pos, const u8 *src, u32 n)
{
    if (pos < VM_MEMSIZE && src != vm + pos) {
        u32 k = VM_MEMSIZE - pos;
        if (k > n) k = n;
        memmove(vm + pos, src, k);
    }
}

/* UnpWriteBuf : écrit la fenêtre jusqu'à unp en appliquant les filtres complets ; renvoie la fin du bloc
   de filtre qui bloque (0 si rien ne bloque) */
static u64 vider(void)
{
    u64 bord = wr;
    for (u32 i = 0; i < nb_pile; i++) {
        FiltreInst *f = &pile[i];
        if (!f->actif) continue;
        u64 d = f->debut;
        if (d >= bord && d < unp) {
            if (d > bord) { ecrire_fen(bord, d); bord = d; }
            if (d + f->longueur <= unp) {
                u32 a = (u32)d & fen_masque, l = f->longueur;
                if (a + l <= fen_taille) vm_charger(0, fen + a, l);
                else {
                    u32 l1 = fen_taille - a;
                    vm_charger(0, fen + a, l1);
                    vm_charger(l1, fen, l - l1);
                }
                u8 *res;
                u32 rn;
                executer(f, &res, &rn);
                f->actif = 0;
                while (i + 1 < nb_pile) {
                    FiltreInst *g = &pile[i + 1];
                    if (!g->actif || g->debut != d || g->longueur != rn) break;
                    vm_charger(0, res, rn);
                    executer(g, &res, &rn);
                    i++;
                    g->actif = 0;
                }
                sortie(res, rn);
                bord = d + f->longueur;
            } else {
                wr = bord;
                return d + f->longueur;
            }
        }
    }
    ecrire_fen(bord, unp);
    wr = unp;
    return 0;
}

#define MARGE_FEN 0x1000
static void vidage_planifie(void)
{
    u64 bloc = vider();
    seuil = wr + fen_taille - MARGE_FEN;
    if (bloc) {
        if (bloc > seuil) meurt("bloc de filtre plus grand que la fenêtre (%llu octets en attente)", (unsigned long long)(bloc - wr));
        seuil = bloc;
    }
}

/* ================================================================== LZ version 29 */
static const u8 LDecode[28] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224};
static const u8 LBits[28] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5};
static const u8 SDDecode[8] = {0, 4, 8, 16, 32, 64, 128, 192};
static const u8 SDBits[8] = {2, 2, 3, 4, 5, 6, 6, 6};
static u32 DDecode[DC];
static u8 DBits[DC];

static Huff tLD, tDD, tLDD, tRD, tBD;
static u8 ancienne_table[HUFF_TABLE_SIZE];
static u32 OldDist[4], LastLength, PrevLowDist, LowDistRepCount;
static int bloc_ppm, esc_ppm, tables_lues;

static void init_distances(void)
{
    static const int compte[] = {4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 14, 0, 12};
    u32 dist = 0, slot = 0;
    for (u32 bl = 0; bl < sizeof compte / sizeof compte[0]; bl++)
        for (int i = 0; i < compte[bl]; i++, slot++) {
            DDecode[slot] = dist;
            DBits[slot] = (u8)bl;
            dist += 1u << bl;
        }
}

static int lire_tables(void)
{
    u8 lb[BC], table[HUFF_TABLE_SIZE];
    ent_assure();
    addbits((8 - ent_bit) & 7);
    u32 bf = getbits();
    if (bf & 0x8000) {
        bloc_ppm = 1;
        stat_ppm_blocs++;
        return ppm_init(&esc_ppm);
    }
    bloc_ppm = 0;
    stat_lz_tables++;
    PrevLowDist = 0;
    LowDistRepCount = 0;
    if (!(bf & 0x4000)) memset(ancienne_table, 0, sizeof ancienne_table);
    addbits(2);
    for (u32 i = 0; i < BC; i++) {
        u32 l = getbits() >> 12;
        addbits(4);
        if (l == 15) {
            u32 z = getbits() >> 12;
            addbits(4);
            if (z == 0) lb[i] = 15;
            else {
                z += 2;
                while (z-- > 0 && i < BC) lb[i++] = 0;
                i--;
            }
        } else
            lb[i] = (u8)l;
    }
    faire_tables(lb, &tBD, BC);
    for (u32 i = 0; i < HUFF_TABLE_SIZE;) {
        ent_assure();
        u32 num = decoder_num(&tBD);
        if (num < 16) {
            table[i] = (u8)((num + ancienne_table[i]) & 0xF);
            i++;
        } else if (num < 18) {
            u32 n;
            if (num == 16) { n = (getbits() >> 13) + 3; addbits(3); }
            else { n = (getbits() >> 9) + 11; addbits(7); }
            if (i == 0) return 0;
            while (n-- > 0 && i < HUFF_TABLE_SIZE) { table[i] = table[i - 1]; i++; }
        } else {
            u32 n;
            if (num == 18) { n = (getbits() >> 13) + 3; addbits(3); }
            else { n = (getbits() >> 9) + 11; addbits(7); }
            while (n-- > 0 && i < HUFF_TABLE_SIZE) table[i++] = 0;
        }
    }
    tables_lues = 1;
    if (ent_epuise) return 0;
    faire_tables(&table[0], &tLD, NC);
    faire_tables(&table[NC], &tDD, DC);
    faire_tables(&table[NC + DC], &tLDD, LDC);
    faire_tables(&table[NC + DC + LDC], &tRD, RC);
    memcpy(ancienne_table, table, sizeof ancienne_table);
    return 1;
}

/* fin de bloc : 0 = fin du fichier (ou erreur), 1 = continuer */
static int fin_de_bloc(void)
{
    u32 bf = getbits();
    int nouvelle_table, nouveau_fichier = 0;
    if (bf & 0x8000) { nouvelle_table = 1; addbits(1); }
    else { nouveau_fichier = 1; nouvelle_table = (bf & 0x4000) != 0; addbits(2); }
    tables_lues = !nouvelle_table;
    if (nouveau_fichier) return 0;
    return !nouvelle_table || lire_tables();
}

static int lire_code_vm(void)
{
    u32 premier = getbits() >> 8;
    addbits(8);
    u32 n = (premier & 7) + 1;
    if (n == 7) { n = (getbits() >> 8) + 7; addbits(8); }
    else if (n == 8) { n = getbits(); addbits(16); }
    if (n == 0) return 0;
    u8 *code = (u8 *)malloc(n);
    if (!code) meurt("mémoire");
    for (u32 i = 0; i < n; i++) {
        ent_assure();
        if (ent_epuise) { free(code); return 0; }
        code[i] = (u8)(getbits() >> 8);
        addbits(8);
    }
    int r = ajouter_filtre(premier, code, n);
    free(code);
    return r;
}

static int lire_code_vm_ppm(void)
{
    int premier = ppm_car();
    if (premier == -1) return 0;
    int n = (premier & 7) + 1;
    if (n == 7) {
        int b = ppm_car();
        if (b == -1) return 0;
        n = b + 7;
    } else if (n == 8) {
        int b1 = ppm_car();
        if (b1 == -1) return 0;
        int b2 = ppm_car();
        if (b2 == -1) return 0;
        n = b1 * 256 + b2;
    }
    if (n == 0) return 0;
    u8 *code = (u8 *)malloc((size_t)n);
    if (!code) meurt("mémoire");
    for (int i = 0; i < n; i++) {
        int c = ppm_car();
        if (c == -1) { free(code); return 0; }
        code[i] = (u8)c;
    }
    int r = ajouter_filtre((u32)premier, code, (u32)n);
    free(code);
    return r;
}

static inline void inserer_dist(u32 d)
{
    OldDist[3] = OldDist[2];
    OldDist[2] = OldDist[1];
    OldDist[1] = OldDist[0];
    OldDist[0] = d;
}

/* une étape en bloc PPM (variables globales) : 0 = continuer, 1 = fin propre (échappement 2), 2 = entrée épuisée */
static int etape_ppm(void)
{
    int ch = ppm_car();
    if (ch == -1 && ent_epuise) return 2;   /* entrée finie : la taille et la CRC trancheront */
    if (ch == -1) meurt("bloc PPM corrompu (à l'octet compressé %llu)", (unsigned long long)(ent_base + ent_pos));
    if (ch == esc_ppm) {
        int nx = ppm_car();
        if (nx == 0) {
            if (!lire_tables()) meurt("tables illisibles après un bloc PPM");
            return 0;
        }
        if (nx == -1) {
            if (ent_epuise) return 2;
            meurt("bloc PPM corrompu (échappement)");
        }
        if (nx == 2) return 1;
        if (nx == 3) {
            if (!lire_code_vm_ppm()) meurt("code de filtre illisible (PPM)");
            return 0;
        }
        if (nx == 4) {
            u32 dist = 0, lng = 0;
            for (int i = 0; i < 4; i++) {
                int c = ppm_car();
                if (c == -1) meurt("bloc PPM corrompu (copie)");
                if (i == 3) lng = (u8)c;
                else dist = (dist << 8) + (u8)c;
            }
            copier(lng + 32, dist + 2);
            return 0;
        }
        if (nx == 5) {
            int c = ppm_car();
            if (c == -1) meurt("bloc PPM corrompu (répétition)");
            copier((u32)c + 4, 1);
            return 0;
        }
        /* 1 ou autre : le caractère d'échappement lui-même */
    }
    fen[(u32)unp & fen_masque] = (u8)ch;
    unp++;
    return 0;
}

/* renvoie 1 si le flux s'est terminé proprement (marque de fin ou taille atteinte).
   La boucle LZ travaille sur des copies LOCALES de l'état (tampon de bits 64 bits en registre, position de fenêtre,
   distances) : sans cela chaque écriture d'octet dans la fenêtre forcerait le compilateur à relire les globales.
   RANGER() / CHARGER() synchronisent avant / après tout appel qui utilise l'état global (ent_pos / ent_bit).
   Mesuré (i3-6100U, données incompressibles de LEGO HP) : 76 Mo/s (globales) -> 92 (locales) -> 113 (tampon de bits). */
#if defined(_MSC_VER)
#define FORCE_INLINE __forceinline
#else
#define FORCE_INLINE inline __attribute__((always_inline))
#endif
static inline u64 lit64be(const u8 *p)
{
    u64 v;
    memcpy(&v, p, 8);
#if defined(_MSC_VER)
    return _byteswap_uint64(v);
#else
    return __builtin_bswap64(v);
#endif
}
/* tampon de bits : les nb bits de poids fort de bb sont les prochains bits du flux ; les bits en dessous sont
   soit justes soit nuls (recharge par OU, méthode « bitptr / bitcount ») ; ptr = prochain octet à charger */
static FORCE_INLINE u32 dec_bb(const Huff *d, u64 *bb, u32 *nb)
{
    u32 bf = (u32)(*bb >> 48) & 0xFFFE;
    if (bf < d->declen[d->quickbits]) {
        u32 c = bf >> (16 - d->quickbits), l = d->quicklen[c];
        *bb <<= l; *nb -= l;
        return d->quicknum[c];
    }
    u32 bits = 15;
    for (u32 i = d->quickbits + 1; i < 15; i++)
        if (bf < d->declen[i]) { bits = i; break; }
    *bb <<= bits; *nb -= bits;
    u32 pos = d->decpos[bits] + ((bf - d->declen[bits - 1]) >> (16 - bits));
    if (pos >= d->maxnum) pos = 0;
    return d->decnum[pos];
}
static FORCE_INLINE void copie_locale(u8 *W, u32 M, u32 taille, u64 U, u32 len, u32 dist)
{
    u32 d = (u32)U & M, s = (d - dist) & M;
    if (d + len + 8 <= taille && s + len + 8 <= taille) {
        u8 *o = W + d;
        const u8 *i = W + s;
        if (dist >= 8) {
            u32 k = 0;
            do { memcpy(o + k, i + k, 8); k += 8; } while (k < len);
        } else if (dist == 1) {
            memset(o, i[0], len);
        } else {
            for (u32 k = 0; k < len; k++) o[k] = i[k];
        }
    } else {
        while (len--) { W[d] = W[s]; d = (d + 1) & M; s = (s + 1) & M; }
    }
}

static int depaqueter(void)
{
    /* UnpInitData(non solide) */
    memset(OldDist, 0, sizeof OldDist);
    LastLength = 0;
    memset(ancienne_table, 0, sizeof ancienne_table);
    esc_ppm = 2;
    bloc_ppm = 0;
    tables_lues = 0;
    reinit_filtres(0);
    unp = wr = ecrit = 0;
    seuil = fen_taille - MARGE_FEN;

    ent_remplir();
    if (!lire_tables()) return 0;
    int propre = 0;
    const u8 *E = ent;
    u8 *W = fen;
    const u32 M = fen_masque, FT = fen_taille;
    size_t BORD;
    const u8 *ptr;
    u64 bb, U, SEUIL;
    u32 nb;
    u32 od0, od1, od2, od3, lastlen, prevlow, lowrep;
#define REMPLIR() (bb |= lit64be(ptr) >> nb, ptr += (63 - nb) >> 3, nb |= 56)
#define CHARGER() (ptr = E + ent_pos, bb = 0, nb = 0, REMPLIR(), bb <<= ent_bit, nb -= ent_bit, U = unp, BORD = ent_bord, SEUIL = seuil, od0 = OldDist[0], od1 = OldDist[1], \
                   od2 = OldDist[2], od3 = OldDist[3], lastlen = LastLength, prevlow = PrevLowDist, lowrep = LowDistRepCount)
#define RANGER() (ent_pos = (size_t)(((u64)(ptr - E) * 8 - nb) >> 3), ent_bit = (u32)(((u64)(ptr - E) * 8 - nb) & 7), unp = U, OldDist[0] = od0, OldDist[1] = od1, OldDist[2] = od2, OldDist[3] = od3, \
                  LastLength = lastlen, PrevLowDist = prevlow, LowDistRepCount = lowrep)
#define LGET() ((u32)(bb >> 48))
#define LADD(k) do { u32 n_ = (k); bb <<= n_; nb -= n_; } while (0)
#define COPIE(l, dd) do { copie_locale(W, M, FT, U, (l), (dd)); U += (l); } while (0)
    CHARGER();
    for (;;) {
        if ((size_t)(ptr - E) > BORD) {
            RANGER(); ent_remplir(); CHARGER();
            if (ent_epuise) break;
        }
        if (U >= SEUIL) {
            RANGER(); vidage_planifie(); CHARGER();
            if (ecrit >= taille_dest) { propre = 1; break; }
        }
        if (bloc_ppm) {
            RANGER();
            int r = etape_ppm();
            CHARGER();
            if (r == 1) { propre = 1; break; }
            if (r == 2) break;
            continue;
        }
        REMPLIR();
        u32 num = dec_bb(&tLD, &bb, &nb);
        if (num < 256) {
            W[(u32)U & M] = (u8)num;
            U++;
            continue;
        }
        if (num >= 271) {
            num -= 271;
            u32 lng = LDecode[num] + 3, bits;
            if ((bits = LBits[num]) > 0) { lng += LGET() >> (16 - bits); LADD(bits); }
            u32 dn = dec_bb(&tDD, &bb, &nb);
            u32 dist = DDecode[dn] + 1;
            REMPLIR();
            if ((bits = DBits[dn]) > 0) {
                if (dn > 9) {
                    if (bits > 4) { dist += (LGET() >> (20 - bits)) << 4; LADD(bits - 4); }
                    if (lowrep > 0) {
                        lowrep--;
                        dist += prevlow;
                    } else {
                        u32 ld = dec_bb(&tLDD, &bb, &nb);
                        if (ld == 16) {
                            lowrep = 16 - 1;
                            dist += prevlow;
                        } else {
                            dist += ld;
                            prevlow = ld;
                        }
                    }
                } else {
                    dist += LGET() >> (16 - bits);
                    LADD(bits);
                }
            }
            if (dist >= 0x2000) {
                lng++;
                if (dist >= 0x40000) lng++;
            }
            od3 = od2; od2 = od1; od1 = od0; od0 = dist;
            lastlen = lng;
            COPIE(lng, dist);
            continue;
        }
        if (num == 256) {
            RANGER();
            int r = fin_de_bloc();   /* peut relire les tables (et remettre PrevLowDist / LowDistRepCount à 0) */
            CHARGER();
            if (!r) { propre = !ent_epuise; break; }
            continue;
        }
        if (num == 257) {
            RANGER();
            int r = lire_code_vm();
            CHARGER();
            if (!r) meurt("code de filtre illisible");
            continue;
        }
        if (num == 258) {
            if (lastlen != 0) COPIE(lastlen, od0);
            continue;
        }
        if (num < 263) {
            u32 k = num - 259, dist;
            switch (k) {   /* OldDist[k] remonte en tête, ceux d'avant reculent d'un cran */
            case 0: dist = od0; break;
            case 1: dist = od1; od1 = od0; break;
            case 2: dist = od2; od2 = od1; od1 = od0; break;
            default: dist = od3; od3 = od2; od2 = od1; od1 = od0; break;
            }
            od0 = dist;
            u32 ln = dec_bb(&tRD, &bb, &nb), bits;
            u32 lng = LDecode[ln] + 2;
            if ((bits = LBits[ln]) > 0) { lng += LGET() >> (16 - bits); LADD(bits); }
            lastlen = lng;
            COPIE(lng, dist);
            continue;
        }
        /* 263..270 : distances courtes */
        {
            u32 k = num - 263, bits;
            u32 dist = SDDecode[k] + 1;
            if ((bits = SDBits[k]) > 0) { dist += LGET() >> (16 - bits); LADD(bits); }
            od3 = od2; od2 = od1; od1 = od0; od0 = dist;
            lastlen = 2;
            COPIE(2, dist);
        }
    }
    RANGER();
#undef CHARGER
#undef RANGER
#undef LGET
#undef LADD
#undef REMPLIR
#undef COPIE
    if (ecrit < taille_dest) vider();
    return propre;
}

/* ================================================================== programme */
int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage : rar3 <taille_depliee> <taille_dico> [-c | -o FICHIER | -n] < donnees_compressees\n");
        return 2;
    }
    crc_init();
    init_distances();
    taille_dest = strtoull(argv[1], NULL, 10);
    u64 dico = strtoull(argv[2], NULL, 10);
    mode_sortie = 1;
    const char *chemin = NULL;
    for (int i = 3; i < argc; i++) {
        if (!strcmp(argv[i], "-n")) mode_sortie = 0;
        else if (!strcmp(argv[i], "-c")) { mode_sortie = 1; chemin = NULL; }
        else if (!strcmp(argv[i], "-o") && i + 1 < argc) { mode_sortie = 1; chemin = argv[++i]; }
        else meurt("argument inconnu : %s", argv[i]);
    }
    if (dico == 0 || dico > (1u << 22)) meurt("taille de dictionnaire invalide pour RAR 2.9 : %llu", (unsigned long long)dico);
#ifdef _WIN32
    h_in = GetStdHandle(STD_INPUT_HANDLE);
    h_out = GetStdHandle(STD_OUTPUT_HANDLE);
#endif
    if (mode_sortie && chemin) {
        f_sortie = fopen(chemin, "wb");
        if (!f_sortie) meurt("impossible de créer %s", chemin);
        setvbuf(f_sortie, NULL, _IOFBF, 1 << 22);
    }
#ifndef _WIN32
    else if (mode_sortie) f_sortie = stdout;
#endif
    /* fenêtre = au moins 2 × dictionnaire (copies par 8 octets sans risque), au moins 8 Mo */
    fen_taille = 8u << 20;
    while (fen_taille < 2 * dico) fen_taille <<= 1;
    fen_masque = fen_taille - 1;
    fen = (u8 *)calloc((size_t)fen_taille + 64, 1);
    ent = (u8 *)malloc(ENT_TAILLE + ENT_MARGE);
    vm = (u8 *)calloc(VM_MEMSIZE + 64, 1);
    defs = (FiltreDef *)calloc(MAX_FILTRES + 2, sizeof *defs);
    anc_long = (u32 *)calloc(MAX_FILTRES + 2, sizeof *anc_long);
    pile = (FiltreInst *)calloc(MAX_FILTRES + 2, sizeof *pile);
    if (!fen || !ent || !vm || !defs || !anc_long || !pile) meurt("mémoire insuffisante");
    memset(ent, 0, ENT_TAILLE + ENT_MARGE);
    ent_haut = ent_pos = 0;
    ent_bord = 0;

    int propre = 1;
    if (taille_dest > 0) propre = depaqueter();
    /* vider l'entrée restante (l'appelant écrit tout le flux) */
    if (!ent_fin) {
        ent_base += ent_haut;
        ent_pos = ent_haut = 0;
        for (;;) {
            size_t n = lire_brut(ent, ENT_TAILLE);
            if (!n) break;
            ent_base += n;
        }
    }
    if (f_sortie && f_sortie != stdout && fclose(f_sortie) != 0) meurt("fermeture de la sortie impossible");
    if (ecrit < taille_dest)
        meurt("sortie trop courte : %llu octets sur %llu (%s)", (unsigned long long)ecrit, (unsigned long long)taille_dest,
              ent_epuise ? "données compressées épuisées" : (propre ? "marque de fin prématurée" : "flux interrompu"));
    fprintf(stderr, "RAR3 OK crc=%08X taille=%llu sortis=%llu lus=%llu ppm=%llu lz=%llu", crc_sortie,
            (unsigned long long)taille_dest, (unsigned long long)ecrit, (unsigned long long)(ent_base + ent_haut),
            (unsigned long long)stat_ppm_blocs, (unsigned long long)stat_lz_tables);
    for (int t = 1; t < F_NB; t++)
        if (stat_filtres[t]) fprintf(stderr, " %s=%llu", NOM_FILTRE[t], (unsigned long long)stat_filtres[t]);
    fprintf(stderr, "\n");
    fflush(stderr);
    return 0;
}
