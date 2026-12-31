# Dokumentacja techniczna

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · **Polski** · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.pl.md)

## Ogólny obraz

Launcher to natywne okno systemu Windows, które wyświetla swój interfejs za pomocą Microsoft Edge WebView2. Za nim działa silnik w języku Python, wbudowany i odizolowany od reszty komputera. Oba komunikują się prywatnym kanałem systemu Windows: żaden port sieciowy nie jest otwierany i nic nie jest dostępne z zewnątrz.

Przy uruchamianiu gry silnik:

1. wybiera odpowiedni emulator lub silnik gry;
2. zapisuje jego ustawienia: rozdzielczość, format obrazu, język, kontrolery, zapisy;
3. uruchamia grę na pełnym ekranie, a potem czeka na jej zamknięcie, aby wrócić do interfejsu.

| Platforma | Używany program | Wersja |
|---|---|---|
| Windows, lata od 1 do 3 | Nasze zastępcze silniki | dostarczane z launcherem |
| Windows, lata od 4 do 7 i dodatki | Oryginalna gra | — |
| PlayStation 1 | GooseStation | 0.3, zmodyfikowany |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, zmodyfikowany |
| PSP | PPSSPP, w RetroArch | najnowsza wersja |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, zmodyfikowana |
| GameCube, Wii | Dolphin, w RetroArch | listopad 2026, zmodyfikowany |
| Game Boy Color, Game Boy Advance | mGBA, w RetroArch | najnowsza wersja |
| DS | melonDS DS, w RetroArch | najnowsza wersja |
| Gry mobilne (Java) | FreeJ2ME-Plus, w RetroArch | grudzień 2026, zmodyfikowany |
| Płyty DVD z dodatkami | VLC, Ruffle, Shockwave i QuickTime | 3.0.24 dla VLC, zmodyfikowany |

Zmiany są opisane na stronie [Źródła zmodyfikowanych programów](zrodla.md).

## Zastępcze silniki trzech pierwszych gier dla Windows

Accio instaluje grę z Twojej kopii, a następnie umieszcza nasze silniki w miejscu oryginalnych programów. Te ostatnie są odkładane na bok, nigdy nie są usuwane.

**Renderowanie.** Ten sam rdzeń graficzny DirectX 11 obsługuje wszystkie trzy gry. Komunikuje się bezpośrednio z kartą graficzną, bez żadnego pośrednika. W przypadku dwóch pierwszych gier punktem wyjścia był [renderer Direct3D 9 Chrisa Dohnala](https://www.cwdohnal.com/utglr/) dla Unreal Tournament, który sam wywodzi się z renderera OpenGL Daniela Vogela i Epic Games; przenieśliśmy go na DirectX 11 i rozbudowaliśmy.

| Ulepszenie | Co robi | Domyślnie |
|---|---|---|
| Oświetlenie HD | 4 razy dokładniejsze cienie świateł | Włączone |
| HDR | Oko przyzwyczaja się do światła | Włączone |
| Poświata | Poświata wokół jasnych miejsc | Włączone |
| Odbicia | Wypolerowane podłogi odbijające scenę | Włączone |
| Zaokrąglenia | Mniej kanciaste postacie | Włączone |
| Okluzja otoczenia | Przyciemnione kąty i zagłębienia | Wyłączone (wymagające) |
| Jakość ultra | Obraz obliczany w podwójnej rozdzielczości | Wyłączone (wymagające) |

Inne ulepszenia działają zawsze: wygładzanie krawędzi 8×, wygładzone liście i włosy, zmiękczone cienie otoczenia, oświetlenie w każdym pikselu, rzucane cienie, cząsteczki wtapiające się w otoczenie, najwyższy poziom szczegółów z każdej odległości, dokładniejszy bufor głębi.

**Liczba klatek.** Gra podąża za częstotliwością ekranu, a jej szybkość się nie zmienia. Pierwsza gra dzieli swój czas na małe kroki: pułapki i zagadki działają prawidłowo nawet na wolnym komputerze.

**Ekran.** Pełny ekran bez ramki, na wybranym przez Ciebie ekranie i z wybraną częstotliwością. Pole widzenia jest naprawdę szersze; obraz nie jest ani rozciągnięty, ani przycięty. Teksty trzeciej gry pozostają czytelne w 4K.

**Poprawione pierwotne błędy.**

| Gra | Błąd | Przyczyna |
|---|---|---|
| Pierwsza | Pani Norris utyka przy regale z książkami | Jej skok przewyższał mebel tylko o włos; gdy tylko się nie udał, szła w jego stronę bez końca |
| Pierwsza | Podniesiona fasolka lub czekoladowa żaba odlatuje w dal, zamiast polecieć w stronę górnej krawędzi ekranu | Na końcu lotu odległość była dzielona przez niemal zerowy pozostały czas |
| Pierwsza i druga | Płomienie pochodni zbyt szybkie lub nieruchome na szybkim ekranie | Wiek płomieni, zapisany w poziomie, jest tak duży, że komputer zaokrąglał czas, który upłynął między dwiema klatkami |
| Druga | Magiblok nie spada z komina na poziomie Goyle'a | Po dotarciu do krawędzi blok zahaczał o brzeg podłogi, po której się ślizgał; silnik brał go za ścianę |
| Druga | Licznik sekretów zatrzymuje się na 3 z 4 na poziomie prowadzącym do Komnaty | Dwie wnęki otwierają się zaklęciem Lumos, ale znacznik jednej z nich był wyłączony: nigdy jej nie liczono |
| Druga | Celowanie niemożliwe po niektórych scenach filmowych, a kamera pozostaje zablokowana | Ustawienie kamery pozostawione przez scenę filmową jako aktywne; celowanie zaczynało się wtedy zawsze od tego samego punktu |
| Trzecia | Licznik w bibliotece pokazuje nieistniejące tajne przejścia | Liczono cztery znaczniki z błoni, skopiowane razem z otoczeniem sceny otwierającej |
| Trzecia | Licznik wyścigów na hipogryfie źle umieszczony na szerokim ekranie | Jego wysokość obliczano na podstawie szerokości ekranu |
| Trzecia | Drzwi w Hogwarcie pozostają zamknięte, gdy zbliża się Harry, zwłaszcza powyżej 100 klatek na sekundę | Silnik zgłaszał kontakt nieco za wcześnie; prawdziwy kontakt, następujący tuż po nim, był przez drzwi odrzucany |

## Gry obsługiwane eksperymentalnie

Oficjalne emulatory nie uznają jeszcze tych gier za grywalne. Działają z naszymi zmodyfikowanymi wersjami.

| Gra | Oficjalny stan | W HP Enhanced Collection |
|---|---|---|
| Rok 7, części 1 i 2 (PlayStation 3) | „Ingame”: gra się uruchamia, ale nie jest uznawana za grywalną | Grywalne; szybkość zależy od komputera |
| Wonderbook, obie książki (PlayStation 3) | „Intro”: gra nie wychodzi poza wprowadzenie | Instalacja, kalibracja, kamera i Move działają |
| Gra Kinect (Xbox 360) | Kinect nieobsługiwany | Grywalna od początku do końca z prawdziwym Kinectem |

Stan odczytany z listy zgodności RPCS3 z listopada 2026, a dla Xenia z jej oficjalnej wersji.

## Foldery

| Folder | Zawartość |
|---|---|
| Folder instalacji | Launcher, emulatory, okładki, zwiastuny |
| Folder kolekcji, który wybierasz | Twoje gry, uporządkowane według platform |
| `Documents\Enhanced Collection Saves` | Wszystkie zapisy, według platform, a potem według gier |

Program instalacyjny tworzy wszystkie te foldery. Odinstalowanie gry za pomocą Depulso nigdy nie usuwa jej zapisów, a odinstalowanie launchera nie narusza ani Twoich gier, ani Twoich zapisów. Pamiętaj, aby skopiować ten folder przed zmianą komputera: zawiera wszystkie Twoje postępy.

## Co pobiera launcher

Przy pierwszym uruchomieniu pobiera od wydawców programy, których nie ma prawa lub nie ma powodu rozpowszechniać. Gdy wydawca oferuje stałą wersję, suma kontrolna SHA-256 pliku jest zapisana w launcherze, a każdy inny plik jest odrzucany.

| Składnik | Strona | Kontrola |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Stała suma kontrolna |
| Rdzenie mGBA, melonDS DS i PPSSPP, pliki systemowe Dolphin | buildbot.libretro.com | Zawartość archiwum |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Stała suma kontrolna |
| Środowisko Java dla FreeJ2ME-Plus 1.53 | github.com | Stała suma kontrolna |
| VLC 3.0.24 | download.videolan.org | Stała suma kontrolna |
| yt-dlp, Deno | github.com | Suma kontrolna opublikowana z plikiem |
| FFmpeg 9.1 | github.com | Stała suma kontrolna |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Stała suma kontrolna |
| QuickTime 7.7.9 | apple.com | Stała suma kontrolna |
| Visual C++ i DirectX 9 | download.microsoft.com | Podpis Microsoft |

Zwiastuny gier pochodzą z YouTube i pozostają na Twoim komputerze; launcher ich nie rozpowszechnia.

Shockwave i QuickTime służą wyłącznie do części na PC płyt DVD z dodatkami. Są rozpakowywane do folderu launchera, bez instalowania w systemie Windows: nie widzi ich ani Twoja przeglądarka, ani inne programy.

## Akceptowane formaty

- **Kartridże**: gba, gbc, gb, nds, ids, dsi
- **Płyty**: iso, bin i cue, img i ccd, mdf i mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube i Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Gry mobilne**: jar
- **Archiwa**: zip, rar, 7z, także wieloczęściowe
- **Gry na PC na kilku płytach CD**: podaj obraz lub archiwum dowolnej z nich, pozostałe zostaną znalezione w tym samym folderze

Accio rozpoznaje grę po jej zawartości, nigdy po nazwie pliku, a następnie porównuje jej sumę kontrolną z bazami Redump, No-Intro, JARchive lub GOG. Kopia konsolowa, której nie ma w tych bazach, może zostać przyjęta; jest wtedy oznaczana jako niecertyfikowana.

Gra na PC, której nie ma w tych bazach, jest rozpoznawana po plikach wspólnych dla wszystkich jej wydań: mapach, muzyce, teksturach, otoczeniu. Accio podaje wtedy, czy jej autentyczność jest potwierdzona, gdy wszystkie te pliki są oryginalne, czy też jest zmodyfikowana. Języki są odczytywane z samej płyty: hiszpański, włoski, portugalski, angielski, francuski, niemiecki, niderlandzki, duński, szwedzki, polski, norweski lub rosyjski, zależnie od wydania. Odczytywane są również te, których launcher nie zna (czeski, węgierski, koreański…): wydanie, które nie ma innego języka, uruchamia się we własnym.

## Mody i pakiety tekstur

Accio analizuje archiwum moda przed jego zainstalowaniem. Ustala, do której gry jest przeznaczone, sprawdza, czy niczego nie brakuje, i prosi o Twoją zgodę. Pliki oryginalnej gry są zachowywane: Depulso usuwa mod i przywraca grę do poprzedniego stanu. Programy instalacyjne zawarte w modach nigdy nie są uruchamiane.

Mody stworzone dla trzech pierwszych gier dla Windows w ogromnej większości działają: spośród 18 zbadanych modów społeczności 16 jest grywalnych. Dwa pozostałe potrzebują plików z innych modów, których nie ma w ich archiwum.

## Prywatność

- Żadnego konta, żadnych reklam, żadnych statystyk użytkowania.
- Launcher nie wysyła listy Twoich gier, Twoich zapisów ani żadnych informacji o Twoim komputerze.
- Łączy się z internetem wyłącznie w celu pobrania plików opisanych powyżej.
- Agent odczytujący płyty komunikuje się tylko z Twoją siecią lokalną i tylko wtedy, gdy go uruchomisz.
- WebView2 jest składnikiem systemu Windows: podlega ustawieniom prywatności Twojego systemu.

## Ostrzeżenie systemu Windows przy pierwszym uruchomieniu

Program nie jest podpisany płatnym certyfikatem. Windows może więc wyświetlić komunikat „System Windows ochronił ten komputer”. Zanim przejdziesz dalej, sprawdź, czy plik jest właściwy: jego suma kontrolna SHA-256 znajduje się na stronie każdej wersji.

```powershell
Get-FileHash .\nazwa_pliku.exe -Algorithm SHA256
```

Jeśli suma kontrolna jest inna, nie uruchamiaj pliku.

Jeśli jest identyczna, możliwe są trzy sytuacje.

- **Pojawia się niebieskie okno.** Kliknij „Więcej informacji”, a następnie „Uruchom mimo to”.
- **Plik zniknął: program antywirusowy umieścił go w kwarantannie.** Zależy to od komputera: w naszych testach zdarzyło się to na jednym komputerze z dwóch. Otwórz „Zabezpieczenia Windows”, potem „Historia ochrony”, wybierz plik, przywróć go, a następnie sprawdź jego sumę kontrolną. Nie trzeba wyłączać programu antywirusowego ani wykluczać całego folderu. Jeśli blokada się powtórzy, zgłoś nam to, podając nazwę wyświetlonego zagrożenia.
- **„Inteligentna kontrola aplikacji” (Smart App Control) odrzuca program.** To zabezpieczenie systemu Windows 11, aktywne tylko na niektórych komputerach, blokuje niepodpisane programy, których nie zna, a Microsoft nie przewiduje wyjątku dla pojedynczego programu. Trzeba by je wyłączyć dla całego komputera, w „Zabezpieczenia Windows”, „Kontrola aplikacji i przeglądarki”. Najpierw dobrze to przemyśl: zależnie od wersji systemu Windows ponowne włączenie może wymagać zresetowania komputera. Jeśli zależy Ci na tym zabezpieczeniu, zachowaj je i zainstaluj launcher na innym komputerze.

## Znane ograniczenia

- Obsługiwane są zasadniczo wszystkie wersje gier konsolowych, niezależnie od regionu. Gry na PC, których nie ma w bazach referencyjnych, są rozpoznawane po zawartości, a launcher odczytuje ich języki z płyty.
- Część DVD jest certyfikowana dla oryginalnych francuskich wydań płyt z dodatkami, ale nie dla innych wersji językowych.
- Odnośniki do dawnych stron internetowych są wyłączone. Wersje demo gier z tamtych lat się nie uruchamiają: pełne wersje tych gier są w kolekcji.
- W przypadku gry Harry Potter i Komnata Tajemnic na Windows 64-bitowa wersja MetallicaFan212 i wszystkie związane z nią mody nie są niestety jeszcze obsługiwane: chęci są, ale brak kodu źródłowego czyni to zadanie technicznie trudnym.
- Xbox, Xbox 360 i PlayStation 3: wynik zależy od mocy Twojego komputera (procesor, karta graficzna, pamięć). To konsole najtrudniejsze do emulowania.
- Wonderbook: fizyczna książka jest niezbędna, ponieważ kamera musi ją rozpoznać. Nasze testy sięgają momentu, w którym gra prosi o tę książkę; dalszego ciągu nie udało nam się jeszcze sprawdzić.
- Gry na PC z lat od 4 do 7 akceptują tylko kontrolery Xbox i zgodne z nimi: to ograniczenie samych gier.
