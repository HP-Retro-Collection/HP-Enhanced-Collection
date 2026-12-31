# Sources of the modified programs

[Français](../../docs/fr/sources.md) · **English** · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.en.md)

We ship our own version of seven free programs. For each one, this page gives the exact original version, our changes, the licence and how to rebuild the program.

You will find:

- in the [`sources`](../../sources) folder: our patches and build scripts;
- on the [Releases](../../../../releases) page: the **complete sources**, already patched, one archive per program.

Our additions are marked with the word `HPEC` in the code. Comments are in French. Unless stated otherwise, no change is specific to one game: each one fixes a general behaviour.

**These versions do not involve the original projects.** If a game misbehaves in HP Enhanced Collection, report it here and not to them.

| Program | Original version | Licence | Folder |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | 3-clause BSD | [`xenia`](../../sources/xenia) |
| RetroArch's Dolphin core | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 or later | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT or Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| VLC's DVD module | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 and libdvdcss 1.4.3 | GPL v2 or later | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Modified from 30 November to 10 December 2026.

- **HD texture packs**: much faster search for replacement images, composed pages kept in memory, large backgrounds prepared at start, other palettes of the same image decoded in the background. Freezes lasting several seconds are gone.
- **True colour**: effects that redraw the previous image keep the console's precision. Picking up an item no longer leaves a trail on screen.
- **Transparency**: an opaque HD pixel keeps the game's semi-transparency setting.
- **CD drive**: always at the real console's speed. Accelerated reading could block a cutscene.
- **Controllers and keyboard**: a very short press is no longer lost; each press stays visible for at least four console frames.
- **Display**: only one frame queued in the graphics driver, to shorten the delay between the controller and the screen.
- **Compatibility message** hidden at start when messages are turned off.

**Rebuilding**: Visual Studio 2022 and Qt 6.12.0. Run `construire_deps_allege.bat`, then `construire_deps_fin.bat`, then build `duckstation.sln` (project `duckstation-qt`, configuration `ReleaseLTCG`, platform `x64`).

## RPCS3 (PlayStation 3)

Modified from 4 to 19 December 2026. Each fix can be turned off with the environment variable shown, to get the original behaviour back.

- **Game clock paused during compilation**: on a modest PC, games believed the console was stuck and stopped (`HPEC_GEL_HORLOGE=0`).
- **Sound**: buffer adapted to the PC's speed and high-priority thread (`HPEC_SON_DABORD=0`); memory kept until the game ends, against freezes on exit (`HPEC_FERMETURE_SON=0`).
- **Exchanges between processors**: message order faithful to the console (`HPEC_BOITE_SYNC=0`) and waiting SPU processors put to sleep (`HPEC_SOMMEIL_BOITE=0`).
- **Exit**: the emulator no longer freezes when leaving a game.
- **Network**: when the console's network is off, no port is open to the outside any more.
- **Mouse**: missing locks added, against a crash.
- **Video recording by the game**: the recorded duration is correct.
- **PlayStation Eye**: the camera's USB bridge is imitated (`HPEC_OV534=0`), virtual camera when there is no webcam (`HPEC_CAMERA_VIRTUELLE=0`), and real camera read directly through WinUSB, Microsoft's generic driver.
- **PlayStation Move**: virtual controller driven by the mouse, with its glowing sphere inserted into the picture (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), and real Move controllers connected over Bluetooth.
- **Diagnostic tools**, off by default (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), as well as an experimental virtual Wonderbook (`HPEC_LIVRE=1`).

Reading the PlayStation Eye reuses the sequences of Linux's `ov534` driver (GPL v2 or later: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). The Move protocol comes from PS Move API (2-clause BSD: Thomas Perl and contributors).

**Rebuilding**: Visual Studio 2022, Qt 6.12.1 with Qt Multimedia, Vulkan 1.4.341 headers. Adapt the `RACINE` path at the top of the scripts, run `construire_llvm.bat` once, then `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 and Kinect)

Modified from 2 to 7 December 2026.

- **Kinect games**: physical memory laid out as on the console, missing avatars reported correctly, camera tilt motor really driven, calibration button, true position of the files on the disc.
- **Modest graphics cards**: a Direct3D 12 write that some cards refuse is no longer used.
- **Console language and country** can be set (`--user_language`, `--user_country`).
- **Semaphores**: waiting threads are woken up as on the console (`hpec_reveil_apres_liberation`).
- **Keyboard**: on by default; it can take a player's place alongside the controllers (`hpec_place_du_clavier`).
- **Graphics preparation**: kept on disk from one launch to the next (`hpec_cache_pso`), with a progress screen. A game that needed 20 minutes of preparation at every launch no longer needs any after the first.
- **Diagnostic tools**, off by default.

The memory layout follows the measurements published by dcwestra in xenia-edge (BSD).

**Rebuilding**: Visual Studio 2022, CMake, Ninja and the Vulkan SDK. Run `py xb_maison.py build --config=release` from the folder that contains `source`, then `tools\kinect_runtime\build.ps1` for the Kinect part.

## RetroArch's Dolphin core (GameCube and Wii)

Modified on 3 December 2026.

- **Reconnecting a Wii Remote**: when a game drops a remote and then waits for it again, pressing a button brings it back.
- **Switching off a Wii Remote**: it no longer crashes the emulator.

**Rebuilding**: MSYS2 (mingw64) with GCC, CMake and Ninja. Run `construire.ps1 -Configurer -LTO`, then `construire.ps1 -LTO`.

## Ruffle (Flash content of the bonus DVDs)

Modified on 22 November 2026.

- **Clicking a tilted text field**: the test now uses the field's real rectangle, as in Flash Player. Before, the field overflowed and stole the clicks of nearby buttons.

**Rebuilding**: stable Rust with the `wasm32-unknown-unknown` target, Node.js 24, binaryen 129 and wasm-bindgen 0.2.127. Run `construire.sh`.

## VLC's DVD module

Modified from 22 November to 19 December 2026. Only one VLC file is replaced: `libdvdnav_plugin.dll`.

- **Buttons**: highlighted outside the menus too, where the games of the bonus DVDs are found.
- **Tracks**: the sound and sub-pictures chosen by the disc are respected; hidden tracks only show their forced pictures.
- **Transitions**: videos play to their very last frame, and clock breaks between two scenes no longer cause cuts.
- **Still screens**: a scene made of a single image followed by music appears at once.
- **Remote control**: the arrows move the selection without seeking through the video; "Back" returns to the last menu.
- **Direct playback** of a disc image, with corrections applied in memory (`HPEC_CORRECTIFS` variable): the original disc is never modified.

**Rebuilding**: llvm-mingw 20261117 (msvcrt variant). Run `batir_module.ps1`.

## FreeJ2ME-Plus (Java mobile games)

Modified on 28 November and 20 December 2026.

- **Phone tone generator** (`device://tone`): now linked to its player. Before, Prisoner of Azkaban stayed stuck on its loading screen.
- **Spaces in paths**: the core starts Java with quoted parameters. Before, a folder such as `Program Files` gave “Unable to access jarfile”.

**Rebuilding**: apply `correctif.patch`, then run `ant` (Apache Ant and a JDK 8) for the Java program, and `make` in `src/libretro` (MinGW-w64) for the RetroArch core. The shipped files are the official ones, patched by `correctif_freej2me.py` and `correctif_coeur.py`.

## Our own tools

These programs are our own. They accompany the launcher and are published under the GPL v2 licence or later, with their build scripts.

| Tool | Purpose |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Copies a bonus DVD and prepares its PC content. Contains libdvdcss 1.4.3, unmodified. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Reads a disc on another PC and sends it over the local network, read-only. Contains libdvdcss 1.4.3, unmodified. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Displays the PC content of the bonus DVDs: original pages, Shockwave, QuickTime and voice control. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Displays the Flash pages and the video of the bonus DVDs. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Pairs controllers, Wii Remotes and PlayStation Move over Bluetooth, based on Dolphin and PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Binds the Kinect and the PlayStation Eye to WinUSB, Microsoft's generic driver, and reads the state of Bluetooth controllers. |
| [`compat_pc`](../../sources/outils/compat_pc) | Makes the original PC games work on today's Windows. |
| [`rar3`](../../sources/outils/rar3) | Unpacks version 3 RAR archives. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Checks the checksum of a PlayStation 3 game image. |
| [`freej2me`](../../sources/outils/freej2me) | Fixes FreeJ2ME-Plus: one game stayed stuck while loading. |

## Programs shipped without changes

Python, NumPy, Pillow, 7-Zip, Qt, LLVM and SDL are shipped as they are, under their own licences. The addresses of their sources are listed in the launcher, under **Homenum Revelio**. The other emulators are downloaded from their publishers and are not redistributed.
