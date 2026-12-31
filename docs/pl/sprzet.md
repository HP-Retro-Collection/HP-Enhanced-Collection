# Potrzebny sprzęt

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · **Polski** · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.pl.md)

## Komputer

**System: Windows 10 lub Windows 11, 64-bitowy.** Launcher jest rozwijany w systemie Windows 11. Zaprojektowano go tak, aby działał również w Windows 10, ale nie został tam jeszcze wypróbowany na prawdziwym komputerze: czekamy na Twoje wrażenia.

Potrzebna moc zależy od konsol, na których chcesz grać.

| Aby grać na | Procesor | Karta graficzna | Pamięć |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, gry mobilne, płyty DVD z dodatkami | 2 nowe rdzenie (z 2016 roku lub późniejsze) | Zintegrowany układ zgodny z Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 rdzenie, instrukcje AVX2 | Karta zgodna z Vulkan lub Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 rdzeni lub więcej | Osobna karta, poziom NVIDIA GTX 980 Ti lub lepszy | 16 GB |

To wskazówki, a nie bariery: launcher niczego nie blokuje. Opierają się na naszych testach i na wymaganiach publikowanych przez emulatory ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). Większość naszych testów odbyła się na skromnym laptopie z 2 rdzeniami, zintegrowanym układem graficznym i 12 GB pamięci: zmniejszenie rozdzielczości na karcie „Obraz” często wystarcza, aby odzyskać płynność.

- **Miejsce na dysku**: około 5 GB na launcher i jego składniki. Pełna kolekcja zajmuje około 300 GB; może się znajdować na innym dysku.
- **Połączenie z internetem**: potrzebne przy pierwszym uruchomieniu, a później do zwiastunów gier. Potem we wszystko gra się offline.
- **Ekran**: aż do 4K.

## Twoje gry

| Nośnik | Jak zainstalować |
|---|---|
| Gry na PlayStation 1 i PlayStation 2, płyty DVD z dodatkami | Bezpośrednio z napędu CD/DVD lub z kopii |
| Wszystkie inne gry | Z kopii Twojego egzemplarza: obraz płyty, ROM lub archiwum zip, rar albo 7z |

Twój komputer nie ma napędu? Inny komputer w tej samej sieci lokalnej może odczytać płytę za niego: Accio umieszcza na Twoim pulpicie mały program, który należy tam skopiować. Program ten tylko odczytuje.

Obsługiwane są zasadniczo wszystkie wersje gier konsolowych, niezależnie od regionu. Gry na PC, których nie ma w bazach referencyjnych, są rozpoznawane po zawartości, a launcher odczytuje ich języki z płyty.

Część DVD jest certyfikowana dla oryginalnych francuskich wydań płyt z dodatkami, ale nie dla innych wersji językowych.

## Pliki systemowe do dostarczenia

Launcher nie dostarcza żadnego BIOS-u i nie wskazuje, gdzie go znaleźć: pliki te pochodzą z Twojej własnej konsoli.

| Konsola | Plik | Potrzebny? |
|---|---|---|
| PlayStation 1 | plik scph5500, scph5501 lub scph5502 (.bin) | Niezbędny |
| PlayStation 2 | plik BIOS Twojej konsoli (.bin) | Niezbędny |
| Xbox | dwa pliki: mcpx_1.0.bin i BIOS flash (Complex 4627) | Niezbędny |
| PlayStation 3 | plik PS3UPDAT.PUP (oficjalna strona Sony) | Niezbędny; do pobrania za darmo na stronie [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Pozostałe konsole nie wymagają żadnego pliku.

## Kontrolery

Gry na PC z lat 1–3: działają wszystkie kontrolery. Gry na PC z lat 4–7 (dwie części): obsługiwane są tylko kontrolery Xbox (i zgodne z Xbox).

Prawdziwe kontrolery GameCube: podłącz je przez adapter USB (typu Mayflash) ustawiony w trybie PC, a następnie zainstaluj za pomocą Accio Kontrolery. Tryb Wii U adaptera nie jest obsługiwany.

Gry konsolowe akceptują wszystkie kontrolery rozpoznawane przez system Windows. Zainstaluj swój za pomocą **Accio Kontrolery**: launcher zapamiętuje jego przyciski i używa ich potem we wszystkich grach.

## Wii: Wiimote i Nunchuk

Gry na Wii: tylko z prawdziwymi kontrolerami Wiimote (sparowanymi przez Bluetooth lub DolphinBar), z Nunchukiem, gdy gra tego wymaga.

Można je połączyć na dwa sposoby:

- przez **Bluetooth** komputera, za pomocą **Accio Wiimote**, które zajmuje się parowaniem;
- przez **Mayflash DolphinBar**. DolphinBar musi być podłączona i ustawiona wyłącznie w trybie 4: to ona komunikuje się bezpośrednio z Dolphinem.

Wskaźnik potrzebuje dwóch źródeł światła podczerwonego w pobliżu ekranu. DolphinBar ma własne; przy bezpośrednim połączeniu Bluetooth dodaj listwę podczerwieni USB albo dwie świece.

## Xbox 360: Kinect

Harry Potter dla Kinect (Xbox 360): prawdziwy Kinect jest niezbędny — Kinect Xbox 360 z zasilaczem albo Kinect Xbox One / dla Windows z adapterem USB. Kamera internetowa go nie zastąpi.

**Accio Kinect** instaluje sterownik, tylko raz.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): kontroler PlayStation Move i kamerę PlayStation Eye można zastąpić myszą i kamerą internetową, ale zalecany jest prawdziwy sprzęt. Potrzebne są też fizyczne książki Wonderbook z gry: kamera je filmuje, aby ożywić opowieść.

- **Accio PlayStation Eye** instaluje kamerę, tylko raz.
- **Accio Move** paruje kontroler z Bluetooth komputera. Kabel USB służy do jego sparowania i ładowania; potem gra się bezprzewodowo.
- Fizyczna książka pozostaje niezbędna: żaden program nie może jej zastąpić.
