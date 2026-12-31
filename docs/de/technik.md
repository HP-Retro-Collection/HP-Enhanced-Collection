# Technische Dokumentation

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · **Deutsch** · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.de.md)

## Überblick

Der Launcher ist ein natives Windows-Fenster, das seine Oberfläche mit Microsoft Edge WebView2 anzeigt. Dahinter arbeitet eine in Python geschriebene Engine, die mitgeliefert und vom Rest des PCs isoliert ist. Beide kommunizieren über einen privaten Windows-Kanal: Es wird kein Netzwerkport geöffnet, und von außen ist nichts erreichbar.

Beim Start eines Spiels geht die Engine so vor:

1. Sie wählt den passenden Emulator oder die passende Spiel-Engine.
2. Sie schreibt deren Einstellungen: Auflösung, Bildformat, Sprache, Controller, Speicherstände.
3. Sie startet das Spiel im Vollbild und wartet auf sein Ende, um zur Oberfläche zurückzukehren.

| Plattform | Verwendetes Programm | Version |
|---|---|---|
| Windows, Jahre 1 bis 3 | Unsere Ersatz-Engines | im Launcher enthalten |
| Windows, Jahre 4 bis 7 und Extras | Das Originalspiel | — |
| PlayStation 1 | GooseStation | 0.3, geändert |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, geändert |
| PSP | PPSSPP, in RetroArch | neueste Version |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, geändert |
| GameCube, Wii | Dolphin, in RetroArch | November 2026, geändert |
| Game Boy Color, Game Boy Advance | mGBA, in RetroArch | neueste Version |
| DS | melonDS DS, in RetroArch | neueste Version |
| Handy (Java) | FreeJ2ME-Plus, in RetroArch | Dezember 2026, geändert |
| Bonus-DVDs | VLC, Ruffle, Shockwave und QuickTime | 3.0.24 bei VLC, geändert |

Die Änderungen sind unter [Quellcode der geänderten Programme](quellcode.md) beschrieben.

## Die Ersatz-Engines der ersten drei Windows-Spiele

Accio installiert das Spiel aus Ihrer Kopie und setzt dann unsere Engines an die Stelle der Originalprogramme. Diese werden beiseitegelegt, nie gelöscht.

**Darstellung.** Ein und derselbe DirectX-11-Grafikkern bedient alle drei Spiele. Er spricht direkt mit der Grafikkarte, ohne Übersetzer dazwischen. Bei den ersten beiden Spielen ging er vom [Direct3D-9-Renderer von Chris Dohnal](https://www.cwdohnal.com/utglr/) für Unreal Tournament aus, der seinerseits auf dem OpenGL-Renderer von Daniel Vogel und Epic Games beruht; wir haben ihn auf DirectX 11 portiert und erweitert.

| Verbesserung | Was sie bewirkt | Voreinstellung |
|---|---|---|
| HD-Beleuchtung | 4-mal feinere Lichtschatten | Ein |
| HDR | Das Auge gewöhnt sich an das Licht | Ein |
| Leuchten | Lichthof um helle Bereiche | Ein |
| Spiegelungen | Polierte Böden, die die Szene spiegeln | Ein |
| Rundungen | Weniger kantige Figuren | Ein |
| Umgebungsschatten | Abgedunkelte Ecken und Vertiefungen | Aus (anspruchsvoll) |
| Ultimative Qualität | Bild in doppelter Auflösung berechnet | Aus (anspruchsvoll) |

Weitere Verbesserungen sind dauerhaft aktiv: 8-fache Kantenglättung, geglättetes Laub und Haar, weiche Umgebungsschatten, Beleuchtung pro Pixel, Schlagschatten, Partikel, die mit der Umgebung verschmelzen, höchste Detailstufe auf jede Entfernung, genauerer Tiefenpuffer.

**Bildrate.** Das Spiel folgt der Frequenz des Bildschirms, ohne dass sich seine Geschwindigkeit ändert. Das erste Spiel teilt seine Zeit in kleine Schritte auf: Fallen und Rätsel bleiben auch auf einem langsamen PC korrekt.

**Bildschirm.** Randloses Vollbild, auf dem Bildschirm und mit der Frequenz Ihrer Wahl. Das Sichtfeld wird wirklich erweitert; das Bild wird weder gestreckt noch beschnitten. Die Texte des dritten Spiels bleiben in 4K lesbar.

**Behobene Fehler des Originals.**

| Spiel | Fehler | Ursache |
|---|---|---|
| Erstes | Mrs Norris hängt am Bücherregal fest | Ihr Sprung reichte nur um Haaresbreite über das Möbelstück; verfehlte sie ihn, lief sie endlos dagegen |
| Erstes | Bohne oder Schokofrosch fliegt nach dem Aufsammeln in die Ferne statt zum oberen Bildschirmrand | Bei der Ankunft wurde die Entfernung durch eine Restzeit von fast null geteilt |
| Erstes und zweites | Zu schnelle oder stehende Fackelflammen auf einem schnellen Bildschirm | Das im Level gespeicherte Alter der Flammen ist so groß, dass der Computer die zwischen zwei Bildern vergangene Zeit rundete |
| Zweites | Zauberblock, der im Goyle-Level nicht aus dem Kamin fällt | Am Rand blieb der Block an der Kante des Bodens hängen, über den er glitt; die Engine hielt sie für eine Wand |
| Zweites | Geheimnis-Zähler, der im Level zur Kammer bei 3 von 4 stehen bleibt | Zwei Nischen öffnen sich mit Lumos, doch die Markierung der einen war abgeschaltet: Sie wurde nie gezählt |
| Zweites | Zielen nach bestimmten Zwischensequenzen unmöglich, weil die Kamera hängen blieb | Eine Kameraeinstellung, die die Zwischensequenz aktiv ließ; das Zielen ging dann stets vom selben Punkt aus |
| Drittes | Zähler der Bibliothek, der nicht vorhandene Geheimgänge anzeigt | Vier Markierungen vom Schlossgelände, mit der Kulisse der Eröffnungssequenz kopiert, wurden mitgezählt |
| Drittes | Zähler der Hippogreif-Rennen, der auf einem Breitbildschirm falsch sitzt | Seine Höhe wurde aus der Breite des Bildschirms berechnet |
| Drittes | Türen in Hogwarts bleiben geschlossen, wenn Harry näher kommt, vor allem bei mehr als 100 Bildern pro Sekunde | Die Engine meldete die Berührung etwas zu früh; die echte Berührung kurz danach wurde von der Tür abgewiesen |

## Experimentell unterstützte Spiele

Diese Spiele gelten bei den offiziellen Emulatoren noch nicht als spielbar. Mit unseren geänderten Versionen laufen sie.

| Spiel | Offizieller Stand | In HP Enhanced Collection |
|---|---|---|
| Jahr 7, Teile 1 und 2 (PlayStation 3) | „Ingame“: Das Spiel startet, gilt aber nicht als spielbar | Spielbar; das Tempo hängt vom PC ab |
| Wonderbook, beide Bücher (PlayStation 3) | „Intro“: Das Spiel kommt nicht über die Einleitung hinaus | Installation, Kalibrierung, Kamera und Move funktionieren |
| Kinect-Spiel (Xbox 360) | Kinect nicht unterstützt | Mit einem echten Kinect von Anfang bis Ende spielbar |

Stand laut der Kompatibilitätsliste von RPCS3 vom November 2026 und, bei Xenia, laut der offiziellen Version.

## Die Ordner

| Ordner | Inhalt |
|---|---|
| Installationsordner | Der Launcher, die Emulatoren, die Cover, die Trailer |
| Ordner der Sammlung, von Ihnen gewählt | Ihre Spiele, nach Plattform sortiert |
| `Documents\Enhanced Collection Saves` | Alle Speicherstände, nach Plattform und dann nach Spiel |

Das Installationsprogramm legt alle diese Ordner an. Beim Deinstallieren eines Spiels mit Depulso werden seine Speicherstände nie gelöscht, und das Deinstallieren des Launchers rührt weder Ihre Spiele noch Ihre Speicherstände an. Denken Sie daran, diesen Ordner vor einem PC-Wechsel zu kopieren: Er enthält Ihren gesamten Fortschritt.

## Was der Launcher herunterlädt

Beim ersten Start holt er bei den jeweiligen Herausgebern die Programme, die er nicht weitergeben darf oder bei denen es keinen Grund dafür gibt. Bietet der Herausgeber eine feste Version an, ist die SHA-256-Prüfsumme der Datei im Launcher hinterlegt, und jede abweichende Datei wird abgelehnt.

| Komponente | Website | Prüfung |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Feste Prüfsumme |
| Cores mGBA, melonDS DS und PPSSPP, Systemdateien von Dolphin | buildbot.libretro.com | Inhalt des Archivs |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Feste Prüfsumme |
| Java-Umgebung von FreeJ2ME-Plus 1.53 | github.com | Feste Prüfsumme |
| VLC 3.0.24 | download.videolan.org | Feste Prüfsumme |
| yt-dlp, Deno | github.com | Mit der Datei veröffentlichte Prüfsumme |
| FFmpeg 9.1 | github.com | Feste Prüfsumme |
| Shockwave Player 12.3, QuickTime-3-Xtra | macromedia.com (Adobe) | Feste Prüfsumme |
| QuickTime 7.7.9 | apple.com | Feste Prüfsumme |
| Visual C++ und DirectX 9 | download.microsoft.com | Signatur von Microsoft |

Die Trailer der Spiele stammen von YouTube und bleiben auf Ihrem PC; der Launcher gibt sie nicht weiter.

Shockwave und QuickTime dienen nur den PC-Inhalten der Bonus-DVDs. Sie werden in den Ordner des Launchers entpackt, ohne in Windows installiert zu werden: Weder Ihr Browser noch Ihre anderen Programme sehen sie.

## Unterstützte Formate

- **Module**: gba, gbc, gb, nds, ids, dsi
- **Discs**: iso, bin und cue, img und ccd, mdf und mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube und Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Handy**: jar
- **Archive**: zip, rar, 7z, auch mehrteilig
- **PC-Spiele auf mehreren CDs**: Geben Sie das Abbild oder Archiv einer beliebigen CD an, die anderen werden im selben Ordner gefunden

Accio erkennt ein Spiel an seinem Inhalt, nie am Dateinamen, und vergleicht dann seine Prüfsumme mit den Datenbanken Redump, No-Intro, JARchive oder GOG. Eine Konsolenkopie, die dort fehlt, kann angenommen werden; sie wird dann als nicht zertifiziert gekennzeichnet.

Ein PC-Spiel, das dort fehlt, wird an den Dateien erkannt, die alle seine Ausgaben gemeinsam haben: Karten, Musik, Texturen, Kulissen. Accio gibt dann an, ob es bestätigt ist, wenn alle diese Dateien die Originale sind, oder geändert. Die Sprachen werden von der Disc selbst gelesen: Spanisch, Italienisch, Portugiesisch, Englisch, Französisch, Deutsch, Niederländisch, Dänisch, Schwedisch, Polnisch, Norwegisch oder Russisch, je nach Ausgabe. Auch Sprachen, die der Launcher nicht spricht (Tschechisch, Ungarisch, Koreanisch…), werden gelesen: Eine Ausgabe, die keine andere hat, startet in ihrer eigenen.

## Mods und Texturpakete

Accio analysiert das Archiv einer Mod vor der Installation. Es findet heraus, für welches Spiel sie gedacht ist, prüft, ob nichts fehlt, und bittet um Ihre Zustimmung. Die Dateien des Originalspiels bleiben erhalten: Depulso entfernt die Mod und versetzt das Spiel in seinen vorherigen Zustand. In Mods enthaltene Installationsprogramme werden nie ausgeführt.

Die allermeisten Mods für die ersten drei Windows-Spiele funktionieren: Von 18 untersuchten Community-Mods sind 16 spielbar. Die beiden anderen benötigen Dateien aus anderen Mods, die in ihrem Archiv fehlen.

## Privatsphäre

- Kein Konto, keine Werbung, keine Nutzungsstatistik.
- Der Launcher sendet weder die Liste Ihrer Spiele noch Ihre Speicherstände noch irgendwelche Angaben über Ihren PC.
- Er verbindet sich nur für die oben beschriebenen Downloads mit dem Internet.
- Der Agent zum Lesen der Discs spricht nur mit Ihrem lokalen Netzwerk und nur, wenn Sie ihn starten.
- WebView2 ist eine Windows-Komponente: Sie richtet sich nach den Datenschutzeinstellungen Ihres Systems.

## Windows-Warnung beim ersten Start

Das Programm ist nicht mit einem kostenpflichtigen Zertifikat signiert. Windows kann deshalb „Der Computer wurde durch Windows geschützt“ anzeigen. Prüfen Sie vor dem Fortfahren, ob es die richtige Datei ist: Ihre SHA-256-Prüfsumme steht auf der Seite jeder Version.

```powershell
Get-FileHash .\dateiname.exe -Algorithm SHA256
```

Weicht die Prüfsumme ab, starten Sie die Datei nicht.

Stimmt sie überein, sind drei Fälle möglich.

- **Ein blaues Fenster erscheint.** Klicken Sie auf „Weitere Informationen“ und dann auf „Trotzdem ausführen“.
- **Die Datei ist verschwunden: Der Virenschutz hat sie in Quarantäne verschoben.** Das hängt vom PC ab: Bei unseren Tests geschah es auf einem von zwei Computern. Öffnen Sie „Windows-Sicherheit“, dann „Schutzverlauf“, wählen Sie die Datei aus, stellen Sie sie wieder her und prüfen Sie dann ihre Prüfsumme. Sie müssen weder den Virenschutz abschalten noch einen ganzen Ordner ausschließen. Wird die Datei erneut blockiert, melden Sie es uns bitte mit dem angezeigten Namen der Bedrohung.
- **„Smart App Control“ lehnt das Programm ab.** Dieser Schutz von Windows 11, der nur auf manchen PCs aktiv ist, blockiert unsignierte Programme, die er nicht kennt, und Microsoft sieht keine Ausnahme für ein einzelnes Programm vor. Man müsste ihn für den gesamten PC ausschalten, unter „Windows-Sicherheit“, „App- und Browsersteuerung“. Überlegen Sie es sich gut: Je nach Windows-Version kann das erneute Einschalten ein Zurücksetzen des PCs erfordern. Ist Ihnen dieser Schutz wichtig, behalten Sie ihn und installieren Sie den Launcher auf einem anderen Computer.

## Bekannte Grenzen

- Alle Versionen der Konsolenspiele sollten unabhängig von ihrer Region unterstützt werden. PC-Spiele, die in den Referenzdatenbanken fehlen, werden an ihrem Inhalt erkannt, und der Launcher liest ihre Sprachen von der Disc.
- Der DVD-Bereich ist für die französischen Originalausgaben der Bonus-DVDs zertifiziert, nicht aber für ihre anderen Lokalisierungen.
- Die Links zu den alten Internetseiten sind deaktiviert. Die Demos der damaligen Videospiele starten nicht: Diese Spiele sind als Vollversion in der Sammlung enthalten.
- Für Harry Potter und die Kammer des Schreckens unter Windows werden die 64-Bit-Version von MetallicaFan212 und alle dazugehörigen Mods leider noch nicht unterstützt: Der Wille ist da, doch ohne ihren Quellcode ist die Aufgabe technisch kompliziert.
- Xbox, Xbox 360 und PlayStation 3: Das Ergebnis hängt von der Leistung Ihres PCs ab (Prozessor, Grafikkarte, Arbeitsspeicher). Es sind die am schwersten zu emulierenden Konsolen.
- Wonderbook: Das physische Buch ist unverzichtbar, da die Kamera es erkennen muss. Unsere Tests reichen bis zu der Stelle, an der das Spiel dieses Buch verlangt; was danach kommt, konnten wir noch nicht prüfen.
- Die PC-Spiele der Jahre 4 bis 7 akzeptieren nur Xbox- und kompatible Controller: Das ist eine Grenze der Spiele selbst.
