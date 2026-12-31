# Technische documentatie

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · **Nederlands** · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.nl.md)

## Overzicht

De launcher is een echt Windows-venster dat zijn interface toont met Microsoft Edge WebView2. Daarachter draait een motor in Python, ingebouwd en afgezonderd van de rest van de pc. Beide communiceren via een privékanaal van Windows: er wordt geen enkele netwerkpoort geopend en niets is van buitenaf bereikbaar.

Bij het starten van een spel doet die motor het volgende:

1. hij kiest de geschikte emulator of spelengine;
2. hij schrijft de instellingen: resolutie, beeldverhouding, taal, controllers, opgeslagen spellen;
3. hij start het spel op volledig scherm en wacht tot het wordt afgesloten om naar de interface terug te keren.

| Platform | Gebruikt programma | Versie |
|---|---|---|
| Windows, jaar 1 tot 3 | Onze vervangende engines | meegeleverd met de launcher |
| Windows, jaar 4 tot 7 en extra's | Het originele spel | — |
| PlayStation 1 | GooseStation | 0.3, aangepast |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, aangepast |
| PSP | PPSSPP, in RetroArch | nieuwste versie |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, aangepast |
| GameCube, Wii | Dolphin, in RetroArch | november 2026, aangepast |
| Game Boy Color, Game Boy Advance | mGBA, in RetroArch | nieuwste versie |
| DS | melonDS DS, in RetroArch | nieuwste versie |
| Mobiel (Java) | FreeJ2ME-Plus, in RetroArch | december 2026, aangepast |
| Bonus-dvd's | VLC, Ruffle, Shockwave en QuickTime | 3.0.24 voor VLC, aangepast |

De wijzigingen staan beschreven in [Broncode van de aangepaste programma's](broncode.md).

## De vervangende engines van de eerste drie Windows-spellen

Accio installeert het spel vanaf uw kopie en zet daarna onze engines op de plaats van de oorspronkelijke programma's. Die worden apart gezet, nooit gewist.

**Weergave.** Eén grafische kern in DirectX 11 bedient de drie spellen. Hij spreekt de grafische kaart rechtstreeks aan, zonder tussenliggende vertaler. Voor de eerste twee spellen vertrok hij van de [Direct3D 9-renderer van Chris Dohnal](https://www.cwdohnal.com/utglr/) voor Unreal Tournament, zelf voortgekomen uit de OpenGL-renderer van Daniel Vogel en Epic Games; wij hebben hem naar DirectX 11 overgezet en uitgebreid.

| Verbetering | Wat ze doet | Standaard |
|---|---|---|
| HD-belichting | 4 keer fijnere lichtschaduwen | Aan |
| HDR | Het oog went aan het licht | Aan |
| Gloed | Gloed rond heldere zones | Aan |
| Weerspiegelingen | Gepolijste vloeren die de scène weerspiegelen | Aan |
| Afgerond | Minder hoekige personages | Aan |
| Omgevingsschaduw | Donkerdere hoeken en holtes | Uit (zwaar) |
| Ultrakwaliteit | Beeld berekend in dubbele resolutie | Uit (zwaar) |

Andere verbeteringen zijn altijd aanwezig: 8× antialiasing, gladde bladeren en haren, zachtere schaduwen van de omgeving, belichting per pixel, slagschaduwen, deeltjes die opgaan in de omgeving, maximaal detail op elke afstand, een nauwkeurigere dieptebuffer.

**Beeldsnelheid.** Het spel volgt de verversingssnelheid van het scherm, zonder dat zijn eigen snelheid verandert. Het eerste spel verdeelt zijn tijd in kleine stappen: vallen en puzzels blijven kloppen, zelfs op een trage pc.

**Scherm.** Volledig scherm zonder rand, op het scherm en met de verversingssnelheid van uw keuze. Het gezichtsveld wordt echt verbreed: het beeld is niet uitgerekt en niet bijgesneden. De teksten van het derde spel blijven leesbaar in 4K.

**Verholpen oorspronkelijke fouten.**

| Spel | Fout | Oorzaak |
|---|---|---|
| Eerste | Mevrouw Norks zit vast tegen de boekenkast | Haar sprong kwam maar een haar boven het meubel uit; zodra ze hem miste, liep ze er eindeloos tegenaan |
| Eerste | Een opgeraapte Smekkie of Chocokikker schiet weg in de verte in plaats van naar de bovenkant van het scherm te vliegen | Bij aankomst werd de afstand gedeeld door een resterende tijd van bijna nul |
| Eerste en tweede | Vlammen van de fakkels te snel of bevroren op een snel scherm | De leeftijd van de vlammen, opgeslagen in het level, is zo groot dat de computer de verstreken tijd tussen twee beelden afrondde |
| Tweede | Magiblok dat niet uit de schoorsteen valt, in het level van Kwast | Aan de rand stootte het blok tegen de kant van de vloer waarover het gleed; de engine hield die voor een muur |
| Tweede | Teller van de geheimen blijft op 3 van 4 steken in het level dat naar de Kamer leidt | Twee nissen gaan open met Lumos, maar de markering van één ervan was uitgeschakeld: ze werd nooit meegeteld |
| Tweede | Richten onmogelijk na sommige filmpjes, de camera blijft hangen | Een camera-instelling die het filmpje actief liet; het richten vertrok dan altijd vanuit hetzelfde punt |
| Derde | De teller van de bibliotheek toont geheime gangen die niet bestaan | Vier markeringen van het terrein, meegekopieerd met het decor van het openingsfilmpje, werden meegeteld |
| Derde | Teller van de hippogriefraces staat verkeerd op een breedbeeldscherm | De hoogte werd berekend op basis van de breedte van het scherm |
| Derde | Deuren van Zweinstein blijven dicht als Harry nadert, vooral boven 100 beelden per seconde | De engine meldde het contact iets te vroeg; het echte contact, dat vlak daarna kwam, werd door de deur geweigerd |

## Experimenteel ondersteunde spellen

Deze spellen worden door de officiële emulators nog niet speelbaar genoemd. Met onze aangepaste versies werken ze.

| Spel | Officiële status | In HP Enhanced Collection |
|---|---|---|
| Jaar 7, deel 1 en 2 (PlayStation 3) | “Ingame”: het spel start, maar wordt niet speelbaar geacht | Speelbaar; de snelheid hangt af van de pc |
| Wonderbook, beide boeken (PlayStation 3) | “Intro”: het spel komt niet voorbij de inleiding | Installatie, kalibratie, camera en Move werken |
| Kinect-spel (Xbox 360) | Kinect niet ondersteund | Speelbaar van begin tot eind met een echte Kinect |

Status volgens de compatibiliteitslijst van RPCS3 van november 2026, en voor Xenia volgens de officiële versie.

## De mappen

| Map | Inhoud |
|---|---|
| Installatiemap | De launcher, de emulators, de hoezen, de trailers |
| Map van de collectie, door u gekozen | Uw spellen, geordend per platform |
| `Documents\Enhanced Collection Saves` | Alle opgeslagen spellen, per platform en dan per spel |

Het installatieprogramma maakt al deze mappen aan. Een spel verwijderen met Depulso wist nooit de opgeslagen spellen, en de launcher verwijderen raakt noch uw spellen, noch uw opgeslagen spellen aan. Kopieer die map voordat u van pc verandert: ze bevat al uw voortgang.

## Wat de launcher downloadt

Bij de eerste start haalt hij bij de uitgevers de programma's op die hij niet mag of niet hoeft te verspreiden. Biedt de uitgever een vaste versie aan, dan staat de SHA-256-vingerafdruk van het bestand in de launcher en wordt elk afwijkend bestand geweigerd.

| Onderdeel | Site | Controle |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Vaste vingerafdruk |
| Cores mGBA, melonDS DS en PPSSPP, systeembestanden van Dolphin | buildbot.libretro.com | Inhoud van het archief |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Vaste vingerafdruk |
| Java-omgeving van FreeJ2ME-Plus 1.53 | github.com | Vaste vingerafdruk |
| VLC 3.0.24 | download.videolan.org | Vaste vingerafdruk |
| yt-dlp, Deno | github.com | Vingerafdruk gepubliceerd bij het bestand |
| FFmpeg 9.1 | github.com | Vaste vingerafdruk |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Vaste vingerafdruk |
| QuickTime 7.7.9 | apple.com | Vaste vingerafdruk |
| Visual C++ en DirectX 9 | download.microsoft.com | Handtekening van Microsoft |

De trailers van de spellen komen van YouTube en blijven op uw pc; de launcher verspreidt ze niet verder.

Shockwave en QuickTime dienen alleen voor het pc-gedeelte van de bonus-dvd's. Ze worden uitgepakt in de map van de launcher, zonder in Windows te worden geïnstalleerd: noch uw browser, noch uw andere programma's zien ze.

## Ondersteunde bestandsformaten

- **Cartridges**: gba, gbc, gb, nds, ids, dsi
- **Schijven**: iso, bin en cue, img en ccd, mdf en mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube en Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Mobiel**: jar
- **Archieven**: zip, rar, 7z, ook in meerdere delen
- **Pc-spellen op meerdere cd's**: geef de kopie of het archief van een willekeurige cd, de andere worden in dezelfde map gevonden

Accio herkent het spel aan zijn inhoud, nooit aan de bestandsnaam, en vergelijkt daarna de vingerafdruk met de databases Redump, No-Intro, JARchive of GOG. Een consolekopie die daar niet in staat, kan worden geaccepteerd; ze wordt dan als niet gecertificeerd aangemerkt.

Een pc-spel dat niet in deze databases staat, wordt herkend aan de bestanden die al zijn edities gemeen hebben: kaarten, muziek, texturen, decors. Accio zegt dan of het geauthenticeerd is, als al deze bestanden origineel zijn, of gewijzigd. De talen worden van de schijf zelf gelezen: Spaans, Italiaans, Portugees, Engels, Frans, Duits, Nederlands, Deens, Zweeds, Pools, Noors of Russisch, afhankelijk van de editie. De talen die de launcher niet spreekt (Tsjechisch, Hongaars, Koreaans…) worden ook gelezen: een editie die geen andere taal heeft, start in de hare.

## Mods en texturepacks

Accio onderzoekt het archief van een mod voordat het die installeert. Het vindt het spel waarvoor de mod bedoeld is, controleert of er niets ontbreekt en vraagt uw toestemming. De bestanden van het originele spel worden bewaard: Depulso haalt de mod weg en brengt het spel terug in zijn vorige toestand. Installatieprogramma's die in mods zitten, worden nooit uitgevoerd.

De mods voor de eerste drie Windows-spellen werken voor het overgrote deel: van de 18 onderzochte mods van de community zijn er 16 speelbaar. De twee andere hebben bestanden uit andere mods nodig, die in hun archief ontbreken.

## Privacy

- Geen account, geen reclame, geen gebruiksstatistieken.
- De launcher verstuurt noch de lijst van uw spellen, noch uw opgeslagen spellen, noch enige informatie over uw pc.
- Hij maakt alleen verbinding met internet voor de hierboven beschreven downloads.
- De agent die schijven leest, spreekt alleen met uw lokale netwerk, en alleen wanneer u hem start.
- WebView2 is een onderdeel van Windows: het volgt de privacy-instellingen van uw systeem.

## Waarschuwing van Windows bij de eerste start

Het programma is niet ondertekend met een betaald certificaat. Windows kan dus “Windows heeft uw pc beveiligd” tonen. Controleer voordat u doorgaat of het bestand het juiste is: de SHA-256-vingerafdruk staat op de pagina van elke versie.

```powershell
Get-FileHash .\bestandsnaam.exe -Algorithm SHA256
```

Is de vingerafdruk anders, start het bestand dan niet.

Is ze gelijk, dan zijn er drie mogelijkheden.

- **Er verschijnt een blauw venster.** Klik op “Meer informatie” en daarna op “Toch uitvoeren”.
- **Het bestand is verdwenen: de virusscanner heeft het in quarantaine geplaatst.** Dat hangt af van de pc: bij onze proeven gebeurde het op één computer van de twee. Open “Windows-beveiliging” en daarna “Beveiligingsgeschiedenis”, kies het bestand, herstel het en controleer dan de vingerafdruk. U hoeft de virusscanner niet uit te schakelen en ook geen hele map uit te sluiten. Komt de blokkering terug, meld het ons dan met de naam van de getoonde bedreiging.
- **“Smart App Control” weigert het programma.** Deze bescherming van Windows 11, die maar op sommige pc's actief is, blokkeert niet-ondertekende programma's die ze niet kent, en Microsoft voorziet geen uitzondering voor één programma. U zou ze voor de hele pc moeten uitschakelen, in “Windows-beveiliging”, “App- en browserbeheer”. Denk daar eerst over na: afhankelijk van de Windows-versie kan het nodig zijn de pc opnieuw in te stellen om ze weer in te schakelen. Hecht u aan deze bescherming, houd ze dan en installeer de launcher op een andere computer.

## Bekende beperkingen

- Alle versies van de consolespellen worden normaal gesproken ondersteund, ongeacht hun regio. Pc-spellen die niet in de referentiedatabases staan, worden aan hun inhoud herkend, en de launcher leest hun talen van de schijf.
- Het dvd-gedeelte is gecertificeerd voor de originele Franse edities van de bonus-dvd's, maar niet voor de andere taalversies.
- De links naar de oude websites zijn uitgeschakeld. De gamedemo's uit die tijd starten niet: de volledige versies van deze spellen zitten in de collectie.
- Voor Harry Potter en de Geheime Kamer op Windows worden de 64-bits versie van MetallicaFan212 en alle bijbehorende mods helaas nog niet ondersteund: de wil is er, maar zonder de broncode is dat technisch ingewikkeld.
- Xbox, Xbox 360 en PlayStation 3: het resultaat hangt af van de kracht van uw pc (processor, grafische kaart, geheugen). Dit zijn de zwaarste consoles om te emuleren.
- Wonderbook: het fysieke boek is onmisbaar, omdat de camera het moet herkennen. Onze proeven gaan tot het moment waarop het spel om dat boek vraagt; het vervolg hebben wij nog niet kunnen controleren.
- De pc-spellen van jaar 4 tot 7 accepteren alleen Xbox-controllers en compatibele modellen: dat is een beperking van de spellen zelf.
