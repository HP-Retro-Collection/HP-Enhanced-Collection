# Utrustning som behövs

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · **Svenska** · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.sv.md)

## Datorn

**System: Windows 10 eller Windows 11, 64 bitar.** Launchern är utvecklad i Windows 11. Den är gjord för att fungera även i Windows 10, men har ännu inte provats där på en riktig dator: berätta gärna hur det går.

Hur kraftfull dator som behövs beror på vilka konsoler du vill spela på.

| För att spela på | Processor | Grafikkort | Minne |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobil, bonus-dvd | 2 moderna kärnor (2016 eller senare) | Integrerad krets med stöd för Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 kärnor, AVX2-instruktioner | Kort med stöd för Vulkan eller Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 kärnor eller fler | Separat grafikkort, i nivå med NVIDIA GTX 980 Ti eller bättre | 16 GB |

Det här är riktmärken, inga hinder: launchern blockerar ingenting. De bygger på våra egna försök och på de krav som emulatorerna publicerar ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). De flesta av våra försök har gjorts på en enkel bärbar dator med 2 kärnor, integrerad grafikkrets och 12 GB minne: att sänka upplösningen på fliken ”Bild” räcker ofta för att spelet ska flyta igen.

- **Diskutrymme**: cirka 5 GB för launchern och dess komponenter. Hela samlingen tar cirka 300 GB; den kan ligga på en annan disk.
- **Internetanslutning**: behövs vid första starten och sedan för spelens trailrar. Därefter spelas allt offline.
- **Skärm**: upp till 4K.

## Dina spel

| Medium | Så installerar du det |
|---|---|
| Spel till PlayStation 1 och PlayStation 2, bonus-dvd:er | Direkt från en cd-/dvd-enhet, eller från en kopia |
| Alla andra spel | Från en kopia av ditt exemplar: skivavbild, ROM eller zip-, rar- eller 7z-arkiv |

Har din dator ingen skivenhet? En annan dator i samma lokala nätverk kan läsa skivan åt den: Accio lägger ett litet program på ditt skrivbord som du kopierar dit. Det bara läser.

Alla versioner av konsolspelen stöds normalt, oavsett region. PC-spel som saknas i referensdatabaserna känns igen på sitt innehåll, och launchern läser deras språk på skivan.

Dvd-delen är certifierad för de franska originalutgåvorna av bonus-dvd:erna, men inte för deras andra språkversioner.

## Systemfiler som du bidrar med

Launchern tillhandahåller inget BIOS och talar inte om var det går att hitta: filerna kommer från din egen konsol.

| Konsol | Fil | Behövs den? |
|---|---|---|
| PlayStation 1 | filen scph5500, scph5501 eller scph5502 (.bin) | Nödvändig |
| PlayStation 2 | BIOS-filen från din konsol (.bin) | Nödvändig |
| Xbox | två filer: mcpx_1.0.bin och flash-BIOS (Complex 4627) | Nödvändig |
| PlayStation 3 | filen PS3UPDAT.PUP (Sonys officiella webbplats) | Nödvändig; kan laddas ner gratis hos [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Inga filer krävs för de andra konsolerna.

## Handkontroller

PC-spel från år 1 till 3: alla handkontroller fungerar. PC-spel från år 4 till 7 (två delar): bara Xbox-handkontroller (och Xbox-kompatibla) stöds.

Riktiga GameCube-kontroller: anslut dem med en USB-adapter (av typen Mayflash) i PC-läge och installera dem sedan med Accio Handkontroller. Adapterns Wii U-läge stöds inte.

Konsolspelen godtar alla handkontroller som Windows känner igen. Installera din med **Accio Handkontroller**: launchern kommer ihåg dess knappar och använder dem sedan i alla spel.

## Wii: Wiimote och Nunchuk

Wii-spel: endast med riktiga Wiimote-kontroller (parkopplade via Bluetooth eller med en DolphinBar), tillsammans med Nunchuk när spelet kräver det.

Det finns två sätt att ansluta dem:

- via datorns **Bluetooth**, med **Accio Wiimote**, som sköter parkopplingen;
- via en **Mayflash DolphinBar**. DolphinBar måste vara ansluten och inställd på läge 4, inget annat: det är den som kommunicerar direkt med Dolphin.

Pekaren behöver två infraröda ljuskällor nära skärmen. DolphinBar har sina egna; med direkt Bluetooth lägger du till en infraröd USB-list eller två stearinljus.

## Xbox 360: Kinect

Harry Potter för Kinect (Xbox 360): en riktig Kinect är nödvändig — Kinect för Xbox 360 med sin nätadapter, eller Kinect för Xbox One / Windows med sin USB-adapter. En webbkamera kan inte ersätta den.

**Accio Kinect** installerar drivrutinen, en enda gång.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): handkontrollen PlayStation Move och kameran PlayStation Eye kan ersättas av musen och en webbkamera, men den riktiga utrustningen rekommenderas. Spelets fysiska Wonderbook-böcker behövs också: kameran filmar dem för att ge berättelsen liv.

- **Accio PlayStation Eye** installerar kameran, en enda gång.
- **Accio Move** parkopplar handkontrollen med datorns Bluetooth. USB-kabeln används för att parkoppla och ladda den; sedan spelar du trådlöst.
- Den fysiska boken är fortfarande nödvändig: inget program kan ersätta den.
