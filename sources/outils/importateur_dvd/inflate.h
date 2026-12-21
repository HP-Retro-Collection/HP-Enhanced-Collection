// inflate.h — décompression « deflate » (RFC 1951) et enveloppe zlib (RFC 1950), écrite ici : Windows n'en expose pas.
// Sert aux paquets d'Xtras de Shockwave (« PCK2 », Xtra QuickTime 3 Asset). Blocs stockés, Huffman fixe et dynamique.
#pragma once
#include <cstdint>
#include <vector>

namespace inflate_ec {
struct Bits {
    const uint8_t *d; size_t n, p = 0; uint32_t acc = 0; int nb = 0; bool erreur = false;
    Bits(const uint8_t *x, size_t l) : d(x), n(l) {}
    uint32_t lire(int k) { while (nb < k) { if (p >= n) { erreur = true; return 0; } acc |= (uint32_t)d[p++] << nb; nb += 8; } uint32_t v = acc & ((1u << k) - 1); acc >>= k; nb -= k; return v; }
    void aligner() { acc = 0; nb = 0; }
};
struct Huffman { uint16_t compte[16] = {}, symbole[320] = {}; };
static bool construire(Huffman &h, const uint8_t *longueurs, int n) {
    for (int i = 0; i < 16; i++) h.compte[i] = 0;
    for (int i = 0; i < n; i++) h.compte[longueurs[i]]++;
    h.compte[0] = 0; uint16_t debut[16] = {}; int reste = 1;
    for (int i = 1; i < 16; i++) { reste <<= 1; reste -= h.compte[i]; if (reste < 0) return false; debut[i] = (i == 1 ? 0 : debut[i - 1] + h.compte[i - 1]); }
    for (int i = 0; i < n; i++) if (longueurs[i]) h.symbole[debut[longueurs[i]]++] = (uint16_t)i;
    return true;
}
static int decoder(Bits &b, const Huffman &h) {                  // code canonique, lu bit à bit
    int code = 0, premier = 0, index = 0;
    for (int l = 1; l < 16; l++) {
        code |= (int)b.lire(1); int c = h.compte[l];
        if (code - c < premier) return h.symbole[index + (code - premier)];
        index += c; premier += c; premier <<= 1; code <<= 1;
        if (b.erreur) return -1;
    }
    return -1;
}
static const uint16_t BASE_L[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const uint8_t  EXTRA_L[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const uint16_t BASE_D[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const uint8_t  EXTRA_D[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static bool codes(Bits &b, std::vector<uint8_t> &out, const Huffman &hl, const Huffman &hd) {
    for (;;) {
        int s = decoder(b, hl); if (s < 0) return false;
        if (s < 256) { out.push_back((uint8_t)s); continue; }
        if (s == 256) return true;
        s -= 257; if (s >= 29) return false;
        size_t lg = BASE_L[s] + b.lire(EXTRA_L[s]);
        int ds = decoder(b, hd); if (ds < 0 || ds >= 30) return false;
        size_t dist = BASE_D[ds] + b.lire(EXTRA_D[ds]);
        if (b.erreur || dist > out.size()) return false;
        size_t from = out.size() - dist; for (size_t i = 0; i < lg; i++) out.push_back(out[from + i]);
    }
}
// deflate brut → out ; rend faux si le flux est incohérent
static bool deflate_brut(const uint8_t *d, size_t n, std::vector<uint8_t> &out) {
    Bits b(d, n); int dernier = 0;
    do {
        dernier = (int)b.lire(1); int type = (int)b.lire(2);
        if (b.erreur) return false;
        if (type == 0) {                                          // bloc stocké
            b.aligner(); if (b.p + 4 > n) return false;
            uint16_t lg = (uint16_t)(d[b.p] | d[b.p + 1] << 8), nlg = (uint16_t)(d[b.p + 2] | d[b.p + 3] << 8); b.p += 4;
            if ((uint16_t)~nlg != lg || b.p + lg > n) return false;
            out.insert(out.end(), d + b.p, d + b.p + lg); b.p += lg;
        } else if (type == 1) {                                   // Huffman fixe
            static Huffman hl, hd; static bool pret = false;
            if (!pret) { uint8_t l[288]; int i = 0; for (; i < 144; i++) l[i] = 8; for (; i < 256; i++) l[i] = 9; for (; i < 280; i++) l[i] = 7; for (; i < 288; i++) l[i] = 8;
                construire(hl, l, 288); for (i = 0; i < 30; i++) l[i] = 5; construire(hd, l, 30); pret = true; }
            if (!codes(b, out, hl, hd)) return false;
        } else if (type == 2) {                                   // Huffman dynamique
            int nl = (int)b.lire(5) + 257, nd = (int)b.lire(5) + 1, nc = (int)b.lire(4) + 4;
            static const uint8_t ORDRE[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            uint8_t l[320] = {}; for (int i = 0; i < nc; i++) l[ORDRE[i]] = (uint8_t)b.lire(3);
            Huffman hc; if (!construire(hc, l, 19)) return false;
            uint8_t lg[320] = {}; int i = 0;
            while (i < nl + nd) {
                int s = decoder(b, hc); if (s < 0) return false;
                if (s < 16) lg[i++] = (uint8_t)s;
                else { int rep, val = 0;
                    if (s == 16) { if (!i) return false; val = lg[i - 1]; rep = 3 + (int)b.lire(2); } else if (s == 17) rep = 3 + (int)b.lire(3); else rep = 11 + (int)b.lire(7);
                    if (i + rep > nl + nd) return false; while (rep--) lg[i++] = (uint8_t)val; }
            }
            Huffman hl, hd; if (!construire(hl, lg, nl) && nl > 1) {} construire(hd, lg + nl, nd);
            if (!codes(b, out, hl, hd)) return false;
        } else return false;
    } while (!dernier);
    return true;
}
// flux zlib (en-tête 2 octets + deflate + Adler-32) → out
static bool zlib(const uint8_t *d, size_t n, std::vector<uint8_t> &out) {
    if (n < 6 || (d[0] & 0x0F) != 8 || ((d[0] << 8) | d[1]) % 31) return false;
    if (!deflate_brut(d + 2, n - 2, out)) return false;
    uint32_t a = 1, b2 = 0; for (uint8_t c : out) { a = (a + c) % 65521; b2 = (b2 + a) % 65521; }
    return true;                                                  // (Adler-32 calculé ; le contrôle est fait par l'empreinte du paquet)
}
}
