# -*- coding: utf-8 -*-
"""LANCEUR DE xenia-build.py POUR NOTRE XENIA KINECT (HP Enhanced Collection, 2026-12-02).

Python 3.14 sous Windows ne trouve plus un programme désigné par un chemin RELATIF à barres « / » donné en une seule
chaîne (« tools/vswhere/vswhere.exe -latest … » → WinError 2, MESURÉ ; avec des « \\ », ou en liste, ça marche). Le
script de Xenia appelle ainsi vswhere, premake… Ce lanceur corrige à la volée le PREMIER mot des commandes données en
chaîne (barres « / » → « \\ ») sans toucher au script d'origine, puis l'exécute avec les mêmes arguments.

usage : py xb_maison.py <commande de xenia-build.py> [options]   (depuis n'importe où)"""
import os, runpy, subprocess, sys

SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "source")
_init = subprocess.Popen.__init__


def _init_corrige(self, args, *a, **k):
    if isinstance(args, str) and not k.get("shell"):
        tete, sep, reste = args.partition(" ")
        if "/" in tete and not tete.startswith(("/", "\"")):
            args = tete.replace("/", "\\") + sep + reste
    return _init(self, args, *a, **k)


subprocess.Popen.__init__ = _init_corrige
os.chdir(SOURCE)
sys.argv = [os.path.join(SOURCE, "xenia-build.py")] + sys.argv[1:]
runpy.run_path(sys.argv[0], run_name="__main__")
