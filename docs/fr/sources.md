# Sources des programmes modifiés

**Français** · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.md)

Nous livrons notre propre version de sept logiciels libres. Pour chacun, cette page donne la version d'origine exacte, nos modifications, la licence et la façon de refaire le programme.

Vous trouverez :

- dans le dossier [`sources`](../../sources) : nos correctifs et nos scripts de construction ;
- dans la page [Versions](../../../../releases) : les **sources complètes**, déjà corrigées, une archive par programme.

Nos ajouts sont signalés par le mot `HPEC` dans le code. Les commentaires sont en français. Aucune modification n'est propre à un jeu, sauf mention contraire : chacune corrige un comportement général.

**Ces versions n'engagent pas les projets d'origine.** Si un jeu pose problème dans HP Enhanced Collection, signalez-le ici et non chez eux.

| Programme | Version d'origine | Licence | Dossier |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD à 3 clauses | [`xenia`](../../sources/xenia) |
| Cœur Dolphin de RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 ou ultérieure | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT ou Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Module DVD de VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 et libdvdcss 1.4.3 | GPL v2 ou ultérieure | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Modifié du 30 novembre au 10 décembre 2026.

- **Packs de textures HD** : recherche des images de remplacement beaucoup plus rapide, pages déjà composées gardées en mémoire, grands fonds préparés au démarrage, autres palettes d'une même image décodées en tâche de fond. Les gels de plusieurs secondes disparaissent.
- **Couleurs vraies** : les effets qui redessinent l'image précédente gardent la précision de la console. Le ramassage d'un objet ne laisse plus de traînée à l'écran.
- **Transparence** : un pixel HD opaque conserve le réglage de semi-transparence du jeu.
- **Lecteur CD** : toujours à la vitesse de la vraie console. La lecture accélérée pouvait bloquer une cinématique.
- **Manettes et clavier** : un appui très bref n'est plus perdu ; chaque appui reste visible au moins quatre images de la console.
- **Affichage** : une seule image d'avance chez le pilote graphique, pour réduire le délai entre la manette et l'écran.
- **Message de compatibilité** masqué au démarrage quand les messages sont désactivés.

**Reconstruire** : Visual Studio 2022 et Qt 6.12.0. Lancez `construire_deps_allege.bat`, puis `construire_deps_fin.bat`, puis compilez `duckstation.sln` (projet `duckstation-qt`, configuration `ReleaseLTCG`, plate-forme `x64`).

## RPCS3 (PlayStation 3)

Modifié du 4 au 19 décembre 2026. Chaque correction peut être coupée par la variable d'environnement indiquée, pour retrouver le comportement d'origine.

- **Horloge du jeu suspendue pendant les compilations** : sur un PC modeste, les jeux croyaient la console bloquée et s'arrêtaient (`HPEC_GEL_HORLOGE=0`).
- **Son** : réserve adaptée à la vitesse du PC et fil prioritaire (`HPEC_SON_DABORD=0`) ; mémoire gardée jusqu'à la fin du jeu, contre les blocages à la fermeture (`HPEC_FERMETURE_SON=0`).
- **Échanges entre processeurs** : ordre des messages fidèle à la console (`HPEC_BOITE_SYNC=0`) et mise en sommeil des processeurs SPU en attente (`HPEC_SOMMEIL_BOITE=0`).
- **Fermeture** : plus de blocage de l'émulateur en quittant un jeu.
- **Réseau** : quand le réseau de la console est coupé, plus aucun port n'est ouvert vers l'extérieur.
- **Souris** : verrous manquants ajoutés, contre un plantage.
- **Enregistrement vidéo par le jeu** : la durée enregistrée est correcte.
- **PlayStation Eye** : pont USB de la caméra imité (`HPEC_OV534=0`), caméra virtuelle sans webcam (`HPEC_CAMERA_VIRTUELLE=0`), et vraie caméra lue directement par WinUSB, le pilote générique de Microsoft.
- **PlayStation Move** : manette virtuelle pilotée à la souris, avec sa sphère lumineuse incrustée dans l'image (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), et vraies Move reliées en Bluetooth.
- **Outils de diagnostic** coupés par défaut (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), ainsi qu'un livre Wonderbook virtuel expérimental (`HPEC_LIVRE=1`).

La lecture de la PlayStation Eye reprend les séquences du pilote `ov534` de Linux (GPL v2 ou ultérieure : Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Le protocole des Move vient de PS Move API (BSD à 2 clauses : Thomas Perl et contributeurs).

**Reconstruire** : Visual Studio 2022, Qt 6.12.1 avec Qt Multimedia, en-têtes Vulkan 1.4.341. Adaptez le chemin `RACINE` en tête des scripts, lancez `construire_llvm.bat` une fois, puis `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 et Kinect)

Modifié du 2 au 7 décembre 2026.

- **Jeux Kinect** : mémoire physique placée comme sur la console, avatars absents correctement signalés, moteur d'inclinaison de la caméra commandé pour de vrai, bouton de calibrage, position réelle des fichiers du disque.
- **Cartes graphiques modestes** : une écriture Direct3D 12 que certaines cartes refusent n'est plus employée.
- **Langue et pays** de la console réglables (`--user_language`, `--user_country`).
- **Sémaphores** : les fils en attente sont réveillés comme sur la console (`hpec_reveil_apres_liberation`).
- **Clavier** : activé par défaut ; il peut prendre la place d'un joueur à côté des manettes (`hpec_place_du_clavier`).
- **Préparation des graphismes** : gardée sur le disque d'un lancement à l'autre (`hpec_cache_pso`), avec un écran de progression. Un jeu qui demandait 20 minutes de préparation à chaque lancement n'en demande plus après le premier.
- **Outils de diagnostic** coupés par défaut.

Le placement de la mémoire suit les mesures publiées par dcwestra dans xenia-edge (BSD).

**Reconstruire** : Visual Studio 2022, CMake, Ninja et le SDK Vulkan. Lancez `py xb_maison.py build --config=release` depuis le dossier qui contient `source`, puis `tools\kinect_runtime\build.ps1` pour la partie Kinect.

## Cœur Dolphin de RetroArch (GameCube et Wii)

Modifié le 3 décembre 2026.

- **Reconnexion d'une Wiimote** : quand un jeu lâche une manette puis l'attend de nouveau, un appui sur un bouton la reprend.
- **Extinction d'une Wiimote** : elle ne fait plus planter l'émulateur.

**Reconstruire** : MSYS2 (mingw64) avec GCC, CMake et Ninja. Lancez `construire.ps1 -Configurer -LTO`, puis `construire.ps1 -LTO`.

## Ruffle (parties Flash des DVD bonus)

Modifié le 22 novembre 2026.

- **Clic sur un champ de texte incliné** : le test porte sur le vrai rectangle du champ, comme dans Flash Player. Auparavant, le champ débordait et volait les clics des boutons voisins.

**Reconstruire** : Rust stable avec la cible `wasm32-unknown-unknown`, Node.js 24, binaryen 129 et wasm-bindgen 0.2.127. Lancez `construire.sh`.

## Module DVD de VLC

Modifié du 22 novembre au 19 décembre 2026. Un seul fichier de VLC est remplacé : `libdvdnav_plugin.dll`.

- **Boutons** : surlignés aussi en dehors des menus, là où se trouvent les jeux des DVD bonus.
- **Pistes** : le son et les sous-images choisis par le disque sont respectés ; les pistes masquées n'affichent que leurs images forcées.
- **Enchaînements** : les vidéos vont jusqu'à leur dernière image, et les ruptures d'horloge entre deux scènes ne provoquent plus de coupure.
- **Écrans fixes** : une scène composée d'une seule image suivie de musique s'affiche aussitôt.
- **Télécommande** : les flèches déplacent la sélection sans avancer ni reculer la vidéo ; « Retour » ramène au dernier menu.
- **Lecture directe** d'une image de disque, avec corrections appliquées en mémoire (variable `HPEC_CORRECTIFS`) : le disque d'origine n'est jamais modifié.

**Reconstruire** : llvm-mingw 20261117 (variante msvcrt). Lancez `batir_module.ps1`.

## FreeJ2ME-Plus (jeux mobiles Java)

Modifié les 28 novembre et 20 décembre 2026.

- **Générateur de sons du téléphone** (`device://tone`) : relié à son lecteur. Auparavant, le Prisonnier d'Azkaban restait bloqué sur son écran de chargement.
- **Espaces dans les chemins** : le cœur lance Java avec des paramètres entre guillemets. Auparavant, un dossier comme `Program Files` donnait « Unable to access jarfile ».

**Reconstruire** : appliquez `correctif.patch`, puis lancez `ant` (Apache Ant et un JDK 8) pour le programme Java, et `make` dans `src/libretro` (MinGW-w64) pour le cœur RetroArch. Les fichiers livrés sont les fichiers officiels, corrigés par `correctif_freej2me.py` et `correctif_coeur.py`.

## Nos propres outils

Ces programmes sont les nôtres. Ils accompagnent le launcher et sont publiés sous licence GPL v2 ou ultérieure, avec leurs scripts de construction.

| Outil | Rôle |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Copie un DVD bonus et prépare ses contenus PC. Contient libdvdcss 1.4.3, non modifiée. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Lit un disque sur un autre PC et l'envoie par le réseau local, en lecture seule. Contient libdvdcss 1.4.3, non modifiée. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Affiche la partie PC des DVD bonus : pages d'origine, Shockwave, QuickTime et commande vocale. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Affiche les pages Flash et la vidéo des DVD bonus. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Associe en Bluetooth les manettes, les Wiimote et les PlayStation Move, d'après Dolphin et PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Lie la Kinect et la PlayStation Eye à WinUSB, le pilote générique de Microsoft, et lit l'état des manettes Bluetooth. |
| [`compat_pc`](../../sources/outils/compat_pc) | Fait fonctionner les jeux PC d'époque sur un Windows actuel. |
| [`rar3`](../../sources/outils/rar3) | Décompresse les archives RAR de version 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Contrôle l'empreinte d'une image de jeu PlayStation 3. |
| [`freej2me`](../../sources/outils/freej2me) | Corrige FreeJ2ME-Plus : un jeu restait bloqué au chargement. |

## Programmes livrés sans modification

Python, NumPy, Pillow, 7-Zip, Qt, LLVM et SDL sont livrés tels quels, sous leurs propres licences. Les adresses de leurs sources figurent dans le launcher, sous **Hominum Revelio**. Les autres émulateurs sont téléchargés chez leurs éditeurs et ne sont pas redistribués.
