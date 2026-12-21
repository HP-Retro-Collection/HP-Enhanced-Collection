// des_ipix.h — déchiffrement des films IPIX « .360 » (iPIXV360Q, visites à 360° du DVD bonus de HP1), port C++ exact de
// lecteur_dvdrom\ipix_dechiffrer.py (recette retrouvée dans le visualiseur « iPIX movieViewer » de 2002, validée contre
// l'émulation de son code) :
//  - DES aux tables standard, mais bits comptés depuis le poids faible (bit de sortie i = bit d'entrée table[i]-1),
//    C = 28 bits bas de la clé permutée, blocs de 8 octets lus en petit-boutiste, ECB ;
//  - une zone de n octets = n/8 blocs, un de moins si n n'est pas multiple de 8 ; le reste est laissé tel quel ;
//  - en-tête de 0x408 octets : « iPIXV360Q\0\0\0 » puis 0x3FF octets chiffrés, clé 0x2502 ; on y lit la taille
//    d'en-tête (+0x0C), la taille du fichier (+0x10), la clé de la zone suivante (+0x60), la longueur L (+0x210) ;
//  - l'AVI commence à L + taille d'en-tête, et ses L + taille d'en-tête premiers octets sont chiffrés avec la seconde clé.
// GARDE-FOU (HPEC, comme le CSS) : l'importateur n'appelle ceci que sur un film lu sur le DVD ORIGINAL.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace ipix {
static const uint8_t IP[64] = {58,50,42,34,26,18,10,2,60,52,44,36,28,20,12,4,62,54,46,38,30,22,14,6,64,56,48,40,32,24,16,8,57,49,41,33,25,17,9,1,59,51,43,35,27,19,11,3,61,53,45,37,29,21,13,5,63,55,47,39,31,23,15,7};
static const uint8_t FP[64] = {40,8,48,16,56,24,64,32,39,7,47,15,55,23,63,31,38,6,46,14,54,22,62,30,37,5,45,13,53,21,61,29,36,4,44,12,52,20,60,28,35,3,43,11,51,19,59,27,34,2,42,10,50,18,58,26,33,1,41,9,49,17,57,25};
static const uint8_t E[48] = {32,1,2,3,4,5,4,5,6,7,8,9,8,9,10,11,12,13,12,13,14,15,16,17,16,17,18,19,20,21,20,21,22,23,24,25,24,25,26,27,28,29,28,29,30,31,32,1};
static const uint8_t P[32] = {16,7,20,21,29,12,28,17,1,15,23,26,5,18,31,10,2,8,24,14,32,27,3,9,19,13,30,6,22,11,4,25};
static const uint8_t PC1[56] = {57,49,41,33,25,17,9,1,58,50,42,34,26,18,10,2,59,51,43,35,27,19,11,3,60,52,44,36,63,55,47,39,31,23,15,7,62,54,46,38,30,22,14,6,61,53,45,37,29,21,13,5,28,20,12,4};
static const uint8_t PC2[48] = {14,17,11,24,1,5,3,28,15,6,21,10,23,19,12,4,26,8,16,7,27,20,13,2,41,52,31,37,47,55,30,40,51,45,33,48,44,49,39,56,34,53,46,42,50,36,29,32};
static const uint8_t SH[16] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
static const uint8_t S[8][64] = {
{14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13},
{15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9},
{10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12},
{7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14},
{2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3},
{12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13},
{4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12},
{13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11}};

template <size_t N> static uint64_t permuter(uint64_t v, const uint8_t (&t)[N]) {
    uint64_t o = 0; for (size_t i = 0; i < N; i++) o |= ((v >> (t[i] - 1)) & 1ull) << i; return o;
}
class Des {
    uint64_t ks[16]; uint32_t sp[8][64];
public:
    explicit Des(uint64_t cle) {
        for (int b = 0; b < 8; b++) for (int x = 0; x < 64; x++)
            sp[b][x] = (uint32_t)permuter((uint64_t)S[b][(((x >> 4) & 2) | (x & 1)) * 16 + ((x >> 1) & 15)] << (4 * b), P);
        uint64_t k56 = permuter(cle, PC1), c = k56 & 0xFFFFFFF, d = (k56 >> 28) & 0xFFFFFFF;
        for (int i = 0; i < 16; i++) {
            for (int s = 0; s < SH[i]; s++) { c = ((c << 1) & 0xFFFFFFF) | (c >> 27); d = ((d << 1) & 0xFFFFFFF) | (d >> 27); }
            ks[i] = permuter(c | (d << 28), PC2);
        }
    }
    uint32_t f(uint32_t r, uint64_t k) const { uint64_t x = permuter((uint64_t)r, E) ^ k; uint32_t o = 0; for (int j = 0; j < 8; j++) o |= sp[j][(x >> (6 * j)) & 63]; return o; }
    void bloc(uint8_t *b8) const {
        uint64_t v; memcpy(&v, b8, 8); v = permuter(v, IP);                     // petit-boutiste (x86)
        uint32_t l = (uint32_t)v, r = (uint32_t)(v >> 32);
        for (int i = 15; i >= 0; i--) { uint32_t t = r; r = l ^ f(r, ks[i]); l = t; }
        v = permuter((uint64_t)r | ((uint64_t)l << 32), FP); memcpy(b8, &v, 8);
    }
    void zone(uint8_t *buf, size_t n) const { long long k = (long long)(n >> 3) - ((n & 7) ? 1 : 0); for (long long i = 0; i < k; i++) bloc(buf + 8 * i); }
};
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

// d : le film entier ; renvoie l'AVI (vide + erreur si incohérent)
static std::vector<uint8_t> dechiffrer(std::vector<uint8_t> &d, std::wstring &erreur, std::string *titre = nullptr) {
    // le visualiseur ne compare que « iPIXV360 » (8 octets, mesuré : 0x43062E) : films « …Q » (français) et « …R » (allemand,
    // anglais) se lisent de la même façon
    if (d.size() < 0x408 || memcmp(d.data(), "iPIXV360", 8)) { erreur = L"pas un film iPIX V360"; return {}; }
    std::vector<uint8_t> h(d.begin(), d.begin() + 0x408);
    Des(0x2502).zone(h.data() + 12, 0x3FF);
    uint32_t taille_entete = u32(&h[0x0C]), taille_fichier = u32(&h[0x10]), cle = u32(&h[0x60]), L = u32(&h[0x210]);
    if (taille_fichier != d.size()) { erreur = L"taille inattendue : film incomplet ?"; return {}; }
    size_t debut = (size_t)L + taille_entete, n = debut;
    if (debut + n > d.size() || debut >= d.size()) { erreur = L"en-tête incohérent"; return {}; }
    std::vector<uint8_t> avi(d.begin() + debut, d.end());
    Des(cle).zone(avi.data(), n);
    if (avi.size() < 12 || memcmp(avi.data(), "RIFF", 4) || memcmp(avi.data() + 8, "AVI ", 4)) { erreur = L"déchiffrement incohérent (pas d'AVI)"; return {}; }
    size_t utile = 8 + (size_t)u32(avi.data() + 4); if (utile < avi.size()) avi.resize(utile);
    if (titre) { const char *t = (const char *)&h[0x1E8]; *titre = std::string(t, strnlen(t, 32)); }
    return avi;
}
}
