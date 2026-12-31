# Källkod till de ändrade programmen

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · **Svenska** · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.sv.md)

Vi levererar vår egen version av sju fria program. För vart och ett anger den här sidan den exakta originalversionen, våra ändringar, licensen och hur programmet byggs om.

Här finns:

- i mappen [`sources`](../../sources): våra rättelser och våra byggskript;
- på sidan [Versioner](../../../../releases): **den fullständiga källkoden**, redan rättad, ett arkiv per program.

Våra tillägg är märkta med ordet `HPEC` i koden. Kommentarerna är på franska. Ingen ändring gäller ett enskilt spel om inget annat anges: var och en rättar ett allmänt beteende.

**De här versionerna är inte originalprojektens ansvar.** Om ett spel krånglar i HP Enhanced Collection, rapportera det här och inte hos dem.

| Program | Originalversion | Licens | Mapp |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD med 3 klausuler | [`xenia`](../../sources/xenia) |
| RetroArchs Dolphin-kärna | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 eller senare | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT eller Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| VLC:s dvd-modul | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 och libdvdcss 1.4.3 | GPL v2 eller senare | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Ändrad från den 30 november till den 10 december 2026.

- **HD-texturpaket**: mycket snabbare sökning efter ersättningsbilder, redan sammansatta sidor behålls i minnet, stora bakgrunder förbereds vid starten, andra paletter för samma bild avkodas i bakgrunden. Frysningar på flera sekunder försvinner.
- **Äkta färger**: effekter som ritar om den föregående bilden behåller konsolens noggrannhet. När ett föremål plockas upp blir det inte längre något spår på skärmen.
- **Genomskinlighet**: en ogenomskinlig HD-bildpunkt behåller spelets inställning för halvgenomskinlighet.
- **Cd-enhet**: alltid samma hastighet som den riktiga konsolen. Snabbläsning kunde låsa en filmsekvens.
- **Handkontroller och tangentbord**: ett mycket kort tryck går inte längre förlorat; varje tryck syns i minst fyra av konsolens bilder.
- **Visning**: bara en bild i förväg hos grafikdrivrutinen, för att korta fördröjningen mellan handkontrollen och skärmen.
- **Kompatibilitetsmeddelandet** döljs vid starten när meddelanden är avstängda.

**Bygga om**: Visual Studio 2022 och Qt 6.12.0. Kör `construire_deps_allege.bat`, sedan `construire_deps_fin.bat`, och kompilera därefter `duckstation.sln` (projektet `duckstation-qt`, konfigurationen `ReleaseLTCG`, plattformen `x64`).

## RPCS3 (PlayStation 3)

Ändrad från den 4 till den 19 december 2026. Varje rättelse kan stängas av med den angivna miljövariabeln för att få tillbaka det ursprungliga beteendet.

- **Spelets klocka pausas under kompileringen**: på en enklare dator trodde spelen att konsolen hade hängt sig och stannade (`HPEC_GEL_HORLOGE=0`).
- **Ljud**: en reserv anpassad efter datorns hastighet och en prioriterad tråd (`HPEC_SON_DABORD=0`); minnet behålls tills spelet är slut, mot låsningar vid avslutning (`HPEC_FERMETURE_SON=0`).
- **Utbyte mellan processorerna**: meddelandenas ordning är trogen konsolen (`HPEC_BOITE_SYNC=0`), och väntande SPU-processorer försätts i vila (`HPEC_SOMMEIL_BOITE=0`).
- **Avslutning**: emulatorn låser sig inte längre när man avslutar ett spel.
- **Nätverk**: när konsolens nätverk är avstängt öppnas inte längre någon port utåt.
- **Mus**: saknade lås har lagts till, mot en krasch.
- **Videoinspelning gjord av spelet**: den inspelade längden är rätt.
- **PlayStation Eye**: kamerans USB-brygga efterliknas (`HPEC_OV534=0`), virtuell kamera utan webbkamera (`HPEC_CAMERA_VIRTUELLE=0`), och en riktig kamera som läses direkt med WinUSB, Microsofts allmänna drivrutin.
- **PlayStation Move**: virtuell handkontroll som styrs med musen, med sitt lysande klot infogat i bilden (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), och riktiga Move anslutna via Bluetooth.
- **Diagnosverktyg**, avstängda som standard (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), liksom en virtuell Wonderbook-bok på försök (`HPEC_LIVRE=1`).

Läsningen av PlayStation Eye bygger på sekvenserna i Linux-drivrutinen `ov534` (GPL v2 eller senare: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Move-protokollet kommer från PS Move API (BSD med 2 klausuler: Thomas Perl och medverkande).

**Bygga om**: Visual Studio 2022, Qt 6.12.1 med Qt Multimedia, Vulkan-huvudfiler 1.4.341. Anpassa sökvägen `RACINE` överst i skripten, kör `construire_llvm.bat` en gång och sedan `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 och Kinect)

Ändrad från den 2 till den 7 december 2026.

- **Kinect-spel**: det fysiska minnet placeras som på konsolen, saknade avatarer anmäls korrekt, motorn som lutar kameran styrs på riktigt, kalibreringsknapp, filernas verkliga position på skivan.
- **Enklare grafikkort**: en Direct3D 12-skrivning som vissa kort nekar används inte längre.
- **Språk och land** för konsolen går att ställa in (`--user_language`, `--user_country`).
- **Semaforer**: väntande trådar väcks som på konsolen (`hpec_reveil_apres_liberation`).
- **Tangentbord**: på som standard; det kan ta en spelares plats bredvid handkontrollerna (`hpec_place_du_clavier`).
- **Förberedelse av grafiken**: sparas på disken från en start till nästa (`hpec_cache_pso`), med en förloppsskärm. Ett spel som krävde 20 minuters förberedelse vid varje start kräver ingen efter den första.
- **Diagnosverktyg**, avstängda som standard.

Minnets placering följer de mätningar som dcwestra har publicerat i xenia-edge (BSD).

**Bygga om**: Visual Studio 2022, CMake, Ninja och Vulkan SDK. Kör `py xb_maison.py build --config=release` från mappen som innehåller `source`, och sedan `tools\kinect_runtime\build.ps1` för Kinect-delen.

## RetroArchs Dolphin-kärna (GameCube och Wii)

Ändrad den 3 december 2026.

- **Återanslutning av en Wiimote**: när ett spel släpper en handkontroll och sedan väntar på den igen räcker det att trycka på en knapp.
- **Avstängning av en Wiimote**: den får inte längre emulatorn att krascha.

**Bygga om**: MSYS2 (mingw64) med GCC, CMake och Ninja. Kör `construire.ps1 -Configurer -LTO` och sedan `construire.ps1 -LTO`.

## Ruffle (bonus-dvd:ernas Flash-delar)

Ändrad den 22 november 2026.

- **Klick på ett lutande textfält**: prövningen gäller fältets verkliga rektangel, som i Flash Player. Tidigare sträckte sig fältet för långt och stal klicken från knapparna intill.

**Bygga om**: stabila Rust med målet `wasm32-unknown-unknown`, Node.js 24, binaryen 129 och wasm-bindgen 0.2.127. Kör `construire.sh`.

## VLC:s dvd-modul

Ändrad från den 22 november till den 19 december 2026. En enda VLC-fil ersätts: `libdvdnav_plugin.dll`.

- **Knappar**: markeras även utanför menyerna, där bonus-dvd:ernas spel finns.
- **Spår**: det ljud och de underbilder som skivan väljer respekteras; dolda spår visar bara sina tvingade bilder.
- **Övergångar**: filmerna spelas till sista bilden, och klockavbrott mellan två scener orsakar inte längre något hack.
- **Stillbilder**: en scen som består av en enda bild följd av musik visas direkt.
- **Fjärrkontroll**: pilarna flyttar markeringen utan att spola filmen framåt eller bakåt; ”Tillbaka” leder till den senaste menyn.
- **Direkt uppspelning** av en skivavbild, med rättelser som görs i minnet (variabeln `HPEC_CORRECTIFS`): originalskivan ändras aldrig.

**Bygga om**: llvm-mingw 20261117 (varianten msvcrt). Kör `batir_module.ps1`.

## FreeJ2ME-Plus (mobilspel i Java)

Ändrad den 28 november och den 20 december 2026.

- **Telefonens tongenerator** (`device://tone`): kopplad till sin uppspelare. Tidigare fastnade Fången från Azkaban på sin laddningsskärm.
- **Mellanslag i sökvägar**: kärnan startar Java med parametrar inom citattecken. Tidigare gav en mapp som `Program Files` felet ”Unable to access jarfile”.

**Bygga om**: lägg på `correctif.patch`, kör sedan `ant` (Apache Ant och en JDK 8) för Java-programmet och `make` i `src/libretro` (MinGW-w64) för RetroArch-kärnan. De levererade filerna är de officiella, rättade av `correctif_freej2me.py` och `correctif_coeur.py`.

## Våra egna verktyg

De här programmen är våra. De följer med launchern och publiceras under licensen GPL v2 eller senare, med sina byggskript.

| Verktyg | Uppgift |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopierar en bonus-dvd och förbereder dess PC-innehåll. Innehåller libdvdcss 1.4.3, oförändrat. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Läser en skiva på en annan dator och skickar den via det lokala nätverket, endast läsning. Innehåller libdvdcss 1.4.3, oförändrat. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Visar bonus-dvd:ernas PC-del: originalsidor, Shockwave, QuickTime och röststyrning. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Visar bonus-dvd:ernas Flash-sidor och film. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Parkopplar handkontroller, Wiimote och PlayStation Move via Bluetooth, efter Dolphin och PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Kopplar Kinect och PlayStation Eye till WinUSB, Microsofts allmänna drivrutin, och läser Bluetooth-kontrollernas tillstånd. |
| [`compat_pc`](../../sources/outils/compat_pc) | Får dåtidens PC-spel att fungera i ett modernt Windows. |
| [`rar3`](../../sources/outils/rar3) | Packar upp RAR-arkiv av version 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Kontrollerar kontrollsumman för en skivavbild av ett PlayStation 3-spel. |
| [`freej2me`](../../sources/outils/freej2me) | Rättar FreeJ2ME-Plus: ett spel fastnade under inläsningen. |

## Program som levereras oförändrade

Python, NumPy, Pillow, 7-Zip, Qt, LLVM och SDL levereras som de är, under sina egna licenser. Adresserna till deras källkod finns i launchern, under **Homenum Revelio**. De andra emulatorerna laddas ner från sina utgivare och sprids inte vidare.
