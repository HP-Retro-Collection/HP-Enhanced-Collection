# Kildekoden til de endrede programmene

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · **Norsk** · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.no.md)

Vi leverer vår egen versjon av sju frie programmer. For hvert av dem oppgir denne siden den nøyaktige originalversjonen, endringene våre, lisensen og hvordan programmet bygges på nytt.

Her finner du:

- i mappen [`sources`](../../sources): rettelsene og byggeskriptene våre;
- på siden [Versjoner](../../../../releases): **den fullstendige kildekoden**, ferdig rettet, ett arkiv per program.

Tilleggene våre er merket med ordet `HPEC` i koden. Kommentarene er på fransk. Ingen endring gjelder et enkelt spill hvis ikke noe annet er oppgitt: Hver av dem retter en generell oppførsel.

**Originalprosjektene har ikke ansvar for disse versjonene.** Hvis et spill skaper problemer i HP Enhanced Collection, meld fra om det her og ikke hos dem.

| Program | Originalversjon | Lisens | Mappe |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD med 3 klausuler | [`xenia`](../../sources/xenia) |
| Dolphin-kjernen til RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 eller nyere | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT eller Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| DVD-modulen til VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 og libdvdcss 1.4.3 | GPL v2 eller nyere | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Endret fra 30. november til 10. desember 2026.

- **HD-teksturpakker**: langt raskere søk etter erstatningsbilder, sider som allerede er satt sammen, beholdes i minnet, store bakgrunner klargjøres ved oppstart, andre paletter for samme bilde dekodes i bakgrunnen. Frysninger på flere sekunder forsvinner.
- **Ekte farger**: Effekter som tegner det forrige bildet på nytt, beholder presisjonen til konsollen. Når en gjenstand plukkes opp, etterlater den ikke lenger noe spor på skjermen.
- **Gjennomsiktighet**: En ugjennomsiktig HD-piksel beholder spillets innstilling for halvgjennomsiktighet.
- **CD-stasjon**: alltid samme hastighet som på den ekte konsollen. Hurtiglesing kunne låse en filmsekvens.
- **Håndkontroller og tastatur**: Et svært kort trykk går ikke lenger tapt; hvert trykk er synlig i minst fire av konsollens bilder.
- **Visning**: bare ett bilde på forhånd hos grafikkdriveren, for å korte ned forsinkelsen mellom håndkontrollen og skjermen.
- **Kompatibilitetsmeldingen** skjules ved oppstart når meldinger er slått av.

**Bygge på nytt**: Visual Studio 2022 og Qt 6.12.0. Kjør `construire_deps_allege.bat`, deretter `construire_deps_fin.bat`, og kompiler så `duckstation.sln` (prosjektet `duckstation-qt`, konfigurasjonen `ReleaseLTCG`, plattformen `x64`).

## RPCS3 (PlayStation 3)

Endret fra 4. til 19. desember 2026. Hver rettelse kan slås av med den oppgitte miljøvariabelen, for å få tilbake den opprinnelige oppførselen.

- **Spillets klokke settes på pause under kompileringen**: På en enkel PC trodde spillene at konsollen hadde hengt seg opp, og stoppet (`HPEC_GEL_HORLOGE=0`).
- **Lyd**: en reserve tilpasset hastigheten til PC-en og en prioritert tråd (`HPEC_SON_DABORD=0`); minnet beholdes til spillet er slutt, mot frysninger ved avslutning (`HPEC_FERMETURE_SON=0`).
- **Utveksling mellom prosessorene**: Rekkefølgen på meldingene er tro mot konsollen (`HPEC_BOITE_SYNC=0`), og SPU-prosessorer som venter, settes i hvile (`HPEC_SOMMEIL_BOITE=0`).
- **Avslutning**: Emulatoren fryser ikke lenger når du avslutter et spill.
- **Nettverk**: Når nettverket til konsollen er slått av, åpnes det ikke lenger noen port utover.
- **Mus**: Manglende låser er lagt til, mot et krasj.
- **Videoopptak gjort av spillet**: Den innspilte varigheten er riktig.
- **PlayStation Eye**: USB-broen til kameraet etterlignes (`HPEC_OV534=0`), virtuelt kamera uten webkamera (`HPEC_CAMERA_VIRTUELLE=0`), og et ekte kamera som leses direkte med WinUSB, den generelle driveren fra Microsoft.
- **PlayStation Move**: virtuell Move-kontroller som styres med musen, med den lysende kulen satt inn i bildet (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), og ekte Move-kontrollere koblet til via Bluetooth.
- **Diagnoseverktøy**, slått av som standard (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), og en eksperimentell virtuell Wonderbook-bok (`HPEC_LIVRE=1`).

Avlesingen av PlayStation Eye bygger på sekvensene i Linux-driveren `ov534` (GPL v2 eller nyere: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Move-protokollen kommer fra PS Move API (BSD med 2 klausuler: Thomas Perl og bidragsytere).

**Bygge på nytt**: Visual Studio 2022, Qt 6.12.1 med Qt Multimedia, Vulkan-headere 1.4.341. Tilpass banen `RACINE` øverst i skriptene, kjør `construire_llvm.bat` én gang og deretter `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 og Kinect)

Endret fra 2. til 7. desember 2026.

- **Kinect-spill**: Det fysiske minnet plasseres som på konsollen, manglende avatarer meldes riktig, motoren som vipper kameraet, styres på ordentlig, kalibreringsknapp, filenes virkelige plassering på platen.
- **Enklere skjermkort**: En Direct3D 12-skriving som enkelte kort nekter, brukes ikke lenger.
- **Språk og land** for konsollen kan stilles inn (`--user_language`, `--user_country`).
- **Semaforer**: Ventende tråder vekkes som på konsollen (`hpec_reveil_apres_liberation`).
- **Tastatur**: på som standard; det kan ta plassen til én spiller ved siden av håndkontrollene (`hpec_place_du_clavier`).
- **Klargjøring av grafikken**: tas vare på på disken fra én oppstart til den neste (`hpec_cache_pso`), med en fremdriftsskjerm. Et spill som krevde 20 minutters klargjøring ved hver oppstart, krever ingen etter den første.
- **Diagnoseverktøy**, slått av som standard.

Plasseringen av minnet følger målingene som dcwestra har publisert i xenia-edge (BSD).

**Bygge på nytt**: Visual Studio 2022, CMake, Ninja og Vulkan SDK. Kjør `py xb_maison.py build --config=release` fra mappen som inneholder `source`, og deretter `tools\kinect_runtime\build.ps1` for Kinect-delen.

## Dolphin-kjernen til RetroArch (GameCube og Wii)

Endret 3. desember 2026.

- **Gjenoppkobling av en Wiimote**: Når et spill slipper en håndkontroll og så venter på den igjen, er det nok å trykke på en knapp.
- **Når en Wiimote slås av**: Den får ikke lenger emulatoren til å krasje.

**Bygge på nytt**: MSYS2 (mingw64) med GCC, CMake og Ninja. Kjør `construire.ps1 -Configurer -LTO` og deretter `construire.ps1 -LTO`.

## Ruffle (Flash-delene på bonus-DVD-ene)

Endret 22. november 2026.

- **Klikk på et skrått tekstfelt**: Testen gjelder feltets virkelige rektangel, som i Flash Player. Tidligere strakk feltet seg for langt og stjal klikkene fra knappene ved siden av.

**Bygge på nytt**: stabil Rust med målet `wasm32-unknown-unknown`, Node.js 24, binaryen 129 og wasm-bindgen 0.2.127. Kjør `construire.sh`.

## DVD-modulen til VLC

Endret fra 22. november til 19. desember 2026. Én eneste VLC-fil erstattes: `libdvdnav_plugin.dll`.

- **Knapper**: utheves også utenfor menyene, der spillene på bonus-DVD-ene befinner seg.
- **Spor**: Lyden og underbildene som platen velger, blir respektert; skjulte spor viser bare de tvungne bildene sine.
- **Overganger**: Videoene spilles til siste bilde, og klokkebrudd mellom to scener fører ikke lenger til noe avbrudd.
- **Stillbilder**: En scene som består av ett eneste bilde fulgt av musikk, vises med en gang.
- **Fjernkontroll**: Pilene flytter markeringen uten å spole videoen frem eller tilbake; «Tilbake» fører til den siste menyen.
- **Direkte avspilling** av en diskavbildning, med rettelser som gjøres i minnet (variabelen `HPEC_CORRECTIFS`): Originalplaten endres aldri.

**Bygge på nytt**: llvm-mingw 20261117 (varianten msvcrt). Kjør `batir_module.ps1`.

## FreeJ2ME-Plus (Java-mobilspill)

Endret 28. november og 20. desember 2026.

- **Tonegeneratoren i telefonen** (`device://tone`): koblet til avspilleren sin. Tidligere ble Fangen fra Azkaban stående fast på lasteskjermen.
- **Mellomrom i filbaner**: Kjernen starter Java med parametere i anførselstegn. Tidligere ga en mappe som `Program Files` feilen «Unable to access jarfile».

**Bygge på nytt**: Legg på `correctif.patch`, kjør deretter `ant` (Apache Ant og en JDK 8) for Java-programmet, og `make` i `src/libretro` (MinGW-w64) for RetroArch-kjernen. Filene som leveres, er de offisielle filene, rettet av `correctif_freej2me.py` og `correctif_coeur.py`.

## Våre egne verktøy

Disse programmene er våre egne. De følger med launcheren og er publisert under lisensen GPL v2 eller nyere, sammen med byggeskriptene sine.

| Verktøy | Oppgave |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopierer en bonus-DVD og klargjør PC-innholdet. Inneholder libdvdcss 1.4.3, uendret. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Leser en plate på en annen PC og sender den via det lokale nettverket, bare lesing. Inneholder libdvdcss 1.4.3, uendret. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Viser PC-delen av bonus-DVD-ene: originalsider, Shockwave, QuickTime og talestyring. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Viser Flash-sidene og videoen på bonus-DVD-ene. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Parer håndkontroller, Wiimoter og PlayStation Move via Bluetooth, etter Dolphin og PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Knytter Kinect og PlayStation Eye til WinUSB, den generelle driveren fra Microsoft, og leser tilstanden til Bluetooth-kontrollerne. |
| [`compat_pc`](../../sources/outils/compat_pc) | Får datidens PC-spill til å virke i et moderne Windows. |
| [`rar3`](../../sources/outils/rar3) | Pakker ut RAR-arkiver av versjon 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Kontrollerer kontrollsummen til avbildningen av et PlayStation 3-spill. |
| [`freej2me`](../../sources/outils/freej2me) | Retter FreeJ2ME-Plus: Et spill ble stående fast under lastingen. |

## Programmer som leveres uendret

Python, NumPy, Pillow, 7-Zip, Qt, LLVM og SDL leveres som de er, under sine egne lisenser. Adressene til kildekoden deres står i launcheren, under **Humanum Exponerio**. De andre emulatorene lastes ned fra utgiverne sine og distribueres ikke videre.
