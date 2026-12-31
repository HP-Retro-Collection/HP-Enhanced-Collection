# Teknisk dokumentation

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · **Dansk** · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.da.md)

## Overblik

Launcheren er et ægte Windows-vindue, der viser sin brugerflade med Microsoft Edge WebView2. Bag den kører en motor i Python, som er indbygget og adskilt fra resten af pc'en. De to taler sammen gennem en privat Windows-kanal: ingen netværksport åbnes, og intet kan nås udefra.

Når et spil startes, gør motoren følgende:

1. den vælger den rette emulator eller spilmotor;
2. den skriver indstillingerne: opløsning, billedformat, sprog, controllere, gemte spil;
3. den starter spillet i fuld skærm og holder øje med, hvornår det lukkes, for at vende tilbage til brugerfladen.

| Platform | Anvendt program | Version |
|---|---|---|
| Windows, år 1 til 3 | Vores erstatningsmotorer | leveres med launcheren |
| Windows, år 4 til 7 og ekstra | Det originale spil | — |
| PlayStation 1 | GooseStation | 0.3, ændret |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, ændret |
| PSP | PPSSPP, i RetroArch | nyeste version |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, ændret |
| GameCube, Wii | Dolphin, i RetroArch | november 2026, ændret |
| Game Boy Color, Game Boy Advance | mGBA, i RetroArch | nyeste version |
| DS | melonDS DS, i RetroArch | nyeste version |
| Mobil (Java) | FreeJ2ME-Plus, i RetroArch | december 2026, ændret |
| Bonus-dvd'er | VLC, Ruffle, Shockwave og QuickTime | 3.0.24 for VLC, ændret |

Ændringerne er beskrevet i [Kildekode til de ændrede programmer](kildekode.md).

## Erstatningsmotorerne til de tre første Windows-spil

Accio installerer spillet fra din kopi og sætter derefter vores motorer ind i stedet for de oprindelige programmer. De lægges til side og slettes aldrig.

**Gengivelse.** Én og samme grafikkerne i DirectX 11 betjener de tre spil. Den taler direkte med grafikkortet, uden en oversætter imellem. Til de to første spil tog den udgangspunkt i [Chris Dohnals Direct3D 9-renderer](https://www.cwdohnal.com/utglr/) til Unreal Tournament, som selv stammer fra OpenGL-rendereren af Daniel Vogel og Epic Games; vi har overført den til DirectX 11 og udvidet den.

| Forbedring | Hvad den gør | Standard |
|---|---|---|
| HD-belysning | 4 gange finere lysskygger | Til |
| HDR | Øjet vænner sig til lyset | Til |
| Glød | Glød omkring lyse områder | Til |
| Spejlinger | Blanke gulve, der spejler scenen | Til |
| Afrundede | Mindre kantede figurer | Til |
| Omgivende skygge | Mørkere hjørner og fordybninger | Fra (krævende) |
| Ultrakvalitet | Billedet beregnes i dobbelt opløsning | Fra (krævende) |

Andre forbedringer er altid til stede: 8× kantudjævning, udglattet løv og hår, blødere skygger i omgivelserne, belysning pixel for pixel, slagskygger, partikler, der glider ind i omgivelserne, størst mulig detalje på enhver afstand, mere præcis dybdebuffer.

**Billedhastighed.** Spillet følger skærmens frekvens, uden at dets egen hastighed ændrer sig. Det første spil deler sin tid op i små skridt: fælder og gåder passer stadig, selv på en langsom pc.

**Skærm.** Fuld skærm uden ramme, på den skærm og med den frekvens, du vælger. Synsfeltet gøres reelt bredere: billedet er hverken strakt eller beskåret. Teksterne i det tredje spil kan stadig læses i 4K.

**Rettede oprindelige fejl.**

| Spil | Fejl | Årsag |
|---|---|---|
| Første | Fru Norris sidder fast mod bogreolen | Hendes spring nåede kun lige akkurat over møblet; så snart hun missede det, gik hun imod det i det uendelige |
| Første | En opsamlet multismagsbønne eller chokoladefrø farer væk i det fjerne i stedet for at flyve mod toppen af skærmen | Ved ankomsten blev afstanden divideret med en resterende tid på næsten nul |
| Første og andet | Faklernes flammer er for hurtige eller frosne på en hurtig skærm | Flammernes alder, som er gemt i banen, er så stor, at computeren afrundede tiden mellem to billeder |
| Andet | Magiblok, der ikke falder ned fra skorstenen, i Goyles bane | Ved kanten stødte blokken mod siden af det gulv, den gled på; motoren tog den for en mur |
| Andet | Tælleren for hemmeligheder går i stå ved 3 af 4 i banen, der fører til Kammeret | To nicher åbnes med Lumos, men mærket i den ene var slået fra: den blev aldrig talt med |
| Andet | Umuligt at sigte efter visse filmsekvenser, kameraet hænger fast | En kameraindstilling, som filmsekvensen lod være aktiv; sigtet gik så altid ud fra samme punkt |
| Tredje | Bibliotekets tæller viser hemmelige gange, der ikke findes | Fire mærker fra området omkring slottet, kopieret med åbningsfilmens kulisser, blev talt med |
| Tredje | Tælleren i hippogrifløbene sidder forkert på en bred skærm | Dens højde blev beregnet ud fra skærmens bredde |
| Tredje | Døre på Hogwarts forbliver lukkede, når Harry nærmer sig, især over 100 billeder i sekundet | Motoren meldte om kontakten lidt for tidligt; den rigtige kontakt, som kom lige efter, blev afvist af døren |

## Spil, der understøttes eksperimentelt

De officielle emulatorer kalder endnu ikke disse spil spilbare. De virker med vores ændrede versioner.

| Spil | Officiel status | I HP Enhanced Collection |
|---|---|---|
| År 7, del 1 og 2 (PlayStation 3) | »Ingame«: spillet starter, men regnes ikke for spilbart | Spilbare; hastigheden afhænger af pc'en |
| Wonderbook, begge bøger (PlayStation 3) | »Intro«: spillet kommer ikke længere end til introen | Installation, kalibrering, kamera og Move virker |
| Kinect-spillet (Xbox 360) | Kinect understøttes ikke | Spilbart fra ende til anden med en ægte Kinect |

Status ifølge RPCS3's kompatibilitetsliste fra november 2026 og for Xenia ifølge den officielle version.

## Mapperne

| Mappe | Indhold |
|---|---|
| Installationsmappen | Launcheren, emulatorerne, omslagene, trailerne |
| Samlingens mappe, som du selv vælger | Dine spil, ordnet efter platform |
| `Documents\Enhanced Collection Saves` | Alle gemte spil, efter platform og derefter efter spil |

Installationsprogrammet opretter alle disse mapper. Når du afinstallerer et spil med Depulso, slettes dets gemte spil aldrig, og når du afinstallerer launcheren, røres hverken dine spil eller dine gemte spil. Husk at kopiere den mappe, før du skifter pc: den rummer alle dine fremskridt.

## Hvad launcheren henter

Ved første start henter den hos udgiverne de programmer, som den ikke må eller ikke behøver at videregive. Når udgiveren tilbyder en fast version, står filens SHA-256-fingeraftryk i launcheren, og enhver afvigende fil afvises.

| Komponent | Websted | Kontrol |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Fast fingeraftryk |
| Kernerne mGBA, melonDS DS og PPSSPP, Dolphins systemfiler | buildbot.libretro.com | Arkivets indhold |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Fast fingeraftryk |
| Java-miljø til FreeJ2ME-Plus 1.53 | github.com | Fast fingeraftryk |
| VLC 3.0.24 | download.videolan.org | Fast fingeraftryk |
| yt-dlp, Deno | github.com | Fingeraftryk udgivet sammen med filen |
| FFmpeg 9.1 | github.com | Fast fingeraftryk |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Fast fingeraftryk |
| QuickTime 7.7.9 | apple.com | Fast fingeraftryk |
| Visual C++ og DirectX 9 | download.microsoft.com | Microsofts signatur |

Spillenes trailere kommer fra YouTube og bliver på din pc; launcheren videregiver dem ikke.

Shockwave og QuickTime bruges kun til pc-delen af bonus-dvd'erne. De pakkes ud i launcherens mappe uden at blive installeret i Windows: hverken din browser eller dine andre programmer ser dem.

## Understøttede formater

- **Spilkassetter**: gba, gbc, gb, nds, ids, dsi
- **Diske**: iso, bin og cue, img og ccd, mdf og mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube og Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Mobil**: jar
- **Arkiver**: zip, rar, 7z, også i flere dele
- **Pc-spil på flere cd'er**: angiv kopien eller arkivet af en hvilken som helst af dem, så findes de andre i samme mappe

Accio genkender spillet på dets indhold, aldrig på filnavnet, og sammenligner derefter dets fingeraftryk med databaserne Redump, No-Intro, JARchive eller GOG. En konsolkopi, der ikke findes i dem, kan godt accepteres; den mærkes så som ikke certificeret.

Et pc-spil, der ikke findes i databaserne, genkendes på de filer, som alle dets udgaver har til fælles: baner, musik, teksturer, kulisser. Accio siger så, om det er bekræftet ægte, når alle disse filer er originale, eller ændret. Sprogene læses på selve disken: spansk, italiensk, portugisisk, engelsk, fransk, tysk, nederlandsk, dansk, svensk, polsk, norsk eller russisk, afhængigt af udgaven. De sprog, launcheren ikke taler (tjekkisk, ungarsk, koreansk…), læses også: en udgave, der ikke har andre, starter på sit eget.

## Mods og teksturpakker

Accio undersøger en mods arkiv, før den installeres. Det finder det spil, arkivet hører til, kontrollerer, at intet mangler, og beder om dit samtykke. Det originale spils filer bevares: Depulso fjerner modden og fører spillet tilbage til dets tidligere tilstand. Installationsprogrammer, der ligger i mods, køres aldrig.

De mods, der er lavet til de tre første Windows-spil, virker for langt de flestes vedkommende: ud af 18 undersøgte mods fra fællesskabet kan 16 spilles. De to andre har brug for filer fra andre mods, som mangler i deres arkiv.

## Privatliv

- Ingen konto, ingen reklamer, ingen brugsstatistik.
- Launcheren sender hverken listen over dine spil, dine gemte spil eller nogen oplysninger om din pc.
- Den går kun på internettet for at hente det, der er beskrevet ovenfor.
- Agenten, der læser diske, taler kun med dit lokale netværk, og kun når du starter den.
- WebView2 er en del af Windows: den følger dit systems indstillinger for beskyttelse af personlige oplysninger.

## Advarsel fra Windows ved første start

Programmet er ikke signeret med et betalt certifikat. Windows kan derfor vise »Windows beskyttede din pc«. Kontrollér, før du fortsætter, at det er den rigtige fil: dens SHA-256-fingeraftryk står på siden for hver version.

```powershell
Get-FileHash .\filnavn.exe -Algorithm SHA256
```

Hvis fingeraftrykket er anderledes, så start ikke filen.

Hvis det er det samme, er der tre muligheder.

- **Der vises et blåt vindue.** Klik på »Flere oplysninger« og derefter på »Kør alligevel«.
- **Filen er væk: antivirusprogrammet har sat den i karantæne.** Det afhænger af pc'en: i vores forsøg skete det på én ud af to computere. Åbn »Windows Sikkerhed« og derefter »Beskyttelsesoversigt«, vælg filen, gendan den, og kontrollér så dens fingeraftryk. Du behøver ikke at slå antivirusprogrammet fra eller udelukke en hel mappe. Kommer blokeringen igen, så meld det til os med navnet på den viste trussel.
- **»Smart App Control« afviser programmet.** Denne beskyttelse i Windows 11, som kun er aktiv på nogle pc'er, blokerer usignerede programmer, den ikke kender, og Microsoft tilbyder ingen undtagelse for et enkelt program. Du skulle slå den fra for hele pc'en i »Windows Sikkerhed«, »App- og browserstyring«. Tænk dig om først: afhængigt af Windows-versionen kan det kræve en nulstilling af pc'en at slå den til igen. Er beskyttelsen vigtig for dig, så behold den, og installer launcheren på en anden computer.

## Kendte begrænsninger

- Alle versioner af konsolspillene understøttes normalt, uanset deres region. Pc-spil, der ikke findes i referencedatabaserne, genkendes på deres indhold, og launcheren læser deres sprog på disken.
- Dvd-delen er certificeret til de originale franske udgaver af bonus-dvd'erne, men ikke til de andre sprogversioner.
- Links til de gamle websteder er slået fra. Datidens spildemoer starter ikke: spillene findes i fuld version i samlingen.
- Til Harry Potter og Hemmelighedernes Kammer på Windows understøttes MetallicaFan212's 64 bit-version og alle de mods, der hører til den, desværre ikke endnu: viljen er der, men uden kildekoden er opgaven teknisk kompliceret.
- Xbox, Xbox 360 og PlayStation 3: resultatet afhænger af din pc's ydeevne (processor, grafikkort, hukommelse). Det er de mest krævende konsoller at emulere.
- Wonderbook: den fysiske bog er nødvendig, fordi kameraet skal genkende den. Vores forsøg går til det øjeblik, hvor spillet beder om bogen; resten har vi endnu ikke kunnet efterprøve.
- Pc-spillene fra år 4 til 7 accepterer kun Xbox-controllere og kompatible modeller: det er en begrænsning i selve spillene.
