# Technical documentation

[Français](../../docs/fr/technique.md) · **English** · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.en.md)

## Overview

The launcher is a native Windows window that displays its interface with Microsoft Edge WebView2. An engine written in Python, embedded and isolated from the rest of the PC, runs behind it. The two communicate through a private Windows channel: no network port is opened and nothing can be reached from outside.

When a game is launched, the engine:

1. picks the right emulator or game engine;
2. writes its settings: resolution, aspect ratio, language, controllers, saves;
3. starts the game full screen, then waits for it to close before returning to the interface.

| Platform | Program used | Version |
|---|---|---|
| Windows, years 1 to 3 | Our replacement engines | shipped with the launcher |
| Windows, years 4 to 7 and extras | The original game | — |
| PlayStation 1 | GooseStation | 0.3, modified |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, modified |
| PSP | PPSSPP, in RetroArch | latest version |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, modified |
| GameCube, Wii | Dolphin, in RetroArch | November 2026, modified |
| Game Boy Color, Game Boy Advance | mGBA, in RetroArch | latest version |
| DS | melonDS DS, in RetroArch | latest version |
| Mobile (Java) | FreeJ2ME-Plus, in RetroArch | December 2026, modified |
| Bonus DVDs | VLC, Ruffle, Shockwave and QuickTime | 3.0.24 for VLC, modified |

The changes are described in [Sources of the modified programs](sources.md).

## The replacement engines of the first three Windows games

Accio installs the game from your copy, then puts our engines in place of the original programs. Those are set aside, never deleted.

**Rendering.** The same DirectX 11 graphics core serves all three games. It talks directly to the graphics card, with no translator in between. For the first two games, it started from [Chris Dohnal's Direct3D 9 renderer](https://www.cwdohnal.com/utglr/) for Unreal Tournament, itself derived from the OpenGL renderer by Daniel Vogel and Epic Games; we ported it to DirectX 11 and extended it.

| Enhancement | What it does | Default |
|---|---|---|
| HD lighting | Light shadows 4 times finer | On |
| HDR | The eye adjusts to the light | On |
| Bloom | Glow around bright areas | On |
| Reflections | Polished floors that reflect the scene | On |
| Smoothing | Less angular characters | On |
| Ambient occlusion | Darker corners and crevices | Off (demanding) |
| Ultimate quality | Image rendered at double resolution | Off (demanding) |

Other gains are permanent: 8× anti-aliasing, smoothed foliage and hair, softened scenery shadows, per-pixel lighting, cast shadows, particles that blend into the scenery, maximum detail at any distance, more precise depth buffer.

**Frame rate.** The game follows the screen's refresh rate without its speed changing. The first game splits its time into small steps: traps and puzzles stay accurate even on a slow PC.

**Screen.** Borderless full screen, on the screen and at the refresh rate of your choice. The field of view is really widened; the picture is neither stretched nor cropped. The third game's texts remain readable in 4K.

**Original defects fixed.**

| Game | Defect | Cause |
|---|---|---|
| First | Mrs Norris stuck against the bookcase | Her jump cleared the furniture by only a hair; as soon as she missed it, she walked against it forever |
| First | Bean or Chocolate Frog that flies off into the distance instead of to the top of the screen once picked up | On arrival, the distance was divided by a remaining time close to zero |
| First and second | Torch flames too fast or frozen on a fast display | The age of the flames, stored in the level, is so large that the computer rounded the time elapsed between two frames |
| Second | Magic Block that does not fall from the fireplace, in the Goyle level | At the edge, the block caught on the rim of the floor it was sliding on; the engine took it for a wall |
| Second | Secrets counter stuck at 3 out of 4 in the level leading to the Chamber | Two alcoves open with Lumos, but the marker of one was disabled: it was never counted |
| Second | Aiming impossible after certain cutscenes, as the camera stayed attached | A camera setting left active by the cutscene; aiming then always started from the same point |
| Third | Library counter showing secret passages that do not exist | Four markers from the grounds, copied along with the scenery of the opening cutscene, were being counted |
| Third | Hippogriff race counter misplaced on a widescreen display | Its height was calculated from the width of the screen |
| Third | Hogwarts doors that stay closed when Harry approaches, mostly above 100 frames per second | The engine reported the contact slightly too early; the real contact, coming just after, was refused by the door |

## Games supported experimentally

These games are not yet declared playable by the official emulators. They work with our modified versions.

| Game | Official status | In HP Enhanced Collection |
|---|---|---|
| Year 7, parts 1 and 2 (PlayStation 3) | "Ingame": the game starts, but is not considered playable | Playable; speed depends on the PC |
| Wonderbook, both books (PlayStation 3) | "Intro": the game does not get past the introduction | Installation, calibration, camera and Move work |
| Kinect game (Xbox 360) | Kinect not supported | Playable from start to finish with a genuine Kinect |

Status taken from RPCS3's compatibility list of November 2026 and, for Xenia, from its official version.

## Folders

| Folder | Contents |
|---|---|
| Installation folder | The launcher, emulators, box art and trailers |
| Collection folder, chosen by you | Your games, sorted by platform |
| `Documents\Enhanced Collection Saves` | All saves, by platform and then by game |

The installer creates all these folders. Uninstalling a game with Depulso never deletes its saves, and uninstalling the launcher touches neither your games nor your saves. Remember to copy this folder before changing PC: it holds all your progress.

## What the launcher downloads

On first start, it fetches from their publishers the programs it is not allowed to redistribute, or has no reason to. When the publisher offers a fixed version, the file's SHA-256 checksum is written into the launcher and any different file is rejected.

| Component | Site | Check |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Fixed checksum |
| mGBA, melonDS DS and PPSSPP cores, Dolphin system files | buildbot.libretro.com | Archive contents |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Fixed checksum |
| Java environment of FreeJ2ME-Plus 1.53 | github.com | Fixed checksum |
| VLC 3.0.24 | download.videolan.org | Fixed checksum |
| yt-dlp, Deno | github.com | Checksum published with the file |
| FFmpeg 9.1 | github.com | Fixed checksum |
| Shockwave Player 12.3, QuickTime 3 Xtra | macromedia.com (Adobe) | Fixed checksum |
| QuickTime 7.7.9 | apple.com | Fixed checksum |
| Visual C++ and DirectX 9 | download.microsoft.com | Microsoft signature |

The game trailers come from YouTube and stay on your PC; the launcher does not redistribute them.

Shockwave and QuickTime are only used for the PC content of the bonus DVDs. They are unpacked into the launcher's folder without being installed in Windows: neither your browser nor your other programs can see them.

## Accepted formats

- **Cartridges**: gba, gbc, gb, nds, ids, dsi
- **Discs**: iso, bin and cue, img and ccd, mdf and mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube and Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Mobile**: jar
- **Archives**: zip, rar, 7z, including multi-volume archives
- **PC games on several CDs**: give the image or archive of any one of them, the others are found in the same folder

Accio identifies a game by its contents, never by its file name, then compares its checksum with the Redump, No-Intro, JARchive or GOG databases. A console copy missing from these databases may be accepted; it is then shown as not certified.

A PC game missing from these databases is recognised by the files that all its editions share: maps, music, textures, scenery. Accio then says whether it is authenticated, when all these files are original, or modified. The languages are read from the disc itself: Spanish, Italian, Portuguese, English, French, German, Dutch, Danish, Swedish, Polish, Norwegian or Russian, depending on the edition. Languages the launcher does not speak (Czech, Hungarian, Korean…) are read too: an edition that has no other language starts in its own.

## Mods and texture packs

Accio analyses a mod's archive before installing it. It finds the game the mod is for, checks that nothing is missing and asks for your approval. The original game files are kept: Depulso removes the mod and returns the game to its previous state. Installers found inside mods are never run.

The vast majority of mods made for the first three Windows games work: out of 18 community mods examined, 16 are playable. The other two need files from other mods that are missing from their archive.

## Privacy

- No account, no advertising, no usage statistics.
- The launcher sends neither the list of your games, nor your saves, nor any information about your PC.
- It only connects to the internet for the downloads described above.
- The disc reading agent only talks to your local network, and only when you run it.
- WebView2 is a Windows component: it follows your system's privacy settings.

## Windows warning on first launch

The program is not signed with a paid certificate. Windows may therefore display "Windows protected your PC". Before continuing, make sure you have the right file: its SHA-256 checksum is given on the page of each release.

```powershell
Get-FileHash .\file_name.exe -Algorithm SHA256
```

If the checksum is different, do not run the file.

If it is identical, one of three things may happen.

- **A blue window appears.** Click "More info", then "Run anyway".
- **The file has disappeared: the antivirus has quarantined it.** This depends on the PC: in our tests, it happened on one computer out of two. Open "Windows Security", then "Protection history", choose the file, restore it, then check its checksum. There is no need to turn off the antivirus or to exclude a whole folder. If it is blocked again, let us know, giving the name of the threat displayed.
- **"Smart App Control" refuses the program.** This Windows 11 protection, active on some PCs only, blocks unsigned programs it does not know, and Microsoft provides no exception for a single program. It would have to be turned off for the whole PC, in "Windows Security", "App & browser control". Think it over first: depending on your version of Windows, turning it back on may require resetting the PC. If this protection matters to you, keep it and install the launcher on another computer.

## Known limits

- All versions of the console games, whatever their region, should normally be supported. PC games missing from the reference databases are recognised by their contents, and the launcher reads their languages from the disc.
- The DVD section is certified for the original French editions of the bonus DVDs, but not for their other localisations.
- Links to the old websites are disabled. The demos of the video games of the time do not run: these games are available in full in the collection.
- For Harry Potter and the Chamber of Secrets on Windows, MetallicaFan212's 64-bit version and all the mods associated with it are unfortunately not supported yet: the will is there, but the absence of its source code makes the task technically complicated.
- Xbox, Xbox 360 and PlayStation 3: the result depends on your PC's power (processor, graphics card, memory). These are the most demanding consoles to emulate.
- Wonderbook: the physical book is essential, as the camera has to recognise it. Our tests go up to the moment when the game asks for this book; we have not yet been able to check what follows.
- The PC games of years 4 to 7 only accept Xbox and compatible controllers: this is a limit of the games themselves.
