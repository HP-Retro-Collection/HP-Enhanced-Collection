# Matériel nécessaire

**Français** · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.md)

## L'ordinateur

**Système : Windows 10 ou Windows 11, 64 bits.** Le launcher est mis au point sous Windows 11. Il est conçu pour fonctionner aussi sous Windows 10, mais n'y a pas encore été essayé sur une vraie machine : vos retours sont les bienvenus.

La puissance nécessaire dépend des consoles auxquelles vous voulez jouer.

| Pour jouer à | Processeur | Carte graphique | Mémoire |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobile, DVD bonus | 2 cœurs récents (2016 ou après) | Puce intégrée compatible Direct3D 11 | 8 Go |
| PlayStation 2, GameCube, Wii | 4 cœurs, instructions AVX2 | Carte compatible Vulkan ou Direct3D 12, 4 Go | 16 Go |
| Xbox, Xbox 360, PlayStation 3 | 6 cœurs ou plus | Carte dédiée, niveau NVIDIA GTX 980 Ti ou mieux | 16 Go |

Ce sont des repères, pas des barrières : le launcher ne bloque rien. Ils viennent de nos essais et des exigences publiées par les émulateurs ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). La plupart de nos essais ont eu lieu sur un portable modeste à 2 cœurs, avec une puce graphique intégrée et 12 Go de mémoire : baisser la définition dans l'onglet « Affichage » suffit souvent à retrouver de la fluidité.

- **Espace disque** : environ 5 Go pour le launcher et ses composants. La collection complète occupe environ 300 Go ; elle peut se trouver sur un autre disque.
- **Connexion internet** : nécessaire au premier démarrage, puis pour les bandes-annonces des jeux. Ensuite, tout se joue hors ligne.
- **Écran** : jusqu'à la 4K.

## Vos jeux

| Support | Comment l'installer |
|---|---|
| Jeux PlayStation 1 et PlayStation 2, DVD bonus | Directement depuis un lecteur de CD/DVD, ou depuis une copie |
| Tous les autres jeux | Depuis une copie de votre exemplaire : image disque, ROM ou archive zip, rar ou 7z |

Votre PC n'a pas de lecteur ? Un autre ordinateur du même réseau local peut lire le disque pour lui : Accio dépose sur votre bureau un petit programme à y copier. Il ne fait que lire.

Toutes les versions des jeux consoles, quelle que soit leur zone, sont normalement prises en charge. Les jeux PC absents des bases de référence sont reconnus par leur contenu, et le launcher lit leurs langues sur le disque.

La partie DVD est certifiée pour les éditions originales françaises des DVD bonus, mais pas pour leurs autres localisations.

## Les fichiers système à fournir

Le launcher ne fournit aucun BIOS et n'indique pas où en trouver : ils proviennent de votre propre console.

| Console | Fichier | Nécessaire ? |
|---|---|---|
| PlayStation 1 | fichier scph5500, scph5501 ou scph5502 (.bin) | Indispensable |
| PlayStation 2 | fichier BIOS de votre console (.bin) | Indispensable |
| Xbox | deux fichiers : mcpx_1.0.bin et le BIOS flash (Complex 4627) | Indispensable |
| PlayStation 3 | fichier PS3UPDAT.PUP (site officiel de Sony) | Indispensable ; téléchargeable gratuitement chez [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Aucun fichier n'est demandé pour les autres consoles.

## Manettes

Jeux PC des années 1 à 3 : toutes les manettes sont acceptées. Jeux PC des années 4 à 7 (deux parties) : seules les manettes Xbox (et compatibles Xbox) sont prises en charge.

Vraies manettes GameCube : branchez-les avec un adaptateur USB (de type Mayflash) réglé en mode PC, puis installez-les avec Accio Manettes. Le mode Wii U de l'adaptateur n'est pas pris en charge.

Les jeux de console acceptent toutes les manettes reconnues par Windows. Installez la vôtre avec **Accio Manettes** : le launcher retient ses boutons et s'en sert ensuite dans tous les jeux.

## Wii : Wiimote et Nunchuk

Jeux Wii : uniquement avec de vraies Wiimote (associées par Bluetooth ou par une DolphinBar), avec leur Nunchuk quand le jeu le demande.

Deux façons de les relier :

- par le **Bluetooth** du PC, avec **Accio Wiimote**, qui s'occupe de l'association ;
- par une **Mayflash DolphinBar**. La DolphinBar doit être branchée et réglée sur le mode 4, exclusivement : c'est elle qui communique directement avec Dolphin.

Le pointeur a besoin de deux sources de lumière infrarouge près de l'écran. La DolphinBar contient les siennes ; en Bluetooth direct, ajoutez une barre infrarouge USB, ou deux bougies.

## Xbox 360 : Kinect

Harry Potter pour Kinect (Xbox 360) : une vraie Kinect est indispensable — Kinect Xbox 360 avec son adaptateur secteur, ou Kinect Xbox One / pour Windows avec son adaptateur USB. Une webcam ne peut pas la remplacer.

**Accio Kinect** installe le pilote, une seule fois.

## PlayStation 3 : Wonderbook

Wonderbook (PlayStation 3) : la manette PlayStation Move et la caméra PlayStation Eye peuvent être imitées par la souris et une webcam, mais le vrai matériel est conseillé. Il faut aussi les livres Wonderbook physiques du jeu : la caméra les filme pour faire vivre l'histoire.

- **Accio PlayStation Eye** installe la caméra, une seule fois.
- **Accio Move** associe la manette au Bluetooth du PC. Le câble USB sert à l'associer et à la recharger ; on joue ensuite sans fil.
- Le livre physique reste indispensable : aucun programme ne peut le remplacer.
