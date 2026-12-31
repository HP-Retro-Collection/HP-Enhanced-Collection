# Kildekode til de ændrede programmer

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · **Dansk** · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.da.md)

Vi leverer vores egen version af syv frie programmer. For hvert af dem angiver denne side den nøjagtige originalversion, vores ændringer, licensen og måden at bygge programmet på igen.

Du finder:

- i mappen [`sources`](../../sources): vores rettelser og vores byggescripts;
- på siden [Versioner](../../../../releases): den **fulde kildekode**, allerede rettet, ét arkiv pr. program.

Vores tilføjelser er markeret i koden med ordet `HPEC`. Kommentarerne er på fransk. Ingen ændring gælder kun ét spil, medmindre andet er nævnt: hver af dem retter en generel opførsel.

**Disse versioner forpligter ikke de oprindelige projekter.** Hvis et spil giver problemer i HP Enhanced Collection, så meld det her og ikke hos dem.

| Program | Originalversion | Licens | Mappe |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD med 3 klausuler | [`xenia`](../../sources/xenia) |
| RetroArchs Dolphin-kerne | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 eller nyere | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT eller Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| VLC's dvd-modul | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 og libdvdcss 1.4.3 | GPL v2 eller nyere | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Ændret fra den 30. november til den 10. december 2026.

- **HD-teksturpakker**: erstatningsbilleder findes langt hurtigere, allerede sammensatte sider bliver i hukommelsen, store baggrunde gøres klar ved starten, andre paletter til samme billede afkodes i baggrunden. De flere sekunder lange pauser forsvinder.
- **Ægte farver**: effekter, der tegner det forrige billede igen, bevarer konsollens præcision. Når en genstand samles op, efterlader den ikke længere et spor på skærmen.
- **Gennemsigtighed**: en ugennemsigtig HD-pixel beholder den halvgennemsigtighed, spillet har indstillet.
- **Cd-drev**: altid i den rigtige konsols hastighed. Hurtigere læsning kunne låse en filmsekvens fast.
- **Controllere og tastatur**: et meget kort tryk går ikke længere tabt; hvert tryk kan ses i mindst fire af konsollens billeder.
- **Visning**: kun ét billede på forhånd hos grafikdriveren for at mindske forsinkelsen mellem controller og skærm.
- **Kompatibilitetsmeddelelse** skjult ved starten, når meddelelser er slået fra.

**Byg igen**: Visual Studio 2022 og Qt 6.12.0. Kør `construire_deps_allege.bat`, derefter `construire_deps_fin.bat`, og kompilér så `duckstation.sln` (projektet `duckstation-qt`, konfigurationen `ReleaseLTCG`, platformen `x64`).

## RPCS3 (PlayStation 3)

Ændret fra den 4. til den 19. december 2026. Hver rettelse kan slås fra med den nævnte miljøvariabel, så man får den oprindelige opførsel tilbage.

- **Spillets ur sættes på pause under kompilering**: på en beskeden pc troede spillene, at konsollen var gået i stå, og stoppede (`HPEC_GEL_HORLOGE=0`).
- **Lyd**: buffer tilpasset pc'ens hastighed og en tråd med forrang (`HPEC_SON_DABORD=0`); hukommelse beholdt til spillets slutning, mod fastlåsning ved lukning (`HPEC_FERMETURE_SON=0`).
- **Udveksling mellem processorer**: beskedernes rækkefølge som på konsollen (`HPEC_BOITE_SYNC=0`) og ventende SPU-processorer i dvale (`HPEC_SOMMEIL_BOITE=0`).
- **Lukning**: emulatoren låser sig ikke længere fast, når et spil forlades.
- **Netværk**: når konsollens netværk er slået fra, åbnes der ikke længere nogen port udadtil.
- **Mus**: manglende låse tilføjet, mod et nedbrud.
- **Videooptagelse fra spillet**: den optagede varighed er korrekt.
- **PlayStation Eye**: kameraets USB-bro efterlignes (`HPEC_OV534=0`), virtuelt kamera uden webcam (`HPEC_CAMERA_VIRTUELLE=0`), og ægte kamera læst direkte via WinUSB, Microsofts generiske driver.
- **PlayStation Move**: virtuel controller styret med musen, med dens lysende kugle lagt ind i billedet (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), og ægte Move-controllere forbundet via Bluetooth.
- **Diagnoseværktøjer** slået fra som standard (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), ligesom en eksperimentel virtuel Wonderbook-bog (`HPEC_LIVRE=1`).

Læsningen af PlayStation Eye bruger sekvenserne fra Linux-driveren `ov534` (GPL v2 eller nyere: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Move-controllernes protokol kommer fra PS Move API (BSD med 2 klausuler: Thomas Perl og bidragydere).

**Byg igen**: Visual Studio 2022, Qt 6.12.1 med Qt Multimedia, Vulkan-headere 1.4.341. Tilpas stien `RACINE` øverst i scriptene, kør `construire_llvm.bat` én gang og derefter `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 og Kinect)

Ændret fra den 2. til den 7. december 2026.

- **Kinect-spil**: fysisk hukommelse placeret som på konsollen, manglende avatarer meldes korrekt, kameraets vippemotor styres på rigtigt, kalibreringsknap, filernes virkelige placering på disken.
- **Beskedne grafikkort**: en Direct3D 12-skrivning, som nogle kort afviser, bruges ikke længere.
- **Sprog og land** for konsollen kan indstilles (`--user_language`, `--user_country`).
- **Semaforer**: ventende tråde vækkes som på konsollen (`hpec_reveil_apres_liberation`).
- **Tastatur**: slået til som standard; det kan tage en spillers plads ved siden af controllerne (`hpec_place_du_clavier`).
- **Forberedelse af grafikken**: gemmes på disken fra den ene start til den næste (`hpec_cache_pso`), med en skærm, der viser forløbet. Et spil, der krævede 20 minutters forberedelse ved hver start, kræver det ikke længere efter den første.
- **Diagnoseværktøjer** slået fra som standard.

Hukommelsens placering følger de målinger, som dcwestra har offentliggjort i xenia-edge (BSD).

**Byg igen**: Visual Studio 2022, CMake, Ninja og Vulkan SDK. Kør `py xb_maison.py build --config=release` fra den mappe, der indeholder `source`, og derefter `tools\kinect_runtime\build.ps1` til Kinect-delen.

## RetroArchs Dolphin-kerne (GameCube og Wii)

Ændret den 3. december 2026.

- **Genforbindelse af en Wiimote**: når et spil slipper en controller og derefter venter på den igen, får et tryk på en knap den tilbage.
- **Slukning af en Wiimote**: den får ikke længere emulatoren til at gå ned.

**Byg igen**: MSYS2 (mingw64) med GCC, CMake og Ninja. Kør `construire.ps1 -Configurer -LTO` og derefter `construire.ps1 -LTO`.

## Ruffle (bonus-dvd'ernes Flash-dele)

Ændret den 22. november 2026.

- **Klik på et skråt tekstfelt**: prøven bruger feltets virkelige rektangel, som i Flash Player. Før ragede feltet ud og stjal klik fra knapperne ved siden af.

**Byg igen**: stabil Rust med målet `wasm32-unknown-unknown`, Node.js 24, binaryen 129 og wasm-bindgen 0.2.127. Kør `construire.sh`.

## VLC's dvd-modul

Ændret fra den 22. november til den 19. december 2026. Kun én af VLC's filer erstattes: `libdvdnav_plugin.dll`.

- **Knapper**: fremhæves også uden for menuerne, dér hvor bonus-dvd'ernes spil findes.
- **Spor**: den lyd og de underbilleder, disken vælger, respekteres; skjulte spor viser kun deres tvungne billeder.
- **Overgange**: videoerne kører til deres sidste billede, og spring i uret mellem to scener giver ikke længere afbrydelser.
- **Faste skærme**: en scene, der består af ét billede efterfulgt af musik, vises med det samme.
- **Fjernbetjening**: pilene flytter markeringen uden at spole videoen frem eller tilbage; »Tilbage« fører til den seneste menu.
- **Direkte læsning** af et diskaftryk med rettelser, der anvendes i hukommelsen (variablen `HPEC_CORRECTIFS`): den originale disk ændres aldrig.

**Byg igen**: llvm-mingw 20261117 (varianten msvcrt). Kør `batir_module.ps1`.

## FreeJ2ME-Plus (mobile Java-spil)

Ændret den 28. november og den 20. december 2026.

- **Telefonens tonegenerator** (`device://tone`): forbundet med sin afspiller. Før gik Fangen fra Azkaban i stå på indlæsningsskærmen.
- **Mellemrum i stier**: kernen starter Java med parametre i anførselstegn. Før gav en mappe som `Program Files` meddelelsen »Unable to access jarfile«.

**Byg igen**: anvend `correctif.patch`, og kør derefter `ant` (Apache Ant og et JDK 8) til Java-programmet og `make` i `src/libretro` (MinGW-w64) til RetroArch-kernen. De leverede filer er de officielle filer, rettet af `correctif_freej2me.py` og `correctif_coeur.py`.

## Vores egne værktøjer

Disse programmer er vores egne. De følger med launcheren og udgives under licensen GPL v2 eller nyere sammen med deres byggescripts.

| Værktøj | Opgave |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopierer en bonus-dvd og gør dens pc-indhold klar. Indeholder libdvdcss 1.4.3, uændret. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Læser en disk på en anden pc og sender den over det lokale netværk, kun læsning. Indeholder libdvdcss 1.4.3, uændret. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Viser bonus-dvd'ernes pc-del: originale sider, Shockwave, QuickTime og stemmestyring. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Viser bonus-dvd'ernes Flash-sider og video. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Tilknytter controllere, Wiimoter og PlayStation Move via Bluetooth, baseret på Dolphin og PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Knytter Kinect og PlayStation Eye til WinUSB, Microsofts generiske driver, og læser Bluetooth-controlleres tilstand. |
| [`compat_pc`](../../sources/outils/compat_pc) | Får datidens pc-spil til at køre på et nutidigt Windows. |
| [`rar3`](../../sources/outils/rar3) | Udpakker RAR-arkiver af version 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Kontrollerer fingeraftrykket på et PlayStation 3-diskaftryk. |
| [`freej2me`](../../sources/outils/freej2me) | Retter FreeJ2ME-Plus: et spil gik i stå under indlæsningen. |

## Programmer, der leveres uden ændringer

Python, NumPy, Pillow, 7-Zip, Qt, LLVM og SDL leveres, som de er, under deres egne licenser. Adresserne på deres kildekode står i launcheren under **Homenum Revelio**. De andre emulatorer hentes hos deres udgivere og videregives ikke.
