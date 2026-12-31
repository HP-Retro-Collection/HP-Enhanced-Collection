# Broncode van de aangepaste programma's

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · **Nederlands** · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.nl.md)

Wij leveren onze eigen versie van zeven vrije programma's. Voor elk ervan geeft deze pagina de exacte oorspronkelijke versie, onze wijzigingen, de licentie en de manier om het programma opnieuw te bouwen.

U vindt:

- in de map [`sources`](../../sources): onze patches en onze bouwscripts;
- op de pagina [Versies](../../../../releases): de **volledige broncode**, al gepatcht, één archief per programma.

Onze toevoegingen zijn in de code gemarkeerd met het woord `HPEC`. De commentaren zijn in het Frans. Geen enkele wijziging geldt voor één spel, tenzij anders vermeld: elke wijziging verbetert een algemeen gedrag.

**Deze versies binden de oorspronkelijke projecten niet.** Geeft een spel problemen in HP Enhanced Collection, meld het dan hier en niet bij hen.

| Programma | Oorspronkelijke versie | Licentie | Map |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD met 3 clausules | [`xenia`](../../sources/xenia) |
| Dolphin-core van RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 of later | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT of Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Dvd-module van VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 en libdvdcss 1.4.3 | GPL v2 of later | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Aangepast van 30 november tot 10 december 2026.

- **HD-texturepacks**: vervangende beelden worden veel sneller gevonden, al samengestelde pagina's blijven in het geheugen, grote achtergronden worden bij de start voorbereid, andere paletten van hetzelfde beeld worden op de achtergrond gedecodeerd. De haperingen van enkele seconden verdwijnen.
- **Echte kleuren**: effecten die het vorige beeld opnieuw tekenen, behouden de nauwkeurigheid van de console. Een voorwerp oprapen laat geen spoor meer achter op het scherm.
- **Doorzichtigheid**: een ondoorzichtige HD-pixel behoudt de halfdoorzichtigheid die het spel heeft ingesteld.
- **Cd-station**: altijd op de snelheid van de echte console. Versneld lezen kon een filmpje blokkeren.
- **Controllers en toetsenbord**: een heel korte druk gaat niet meer verloren; elke druk blijft minstens vier beelden van de console zichtbaar.
- **Weergave**: slechts één beeld vooruit bij de grafische driver, om de vertraging tussen controller en scherm te beperken.
- **Compatibiliteitsmelding** verborgen bij de start als de meldingen uitgeschakeld zijn.

**Opnieuw bouwen**: Visual Studio 2022 en Qt 6.12.0. Start `construire_deps_allege.bat`, daarna `construire_deps_fin.bat`, en compileer dan `duckstation.sln` (project `duckstation-qt`, configuratie `ReleaseLTCG`, platform `x64`).

## RPCS3 (PlayStation 3)

Aangepast van 4 tot 19 december 2026. Elke verbetering kan met de vermelde omgevingsvariabele worden uitgeschakeld, om het oorspronkelijke gedrag terug te krijgen.

- **Klok van het spel gepauzeerd tijdens het compileren**: op een bescheiden pc dachten de spellen dat de console vastzat en stopten ze (`HPEC_GEL_HORLOGE=0`).
- **Geluid**: reserve aangepast aan de snelheid van de pc en een thread met voorrang (`HPEC_SON_DABORD=0`); geheugen bewaard tot het einde van het spel, tegen vastlopen bij het afsluiten (`HPEC_FERMETURE_SON=0`).
- **Uitwisseling tussen processors**: volgorde van de berichten zoals op de console (`HPEC_BOITE_SYNC=0`) en wachtende SPU-processors in slaapstand (`HPEC_SOMMEIL_BOITE=0`).
- **Afsluiten**: de emulator loopt niet meer vast bij het verlaten van een spel.
- **Netwerk**: als het netwerk van de console uitstaat, wordt geen enkele poort meer naar buiten geopend.
- **Muis**: ontbrekende vergrendelingen toegevoegd, tegen een crash.
- **Video-opname door het spel**: de opgenomen duur klopt.
- **PlayStation Eye**: USB-brug van de camera nagebootst (`HPEC_OV534=0`), virtuele camera zonder webcam (`HPEC_CAMERA_VIRTUELLE=0`), en echte camera rechtstreeks gelezen via WinUSB, de generieke driver van Microsoft.
- **PlayStation Move**: virtuele controller bediend met de muis, met zijn lichtbol in het beeld verwerkt (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), en echte Moves verbonden via Bluetooth.
- **Diagnosehulpmiddelen** standaard uitgeschakeld (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), net als een experimenteel virtueel Wonderbook-boek (`HPEC_LIVRE=1`).

Het lezen van de PlayStation Eye neemt de reeksen over van de `ov534`-driver van Linux (GPL v2 of later: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Het protocol van de Moves komt van PS Move API (BSD met 2 clausules: Thomas Perl en medewerkers).

**Opnieuw bouwen**: Visual Studio 2022, Qt 6.12.1 met Qt Multimedia, Vulkan-headers 1.4.341. Pas het pad `RACINE` bovenaan de scripts aan, start één keer `construire_llvm.bat` en daarna `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 en Kinect)

Aangepast van 2 tot 7 december 2026.

- **Kinect-spellen**: fysiek geheugen geplaatst zoals op de console, ontbrekende avatars correct gemeld, kantelmotor van de camera echt aangestuurd, kalibratieknop, werkelijke positie van de bestanden op de schijf.
- **Bescheiden grafische kaarten**: een Direct3D 12-schrijfbewerking die sommige kaarten weigeren, wordt niet meer gebruikt.
- **Taal en land** van de console instelbaar (`--user_language`, `--user_country`).
- **Semaforen**: wachtende threads worden gewekt zoals op de console (`hpec_reveil_apres_liberation`).
- **Toetsenbord**: standaard actief; het kan naast de controllers de plaats van een speler innemen (`hpec_place_du_clavier`).
- **Voorbereiding van de graphics**: van de ene start tot de andere op de schijf bewaard (`hpec_cache_pso`), met een voortgangsscherm. Een spel dat bij elke start 20 minuten voorbereiding vroeg, heeft die na de eerste keer niet meer nodig.
- **Diagnosehulpmiddelen** standaard uitgeschakeld.

De plaatsing van het geheugen volgt de metingen die dcwestra in xenia-edge heeft gepubliceerd (BSD).

**Opnieuw bouwen**: Visual Studio 2022, CMake, Ninja en de Vulkan SDK. Start `py xb_maison.py build --config=release` vanuit de map die `source` bevat, en daarna `tools\kinect_runtime\build.ps1` voor het Kinect-gedeelte.

## Dolphin-core van RetroArch (GameCube en Wii)

Aangepast op 3 december 2026.

- **Een Wiimote opnieuw verbinden**: als een spel een controller loslaat en er daarna weer op wacht, haalt een druk op een knop hem terug.
- **Een Wiimote uitschakelen**: dit laat de emulator niet meer crashen.

**Opnieuw bouwen**: MSYS2 (mingw64) met GCC, CMake en Ninja. Start `construire.ps1 -Configurer -LTO` en daarna `construire.ps1 -LTO`.

## Ruffle (Flash-gedeelten van de bonus-dvd's)

Aangepast op 22 november 2026.

- **Klikken op een schuin tekstveld**: de test gebruikt de echte rechthoek van het veld, zoals in Flash Player. Vroeger stak het veld uit en pikte het de klikken van naburige knoppen in.

**Opnieuw bouwen**: stabiele Rust met het doel `wasm32-unknown-unknown`, Node.js 24, binaryen 129 en wasm-bindgen 0.2.127. Start `construire.sh`.

## Dvd-module van VLC

Aangepast van 22 november tot 19 december 2026. Slechts één bestand van VLC wordt vervangen: `libdvdnav_plugin.dll`.

- **Knoppen**: ook buiten de menu's gemarkeerd, waar de spellen van de bonus-dvd's zitten.
- **Sporen**: het geluid en de subbeelden die de schijf kiest, worden gerespecteerd; verborgen sporen tonen alleen hun geforceerde beelden.
- **Overgangen**: video's lopen tot hun laatste beeld, en kloksprongen tussen twee scènes veroorzaken geen onderbreking meer.
- **Stilstaande schermen**: een scène van één beeld met daarna muziek verschijnt meteen.
- **Afstandsbediening**: de pijlen verplaatsen de selectie zonder de video vooruit of achteruit te spoelen; “Terug” keert terug naar het laatste menu.
- **Rechtstreeks lezen** van een schijfkopie, met verbeteringen die in het geheugen worden toegepast (variabele `HPEC_CORRECTIFS`): de originele schijf wordt nooit gewijzigd.

**Opnieuw bouwen**: llvm-mingw 20261117 (variant msvcrt). Start `batir_module.ps1`.

## FreeJ2ME-Plus (mobiele Java-spellen)

Aangepast op 28 november en 20 december 2026.

- **Toongenerator van de telefoon** (`device://tone`): verbonden met zijn speler. Vroeger bleef de Gevangene van Azkaban op het laadscherm steken.
- **Spaties in paden**: de core start Java met parameters tussen aanhalingstekens. Vroeger gaf een map als `Program Files` de melding “Unable to access jarfile”.

**Opnieuw bouwen**: pas `correctif.patch` toe, start daarna `ant` (Apache Ant en een JDK 8) voor het Java-programma en `make` in `src/libretro` (MinGW-w64) voor de RetroArch-core. De geleverde bestanden zijn de officiële bestanden, verbeterd door `correctif_freej2me.py` en `correctif_coeur.py`.

## Onze eigen hulpprogramma's

Deze programma's zijn van ons. Ze horen bij de launcher en worden gepubliceerd onder de licentie GPL v2 of later, met hun bouwscripts.

| Hulpprogramma | Functie |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopieert een bonus-dvd en bereidt de pc-inhoud ervan voor. Bevat libdvdcss 1.4.3, ongewijzigd. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Leest een schijf op een andere pc en stuurt ze via het lokale netwerk, alleen-lezen. Bevat libdvdcss 1.4.3, ongewijzigd. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Toont het pc-gedeelte van de bonus-dvd's: originele pagina's, Shockwave, QuickTime en spraakbesturing. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Toont de Flash-pagina's en de video van de bonus-dvd's. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Koppelt controllers, Wiimotes en PlayStation Moves via Bluetooth, op basis van Dolphin en PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Verbindt de Kinect en de PlayStation Eye met WinUSB, de generieke driver van Microsoft, en leest de toestand van Bluetooth-controllers. |
| [`compat_pc`](../../sources/outils/compat_pc) | Laat de pc-spellen van toen werken op een hedendaagse Windows. |
| [`rar3`](../../sources/outils/rar3) | Pakt RAR-archieven van versie 3 uit. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Controleert de vingerafdruk van een PlayStation 3-schijfkopie. |
| [`freej2me`](../../sources/outils/freej2me) | Verbetert FreeJ2ME-Plus: een spel bleef bij het laden steken. |

## Ongewijzigd geleverde programma's

Python, NumPy, Pillow, 7-Zip, Qt, LLVM en SDL worden ongewijzigd geleverd, onder hun eigen licenties. De adressen van hun broncode staan in de launcher, onder **Homenum Revelio**. De andere emulators worden bij hun uitgevers gedownload en niet verder verspreid.
