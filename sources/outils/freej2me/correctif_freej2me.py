# -*- coding: utf-8 -*-
"""CORRECTIF de FreeJ2ME-Plus (émulateur Java des jeux mobiles), 2026-11-28.

DÉFAUT (mesuré sur HP3 mobile, WB Wireless 2004, « bloqué sur son écran de chargement ») : le jeu crée le générateur de
sons du téléphone, Manager.createPlayer("device://tone"), puis l'appelle realize() et attend l'état REALIZED (200).
Dans FreeJ2ME-Plus, PlatformPlayer(String locator) crée un MIDIPlayer pour ce générateur SANS le relier à son
PlatformPlayer (setPlatform n'est appelé que par le constructeur à flux PlatformPlayer(InputStream, String)) :
MIDIPlayer.realize() écrit l'état dans « platform » qui est nul → NullPointerException → le constructeur du jeu échoue
(journal : « Problem Constructing … Reason: null ») et le chargement ne finit jamais.

CORRECTION : à la fin de PlatformPlayer.<init>(String), juste avant son unique « return », on ajoute l'équivalent de
« this.player.setPlatform(this); » (8 octets de code). Rien d'autre ne bouge : les sauts qui visaient ce return arrivent
sur l'ajout, la table d'état (StackMapTable) à cet endroit reste juste (pile vide, mêmes variables), max_stack ≥ 2.
La méthode est retrouvée PAR SON NOM (versions « nightly » successives : les numéros internes changent). Déjà corrigé ou
forme inattendue → rien n'est écrit. Le .jar d'origine est gardé à côté (.original).

Usage : correctif_freej2me.py <freej2me_plus-lr.jar> [...]"""
import os, shutil, struct, sys, zipfile

CLASSE = "org/recompile/mobile/PlatformPlayer.class"
# longueur des instructions (désassemblage linéaire) ; tableswitch/lookupswitch traités à part
_L = {}
for o in range(0x00, 0x10): _L[o] = 1
_L.update({0x10: 2, 0x11: 3, 0x12: 2, 0x13: 3, 0x14: 3})
for o in range(0x15, 0x1a): _L[o] = 2
for o in range(0x1a, 0x36): _L[o] = 1
for o in range(0x36, 0x3b): _L[o] = 2
for o in range(0x3b, 0x84): _L[o] = 1
_L[0x84] = 3
for o in range(0x85, 0x99): _L[o] = 1
for o in range(0x99, 0xa9): _L[o] = 3
_L.update({0xa9: 2, 0xac: 1, 0xad: 1, 0xae: 1, 0xaf: 1, 0xb0: 1, 0xb1: 1})
for o in range(0xb2, 0xb9): _L[o] = 3
_L.update({0xb9: 5, 0xba: 5, 0xbb: 3, 0xbc: 2, 0xbd: 3, 0xbe: 1, 0xbf: 1, 0xc0: 3, 0xc1: 3, 0xc2: 1, 0xc3: 1,
           0xc5: 4, 0xc6: 3, 0xc7: 3, 0xc8: 5, 0xc9: 5})

def instructions(code):
    o = 0
    while o < len(code):
        op = code[o]
        if op == 0xaa:                                   # tableswitch
            p = (o + 4) & ~3; lo, hi = struct.unpack(">ii", code[p+4:p+12]); n = p + 12 + 4 * (hi - lo + 1) - o
        elif op == 0xab:                                 # lookupswitch
            p = (o + 4) & ~3; np_ = struct.unpack(">i", code[p+4:p+8])[0]; n = p + 8 + 8 * np_ - o
        elif op == 0xc4:                                 # wide
            n = 6 if code[o+1] == 0x84 else 4
        else:
            n = _L[op]
        yield o, op, n
        o += n

def corriger_classe(d):
    i = 10; n = struct.unpack(">H", d[8:10])[0]; cp = [None] * n; k = 1
    while k < n:
        t = d[i]
        if t == 1: l = struct.unpack(">H", d[i+1:i+3])[0]; cp[k] = ("utf8", d[i+3:i+3+l].decode("utf-8", "replace")); i += 3 + l
        elif t in (3, 4): i += 5
        elif t in (5, 6): i += 9; k += 1
        elif t == 7: cp[k] = ("class", struct.unpack(">H", d[i+1:i+3])[0]); i += 3
        elif t == 8: i += 3
        elif t in (9, 10, 11): cp[k] = ("ref", t, *struct.unpack(">HH", d[i+1:i+5])); i += 5
        elif t == 12: cp[k] = ("nt", *struct.unpack(">HH", d[i+1:i+5])); i += 5
        elif t == 15: i += 4
        elif t == 16: i += 3
        elif t in (17, 18): i += 5
        elif t in (19, 20): i += 3
        else: raise ValueError("entrée de constantes inconnue %d" % t)
        k += 1
    u = lambda x: cp[x][1]
    def ref(genre, classe, nom, desc):
        for idx, e in enumerate(cp):
            if e and e[0] == "ref" and e[1] == genre:
                c, nt = cp[e[2]], cp[e[3]]
                if u(c[1]) == classe and u(nt[1]) == nom and u(nt[2]) == desc: return idx
    champ = ref(9, "org/recompile/mobile/PlatformPlayer", "player", "Lorg/recompile/mobile/players/BasicPlayer;")
    methode = ref(10, "org/recompile/mobile/players/BasicPlayer", "setPlatform", "(Lorg/recompile/mobile/PlatformPlayer;)V")
    if not champ or not methode: raise ValueError("références player / setPlatform introuvables : version inattendue")
    ac, this, sup, ni = struct.unpack(">HHHH", d[i:i+8]); i += 8 + 2 * ni
    nf = struct.unpack(">H", d[i:i+2])[0]; i += 2
    for _ in range(nf):
        i += 6; na = struct.unpack(">H", d[i:i+2])[0]; i += 2
        for _ in range(na): l = struct.unpack(">I", d[i+2:i+6])[0]; i += 6 + l
    nm = struct.unpack(">H", d[i:i+2])[0]; i += 2
    for _ in range(nm):
        af, ni_, di, na = struct.unpack(">HHHH", d[i:i+8]); i += 8
        for _ in range(na):
            an = u(struct.unpack(">H", d[i:i+2])[0]); l = struct.unpack(">I", d[i+2:i+6])[0]
            if an == "Code" and u(ni_) == "<init>" and u(di) == "(Ljava/lang/String;)V":
                ms, ml, cl = struct.unpack(">HHI", d[i+6:i+14]); code = d[i+14:i+14+cl]
                ins = list(instructions(code))
                if any(op in (0xb6, 0xb7) and struct.unpack(">H", code[o+1:o+3])[0] == methode for o, op, _ in ins):
                    return None                                   # déjà corrigé
                retours = [o for o, op, _ in ins if op == 0xb1]
                if len(retours) != 1 or retours[0] != cl - 1: raise ValueError("forme inattendue : %d « return »" % len(retours))
                if struct.unpack(">H", d[i+14+cl:i+16+cl])[0] != 0: raise ValueError("gestionnaires d'exception inattendus")
                ajout = bytes([0x2a, 0xb4]) + struct.pack(">H", champ) + bytes([0x2a, 0xb6]) + struct.pack(">H", methode)
                debut = i + 14 + cl - 1                            # position du return dans le fichier
                tete = d[:i+2] + struct.pack(">I", l + len(ajout)) + struct.pack(">HHI", max(ms, 2), ml, cl + len(ajout))
                return tete + d[i+14:debut] + ajout + d[debut:]
            i += 6 + l
    raise ValueError("constructeur PlatformPlayer(String) introuvable")

def corriger_jar(chemin):
    with zipfile.ZipFile(chemin) as z:
        neuf = corriger_classe(z.read(CLASSE))
        if neuf is None: return "déjà corrigé"
        entrees = [(e, z.read(e.filename)) for e in z.infolist()]
    sauve = chemin + ".original"
    if not os.path.exists(sauve): shutil.copyfile(chemin, sauve)
    tmp = chemin + ".tmp"
    with zipfile.ZipFile(tmp, "w") as s:
        for e, donnees in entrees:
            s.writestr(e, neuf if e.filename == CLASSE else donnees, compress_type=e.compress_type)
    os.replace(tmp, chemin)
    return "corrigé (original gardé : %s)" % os.path.basename(sauve)

if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    for f in sys.argv[1:]:
        try: print(f, ":", corriger_jar(f))
        except Exception as e: print(f, ": NON CORRIGÉ —", e)
