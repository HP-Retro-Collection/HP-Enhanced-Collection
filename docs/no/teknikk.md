# Teknisk dokumentasjon

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · **Norsk** · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.no.md)

## Oversikt

Launcheren er et ekte Windows-vindu som viser grensesnittet sitt med Microsoft Edge WebView2. Bak den arbeider en motor i Python, innebygd og isolert fra resten av PC-en. De to kommuniserer gjennom en privat kanal i Windows: Ingen nettverksport åpnes, og ingenting er tilgjengelig utenfra.

Når et spill startes, gjør motoren dette:

1. Den velger emulatoren eller spillmotoren som passer.
2. Den skriver innstillingene: oppløsning, bildeformat, språk, håndkontroller, lagrede spill.
3. Den starter spillet i fullskjerm og venter så på at det avsluttes, for å gå tilbake til grensesnittet.

| Plattform | Program som brukes | Versjon |
|---|---|---|
| Windows, år 1 til 3 | Erstatningsmotorene våre | følger med launcheren |
| Windows, år 4 til 7 og bonus | Originalspillet | — |
| PlayStation 1 | GooseStation | 0.3, endret |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, endret |
| PSP | PPSSPP, i RetroArch | nyeste versjon |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, endret |
| GameCube, Wii | Dolphin, i RetroArch | november 2026, endret |
| Game Boy Color, Game Boy Advance | mGBA, i RetroArch | nyeste versjon |
| DS | melonDS DS, i RetroArch | nyeste versjon |
| Mobil (Java) | FreeJ2ME-Plus, i RetroArch | desember 2026, endret |
| Bonus-DVD | VLC, Ruffle, Shockwave og QuickTime | 3.0.24 for VLC, endret |

Endringene er beskrevet i [Kildekoden til de endrede programmene](kildekode.md).

## Erstatningsmotorene for de tre første Windows-spillene

Apporto installerer spillet fra kopien din og setter deretter motorene våre inn i stedet for originalprogrammene. Originalene legges til side, de slettes aldri.

**Rendring.** Én og samme DirectX 11-grafikkjerne brukes i alle de tre spillene. Den snakker direkte med skjermkortet, uten noen oversetter imellom. For de to første spillene tok den utgangspunkt i [Chris Dohnals Direct3D 9-rendring](https://www.cwdohnal.com/utglr/) for Unreal Tournament, som selv kommer fra OpenGL-rendringen til Daniel Vogel og Epic Games; vi har flyttet den over til DirectX 11 og utvidet den.

| Forbedring | Hva den gjør | Standard |
|---|---|---|
| HD-lyssetting | 4 ganger finere lysskygger | På |
| HDR | Øyet venner seg til lyset | På |
| Glød | Glød rundt lyse flater | På |
| Speilinger | Blanke gulv som speiler omgivelsene | På |
| Avrunding | Mindre kantete figurer | På |
| Omgivelsesskygger | Mørkere hjørner og kroker | Av (krevende) |
| Ultrakvalitet | Bildet beregnes med dobbel oppløsning | Av (krevende) |

Andre forbedringer er alltid på: kantutjevning 8×, mykere løvverk og hår, mykere skygger i omgivelsene, lyssetting i hver eneste piksel, ekte skygger, partikler som glir inn i omgivelsene, høyeste detaljnivå på alle avstander, mer nøyaktig dybdebuffer.

**Bildefrekvens.** Spillet følger frekvensen til skjermen uten at farten endres. Det første spillet deler opp tiden sin i små steg: Feller og gåter stemmer også på en treg PC.

**Skjerm.** Fullskjerm uten ramme, på skjermen og med frekvensen du velger. Synsfeltet er virkelig utvidet; bildet er verken strukket eller beskåret. Tekstene i det tredje spillet er lesbare også i 4K.

**Opprinnelige feil som er rettet.**

| Spill | Feil | Årsak |
|---|---|---|
| Første | Fru Hansen sitter fast mot bokhyllen | Hoppet hennes klarte møbelet med bare en hårsbredd; så snart hun bommet, gikk hun mot det i det uendelige |
| Første | En bønne eller en sjokoladefrosk som plukkes opp, farer av gårde i det fjerne i stedet for å fly mot toppen av skjermen | Ved ankomsten ble avstanden delt på en gjenstående tid som var nesten null |
| Første og andre | Flammene på faklene går for fort eller står stille på en rask skjerm | Alderen på flammene, som lagres i banen, er så stor at datamaskinen rundet bort tiden mellom to bilder |
| Andre | Magiblokken faller ikke ut av peisen på banen med Gurgel | Ved kanten støtte blokken mot kanten av gulvet den gled på; motoren tok den for en vegg |
| Andre | Telleren for hemmeligheter står fast på 3 av 4 på banen som fører til Mysteriekammeret | To nisjer åpnes med Lumos, men markøren til den ene var slått av: Den ble aldri talt med |
| Andre | Det er umulig å sikte etter visse filmsekvenser, og kameraet sitter fast | Filmsekvensen etterlot en kamerainnstilling som fortsatt var på; siktet gikk da alltid ut fra samme punkt |
| Tredje | Telleren i biblioteket viser hemmelige ganger som ikke finnes | Fire markører fra parken, kopiert sammen med omgivelsene fra åpningsfilmen, ble talt med |
| Tredje | Telleren i hippogriffløpene sitter feil på en bred skjerm | Høyden ble beregnet ut fra bredden på skjermen |
| Tredje | Dører på Galtvort forblir lukket når Harry nærmer seg, særlig over 100 bilder per sekund | Motoren meldte om berøringen litt for tidlig; den virkelige berøringen, rett etterpå, ble avvist av døren |

## Spill med eksperimentell støtte

Disse spillene er ennå ikke erklært spillbare av de offisielle emulatorene. De virker med våre endrede versjoner.

| Spill | Offisiell status | I HP Enhanced Collection |
|---|---|---|
| År 7, del 1 og 2 (PlayStation 3) | «Ingame»: Spillet starter, men regnes ikke som spillbart | Spillbare; farten avhenger av PC-en |
| Wonderbook, begge bøkene (PlayStation 3) | «Intro»: Spillet kommer ikke lenger enn til introduksjonen | Installasjon, kalibrering, kamera og Move virker |
| Kinect-spillet (Xbox 360) | Kinect støttes ikke | Spillbart fra begynnelse til slutt med en ekte Kinect |

Statusen er hentet fra kompatibilitetslisten til RPCS3 i november 2026, og for Xenia fra den offisielle versjonen.

## Mappene

| Mappe | Innhold |
|---|---|
| Installasjonsmappen | Launcheren, emulatorene, omslagene, trailerne |
| Mappen til samlingen, som du velger selv | Spillene dine, ordnet etter plattform |
| `Documents\Enhanced Collection Saves` | Alle lagrede spill, etter plattform og deretter etter spill |

Installasjonsprogrammet oppretter alle disse mappene. Når du avinstallerer et spill med Vikframio, slettes aldri de lagrede spillene, og når du avinstallerer launcheren, røres verken spillene dine eller de lagrede spillene. Husk å kopiere denne mappen før du bytter PC: Den inneholder all fremgangen din.

## Dette laster launcheren ned

Første gang den starter, henter den hos utgiverne de programmene den ikke har rett eller grunn til å distribuere videre. Når utgiveren tilbyr en fast versjon, er SHA-256-kontrollsummen til filen skrevet inn i launcheren, og alle filer som avviker, blir avvist.

| Komponent | Nettsted | Kontroll |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Fast kontrollsum |
| Kjernene mGBA, melonDS DS og PPSSPP, systemfiler for Dolphin | buildbot.libretro.com | Innholdet i arkivet |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Fast kontrollsum |
| Java-miljøet til FreeJ2ME-Plus 1.53 | github.com | Fast kontrollsum |
| VLC 3.0.24 | download.videolan.org | Fast kontrollsum |
| yt-dlp, Deno | github.com | Kontrollsum publisert sammen med filen |
| FFmpeg 9.1 | github.com | Fast kontrollsum |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Fast kontrollsum |
| QuickTime 7.7.9 | apple.com | Fast kontrollsum |
| Visual C++ og DirectX 9 | download.microsoft.com | Signaturen til Microsoft |

Trailerne til spillene kommer fra YouTube og blir på PC-en din; launcheren distribuerer dem ikke videre.

Shockwave og QuickTime brukes bare til PC-delen av bonus-DVD-ene. De pakkes ut i mappen til launcheren, uten å bli installert i Windows: Verken nettleseren din eller de andre programmene dine ser dem.

## Formater som godtas

- **Kassetter**: gba, gbc, gb, nds, ids, dsi
- **Plater**: iso, bin og cue, img og ccd, mdf og mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube og Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Mobil**: jar
- **Arkiver**: zip, rar, 7z, også i flere deler
- **PC-spill på flere CD-er**: Velg avbildningen eller arkivet av en hvilken som helst av dem, så blir de andre funnet i samme mappe

Apporto gjenkjenner spillet på innholdet, aldri på filnavnet, og sammenligner deretter kontrollsummen med databasene Redump, No-Intro, JARchive eller GOG. En konsollkopi som ikke finnes i disse databasene, kan godtas; den blir da merket som ikke sertifisert.

Et PC-spill som ikke finnes i disse databasene, gjenkjennes på filene som alle utgavene har felles: baner, musikk, teksturer, omgivelser. Apporto sier da om det er bekreftet ekte, når alle disse filene er originale, eller endret. Språkene leses på selve platen: spansk, italiensk, portugisisk, engelsk, fransk, tysk, nederlandsk, dansk, svensk, polsk, norsk eller russisk, avhengig av utgaven. Språkene som launcheren ikke snakker (tsjekkisk, ungarsk, koreansk…), leses også: En utgave som ikke har noe annet språk, starter på sitt eget.

## Modder og teksturpakker

Apporto undersøker arkivet til en mod før den installeres. Den finner ut hvilket spill modden er laget for, kontrollerer at ingenting mangler, og ber om godkjenning fra deg. Filene til originalspillet blir tatt vare på: Vikframio fjerner modden og setter spillet tilbake slik det var. Installasjonsprogrammer som ligger i moddene, blir aldri kjørt.

Moddene som er laget for de tre første Windows-spillene, virker i de aller fleste tilfeller: Av 18 undersøkte modder fra modmiljøet er 16 spillbare. De to andre trenger filer fra andre modder, som ikke finnes i arkivet deres.

## Personvern

- Ingen konto, ingen reklame, ingen bruksstatistikk.
- Launcheren sender verken listen over spillene dine, de lagrede spillene dine eller noen opplysninger om PC-en din.
- Den kobler seg til internett bare for nedlastingene som er beskrevet ovenfor.
- Agenten som leser plater, snakker bare med det lokale nettverket ditt, og bare når du starter den.
- WebView2 er en del av Windows: Den følger personverninnstillingene i systemet ditt.

## Advarsel fra Windows ved første oppstart

Programmet er ikke signert med et betalt sertifikat. Windows kan derfor vise «Windows beskyttet PC-en din». Kontroller at filen er den riktige før du går videre: SHA-256-kontrollsummen står på siden til hver versjon.

```powershell
Get-FileHash .\filens_navn.exe -Algorithm SHA256
```

Hvis kontrollsummen er en annen, må du ikke starte filen.

Hvis den er den samme, finnes det tre muligheter.

- **Et blått vindu vises.** Klikk på «Mer informasjon» og deretter på «Kjør likevel».
- **Filen er forsvunnet: Antivirusprogrammet har satt den i karantene.** Det kommer an på PC-en: I forsøkene våre skjedde det på annenhver datamaskin. Åpne «Windows Sikkerhet» og deretter «Beskyttelseslogg», velg filen, gjenopprett den, og kontroller så kontrollsummen. Du trenger verken å slå av antivirusprogrammet eller å unnta en hel mappe. Hvis filen blir blokkert igjen, må du gjerne melde fra til oss, med navnet på trusselen som vises.
- **«Smart appkontroll» (Smart App Control) avviser programmet.** Denne beskyttelsen i Windows 11, som bare er aktiv på enkelte PC-er, blokkerer usignerte programmer den ikke kjenner, og Microsoft gir ingen mulighet til å gjøre unntak for ett enkelt program. Den må i så fall slås av for hele PC-en, i «Windows Sikkerhet», «App- og nettleserkontroll». Tenk deg om først: Avhengig av Windows-versjonen kan det kreve at PC-en tilbakestilles for å slå den på igjen. Er denne beskyttelsen viktig for deg, så behold den og installer launcheren på en annen datamaskin.

## Kjente begrensninger

- Alle versjoner av konsollspillene støttes normalt, uansett region. PC-spill som mangler i referansedatabasene, gjenkjennes på innholdet, og launcheren leser språkene deres på platen.
- DVD-delen er sertifisert for de franske originalutgavene av bonus-DVD-ene, men ikke for de andre språkversjonene.
- Lenkene til de gamle nettstedene er slått av. Demoene av datidens videospill starter ikke: Spillene finnes i fullversjon i samlingen.
- For Harry Potter og Mysteriekammeret på Windows er 64-bitersversjonen til MetallicaFan212 og alle moddene som hører til den, dessverre ikke støttet ennå: Viljen er der, men uten kildekoden er det teknisk vanskelig.
- Xbox, Xbox 360 og PlayStation 3: Resultatet avhenger av hvor kraftig PC-en din er (prosessor, skjermkort, minne). Dette er de mest krevende konsollene å emulere.
- Wonderbook: Den fysiske boken er nødvendig, siden kameraet må kjenne den igjen. Forsøkene våre går frem til det øyeblikket da spillet ber om boken; vi har ennå ikke kunnet kontrollere fortsettelsen.
- PC-spillene fra år 4 til 7 godtar bare Xbox-kontrollere og kompatible: Det er en begrensning i selve spillene.
