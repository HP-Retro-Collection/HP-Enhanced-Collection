# Required hardware

[Français](../../docs/fr/materiel.md) · **English** · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.en.md)

## The computer

**System: Windows 10 or Windows 11, 64-bit.** The launcher is developed on Windows 11. It is designed to run on Windows 10 as well, but has not yet been tried there on a real machine: your feedback is welcome.

The power you need depends on the consoles you want to play.

| To play | Processor | Graphics card | Memory |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobile, bonus DVDs | 2 recent cores (2016 or later) | Integrated graphics with Direct3D 11 support | 8 GB |
| PlayStation 2, GameCube, Wii | 4 cores, AVX2 instructions | Card with Vulkan or Direct3D 12 support, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 cores or more | Dedicated card, NVIDIA GTX 980 Ti level or better | 16 GB |

These are guidelines, not barriers: the launcher blocks nothing. They come from our own tests and from the requirements published by the emulators ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). Most of our tests were run on a modest 2-core laptop with integrated graphics and 12 GB of memory: lowering the resolution in the "Display" tab is often enough to make a game smooth again.

- **Disk space**: about 5 GB for the launcher and its components. The complete collection takes about 300 GB; it can be on another disk.
- **Internet connection**: needed on first start, then for the game trailers. After that, everything can be played offline.
- **Screen**: up to 4K.

## Your games

| Medium | How to install it |
|---|---|
| PlayStation 1 and PlayStation 2 games, bonus DVDs | Directly from a CD/DVD drive, or from a copy |
| All other games | From a copy of the one you own: disc image, ROM, or zip, rar or 7z archive |

No drive in your PC? Another computer on the same local network can read the disc for it: Accio puts a small program on your desktop to copy over there. It only reads.

All versions of the console games, whatever their region, should normally be supported. PC games missing from the reference databases are recognised by their contents, and the launcher reads their languages from the disc.

The DVD section is certified for the original French editions of the bonus DVDs, but not for their other localisations.

## System files to provide

The launcher provides no BIOS and does not say where to find one: they come from your own console.

| Console | File | Required? |
|---|---|---|
| PlayStation 1 | scph5500, scph5501 or scph5502 file (.bin) | Required |
| PlayStation 2 | your console's BIOS file (.bin) | Required |
| Xbox | two files: mcpx_1.0.bin and the flash BIOS (Complex 4627) | Required |
| PlayStation 3 | PS3UPDAT.PUP file (Sony's official website) | Required; free download from [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

No file is needed for the other consoles.

## Controllers

PC games of years 1 to 3: every controller is accepted. PC games of years 4 to 7 (both parts): only Xbox controllers (and Xbox-compatible ones) are supported.

Genuine GameCube controllers: plug them in through a USB adapter (Mayflash type) set to PC mode, then install them with Accio Controllers. The adapter's Wii U mode is not supported.

Console games accept every controller recognised by Windows. Install yours with **Accio Controllers**: the launcher remembers its buttons and then uses them in every game.

## Wii: Wii Remote and Nunchuk

Wii games: genuine Wii Remotes only (paired over Bluetooth or through a DolphinBar), with their Nunchuk when the game asks for it.

There are two ways to connect them:

- over the PC's **Bluetooth**, with **Accio Wii Remote**, which takes care of the pairing;
- through a **Mayflash DolphinBar**. The DolphinBar must be plugged in and set to mode 4, exclusively: it talks directly to Dolphin.

The pointer needs two sources of infrared light near the screen. The DolphinBar has its own; with direct Bluetooth, add a USB infrared bar, or two candles.

## Xbox 360: Kinect

Harry Potter for Kinect (Xbox 360): a genuine Kinect is required — Xbox 360 Kinect with its power adapter, or Kinect for Xbox One / for Windows with its USB adapter. A webcam cannot replace it.

**Accio Kinect** installs the driver, once and for all.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): the PlayStation Move controller and the PlayStation Eye camera can be imitated with the mouse and a webcam, but the real hardware is recommended. You also need the game's physical Wonderbook books: the camera films them to bring the story to life.

- **Accio PlayStation Eye** installs the camera, once and for all.
- **Accio Move** pairs the controller with the PC's Bluetooth. The USB cable is used to pair and charge it; you then play wirelessly.
- The physical book remains essential: no program can replace it.
