/* ps3_rechiffrer — outil maison (2026-11-25) : reconstitue À LA VOLÉE l'image CHIFFRÉE d'origine d'un disque PS3 à
   partir d'une image DÉCHIFFRÉE (la seule que RPCS3 lit), pour la comparer à l'empreinte Redump (qui est celle de
   l'image chiffrée). Rien n'est écrit : le flux sort sur stdout, l'appelant le hache (certifier_ps3.py).

   Format (mesuré sur les 6 disques de la collection) : secteur 0 = table des régions EN CLAIR, gros-boutiste :
   u32 n, u32 (inutilisé), puis n paires (premier, dernier secteur inclus) ; les trous entre deux régions en clair sont
   chiffrés. Chiffrement : AES-128-CBC par secteur de 2048 octets, clé = « Disc Key » de Redump, IV = 12 octets nuls
   puis le numéro de secteur en gros-boutiste.
   Usage : ps3_rechiffrer <image.iso> <clé hexadécimale 32 caractères>    (compilé : gcc -O2 -maes -msse2) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <io.h>
#include <fcntl.h>
#include <wmmintrin.h>

static __m128i cles[11];
static __m128i expansion(__m128i k, __m128i t) {
    t = _mm_shuffle_epi32(t, 0xFF);
    k = _mm_xor_si128(k, _mm_slli_si128(k, 4));
    k = _mm_xor_si128(k, _mm_slli_si128(k, 4));
    k = _mm_xor_si128(k, _mm_slli_si128(k, 4));
    return _mm_xor_si128(k, t);
}
static void preparer(const uint8_t *k) {
    cles[0] = _mm_loadu_si128((const __m128i *)k);
#define E(i, r) cles[i] = expansion(cles[i - 1], _mm_aeskeygenassist_si128(cles[i - 1], r))
    E(1, 0x01); E(2, 0x02); E(3, 0x04); E(4, 0x08); E(5, 0x10); E(6, 0x20); E(7, 0x40); E(8, 0x80); E(9, 0x1B); E(10, 0x36);
}
static void chiffrer_secteur(uint8_t *s, uint32_t lba) {
    uint8_t iv[16] = {0};
    iv[12] = lba >> 24; iv[13] = lba >> 16; iv[14] = lba >> 8; iv[15] = lba;
    __m128i c = _mm_loadu_si128((const __m128i *)iv);
    for (int b = 0; b < 2048; b += 16) {
        __m128i x = _mm_xor_si128(_mm_loadu_si128((const __m128i *)(s + b)), c);
        x = _mm_xor_si128(x, cles[0]);
        for (int r = 1; r < 10; r++) x = _mm_aesenc_si128(x, cles[r]);
        c = _mm_aesenclast_si128(x, cles[10]);
        _mm_storeu_si128((__m128i *)(s + b), c);
    }
}

int main(int argc, char **argv) {
    if (argc != 3 || strlen(argv[2]) != 32) { fprintf(stderr, "usage : ps3_rechiffrer <image.iso> <clé hex>\n"); return 2; }
    uint8_t k[16];
    for (int i = 0; i < 16; i++) { unsigned v; if (sscanf(argv[2] + 2 * i, "%2x", &v) != 1) return 2; k[i] = (uint8_t)v; }
    preparer(k);
    FILE *f = fopen(argv[1], "rb");
    if (!f) { fprintf(stderr, "image illisible\n"); return 3; }
    _setmode(_fileno(stdout), _O_BINARY);
    enum { N = 512 };                                   /* 1 Mo par lecture */
    static uint8_t tampon[N * 2048];
    uint32_t debut[64], fin[64], n = 0;
    size_t lus; uint32_t lba = 0;
    while ((lus = fread(tampon, 1, sizeof tampon, f)) > 0) {
        if (lba == 0) {
            n = (uint32_t)tampon[0] << 24 | tampon[1] << 16 | tampon[2] << 8 | tampon[3];
            if (n == 0 || n > 64) { fprintf(stderr, "table des régions illisible (%u)\n", n); return 4; }
            for (uint32_t i = 0; i < n; i++) {
                const uint8_t *p = tampon + 8 + 8 * i;
                debut[i] = (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
                fin[i] = (uint32_t)p[4] << 24 | p[5] << 16 | p[6] << 8 | p[7];
            }
        }
        uint32_t secteurs = (uint32_t)(lus / 2048);
        for (uint32_t s = 0; s < secteurs; s++) {
            uint32_t l = lba + s; int clair = 0;
            for (uint32_t i = 0; i < n; i++) if (l >= debut[i] && l <= fin[i]) { clair = 1; break; }
            if (!clair) chiffrer_secteur(tampon + 2048 * s, l);
        }
        if (fwrite(tampon, 1, lus, stdout) != lus) return 5;
        lba += secteurs;
    }
    fclose(f);
    return 0;
}
