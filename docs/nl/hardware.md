# Benodigde hardware

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · **Nederlands** · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.nl.md)

## De computer

**Systeem: Windows 10 of Windows 11, 64-bits.** De launcher wordt ontwikkeld onder Windows 11. Hij is ontworpen om ook onder Windows 10 te werken, maar is daar nog niet op een echte machine geprobeerd: uw ervaringen zijn welkom.

Het nodige vermogen hangt af van de consoles waarop u wilt spelen.

| Om te spelen op | Processor | Grafische kaart | Geheugen |
|---|---|---|---|
| Pc, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, mobiel, bonus-dvd's | 2 recente kernen (2016 of later) | Geïntegreerde chip die Direct3D 11 ondersteunt | 8 GB |
| PlayStation 2, GameCube, Wii | 4 kernen, AVX2-instructies | Kaart die Vulkan of Direct3D 12 ondersteunt, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 kernen of meer | Aparte kaart, niveau NVIDIA GTX 980 Ti of beter | 16 GB |

Dit zijn richtwaarden, geen grenzen: de launcher blokkeert niets. Ze komen uit onze proeven en uit de eisen die de emulators publiceren ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). De meeste proeven zijn gedaan op een bescheiden laptop met 2 kernen, een geïntegreerde grafische chip en 12 GB geheugen: de resolutie verlagen op het tabblad “Beeld” is vaak genoeg om weer vloeiend te spelen.

- **Schijfruimte**: ongeveer 5 GB voor de launcher en zijn onderdelen. De volledige collectie neemt ongeveer 300 GB in; ze mag op een andere schijf staan.
- **Internetverbinding**: nodig bij de eerste start, en daarna voor de trailers van de spellen. Verder speelt u alles offline.
- **Scherm**: tot 4K.

## Uw spellen

| Drager | Hoe installeren |
|---|---|
| PlayStation 1- en PlayStation 2-spellen, bonus-dvd's | Rechtstreeks vanuit een cd-/dvd-station, of vanaf een kopie |
| Alle andere spellen | Vanaf een kopie van uw exemplaar: schijfkopie, ROM of zip-, rar- of 7z-archief |

Heeft uw pc geen schijfstation? Een andere computer in hetzelfde lokale netwerk kan de schijf voor hem lezen: Accio zet op uw bureaublad een klein programma dat u ernaar kopieert. Het leest alleen.

Alle versies van de consolespellen worden normaal gesproken ondersteund, ongeacht hun regio. Pc-spellen die niet in de referentiedatabases staan, worden aan hun inhoud herkend, en de launcher leest hun talen van de schijf.

Het dvd-gedeelte is gecertificeerd voor de originele Franse edities van de bonus-dvd's, maar niet voor de andere taalversies.

## Systeembestanden die u zelf levert

De launcher levert geen enkele BIOS en zegt niet waar u er een vindt: die komt van uw eigen console.

| Console | Bestand | Nodig? |
|---|---|---|
| PlayStation 1 | bestand scph5500, scph5501 of scph5502 (.bin) | Onmisbaar |
| PlayStation 2 | BIOS-bestand van uw console (.bin) | Onmisbaar |
| Xbox | twee bestanden: mcpx_1.0.bin en de flash-BIOS (Complex 4627) | Onmisbaar |
| PlayStation 3 | bestand PS3UPDAT.PUP (officiële site van Sony) | Onmisbaar; gratis te downloaden bij [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Voor de andere consoles is geen enkel bestand nodig.

## Controllers

Pc-spellen van jaar 1 tot 3: alle controllers worden geaccepteerd. Pc-spellen van jaar 4 tot 7 (twee delen): alleen Xbox-controllers (en Xbox-compatibele) worden ondersteund.

Echte GameCube-controllers: sluit ze aan met een USB-adapter (type Mayflash) in de pc-stand en installeer ze daarna met Accio Controllers. De Wii U-stand van de adapter wordt niet ondersteund.

Consolespellen accepteren alle controllers die Windows herkent. Installeer de uwe met **Accio Controllers**: de launcher onthoudt de knoppen en gebruikt ze daarna in alle spellen.

## Wii: Wiimote en Nunchuk

Wii-spellen: alleen met echte Wiimotes (gekoppeld via Bluetooth of een DolphinBar), met Nunchuk als het spel die vereist.

Er zijn twee manieren om ze te verbinden:

- via de **Bluetooth** van de pc, met **Accio Wiimote**, dat de koppeling regelt;
- via een **Mayflash DolphinBar**. De DolphinBar moet aangesloten zijn en uitsluitend in stand 4 staan: hij communiceert rechtstreeks met Dolphin.

De aanwijzer heeft twee bronnen van infrarood licht bij het scherm nodig. De DolphinBar heeft de zijne ingebouwd; met rechtstreekse Bluetooth voegt u een USB-infraroodbalk toe, of twee kaarsen.

## Xbox 360: Kinect

Harry Potter voor Kinect (Xbox 360): een echte Kinect is onmisbaar — Xbox 360-Kinect met voedingsadapter, of Kinect voor Xbox One / voor Windows met USB-adapter. Een webcam kan hem niet vervangen.

**Accio Kinect** installeert de driver, één keer en voorgoed.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): de PlayStation Move-controller en de PlayStation Eye-camera kunnen door de muis en een webcam worden nagebootst, maar de echte hardware wordt aangeraden. U hebt ook de fysieke Wonderbook-boeken van het spel nodig: de camera filmt ze om het verhaal tot leven te brengen.

- **Accio PlayStation Eye** installeert de camera, één keer en voorgoed.
- **Accio Move** koppelt de controller aan de Bluetooth van de pc. De USB-kabel dient om hem te koppelen en op te laden; daarna speelt u draadloos.
- Het fysieke boek blijft onmisbaar: geen enkel programma kan het vervangen.
