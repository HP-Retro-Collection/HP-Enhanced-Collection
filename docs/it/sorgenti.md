# Sorgenti dei programmi modificati

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · **Italiano** · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.it.md)

Forniamo una nostra versione di sette programmi liberi. Per ciascuno, questa pagina indica la versione originale esatta, le nostre modifiche, la licenza e il modo di ricostruire il programma.

Troverà:

- nella cartella [`sources`](../../sources): le nostre correzioni e i nostri script di costruzione;
- nella pagina [Versioni](../../../../releases): i **sorgenti completi**, già corretti, un archivio per programma.

Le nostre aggiunte sono contrassegnate dalla parola `HPEC` nel codice. I commenti sono in francese. Salvo indicazione contraria, nessuna modifica è specifica di un gioco: ciascuna corregge un comportamento generale.

**Queste versioni non impegnano i progetti originali.** Se un gioco dà problemi in HP Enhanced Collection, lo segnali qui e non a loro.

| Programma | Versione originale | Licenza | Cartella |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD a 3 clausole | [`xenia`](../../sources/xenia) |
| Core Dolphin di RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 o successiva | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT o Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Modulo DVD di VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 e libdvdcss 1.4.3 | GPL v2 o successiva | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Modificato dal 30 novembre al 10 dicembre 2026.

- **Pacchetti di texture HD**: ricerca molto più rapida delle immagini sostitutive, pagine già composte conservate in memoria, grandi sfondi preparati all'avvio, altre tavolozze della stessa immagine decodificate in background. I blocchi di diversi secondi scompaiono.
- **Colori reali**: gli effetti che ridisegnano l'immagine precedente mantengono la precisione della console. Raccogliere un oggetto non lascia più scie sullo schermo.
- **Trasparenza**: un pixel HD opaco conserva l'impostazione di semitrasparenza del gioco.
- **Lettore CD**: sempre alla velocità della vera console. La lettura accelerata poteva bloccare una sequenza filmata.
- **Controller e tastiera**: una pressione brevissima non va più persa; ogni pressione resta visibile per almeno quattro fotogrammi della console.
- **Visualizzazione**: un solo fotogramma in attesa nel driver grafico, per ridurre il ritardo tra controller e schermo.
- **Messaggio di compatibilità** nascosto all'avvio quando i messaggi sono disattivati.

**Ricostruire**: Visual Studio 2022 e Qt 6.12.0. Avvii `construire_deps_allege.bat`, poi `construire_deps_fin.bat`, poi compili `duckstation.sln` (progetto `duckstation-qt`, configurazione `ReleaseLTCG`, piattaforma `x64`).

## RPCS3 (PlayStation 3)

Modificato dal 4 al 19 dicembre 2026. Ogni correzione può essere disattivata con la variabile d'ambiente indicata, per ritrovare il comportamento originale.

- **Orologio del gioco sospeso durante le compilazioni**: su un PC modesto i giochi credevano la console bloccata e si fermavano (`HPEC_GEL_HORLOGE=0`).
- **Audio**: riserva adattata alla velocità del PC e thread prioritario (`HPEC_SON_DABORD=0`); memoria conservata fino alla fine del gioco, contro i blocchi alla chiusura (`HPEC_FERMETURE_SON=0`).
- **Scambi tra processori**: ordine dei messaggi fedele alla console (`HPEC_BOITE_SYNC=0`) e sospensione dei processori SPU in attesa (`HPEC_SOMMEIL_BOITE=0`).
- **Chiusura**: l'emulatore non si blocca più uscendo da un gioco.
- **Rete**: quando la rete della console è disattivata, nessuna porta resta aperta verso l'esterno.
- **Mouse**: aggiunti i blocchi di sincronizzazione mancanti, contro un arresto anomalo.
- **Registrazione video da parte del gioco**: la durata registrata è corretta.
- **PlayStation Eye**: ponte USB della videocamera imitato (`HPEC_OV534=0`), videocamera virtuale in assenza di webcam (`HPEC_CAMERA_VIRTUELLE=0`) e videocamera reale letta direttamente tramite WinUSB, il driver generico di Microsoft.
- **PlayStation Move**: controller virtuale guidato dal mouse, con la sfera luminosa inserita nell'immagine (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), e veri Move collegati in Bluetooth.
- **Strumenti di diagnostica** disattivati per impostazione predefinita (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), così come un libro Wonderbook virtuale sperimentale (`HPEC_LIVRE=1`).

La lettura della PlayStation Eye riprende le sequenze del driver `ov534` di Linux (GPL v2 o successiva: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Il protocollo dei Move proviene da PS Move API (BSD a 2 clausole: Thomas Perl e collaboratori).

**Ricostruire**: Visual Studio 2022, Qt 6.12.1 con Qt Multimedia, intestazioni Vulkan 1.4.341. Adatti il percorso `RACINE` all'inizio degli script, avvii `construire_llvm.bat` una volta, poi `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 e Kinect)

Modificato dal 2 al 7 dicembre 2026.

- **Giochi Kinect**: memoria fisica disposta come sulla console, avatar mancanti segnalati correttamente, motore di inclinazione della videocamera comandato davvero, pulsante di calibrazione, posizione reale dei file del disco.
- **Schede grafiche modeste**: una scrittura Direct3D 12 che alcune schede rifiutano non viene più usata.
- **Lingua e paese** della console regolabili (`--user_language`, `--user_country`).
- **Semafori**: i thread in attesa vengono risvegliati come sulla console (`hpec_reveil_apres_liberation`).
- **Tastiera**: attiva per impostazione predefinita; può prendere il posto di un giocatore accanto ai controller (`hpec_place_du_clavier`).
- **Preparazione della grafica**: conservata su disco da un avvio all'altro (`hpec_cache_pso`), con una schermata di avanzamento. Un gioco che richiedeva 20 minuti di preparazione a ogni avvio non ne richiede più dopo il primo.
- **Strumenti di diagnostica** disattivati per impostazione predefinita.

La disposizione della memoria segue le misure pubblicate da dcwestra in xenia-edge (BSD).

**Ricostruire**: Visual Studio 2022, CMake, Ninja e l'SDK Vulkan. Avvii `py xb_maison.py build --config=release` dalla cartella che contiene `source`, poi `tools\kinect_runtime\build.ps1` per la parte Kinect.

## Core Dolphin di RetroArch (GameCube e Wii)

Modificato il 3 dicembre 2026.

- **Riconnessione di un Wiimote**: quando un gioco lascia un controller e poi lo attende di nuovo, basta premere un pulsante per riprenderlo.
- **Spegnimento di un Wiimote**: non provoca più l'arresto anomalo dell'emulatore.

**Ricostruire**: MSYS2 (mingw64) con GCC, CMake e Ninja. Avvii `construire.ps1 -Configurer -LTO`, poi `construire.ps1 -LTO`.

## Ruffle (contenuti Flash dei DVD bonus)

Modificato il 22 novembre 2026.

- **Clic su un campo di testo inclinato**: il controllo usa il vero rettangolo del campo, come in Flash Player. Prima il campo debordava e rubava i clic dei pulsanti vicini.

**Ricostruire**: Rust stabile con la destinazione `wasm32-unknown-unknown`, Node.js 24, binaryen 129 e wasm-bindgen 0.2.127. Avvii `construire.sh`.

## Modulo DVD di VLC

Modificato dal 22 novembre al 19 dicembre 2026. Viene sostituito un solo file di VLC: `libdvdnav_plugin.dll`.

- **Pulsanti**: evidenziati anche fuori dai menu, dove si trovano i giochi dei DVD bonus.
- **Tracce**: l'audio e le sottoimmagini scelti dal disco vengono rispettati; le tracce nascoste mostrano solo le immagini forzate.
- **Passaggi**: i video arrivano fino all'ultimo fotogramma e le interruzioni d'orologio tra due scene non provocano più tagli.
- **Schermate fisse**: una scena fatta di una sola immagine seguita da musica compare subito.
- **Telecomando**: le frecce spostano la selezione senza avanzare né arretrare nel video; «Indietro» riporta all'ultimo menu.
- **Lettura diretta** di un'immagine del disco, con correzioni applicate in memoria (variabile `HPEC_CORRECTIFS`): il disco originale non viene mai modificato.

**Ricostruire**: llvm-mingw 20261117 (variante msvcrt). Avvii `batir_module.ps1`.

## FreeJ2ME-Plus (giochi Java per cellulare)

Modificato il 28 novembre e il 20 dicembre 2026.

- **Generatore di suoni del telefono** (`device://tone`): collegato al suo lettore. Prima, Il prigioniero di Azkaban restava bloccato sulla schermata di caricamento.
- **Spazi nei percorsi**: il core avvia Java con i parametri tra virgolette. Prima, una cartella come `Program Files` dava «Unable to access jarfile».

**Ricostruire**: applichi `correctif.patch`, poi avvii `ant` (Apache Ant e un JDK 8) per il programma Java e `make` in `src/libretro` (MinGW-w64) per il core RetroArch. I file forniti sono quelli ufficiali, corretti da `correctif_freej2me.py` e `correctif_coeur.py`.

## I nostri strumenti

Questi programmi sono nostri. Accompagnano il launcher e sono pubblicati con licenza GPL v2 o successiva, insieme ai loro script di costruzione.

| Strumento | Ruolo |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Copia un DVD bonus e ne prepara i contenuti per PC. Contiene libdvdcss 1.4.3, non modificata. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Legge un disco su un altro PC e lo invia tramite la rete locale, in sola lettura. Contiene libdvdcss 1.4.3, non modificata. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Mostra i contenuti per PC dei DVD bonus: pagine originali, Shockwave, QuickTime e comandi vocali. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Mostra le pagine Flash e il video dei DVD bonus. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Associa in Bluetooth i controller, i Wiimote e i PlayStation Move, sulla base di Dolphin e PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Collega Kinect e PlayStation Eye a WinUSB, il driver generico di Microsoft, e legge lo stato dei controller Bluetooth. |
| [`compat_pc`](../../sources/outils/compat_pc) | Fa funzionare i giochi PC dell'epoca su un Windows attuale. |
| [`rar3`](../../sources/outils/rar3) | Decomprime gli archivi RAR versione 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Controlla l'impronta di un'immagine di gioco PlayStation 3. |
| [`freej2me`](../../sources/outils/freej2me) | Corregge FreeJ2ME-Plus: un gioco restava bloccato durante il caricamento. |

## Programmi forniti senza modifiche

Python, NumPy, Pillow, 7-Zip, Qt, LLVM e SDL sono forniti così come sono, con le rispettive licenze. Gli indirizzi dei loro sorgenti si trovano nel launcher, sotto **Homenum Revelio**. Gli altri emulatori vengono scaricati dai rispettivi editori e non sono ridistribuiti.
