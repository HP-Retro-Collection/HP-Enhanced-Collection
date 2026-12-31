# Benötigte Hardware

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · **Deutsch** · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.de.md)

## Der Computer

**System: Windows 10 oder Windows 11, 64 Bit.** Der Launcher wird unter Windows 11 entwickelt. Er ist auch für Windows 10 ausgelegt, wurde dort aber noch nicht auf einem echten Rechner ausprobiert: Ihre Rückmeldungen sind willkommen.

Die nötige Leistung hängt davon ab, welche Konsolen Sie spielen möchten.

| Zum Spielen von | Prozessor | Grafikkarte | Arbeitsspeicher |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, Handy, Bonus-DVDs | 2 neuere Kerne (ab 2016) | Integrierte Grafik mit Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 Kerne, AVX2-Befehle | Karte mit Vulkan oder Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 Kerne oder mehr | Eigene Grafikkarte, Niveau NVIDIA GTX 980 Ti oder besser | 16 GB |

Das sind Richtwerte, keine Hürden: Der Launcher sperrt nichts. Sie stammen aus unseren Tests und den von den Emulatoren veröffentlichten Anforderungen ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). Die meisten Tests liefen auf einem bescheidenen Notebook mit 2 Kernen, integrierter Grafik und 12 GB Arbeitsspeicher: Oft genügt es, die Auflösung im Reiter „Anzeige“ zu senken, damit ein Spiel wieder flüssig läuft.

- **Speicherplatz**: rund 5 GB für den Launcher und seine Komponenten. Die vollständige Sammlung belegt rund 300 GB; sie kann auf einem anderen Laufwerk liegen.
- **Internetverbindung**: beim ersten Start nötig, danach für die Trailer der Spiele. Anschließend läuft alles offline.
- **Bildschirm**: bis zu 4K.

## Ihre Spiele

| Medium | So wird es installiert |
|---|---|
| PlayStation-1- und PlayStation-2-Spiele, Bonus-DVDs | Direkt aus einem CD/DVD-Laufwerk oder von einer Kopie |
| Alle anderen Spiele | Von einer Kopie Ihres Exemplars: Disc-Abbild, ROM oder zip-, rar- oder 7z-Archiv |

Ihr PC hat kein Laufwerk? Ein anderer Computer im selben lokalen Netzwerk kann die Disc für ihn lesen: Accio legt auf Ihrem Desktop ein kleines Programm ab, das Sie dorthin kopieren. Es liest nur.

Alle Versionen der Konsolenspiele sollten unabhängig von ihrer Region unterstützt werden. PC-Spiele, die in den Referenzdatenbanken fehlen, werden an ihrem Inhalt erkannt, und der Launcher liest ihre Sprachen von der Disc.

Der DVD-Bereich ist für die französischen Originalausgaben der Bonus-DVDs zertifiziert, nicht aber für ihre anderen Lokalisierungen.

## Bereitzustellende Systemdateien

Der Launcher liefert kein BIOS und sagt nicht, wo man eines findet: Es stammt aus Ihrer eigenen Konsole.

| Konsole | Datei | Nötig? |
|---|---|---|
| PlayStation 1 | Datei scph5500, scph5501 oder scph5502 (.bin) | Unverzichtbar |
| PlayStation 2 | BIOS-Datei Ihrer Konsole (.bin) | Unverzichtbar |
| Xbox | zwei Dateien: mcpx_1.0.bin und das Flash-BIOS (Complex 4627) | Unverzichtbar |
| PlayStation 3 | Datei PS3UPDAT.PUP (offizielle Website von Sony) | Unverzichtbar; kostenloser Download bei [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Für die übrigen Konsolen wird keine Datei benötigt.

## Controller

PC-Spiele der Jahre 1 bis 3: alle Controller werden akzeptiert. PC-Spiele der Jahre 4 bis 7 (beide Teile): nur Xbox-Controller (und Xbox-kompatible) werden unterstützt.

Originale GameCube-Controller: über einen USB-Adapter (Typ Mayflash) im PC-Modus anschließen und dann mit Accio Controller installieren. Der Wii-U-Modus des Adapters wird nicht unterstützt.

Konsolenspiele akzeptieren alle von Windows erkannten Controller. Installieren Sie Ihren mit **Accio Controller**: Der Launcher merkt sich seine Tasten und verwendet sie danach in allen Spielen.

## Wii: Wiimote und Nunchuk

Wii-Spiele: nur mit echten Wii-Fernbedienungen (über Bluetooth oder eine DolphinBar gekoppelt), mit ihrem Nunchuk, wenn das Spiel ihn verlangt.

Es gibt zwei Wege, sie zu verbinden:

- über das **Bluetooth** des PCs, mit **Accio Wiimote**, das sich um die Kopplung kümmert;
- über eine **Mayflash DolphinBar**. Die DolphinBar muss angeschlossen und ausschließlich auf Modus 4 eingestellt sein: Sie kommuniziert direkt mit Dolphin.

Der Zeiger braucht zwei Infrarot-Lichtquellen in der Nähe des Bildschirms. Die DolphinBar hat ihre eigenen; bei direktem Bluetooth ergänzen Sie eine USB-Infrarotleiste oder zwei Kerzen.

## Xbox 360: Kinect

Harry Potter für Kinect (Xbox 360): ein echtes Kinect ist unverzichtbar — Kinect für Xbox 360 mit seinem Netzteil oder Kinect für Xbox One / für Windows mit seinem USB-Adapter. Eine Webcam kann es nicht ersetzen.

**Accio Kinect** installiert den Treiber, ein für alle Mal.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): der PlayStation-Move-Controller und die PlayStation-Eye-Kamera lassen sich mit der Maus und einer Webcam nachahmen, die echte Hardware wird aber empfohlen. Außerdem werden die physischen Wonderbook-Bücher des Spiels benötigt: Die Kamera filmt sie, um die Geschichte zum Leben zu erwecken.

- **Accio PlayStation Eye** installiert die Kamera, ein für alle Mal.
- **Accio Move** koppelt den Controller mit dem Bluetooth des PCs. Das USB-Kabel dient zum Koppeln und Aufladen; danach wird kabellos gespielt.
- Das physische Buch bleibt unverzichtbar: Kein Programm kann es ersetzen.
