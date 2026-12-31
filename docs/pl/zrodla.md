# Źródła zmodyfikowanych programów

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · **Polski** · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.pl.md)

Dostarczamy własną wersję siedmiu wolnych programów. Dla każdego z nich ta strona podaje dokładną oryginalną wersję, nasze zmiany, licencję i sposób ponownego zbudowania programu.

Znajdziesz tu:

- w folderze [`sources`](../../sources): nasze poprawki i nasze skrypty budowania;
- na stronie [Wersje](../../../../releases): **pełne źródła**, już poprawione, jedno archiwum na program.

Nasze dodatki są oznaczone w kodzie słowem `HPEC`. Komentarze są po francusku. O ile nie zaznaczono inaczej, żadna zmiana nie dotyczy jednej konkretnej gry: każda poprawia ogólne zachowanie.

**Oryginalne projekty nie odpowiadają za te wersje.** Jeśli jakaś gra sprawia problem w HP Enhanced Collection, zgłoś to tutaj, a nie u nich.

| Program | Oryginalna wersja | Licencja | Folder |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | 3-klauzulowa BSD | [`xenia`](../../sources/xenia) |
| Rdzeń Dolphin z RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 lub nowsza | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT lub Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Moduł DVD z VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 i libdvdcss 1.4.3 | GPL v2 lub nowsza | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Zmodyfikowany od 30 listopada do 10 grudnia 2026.

- **Pakiety tekstur HD**: znacznie szybsze wyszukiwanie zastępczych obrazów, już złożone strony trzymane w pamięci, duże tła przygotowywane przy uruchomieniu, inne palety tego samego obrazu dekodowane w tle. Kilkusekundowe zacięcia znikają.
- **Prawdziwe kolory**: efekty, które ponownie rysują poprzedni obraz, zachowują dokładność konsoli. Podniesienie przedmiotu nie zostawia już smugi na ekranie.
- **Przezroczystość**: nieprzezroczysty piksel HD zachowuje ustawienie półprzezroczystości gry.
- **Napęd CD**: zawsze z szybkością prawdziwej konsoli. Przyspieszony odczyt mógł zablokować scenę filmową.
- **Kontrolery i klawiatura**: bardzo krótkie naciśnięcie nie przepada; każde naciśnięcie pozostaje widoczne przez co najmniej cztery klatki konsoli.
- **Wyświetlanie**: tylko jedna klatka z wyprzedzeniem w sterowniku graficznym, aby skrócić opóźnienie między kontrolerem a ekranem.
- **Komunikat o zgodności** ukryty przy uruchomieniu, gdy komunikaty są wyłączone.

**Ponowne zbudowanie**: Visual Studio 2022 i Qt 6.12.0. Uruchom `construire_deps_allege.bat`, następnie `construire_deps_fin.bat`, a potem skompiluj `duckstation.sln` (projekt `duckstation-qt`, konfiguracja `ReleaseLTCG`, platforma `x64`).

## RPCS3 (PlayStation 3)

Zmodyfikowany od 4 do 19 grudnia 2026. Każdą poprawkę można wyłączyć podaną zmienną środowiskową, aby przywrócić pierwotne zachowanie.

- **Zegar gry wstrzymywany podczas kompilacji**: na skromnym komputerze gry uznawały, że konsola się zawiesiła, i zatrzymywały się (`HPEC_GEL_HORLOGE=0`).
- **Dźwięk**: zapas dostosowany do szybkości komputera i wątek o wysokim priorytecie (`HPEC_SON_DABORD=0`); pamięć zachowana do końca gry, przeciw zawieszeniom przy zamykaniu (`HPEC_FERMETURE_SON=0`).
- **Wymiana między procesorami**: kolejność komunikatów wierna konsoli (`HPEC_BOITE_SYNC=0`) i usypianie oczekujących procesorów SPU (`HPEC_SOMMEIL_BOITE=0`).
- **Zamykanie**: emulator nie zawiesza się już przy wychodzeniu z gry.
- **Sieć**: gdy sieć konsoli jest wyłączona, żaden port nie jest już otwierany na zewnątrz.
- **Mysz**: dodane brakujące blokady, przeciw awarii.
- **Nagrywanie wideo przez grę**: nagrany czas trwania jest prawidłowy.
- **PlayStation Eye**: odwzorowany mostek USB kamery (`HPEC_OV534=0`), wirtualna kamera bez kamery internetowej (`HPEC_CAMERA_VIRTUELLE=0`) oraz prawdziwa kamera odczytywana bezpośrednio przez WinUSB, uniwersalny sterownik firmy Microsoft.
- **PlayStation Move**: wirtualny kontroler sterowany myszą, z jego świecącą kulą wstawioną w obraz (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), oraz prawdziwe kontrolery Move połączone przez Bluetooth.
- **Narzędzia diagnostyczne** domyślnie wyłączone (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), podobnie jak eksperymentalna wirtualna książka Wonderbook (`HPEC_LIVRE=1`).

Odczyt PlayStation Eye korzysta z sekwencji sterownika `ov534` z systemu Linux (GPL v2 lub nowsza: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). Protokół kontrolerów Move pochodzi z PS Move API (2-klauzulowa BSD: Thomas Perl i współtwórcy).

**Ponowne zbudowanie**: Visual Studio 2022, Qt 6.12.1 z Qt Multimedia, nagłówki Vulkan 1.4.341. Dostosuj ścieżkę `RACINE` na początku skryptów, uruchom raz `construire_llvm.bat`, a następnie `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 i Kinect)

Zmodyfikowana od 2 do 7 grudnia 2026.

- **Gry Kinect**: pamięć fizyczna rozmieszczona jak na konsoli, brak awatarów zgłaszany prawidłowo, silniczek pochylania kamery naprawdę sterowany, przycisk kalibracji, rzeczywiste położenie plików na płycie.
- **Skromne karty graficzne**: zapis Direct3D 12, który niektóre karty odrzucają, nie jest już używany.
- **Język i kraj** konsoli można ustawić (`--user_language`, `--user_country`).
- **Semafory**: oczekujące wątki są budzone jak na konsoli (`hpec_reveil_apres_liberation`).
- **Klawiatura**: domyślnie włączona; może zająć miejsce gracza obok kontrolerów (`hpec_place_du_clavier`).
- **Przygotowanie grafiki**: zachowywane na dysku między uruchomieniami (`hpec_cache_pso`), z ekranem postępu. Gra, która przy każdym uruchomieniu wymagała 20 minut przygotowań, po pierwszym nie wymaga już żadnych.
- **Narzędzia diagnostyczne** domyślnie wyłączone.

Rozmieszczenie pamięci opiera się na pomiarach opublikowanych przez dcwestra w xenia-edge (BSD).

**Ponowne zbudowanie**: Visual Studio 2022, CMake, Ninja i Vulkan SDK. Uruchom `py xb_maison.py build --config=release` z folderu zawierającego `source`, a następnie `tools\kinect_runtime\build.ps1` dla części Kinect.

## Rdzeń Dolphin z RetroArch (GameCube i Wii)

Zmodyfikowany 3 grudnia 2026.

- **Ponowne połączenie Wiimote**: gdy gra porzuca kontroler, a potem znów na niego czeka, wystarczy nacisnąć przycisk.
- **Wyłączenie Wiimote**: nie powoduje już awarii emulatora.

**Ponowne zbudowanie**: MSYS2 (mingw64) z GCC, CMake i Ninja. Uruchom `construire.ps1 -Configurer -LTO`, a następnie `construire.ps1 -LTO`.

## Ruffle (części Flash płyt DVD z dodatkami)

Zmodyfikowany 22 listopada 2026.

- **Kliknięcie pochylonego pola tekstowego**: sprawdzany jest prawdziwy prostokąt pola, jak w programie Flash Player. Wcześniej pole wychodziło poza swój obszar i przejmowało kliknięcia sąsiednich przycisków.

**Ponowne zbudowanie**: stabilny Rust z celem `wasm32-unknown-unknown`, Node.js 24, binaryen 129 i wasm-bindgen 0.2.127. Uruchom `construire.sh`.

## Moduł DVD z VLC

Zmodyfikowany od 22 listopada do 19 grudnia 2026. Zastępowany jest tylko jeden plik VLC: `libdvdnav_plugin.dll`.

- **Przyciski**: podświetlane także poza menu, tam gdzie znajdują się gry z płyt DVD z dodatkami.
- **Ścieżki**: dźwięk i podobrazy wybrane przez płytę są respektowane; ukryte ścieżki wyświetlają tylko swoje wymuszone obrazy.
- **Przejścia**: filmy są odtwarzane do ostatniej klatki, a przerwy zegara między dwiema scenami nie powodują już przycięć.
- **Nieruchome ekrany**: scena złożona z jednego obrazu, po którym następuje muzyka, wyświetla się natychmiast.
- **Pilot**: strzałki przesuwają zaznaczenie bez przewijania filmu; „Powrót” prowadzi do ostatniego menu.
- **Bezpośrednie odtwarzanie** obrazu płyty, z poprawkami nakładanymi w pamięci (zmienna `HPEC_CORRECTIFS`): oryginalna płyta nigdy nie jest modyfikowana.

**Ponowne zbudowanie**: llvm-mingw 20261117 (wariant msvcrt). Uruchom `batir_module.ps1`.

## FreeJ2ME-Plus (gry na telefony w języku Java)

Zmodyfikowany 28 listopada i 20 grudnia 2026.

- **Generator dźwięków telefonu** (`device://tone`): połączony ze swoim odtwarzaczem. Wcześniej Więzień Azkabanu zatrzymywał się na ekranie ładowania.
- **Spacje w ścieżkach**: rdzeń uruchamia środowisko Java z parametrami w cudzysłowach. Wcześniej folder taki jak `Program Files` powodował błąd „Unable to access jarfile”.

**Ponowne zbudowanie**: nałóż `correctif.patch`, a następnie uruchom `ant` (Apache Ant i JDK 8) dla programu w języku Java oraz `make` w `src/libretro` (MinGW-w64) dla rdzenia RetroArch. Dostarczane pliki to pliki oficjalne, poprawione przez `correctif_freej2me.py` i `correctif_coeur.py`.

## Nasze własne narzędzia

Te programy są nasze. Towarzyszą launcherowi i są publikowane na licencji GPL v2 lub nowszej, razem ze skryptami budowania.

| Narzędzie | Rola |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Kopiuje płytę DVD z dodatkami i przygotowuje jej zawartość na PC. Zawiera niezmienioną bibliotekę libdvdcss 1.4.3. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Odczytuje płytę na innym komputerze i wysyła ją przez sieć lokalną, tylko do odczytu. Zawiera niezmienioną bibliotekę libdvdcss 1.4.3. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Wyświetla część na PC płyt DVD z dodatkami: oryginalne strony, Shockwave, QuickTime i sterowanie głosem. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Wyświetla strony Flash i filmy z płyt DVD z dodatkami. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Paruje przez Bluetooth kontrolery, Wiimote i PlayStation Move, na podstawie Dolphin i PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Łączy Kinect i PlayStation Eye z WinUSB, uniwersalnym sterownikiem firmy Microsoft, i odczytuje stan kontrolerów Bluetooth. |
| [`compat_pc`](../../sources/outils/compat_pc) | Pozwala grom na PC z epoki działać we współczesnym systemie Windows. |
| [`rar3`](../../sources/outils/rar3) | Rozpakowuje archiwa RAR w wersji 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Sprawdza sumę kontrolną obrazu gry na PlayStation 3. |
| [`freej2me`](../../sources/outils/freej2me) | Poprawia FreeJ2ME-Plus: jedna z gier zatrzymywała się podczas ładowania. |

## Programy dostarczane bez zmian

Python, NumPy, Pillow, 7-Zip, Qt, LLVM i SDL są dostarczane w niezmienionej postaci, na ich własnych licencjach. Adresy ich źródeł znajdują się w launcherze, w sekcji **Homenum Revelio**. Pozostałe emulatory są pobierane od ich wydawców i nie są rozpowszechniane.
