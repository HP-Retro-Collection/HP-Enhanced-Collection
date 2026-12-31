# Quellcode der geänderten Programme

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · **Deutsch** · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.de.md)

Wir liefern unsere eigene Version von sieben freien Programmen. Diese Seite nennt zu jedem die genaue Originalversion, unsere Änderungen, die Lizenz und den Weg, das Programm neu zu bauen.

Sie finden:

- im Ordner [`sources`](../../sources): unsere Patches und Bauskripte;
- auf der Seite [Versionen](../../../../releases): den **vollständigen Quellcode**, bereits gepatcht, ein Archiv pro Programm.

Unsere Ergänzungen sind im Code mit dem Wort `HPEC` gekennzeichnet. Die Kommentare sind auf Französisch. Sofern nicht anders angegeben, ist keine Änderung auf ein einzelnes Spiel zugeschnitten: Jede behebt ein allgemeines Verhalten.

**Diese Versionen verpflichten die Originalprojekte zu nichts.** Wenn ein Spiel in HP Enhanced Collection Probleme macht, melden Sie es hier und nicht dort.

| Programm | Originalversion | Lizenz | Ordner |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD (3 Klauseln) | [`xenia`](../../sources/xenia) |
| Dolphin-Core von RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 oder neuer | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT oder Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| DVD-Modul von VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 und libdvdcss 1.4.3 | GPL v2 oder neuer | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Geändert vom 30. November bis zum 10. Dezember 2026.

- **HD-Texturpakete**: deutlich schnellere Suche nach Ersatzbildern, fertig zusammengesetzte Seiten bleiben im Speicher, große Hintergründe werden beim Start vorbereitet, weitere Paletten desselben Bildes im Hintergrund dekodiert. Sekundenlange Hänger verschwinden.
- **Echtfarben**: Effekte, die das vorherige Bild neu zeichnen, behalten die Genauigkeit der Konsole. Beim Aufheben eines Gegenstands bleibt keine Spur mehr auf dem Bildschirm.
- **Transparenz**: Ein deckendes HD-Pixel behält die Halbtransparenz-Einstellung des Spiels.
- **CD-Laufwerk**: immer mit der Geschwindigkeit der echten Konsole. Beschleunigtes Lesen konnte eine Zwischensequenz blockieren.
- **Controller und Tastatur**: Ein sehr kurzer Druck geht nicht mehr verloren; jeder Druck bleibt mindestens vier Konsolenbilder lang sichtbar.
- **Anzeige**: nur noch ein Bild in der Warteschlange des Grafiktreibers, um die Verzögerung zwischen Controller und Bildschirm zu verkürzen.
- **Kompatibilitätsmeldung** beim Start ausgeblendet, wenn Meldungen abgeschaltet sind.

**Neu bauen**: Visual Studio 2022 und Qt 6.12.0. Starten Sie `construire_deps_allege.bat`, dann `construire_deps_fin.bat`, und kompilieren Sie `duckstation.sln` (Projekt `duckstation-qt`, Konfiguration `ReleaseLTCG`, Plattform `x64`).

## RPCS3 (PlayStation 3)

Geändert vom 4. bis zum 19. Dezember 2026. Jede Korrektur lässt sich mit der angegebenen Umgebungsvariable abschalten, um das ursprüngliche Verhalten wiederherzustellen.

- **Spieluhr während der Kompilierung angehalten**: Auf einem bescheidenen PC hielten die Spiele die Konsole für blockiert und brachen ab (`HPEC_GEL_HORLOGE=0`).
- **Ton**: an die Geschwindigkeit des PCs angepasster Puffer und bevorzugter Thread (`HPEC_SON_DABORD=0`); Speicher bleibt bis zum Spielende erhalten, gegen Hänger beim Beenden (`HPEC_FERMETURE_SON=0`).
- **Austausch zwischen Prozessoren**: Reihenfolge der Nachrichten wie auf der Konsole (`HPEC_BOITE_SYNC=0`), wartende SPU-Prozessoren werden schlafen gelegt (`HPEC_SOMMEIL_BOITE=0`).
- **Beenden**: Der Emulator hängt beim Verlassen eines Spiels nicht mehr.
- **Netzwerk**: Ist das Netzwerk der Konsole aus, bleibt kein Port mehr nach außen offen.
- **Maus**: fehlende Sperren ergänzt, gegen einen Absturz.
- **Videoaufzeichnung durch das Spiel**: Die aufgezeichnete Dauer stimmt.
- **PlayStation Eye**: USB-Brücke der Kamera nachgebildet (`HPEC_OV534=0`), virtuelle Kamera ohne Webcam (`HPEC_CAMERA_VIRTUELLE=0`) und echte Kamera, direkt über WinUSB gelesen, den generischen Treiber von Microsoft.
- **PlayStation Move**: virtueller, mit der Maus gesteuerter Controller, dessen Leuchtkugel ins Bild eingefügt wird (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), und echte Move-Controller über Bluetooth.
- **Diagnosewerkzeuge**, standardmäßig aus (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), ebenso ein experimentelles virtuelles Wonderbook (`HPEC_LIVRE=1`).

Das Auslesen der PlayStation Eye übernimmt die Abläufe des Linux-Treibers `ov534` (GPL v2 oder neuer: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Das Protokoll der Move stammt aus PS Move API (BSD, 2 Klauseln: Thomas Perl und Mitwirkende).

**Neu bauen**: Visual Studio 2022, Qt 6.12.1 mit Qt Multimedia, Vulkan-Header 1.4.341. Passen Sie den Pfad `RACINE` am Anfang der Skripte an, starten Sie einmal `construire_llvm.bat`, dann `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 und Kinect)

Geändert vom 2. bis zum 7. Dezember 2026.

- **Kinect-Spiele**: physischer Speicher wie auf der Konsole angeordnet, fehlende Avatare korrekt gemeldet, Neigungsmotor der Kamera tatsächlich angesteuert, Kalibrierungstaste, echte Position der Dateien auf der Disc.
- **Bescheidene Grafikkarten**: Ein Direct3D-12-Schreibvorgang, den manche Karten ablehnen, wird nicht mehr verwendet.
- **Sprache und Land** der Konsole einstellbar (`--user_language`, `--user_country`).
- **Semaphore**: Wartende Threads werden wie auf der Konsole geweckt (`hpec_reveil_apres_liberation`).
- **Tastatur**: standardmäßig aktiv; sie kann neben den Controllern den Platz eines Spielers einnehmen (`hpec_place_du_clavier`).
- **Vorbereitung der Grafik**: bleibt von Start zu Start auf der Festplatte erhalten (`hpec_cache_pso`), mit einem Fortschrittsbildschirm. Ein Spiel, das bei jedem Start 20 Minuten Vorbereitung brauchte, braucht nach dem ersten Mal keine mehr.
- **Diagnosewerkzeuge**, standardmäßig aus.

Die Anordnung des Speichers folgt den von dcwestra in xenia-edge veröffentlichten Messungen (BSD).

**Neu bauen**: Visual Studio 2022, CMake, Ninja und das Vulkan-SDK. Starten Sie `py xb_maison.py build --config=release` aus dem Ordner, der `source` enthält, dann `tools\kinect_runtime\build.ps1` für den Kinect-Teil.

## Dolphin-Core von RetroArch (GameCube und Wii)

Geändert am 3. Dezember 2026.

- **Wiederverbinden einer Wiimote**: Wenn ein Spiel einen Controller loslässt und später wieder auf ihn wartet, holt ein Tastendruck ihn zurück.
- **Ausschalten einer Wiimote**: bringt den Emulator nicht mehr zum Absturz.

**Neu bauen**: MSYS2 (mingw64) mit GCC, CMake und Ninja. Starten Sie `construire.ps1 -Configurer -LTO`, dann `construire.ps1 -LTO`.

## Ruffle (Flash-Inhalte der Bonus-DVDs)

Geändert am 22. November 2026.

- **Klick auf ein schräges Textfeld**: Geprüft wird das echte Rechteck des Feldes, wie im Flash Player. Zuvor ragte das Feld über und fing die Klicks benachbarter Schaltflächen ab.

**Neu bauen**: stabiles Rust mit dem Ziel `wasm32-unknown-unknown`, Node.js 24, binaryen 129 und wasm-bindgen 0.2.127. Starten Sie `construire.sh`.

## DVD-Modul von VLC

Geändert vom 22. November bis zum 19. Dezember 2026. Nur eine Datei von VLC wird ersetzt: `libdvdnav_plugin.dll`.

- **Schaltflächen**: auch außerhalb der Menüs hervorgehoben, dort, wo sich die Spiele der Bonus-DVDs befinden.
- **Spuren**: Ton und Teilbilder, die die Disc auswählt, werden beachtet; ausgeblendete Spuren zeigen nur ihre erzwungenen Bilder.
- **Übergänge**: Videos laufen bis zum letzten Bild, und Uhrsprünge zwischen zwei Szenen verursachen keine Unterbrechung mehr.
- **Standbilder**: Eine Szene aus einem einzigen Bild mit anschließender Musik erscheint sofort.
- **Fernbedienung**: Die Pfeiltasten bewegen die Auswahl, ohne im Video zu springen; „Zurück“ führt zum letzten Menü.
- **Direkte Wiedergabe** eines Disc-Abbilds, mit im Speicher angewandten Korrekturen (Variable `HPEC_CORRECTIFS`): Die Original-Disc wird nie verändert.

**Neu bauen**: llvm-mingw 20261117 (Variante msvcrt). Starten Sie `batir_module.ps1`.

## FreeJ2ME-Plus (Java-Handyspiele)

Geändert am 28. November und 20. Dezember 2026.

- **Tongenerator des Telefons** (`device://tone`): mit seinem Player verbunden. Zuvor blieb Der Gefangene von Askaban im Ladebildschirm hängen.
- **Leerzeichen in Pfaden**: Der Core startet Java mit Parametern in Anführungszeichen. Zuvor führte ein Ordner wie `Program Files` zu „Unable to access jarfile“.

**Neu bauen**: Wenden Sie `correctif.patch` an und starten Sie dann `ant` (Apache Ant und ein JDK 8) für das Java-Programm sowie `make` in `src/libretro` (MinGW-w64) für den RetroArch-Core. Geliefert werden die offiziellen Dateien, korrigiert durch `correctif_freej2me.py` und `correctif_coeur.py`.

## Unsere eigenen Werkzeuge

Diese Programme stammen von uns. Sie begleiten den Launcher und werden unter der Lizenz GPL v2 oder neuer veröffentlicht, samt ihren Bauskripten.

| Werkzeug | Aufgabe |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopiert eine Bonus-DVD und bereitet ihre PC-Inhalte vor. Enthält libdvdcss 1.4.3, unverändert. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Liest eine Disc auf einem anderen PC und sendet sie über das lokale Netzwerk, nur lesend. Enthält libdvdcss 1.4.3, unverändert. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Zeigt die PC-Inhalte der Bonus-DVDs: Originalseiten, Shockwave, QuickTime und Sprachsteuerung. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Zeigt die Flash-Seiten und das Video der Bonus-DVDs. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Koppelt Controller, Wiimotes und PlayStation Move über Bluetooth, auf Grundlage von Dolphin und PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Bindet Kinect und PlayStation Eye an WinUSB, den generischen Treiber von Microsoft, und liest den Zustand der Bluetooth-Controller. |
| [`compat_pc`](../../sources/outils/compat_pc) | Bringt die PC-Spiele von damals unter einem heutigen Windows zum Laufen. |
| [`rar3`](../../sources/outils/rar3) | Entpackt RAR-Archive der Version 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Prüft die Prüfsumme eines PlayStation-3-Spielabbilds. |
| [`freej2me`](../../sources/outils/freej2me) | Korrigiert FreeJ2ME-Plus: Ein Spiel blieb beim Laden hängen. |

## Unverändert gelieferte Programme

Python, NumPy, Pillow, 7-Zip, Qt, LLVM und SDL werden unverändert unter ihren eigenen Lizenzen geliefert. Die Adressen ihres Quellcodes stehen im Launcher unter **Homenum Revelio**. Die übrigen Emulatoren werden bei ihren Herausgebern heruntergeladen und nicht weitergegeben.
