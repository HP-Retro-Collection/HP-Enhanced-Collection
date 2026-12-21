# -*- coding: utf-8 -*-
"""CORRECTIF du cœur RetroArch de FreeJ2ME-Plus (freej2me_plus_libretro.dll), 2026-12-20.
DÉFAUT : le cœur lance « javaw -jar … <dossier>\\freej2me_plus-lr.jar 240 320 » en mettant entre guillemets le programme, mais
pas les paramètres : un espace dans le chemin (Program Files) et Java répond « Unable to access jarfile ». Le launcher
donnait un nom de dossier court (PROGRA~1), mais Windows peut ne pas en créer (réglage propre à chaque disque).
CORRECTION, dans la source (freej2me_libretro.c, javaOpen) : chaque paramètre entre guillemets, " \\"%s\\"" au lieu de " %s".
Le fichier contient déjà ce texte (la fin de « tar.exe -xf "%s" -C "%s" ») : il suffit que l'instruction qui désigne " %s"
désigne celui-là. Un seul nombre change (4 octets) ; tout le reste du cœur officiel est intact.
Usage : correctif_coeur.py <freej2me_plus_libretro.dll d'origine> <sortie.dll>"""
import struct, sys


def corriger(b):
    pe = struct.unpack_from("<I", b, 60)[0]; n, opt = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
    S = [struct.unpack_from("<IIII", b, pe + 24 + opt + 40 * i + 8) for i in range(n)]            # taille, adresse, taille fichier, position
    adresse = lambda o: next(o - ro + va for vs, va, rs, ro in S if ro <= o < ro + rs)
    def seul(motif):
        k = b.find(motif); assert k >= 0 and b.find(motif, k + 1) < 0, ("texte attendu une seule fois", motif); return k
    avant, apres = adresse(seul(b"\0" + b" %s\0") + 1), adresse(seul(b' -C "%s"\0') + 3)
    vs, va, rs, ro = S[0]; trouve = []
    for o in range(ro, ro + rs - 7):                                                              # lea registre, [rip + écart]
        if b[o] in (0x48, 0x4C) and b[o + 1] == 0x8D and b[o + 2] & 0xC7 == 5 and o - ro + va + 7 + struct.unpack_from("<i", b, o + 3)[0] == avant: trouve.append(o)
    assert len(trouve) == 1, ("instruction attendue une seule fois", len(trouve)); o = trouve[0]
    return b[:o + 3] + struct.pack("<i", apres - (o - ro + va + 7)) + b[o + 7:]


if __name__ == "__main__":
    d = open(sys.argv[1], "rb").read(); r = corriger(d); open(sys.argv[2], "wb").write(r)
    print("octets changés :", [hex(i) for i in range(len(d)) if d[i] != r[i]])
