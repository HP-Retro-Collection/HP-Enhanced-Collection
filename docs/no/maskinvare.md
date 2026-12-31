# Nødvendig utstyr

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · **Norsk** · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.no.md)

## Datamaskinen

**System: Windows 10 eller Windows 11, 64 biter.** Launcheren er utviklet i Windows 11. Den er laget for å virke også i Windows 10, men er ennå ikke prøvd der på en ekte maskin: Fortell oss gjerne hvordan det går.

Hvor kraftig PC du trenger, avhenger av hvilke konsoller du vil spille på.

| For å spille på | Prosessor | Skjermkort | Minne |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobil, bonus-DVD | 2 nyere kjerner (2016 eller senere) | Integrert brikke med støtte for Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 kjerner, AVX2-instruksjoner | Kort med støtte for Vulkan eller Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 kjerner eller flere | Eget skjermkort, på nivå med NVIDIA GTX 980 Ti eller bedre | 16 GB |

Dette er holdepunkter, ikke stengsler: Launcheren blokkerer ingenting. De bygger på våre egne forsøk og på kravene som emulatorene publiserer ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). De fleste forsøkene våre er gjort på en enkel bærbar PC med 2 kjerner, integrert grafikkbrikke og 12 GB minne: Å senke oppløsningen på fanen «Visning» er ofte nok til at spillet flyter igjen.

- **Diskplass**: rundt 5 GB til launcheren og komponentene. Hele samlingen tar rundt 300 GB; den kan ligge på en annen disk.
- **Internettforbindelse**: nødvendig første gang launcheren starter, og deretter for trailerne til spillene. Etterpå spilles alt uten nett.
- **Skjerm**: opptil 4K.

## Spillene dine

| Medium | Slik installerer du det |
|---|---|
| Spill til PlayStation 1 og PlayStation 2, bonus-DVD-er | Direkte fra en CD-/DVD-stasjon, eller fra en kopi |
| Alle andre spill | Fra en kopi av eksemplaret ditt: diskavbildning, ROM eller zip-, rar- eller 7z-arkiv |

Har ikke PC-en din platestasjon? En annen datamaskin i det samme lokale nettverket kan lese platen for den: Apporto legger et lite program på skrivebordet ditt, som du kopierer dit. Det bare leser.

Alle versjoner av konsollspillene støttes normalt, uansett region. PC-spill som mangler i referansedatabasene, gjenkjennes på innholdet, og launcheren leser språkene deres på platen.

DVD-delen er sertifisert for de franske originalutgavene av bonus-DVD-ene, men ikke for de andre språkversjonene.

## Systemfiler du selv må skaffe

Launcheren leverer ingen BIOS og sier ikke hvor du kan finne noen: Filene kommer fra din egen konsoll.

| Konsoll | Fil | Nødvendig? |
|---|---|---|
| PlayStation 1 | filen scph5500, scph5501 eller scph5502 (.bin) | Ja |
| PlayStation 2 | BIOS-filen fra konsollen din (.bin) | Ja |
| Xbox | to filer: mcpx_1.0.bin og flash-BIOS (Complex 4627) | Ja |
| PlayStation 3 | filen PS3UPDAT.PUP (Sonys offisielle nettsted) | Ja; kan lastes ned gratis hos [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

De andre konsollene krever ingen fil.

## Håndkontroller

PC-spill fra år 1 til 3: Alle håndkontroller godtas. PC-spill fra år 4 til 7 (begge delene): Bare Xbox-kontrollere (og Xbox-kompatible) støttes.

Ekte GameCube-kontrollere: Koble dem til med en USB-adapter (av typen Mayflash) i PC-modus, og installer dem med Apporto Håndkontroller. Wii U-modusen på adapteren støttes ikke.

Konsollspillene godtar alle håndkontroller som Windows gjenkjenner. Installer din med **Apporto Håndkontroller**: Launcheren husker knappene og bruker dem deretter i alle spillene.

## Wii: Wiimote og Nunchuk

Wii-spill: bare med ekte Wiimoter (paret via Bluetooth eller med en DolphinBar), med Nunchuk når spillet krever det.

Det er to måter å koble dem til på:

- via **Bluetooth** på PC-en, med **Apporto Wiimote**, som tar seg av paringen;
- via en **Mayflash DolphinBar**. DolphinBar må være koblet til og stilt på modus 4, og bare den: Det er den som kommuniserer direkte med Dolphin.

Pekeren trenger to infrarøde lyskilder nær skjermen. DolphinBar har sine egne; med direkte Bluetooth legger du til en infrarød sensorlist (USB) eller to stearinlys.

## Xbox 360: Kinect

Harry Potter for Kinect (Xbox 360): En ekte Kinect er nødvendig — Kinect for Xbox 360 med strømadapteren, eller Kinect for Xbox One / Windows med USB-adapteren. Et webkamera kan ikke erstatte den.

**Apporto Kinect** installerer driveren, bare én gang.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): PlayStation Move-kontrolleren og PlayStation Eye-kameraet kan etterlignes med musen og et webkamera, men det ekte utstyret anbefales. Du trenger også de fysiske Wonderbook-bøkene til spillet: Kameraet filmer dem for å gi historien liv.

- **Apporto PlayStation Eye** installerer kameraet, bare én gang.
- **Apporto Move** parer Move-kontrolleren med Bluetooth på PC-en. USB-kabelen brukes til å pare og lade den; deretter spiller du trådløst.
- Den fysiske boken er fortsatt nødvendig: Ikke noe program kan erstatte den.
