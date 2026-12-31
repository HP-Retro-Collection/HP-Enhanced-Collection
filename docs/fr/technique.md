# Documentation technique

**Français** · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.md)

## Vue d'ensemble

Le launcher est une fenêtre Windows native qui affiche son interface avec Microsoft Edge WebView2. Un moteur en Python, embarqué et isolé du reste du PC, tourne derrière elle. Les deux communiquent par un canal privé de Windows : aucun port réseau n'est ouvert, rien n'est accessible depuis l'extérieur.

Au lancement d'un jeu, le moteur :

1. choisit l'émulateur ou le moteur de jeu qui convient ;
2. écrit ses réglages : définition, format d'image, langue, manettes, sauvegardes ;
3. lance le jeu en plein écran, puis surveille sa fermeture pour revenir à l'interface.

| Plate-forme | Programme utilisé | Version |
|---|---|---|
| Windows, années 1 à 3 | Nos moteurs de remplacement | livrés avec le launcher |
| Windows, années 4 à 7 et bonus | Le jeu d'origine | — |
| PlayStation 1 | GooseStation | 0.3, modifié |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, modifié |
| PSP | PPSSPP, dans RetroArch | dernière version |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, modifié |
| GameCube, Wii | Dolphin, dans RetroArch | novembre 2026, modifié |
| Game Boy Color, Game Boy Advance | mGBA, dans RetroArch | dernière version |
| DS | melonDS DS, dans RetroArch | dernière version |
| Mobile (Java) | FreeJ2ME-Plus, dans RetroArch | décembre 2026, modifié |
| DVD bonus | VLC, Ruffle, Shockwave et QuickTime | 3.0.24 pour VLC, modifié |

Les modifications sont décrites dans [Sources des programmes modifiés](sources.md).

## Les moteurs de remplacement des trois premiers jeux Windows

Accio installe le jeu depuis votre copie, puis pose nos moteurs à la place des programmes d'origine. Ceux-ci sont mis de côté, jamais supprimés.

**Rendu.** Un même cœur graphique DirectX 11 sert aux trois jeux. Il parle directement à la carte graphique, sans traducteur intermédiaire. Pour les deux premiers jeux, il est parti du [rendu Direct3D 9 de Chris Dohnal](https://www.cwdohnal.com/utglr/) pour Unreal Tournament, lui-même issu du rendu OpenGL de Daniel Vogel et d'Epic Games ; nous l'avons porté sous DirectX 11 et étendu.

| Amélioration | Ce qu'elle fait | Par défaut |
|---|---|---|
| Éclairage HD | Ombres de lumière 4 fois plus fines | Activée |
| HDR | L'œil s'habitue à la lumière | Activée |
| Éclat | Halo des zones vives | Activée |
| Reflets | Sols polis qui reflètent la scène | Activée |
| Arrondis | Personnages moins anguleux | Activée |
| Ombrage d'ambiance | Coins et creux assombris | Coupée (gourmande) |
| Qualité ultime | Image calculée en double définition | Coupée (gourmande) |

D'autres gains sont permanents : anticrénelage 8×, feuillages et cheveux lissés, ombres du décor adoucies, éclairage en chaque pixel, ombres portées, particules qui se fondent dans le décor, détail maximal à toute distance, tampon de profondeur plus précis.

**Cadence.** Le jeu suit la fréquence de l'écran, sans que sa vitesse change. Le premier jeu découpe son temps en petits pas : les pièges et les énigmes restent justes même sur un PC lent.

**Écran.** Plein écran sans bordure, sur l'écran et à la fréquence de votre choix. Le champ de vision est réellement élargi, l'image n'est ni étirée ni rognée. Les textes du troisième jeu restent lisibles en 4K.

**Défauts d'origine corrigés.**

| Jeu | Défaut | Cause |
|---|---|---|
| Premier | Miss Teigne coincée contre la bibliothèque | Son saut ne dépassait le meuble que d'un cheveu ; dès qu'elle le ratait, elle marchait contre lui sans fin |
| Premier | Dragée ou Chocogrenouille ramassée qui file au loin au lieu de voler vers le haut de l'écran | À l'arrivée, la distance était divisée par un temps restant presque nul |
| Premier et deuxième | Flammes des torches trop rapides ou figées sur un écran rapide | L'âge des flammes, enregistré dans le niveau, est si grand que l'ordinateur arrondissait le temps écoulé entre deux images |
| Deuxième | Magibloc qui ne tombe pas de la cheminée, dans le niveau de Goyle | Arrivé au bord, le bloc butait contre l'arête du sol sur lequel il glissait ; le moteur le prenait pour un mur |
| Deuxième | Compteur de secrets bloqué à 3 sur 4 dans le niveau qui mène à la Chambre | Deux alcôves s'ouvrent au Lumos, mais le marqueur de l'une était désactivé : elle n'était jamais comptée |
| Deuxième | Visée impossible après certaines cinématiques, la caméra restant accrochée | Un réglage de caméra laissé actif par la cinématique ; la visée partait alors toujours du même point |
| Troisième | Compteur de la bibliothèque qui affiche des passages secrets inexistants | Quatre marqueurs du parc, copiés avec le décor de la cinématique d'ouverture, étaient comptés |
| Troisième | Compteur des courses d'hippogriffe mal placé sur un écran large | Sa hauteur était calculée d'après la largeur de l'écran |
| Troisième | Portes de Poudlard qui restent fermées à l'approche de Harry, surtout au-delà de 100 images par seconde | Le moteur annonçait le contact un peu trop tôt ; le vrai contact, venu juste après, était refusé par la porte |

## Jeux pris en charge à titre expérimental

Ces jeux ne sont pas encore déclarés jouables par les émulateurs officiels. Ils fonctionnent avec nos versions modifiées.

| Jeu | État officiel | Dans HP Enhanced Collection |
|---|---|---|
| Année 7, parties 1 et 2 (PlayStation 3) | « Ingame » : le jeu démarre, sans être jugé jouable | Jouables ; la vitesse dépend du PC |
| Wonderbook, les deux livres (PlayStation 3) | « Intro » : le jeu ne dépasse pas l'introduction | Installation, calibrage, caméra et Move fonctionnent |
| Jeu Kinect (Xbox 360) | Kinect non prise en charge | Jouable de bout en bout avec une vraie Kinect |

État relevé dans la liste de compatibilité de RPCS3 de novembre 2026, et pour Xenia dans sa version officielle.

## Les dossiers

| Dossier | Contenu |
|---|---|
| Dossier d'installation | Le launcher, les émulateurs, les jaquettes, les bandes-annonces |
| Dossier de la collection, que vous choisissez | Vos jeux, rangés par plate-forme |
| `Documents\Enhanced Collection Saves` | Toutes les sauvegardes, par plate-forme puis par jeu |

L'installateur crée tous ces dossiers. Désinstaller un jeu avec Répulso ne supprime jamais ses sauvegardes, et désinstaller le launcher ne touche ni à vos jeux ni à vos sauvegardes. Pensez à copier ce dossier avant de changer de PC : il contient toute votre progression.

## Ce que le launcher télécharge

Au premier démarrage, il va chercher chez leurs éditeurs les programmes qu'il n'a pas le droit ou pas de raison de redistribuer. Quand l'éditeur propose une version fixe, l'empreinte SHA-256 du fichier est inscrite dans le launcher et tout fichier différent est refusé.

| Composant | Site | Contrôle |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Empreinte fixe |
| Cœurs mGBA, melonDS DS et PPSSPP, fichiers système de Dolphin | buildbot.libretro.com | Contenu de l'archive |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Empreinte fixe |
| Environnement Java de FreeJ2ME-Plus 1.53 | github.com | Empreinte fixe |
| VLC 3.0.24 | download.videolan.org | Empreinte fixe |
| yt-dlp, Deno | github.com | Empreinte publiée avec le fichier |
| FFmpeg 9.1 | github.com | Empreinte fixe |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Empreinte fixe |
| QuickTime 7.7.9 | apple.com | Empreinte fixe |
| Visual C++ et DirectX 9 | download.microsoft.com | Signature de Microsoft |

Les bandes-annonces des jeux viennent de YouTube et restent sur votre PC ; le launcher ne les redistribue pas.

Shockwave et QuickTime ne servent qu'à la partie PC des DVD bonus. Ils sont extraits dans le dossier du launcher, sans être installés dans Windows : ni votre navigateur, ni vos autres programmes ne les voient.

## Formats acceptés

- **Cartouches** : gba, gbc, gb, nds, ids, dsi
- **Disques** : iso, bin et cue, img et ccd, mdf et mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube et Wii** : iso, gcm, rvz, wia, gcz, wbfs
- **Mobile** : jar
- **Archives** : zip, rar, 7z, y compris en plusieurs volumes
- **Jeux PC sur plusieurs CD** : donnez l'image ou l'archive de n'importe lequel, les autres sont trouvés dans le même dossier

Accio identifie le jeu par son contenu, jamais par son nom de fichier, puis compare son empreinte aux bases Redump, No-Intro, JARchive ou GOG. Une copie de console absente de ces bases peut être acceptée ; elle est alors signalée comme non certifiée.

Un jeu PC absent de ces bases est reconnu par les fichiers que toutes ses éditions ont en commun : cartes, musiques, textures, décors. Accio dit alors s'il est authentifié, quand tous ces fichiers sont d'origine, ou modifié. Les langues sont lues sur le disque lui-même : espagnol, italien, portugais, anglais, français, allemand, néerlandais, danois, suédois, polonais, norvégien ou russe, selon l'édition. Celles que le launcher ne parle pas (tchèque, hongrois, coréen…) sont lues aussi : une édition qui n'en a pas d'autre démarre dans la sienne.

## Mods et packs de textures

Accio analyse l'archive d'un mod avant de l'installer. Il trouve le jeu auquel elle s'adresse, contrôle que rien ne manque et demande votre accord. Les fichiers du jeu d'origine sont conservés : Répulso retire le mod et remet le jeu dans son état précédent. Les programmes d'installation contenus dans les mods ne sont jamais exécutés.

Les mods créés pour les trois premiers jeux Windows fonctionnent dans leur grande majorité : sur 18 mods de la communauté examinés, 16 sont jouables. Les deux autres ont besoin de fichiers venus d'autres mods, absents de leur archive.

## Vie privée

- Aucun compte, aucune publicité, aucune statistique d'utilisation.
- Le launcher n'envoie ni la liste de vos jeux, ni vos sauvegardes, ni aucune information sur votre PC.
- Il ne se connecte à internet que pour les téléchargements décrits plus haut.
- L'agent de lecture des disques ne parle qu'à votre réseau local, et seulement lorsque vous le lancez.
- WebView2 est un composant de Windows : il suit les réglages de confidentialité de votre système.

## Avertissement de Windows au premier lancement

Le programme n'est pas signé par un certificat payant. Windows peut donc afficher « Windows a protégé votre ordinateur ». Avant de continuer, vérifiez que le fichier est le bon : son empreinte SHA-256 figure dans la page de chaque version.

```powershell
Get-FileHash .\nom_du_fichier.exe -Algorithm SHA256
```

Si l'empreinte est différente, ne lancez pas le fichier.

Si elle est identique, trois cas peuvent se présenter.

- **Une fenêtre bleue s'affiche.** Cliquez sur « Informations complémentaires », puis sur « Exécuter quand même ».
- **Le fichier a disparu : l'antivirus l'a mis en quarantaine.** Cela dépend du PC : lors de nos essais, c'est arrivé sur un ordinateur sur deux. Ouvrez « Sécurité Windows », puis « Historique de protection », choisissez le fichier, restaurez-le, puis vérifiez son empreinte. Inutile de couper l'antivirus ou d'exclure un dossier entier. Si le blocage revient, signalez-le-nous avec le nom de la menace affiché.
- **Le « Contrôle intelligent des applications » (Smart App Control) refuse le programme.** Cette protection de Windows 11, active sur certains PC seulement, bloque les programmes non signés qu'elle ne connaît pas, et Microsoft ne prévoit pas d'exception pour un seul programme. Il faudrait la désactiver pour tout le PC, dans « Sécurité Windows », « Contrôle des applications et du navigateur ». Réfléchissez-y avant : selon la version de Windows, la réactiver peut demander de réinitialiser le PC. Si vous tenez à cette protection, gardez-la et installez le launcher sur un autre ordinateur.

## Limites connues

- Toutes les versions des jeux consoles, quelle que soit leur zone, sont normalement prises en charge. Les jeux PC absents des bases de référence sont reconnus par leur contenu, et le launcher lit leurs langues sur le disque.
- La partie DVD est certifiée pour les éditions originales françaises des DVD bonus, mais pas pour leurs autres localisations.
- Les liens vers les anciens sites internet sont coupés. Les démos des jeux vidéo de l'époque ne se lancent pas : ces jeux se trouvent en version intégrale dans la collection.
- Pour Harry Potter et la Chambre des secrets sur Windows, la version 64 bits de MetallicaFan212 et tous les mods qui lui sont associés ne sont malheureusement pas encore pris en charge : la volonté est là, mais l'absence de son code source rend la tâche techniquement compliquée.
- Xbox, Xbox 360 et PlayStation 3 : le résultat dépend de la puissance de votre PC (processeur, carte graphique, mémoire). Ce sont les consoles les plus exigeantes à émuler.
- Wonderbook : le livre physique est indispensable, la caméra devant le reconnaître. Nos essais vont jusqu'au moment où le jeu demande ce livre ; nous n'avons pas encore pu vérifier la suite.
- Les jeux PC des années 4 à 7 n'acceptent que les manettes Xbox et compatibles : c'est une limite des jeux eux-mêmes.
