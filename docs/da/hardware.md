# Nødvendigt udstyr

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · **Dansk** · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.da.md)

## Computeren

**System: Windows 10 eller Windows 11, 64 bit.** Launcheren udvikles på Windows 11. Den er lavet til også at køre på Windows 10, men er endnu ikke prøvet der på en rigtig maskine: dine erfaringer er velkomne.

Hvor meget kraft der skal til, afhænger af, hvilke konsoller du vil spille på.

| For at spille på | Processor | Grafikkort | Hukommelse |
|---|---|---|---|
| Pc, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobil, bonus-dvd'er | 2 nyere kerner (2016 eller senere) | Integreret grafik, der understøtter Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 kerner, AVX2-instruktioner | Kort, der understøtter Vulkan eller Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 kerner eller flere | Separat kort på niveau med NVIDIA GTX 980 Ti eller bedre | 16 GB |

Det er pejlemærker, ikke grænser: launcheren blokerer intet. De kommer fra vores forsøg og fra de krav, emulatorerne selv offentliggør ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). De fleste af vores forsøg er foregået på en beskeden bærbar med 2 kerner, integreret grafik og 12 GB hukommelse: ofte er det nok at sænke opløsningen på fanen »Skærm« for igen at få et flydende billede.

- **Diskplads**: cirka 5 GB til launcheren og dens komponenter. Den fulde samling fylder cirka 300 GB; den kan ligge på en anden disk.
- **Internetforbindelse**: nødvendig ved første start og derefter til spillenes trailere. Ellers spilles alt offline.
- **Skærm**: op til 4K.

## Dine spil

| Medie | Sådan installeres det |
|---|---|
| PlayStation 1- og PlayStation 2-spil, bonus-dvd'er | Direkte fra et cd-/dvd-drev eller fra en kopi |
| Alle andre spil | Fra en kopi af dit eksemplar: diskaftryk, ROM eller zip-, rar- eller 7z-arkiv |

Har din pc intet drev? En anden computer på samme lokale netværk kan læse disken for den: Accio lægger et lille program på dit skrivebord, som du kopierer derover. Det læser kun.

Alle versioner af konsolspillene understøttes normalt, uanset deres region. Pc-spil, der ikke findes i referencedatabaserne, genkendes på deres indhold, og launcheren læser deres sprog på disken.

Dvd-delen er certificeret til de originale franske udgaver af bonus-dvd'erne, men ikke til de andre sprogversioner.

## Systemfiler, du selv leverer

Launcheren leverer ingen BIOS og fortæller ikke, hvor man finder en: den kommer fra din egen konsol.

| Konsol | Fil | Nødvendig? |
|---|---|---|
| PlayStation 1 | filen scph5500, scph5501 eller scph5502 (.bin) | Nødvendig |
| PlayStation 2 | BIOS-fil fra din konsol (.bin) | Nødvendig |
| Xbox | to filer: mcpx_1.0.bin og flash-BIOS'en (Complex 4627) | Nødvendig |
| PlayStation 3 | filen PS3UPDAT.PUP (Sonys officielle websted) | Nødvendig; kan hentes gratis hos [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

De andre konsoller kræver ingen filer.

## Controllere

Pc-spil fra år 1 til 3: alle controllere accepteres. Pc-spil fra år 4 til 7 (to dele): kun Xbox-controllere (og Xbox-kompatible) understøttes.

Ægte GameCube-controllere: tilslut dem med en USB-adapter (af typen Mayflash) indstillet til pc-tilstand, og installer dem derefter med Accio Controllere. Adapterens Wii U-tilstand understøttes ikke.

Konsolspillene accepterer alle controllere, som Windows genkender. Installer din med **Accio Controllere**: launcheren husker dens knapper og bruger dem derefter i alle spil.

## Wii: Wiimote og Nunchuk

Wii-spil: kun med ægte Wiimoter (tilknyttet via Bluetooth eller en DolphinBar), med Nunchuk, når spillet kræver det.

Der er to måder at forbinde dem på:

- via pc'ens **Bluetooth** med **Accio Wiimote**, som klarer tilknytningen;
- via en **Mayflash DolphinBar**. DolphinBaren skal være tilsluttet og udelukkende stå på tilstand 4: det er den, der kommunikerer direkte med Dolphin.

Markøren har brug for to kilder til infrarødt lys tæt ved skærmen. DolphinBaren har sine egne; med direkte Bluetooth tilføjer du en infrarød USB-bar eller to stearinlys.

## Xbox 360: Kinect

Harry Potter til Kinect (Xbox 360): en ægte Kinect er nødvendig — Xbox 360-Kinect med strømadapter eller Kinect til Xbox One / til Windows med USB-adapter. Et webcam kan ikke erstatte den.

**Accio Kinect** installerer driveren, én gang for alle.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): PlayStation Move-controlleren og PlayStation Eye-kameraet kan efterlignes af musen og et webcam, men det ægte udstyr anbefales. Spillets fysiske Wonderbook-bøger er også nødvendige: kameraet filmer dem for at gøre historien levende.

- **Accio PlayStation Eye** installerer kameraet, én gang for alle.
- **Accio Move** tilknytter controlleren til pc'ens Bluetooth. USB-kablet bruges til at tilknytte og oplade den; derefter spiller du trådløst.
- Den fysiske bog er stadig nødvendig: intet program kan erstatte den.
