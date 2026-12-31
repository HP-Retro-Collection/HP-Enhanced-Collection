# Teknisk dokumentation

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · **Svenska** · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.sv.md)

## Översikt

Launchern är ett äkta Windows-fönster som visar sitt gränssnitt med Microsoft Edge WebView2. Bakom det arbetar en motor i Python, inbyggd och avskild från resten av datorn. De två kommunicerar genom en privat Windows-kanal: ingen nätverksport öppnas, och ingenting går att nå utifrån.

När ett spel startas gör motorn följande:

1. den väljer den emulator eller spelmotor som passar;
2. den skriver inställningarna: upplösning, bildformat, språk, handkontroller, sparade spel;
3. den startar spelet i helskärm och väntar sedan på att det avslutas för att återgå till gränssnittet.

| Plattform | Program som används | Version |
|---|---|---|
| Windows, år 1 till 3 | Våra ersättningsmotorer | följer med launchern |
| Windows, år 4 till 7 och bonus | Originalspelet | — |
| PlayStation 1 | GooseStation | 0.3, ändrad |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, ändrad |
| PSP | PPSSPP, i RetroArch | senaste versionen |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, ändrad |
| GameCube, Wii | Dolphin, i RetroArch | november 2026, ändrad |
| Game Boy Color, Game Boy Advance | mGBA, i RetroArch | senaste versionen |
| DS | melonDS DS, i RetroArch | senaste versionen |
| Mobil (Java) | FreeJ2ME-Plus, i RetroArch | december 2026, ändrad |
| Bonus-dvd | VLC, Ruffle, Shockwave och QuickTime | 3.0.24 för VLC, ändrad |

Ändringarna beskrivs i [Källkod till de ändrade programmen](kallkod.md).

## Ersättningsmotorerna för de tre första Windows-spelen

Accio installerar spelet från din kopia och lägger sedan våra motorer på originalprogrammens plats. Originalen läggs undan, de raderas aldrig.

**Rendering.** En och samma DirectX 11-grafikkärna används i alla tre spelen. Den talar direkt med grafikkortet, utan någon översättare emellan. För de två första spelen utgick den från [Chris Dohnals Direct3D 9-rendering](https://www.cwdohnal.com/utglr/) för Unreal Tournament, som i sin tur kommer från Daniel Vogels och Epic Games OpenGL-rendering; vi har flyttat den till DirectX 11 och byggt ut den.

| Förbättring | Vad den gör | Standard |
|---|---|---|
| HD-ljussättning | 4 gånger finare ljusskuggor | På |
| HDR | Ögat vänjer sig vid ljuset | På |
| Ljussken | Sken kring ljusa ytor | På |
| Speglingar | Blanka golv som speglar omgivningen | På |
| Avrundning | Mindre kantiga figurer | På |
| Omgivningsskuggor | Mörkare hörn och vrår | Av (krävande) |
| Ultrakvalitet | Bilden beräknas med dubbel upplösning | Av (krävande) |

Andra förbättringar är alltid på: kantutjämning 8×, mjukare lövverk och hår, mjukare skuggor i miljön, ljussättning i varje bildpunkt, riktiga skuggor, partiklar som smälter in i miljön, högsta detaljnivå på alla avstånd, noggrannare djupbuffert.

**Bildfrekvens.** Spelet följer skärmens frekvens utan att dess hastighet ändras. Det första spelet delar upp sin tid i små steg: fällor och gåtor stämmer även på en långsam dator.

**Skärm.** Helskärm utan ram, på den skärm och med den frekvens du väljer. Synfältet är verkligen bredare; bilden är varken utdragen eller beskuren. Texterna i det tredje spelet går att läsa även i 4K.

**Rättade originalfel.**

| Spel | Fel | Orsak |
|---|---|---|
| Första | Mrs Norris fastnar mot bokhyllan | Hennes hopp klarade möbeln med bara en hårsmån; så fort hon missade gick hon mot den i all oändlighet |
| Första | En upplockad böna eller chokladgroda far i väg i fjärran i stället för att flyga upp mot skärmens överkant | Vid framkomsten dividerades avståndet med en återstående tid som var nästan noll |
| Första och andra | Facklornas lågor går för fort eller står stilla på en snabb skärm | Lågornas ålder, som sparas i banan, är så stor att datorn avrundade bort tiden mellan två bilder |
| Andra | Magiblocket faller inte ner ur skorstenen på Goyles bana | När blocket nådde kanten stötte det mot kanten på golvet det gled på; motorn tog den för en vägg |
| Andra | Räknaren för hemligheter fastnar på 3 av 4 på banan som leder till Hemligheternas kammare | Två nischer öppnas med Lumos, men den enas markör var avstängd: den räknades aldrig |
| Andra | Det går inte att sikta efter vissa filmsekvenser, och kameran sitter fast | Filmsekvensen lämnade en kamerainställning påslagen; siktet utgick då alltid från samma punkt |
| Tredje | Bibliotekets räknare visar hemliga gångar som inte finns | Fyra markörer från parken, kopierade tillsammans med miljön från öppningsfilmen, räknades med |
| Tredje | Räknaren i hippogrifloppen sitter fel på en bred skärm | Dess höjd beräknades utifrån skärmens bredd |
| Tredje | Dörrar på Hogwarts förblir stängda när Harry närmar sig, särskilt över 100 bilder per sekund | Motorn anmälde beröringen lite för tidigt; den verkliga beröringen, strax efteråt, nekades av dörren |

## Spel som stöds på försök

De här spelen är ännu inte förklarade spelbara av de officiella emulatorerna. De fungerar med våra ändrade versioner.

| Spel | Officiell status | I HP Enhanced Collection |
|---|---|---|
| År 7, del 1 och 2 (PlayStation 3) | ”Ingame”: spelet startar men anses inte spelbart | Spelbara; hastigheten beror på datorn |
| Wonderbook, båda böckerna (PlayStation 3) | ”Intro”: spelet kommer inte längre än till introduktionen | Installation, kalibrering, kamera och Move fungerar |
| Kinect-spelet (Xbox 360) | Kinect stöds inte | Spelbart från början till slut med en riktig Kinect |

Statusen är hämtad från RPCS3:s kompatibilitetslista i november 2026, och för Xenia från den officiella versionen.

## Mapparna

| Mapp | Innehåll |
|---|---|
| Installationsmappen | Launchern, emulatorerna, omslagen, trailrarna |
| Samlingens mapp, som du väljer själv | Dina spel, ordnade per plattform |
| `Documents\Enhanced Collection Saves` | Alla sparade spel, per plattform och sedan per spel |

Installationsprogrammet skapar alla de här mapparna. När du avinstallerar ett spel med Depulso raderas aldrig dess sparade spel, och när du avinstallerar launchern rörs varken dina spel eller dina sparade spel. Tänk på att kopiera mappen innan du byter dator: den innehåller allt du har åstadkommit.

## Det här laddar launchern ner

Vid den första starten hämtar den, direkt från utgivarna, de program som den inte har rätt eller anledning att sprida vidare. När utgivaren erbjuder en fast version står filens SHA-256-kontrollsumma i launchern, och varje fil som avviker avvisas.

| Komponent | Webbplats | Kontroll |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Fast kontrollsumma |
| Kärnorna mGBA, melonDS DS och PPSSPP, Dolphins systemfiler | buildbot.libretro.com | Arkivets innehåll |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Fast kontrollsumma |
| Java-miljön i FreeJ2ME-Plus 1.53 | github.com | Fast kontrollsumma |
| VLC 3.0.24 | download.videolan.org | Fast kontrollsumma |
| yt-dlp, Deno | github.com | Kontrollsumma publicerad med filen |
| FFmpeg 9.1 | github.com | Fast kontrollsumma |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Fast kontrollsumma |
| QuickTime 7.7.9 | apple.com | Fast kontrollsumma |
| Visual C++ och DirectX 9 | download.microsoft.com | Microsofts signatur |

Spelens trailrar kommer från YouTube och stannar på din dator; launchern sprider dem inte vidare.

Shockwave och QuickTime används bara till bonus-dvd:ernas PC-del. De packas upp i launcherns mapp utan att installeras i Windows: varken din webbläsare eller dina andra program ser dem.

## Format som godtas

- **Kassetter**: gba, gbc, gb, nds, ids, dsi
- **Skivor**: iso, bin och cue, img och ccd, mdf och mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube och Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Mobil**: jar
- **Arkiv**: zip, rar, 7z, även i flera volymer
- **PC-spel på flera cd-skivor**: ange avbilden eller arkivet för vilken som helst av dem, så hittas de andra i samma mapp

Accio känner igen spelet på dess innehåll, aldrig på filnamnet, och jämför sedan kontrollsumman med databaserna Redump, No-Intro, JARchive eller GOG. En konsolkopia som inte finns i databaserna kan godtas; den visas då som ej certifierad.

Ett PC-spel som inte finns i databaserna känns igen på de filer som alla dess utgåvor har gemensamt: banor, musik, texturer, miljöer. Accio anger då om det är bekräftat äkta, när alla dessa filer är original, eller ändrat. Språken läses på själva skivan: spanska, italienska, portugisiska, engelska, franska, tyska, nederländska, danska, svenska, polska, norska eller ryska, beroende på utgåva. Även de språk som launchern inte talar (tjeckiska, ungerska, koreanska…) läses: en utgåva som inte har något annat språk startar på sitt eget.

## Moddar och texturpaket

Accio undersöker en mods arkiv innan den installeras. Det tar reda på vilket spel den är gjord för, kontrollerar att ingenting saknas och ber om ditt godkännande. Originalspelets filer sparas: Depulso tar bort modden och återställer spelet till hur det var. Installationsprogram som ingår i moddar körs aldrig.

Moddarna till de tre första Windows-spelen fungerar i de allra flesta fall: av 18 undersökta communitymoddar är 16 spelbara. De två andra behöver filer från andra moddar, som inte finns i deras arkiv.

## Integritet

- Inget konto, ingen reklam, ingen användningsstatistik.
- Launchern skickar varken listan över dina spel, dina sparade spel eller någon information om din dator.
- Den ansluter till internet bara för de nedladdningar som beskrivs ovan.
- Agenten som läser skivor talar bara med ditt lokala nätverk, och bara när du startar den.
- WebView2 är en del av Windows: den följer systemets sekretessinställningar.

## Varning från Windows vid första starten

Programmet är inte signerat med ett betalt certifikat. Windows kan därför visa ”Windows skyddade datorn”. Kontrollera att filen är den rätta innan du fortsätter: dess SHA-256-kontrollsumma står på varje versions sida.

```powershell
Get-FileHash .\filens_namn.exe -Algorithm SHA256
```

Om kontrollsumman är en annan ska du inte starta filen.

Om den är densamma finns det tre möjligheter.

- **Ett blått fönster visas.** Klicka på ”Mer information” och sedan på ”Kör ändå”.
- **Filen har försvunnit: antivirusprogrammet har satt den i karantän.** Det beror på datorn: i våra försök hände det på en dator av två. Öppna ”Windows-säkerhet” och sedan ”Skyddshistorik”, välj filen, återställ den och kontrollera sedan dess kontrollsumma. Du behöver varken stänga av antivirusprogrammet eller undanta en hel mapp. Om filen blockeras igen får du gärna rapportera det till oss, med namnet på det hot som visas.
- **”Smart appkontroll” (Smart App Control) nekar programmet.** Det här skyddet i Windows 11, som bara är aktivt på vissa datorer, blockerar osignerade program som det inte känner till, och Microsoft erbjuder inget undantag för ett enskilt program. Du skulle behöva stänga av det för hela datorn, i ”Windows-säkerhet”, ”App- och webbläsarkontroll”. Tänk efter först: beroende på Windows-version kan det krävas en återställning av datorn för att slå på det igen. Om du vill ha kvar skyddet, behåll det och installera launchern på en annan dator.

## Kända begränsningar

- Alla versioner av konsolspelen stöds normalt, oavsett region. PC-spel som saknas i referensdatabaserna känns igen på sitt innehåll, och launchern läser deras språk på skivan.
- Dvd-delen är certifierad för de franska originalutgåvorna av bonus-dvd:erna, men inte för deras andra språkversioner.
- Länkarna till de gamla webbplatserna är avstängda. Dåtidens speldemon startar inte: spelen finns i fullständig version i samlingen.
- För Harry Potter och Hemligheternas kammare på Windows stöds MetallicaFan212:s 64-bitarsversion och alla moddar som hör till den tyvärr inte än: viljan finns, men eftersom källkoden saknas är det tekniskt svårt.
- Xbox, Xbox 360 och PlayStation 3: resultatet beror på hur kraftfull din dator är (processor, grafikkort, minne). Det är de konsoler som är svårast att emulera.
- Wonderbook: den fysiska boken är nödvändig, eftersom kameran måste känna igen den. Våra försök sträcker sig till det ögonblick då spelet ber om boken; vi har ännu inte kunnat kontrollera fortsättningen.
- PC-spelen från år 4 till 7 godtar bara Xbox-kontroller och kompatibla: det är en begränsning i själva spelen.
