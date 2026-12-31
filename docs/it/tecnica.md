# Documentazione tecnica

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · **Italiano** · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.it.md)

## Panoramica

Il launcher è una finestra Windows nativa che mostra la propria interfaccia con Microsoft Edge WebView2. Dietro di essa lavora un motore in Python, incorporato e isolato dal resto del PC. I due comunicano tramite un canale privato di Windows: nessuna porta di rete viene aperta e nulla è raggiungibile dall'esterno.

All'avvio di un gioco, il motore:

1. sceglie l'emulatore o il motore di gioco adatto;
2. ne scrive le impostazioni: risoluzione, formato dell'immagine, lingua, controller, salvataggi;
3. avvia il gioco a schermo intero, poi ne attende la chiusura per tornare all'interfaccia.

| Piattaforma | Programma usato | Versione |
|---|---|---|
| Windows, anni da 1 a 3 | I nostri motori sostitutivi | forniti con il launcher |
| Windows, anni da 4 a 7 ed extra | Il gioco originale | — |
| PlayStation 1 | GooseStation | 0.3, modificato |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, modificato |
| PSP | PPSSPP, in RetroArch | ultima versione |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, modificato |
| GameCube, Wii | Dolphin, in RetroArch | novembre 2026, modificato |
| Game Boy Color, Game Boy Advance | mGBA, in RetroArch | ultima versione |
| DS | melonDS DS, in RetroArch | ultima versione |
| Cellulare (Java) | FreeJ2ME-Plus, in RetroArch | dicembre 2026, modificato |
| DVD bonus | VLC, Ruffle, Shockwave e QuickTime | 3.0.24 per VLC, modificato |

Le modifiche sono descritte in [Sorgenti dei programmi modificati](sorgenti.md).

## I motori sostitutivi dei primi tre giochi Windows

Accio installa il gioco dalla sua copia, poi mette i nostri motori al posto dei programmi originali. Questi vengono messi da parte, mai cancellati.

**Rendering.** Uno stesso nucleo grafico DirectX 11 serve i tre giochi. Dialoga direttamente con la scheda grafica, senza traduttori intermedi. Per i primi due giochi è partito dal [renderer Direct3D 9 di Chris Dohnal](https://www.cwdohnal.com/utglr/) per Unreal Tournament, a sua volta derivato dal renderer OpenGL di Daniel Vogel e di Epic Games; lo abbiamo portato su DirectX 11 e ampliato.

| Miglioramento | Che cosa fa | Impostazione iniziale |
|---|---|---|
| Illuminazione HD | Ombre delle luci 4 volte più fini | Attivo |
| HDR | L'occhio si abitua alla luce | Attivo |
| Bagliore | Alone delle zone luminose | Attivo |
| Riflessi | Pavimenti lucidi che riflettono la scena | Attivo |
| Arrotondamenti | Personaggi meno spigolosi | Attivo |
| Ombreggiatura ambientale | Angoli e incavi scuriti | Disattivato (impegnativo) |
| Qualità suprema | Immagine calcolata a doppia definizione | Disattivato (impegnativo) |

Altri vantaggi sono permanenti: anti-aliasing 8×, fogliame e capelli levigati, ombre degli ambienti ammorbidite, illuminazione pixel per pixel, ombre proiettate, particelle che si fondono con l'ambiente, dettaglio massimo a ogni distanza, buffer di profondità più preciso.

**Frequenza dei fotogrammi.** Il gioco segue la frequenza dello schermo senza che la sua velocità cambi. Il primo gioco suddivide il tempo in piccoli passi: trappole ed enigmi restano corretti anche su un PC lento.

**Schermo.** Schermo intero senza bordi, sullo schermo e alla frequenza che preferisce. Il campo visivo è davvero più ampio; l'immagine non viene né deformata né tagliata. I testi del terzo gioco restano leggibili in 4K.

**Difetti originali corretti.**

| Gioco | Difetto | Causa |
|---|---|---|
| Primo | Mrs Purr incastrata contro la libreria | Il suo salto superava il mobile solo di un soffio; appena lo mancava, continuava a camminarci contro all'infinito |
| Primo | Gelatina o Cioccorana che, una volta raccolta, vola lontano invece che verso la parte alta dello schermo | All'arrivo, la distanza veniva divisa per un tempo rimanente quasi nullo |
| Primo e secondo | Fiamme delle torce troppo veloci o immobili su uno schermo veloce | L'età delle fiamme, registrata nel livello, è così grande che il computer arrotondava il tempo trascorso tra due fotogrammi |
| Secondo | Blocco Magico che non cade dal camino, nel livello di Goyle | Arrivato al bordo, il blocco urtava lo spigolo del pavimento su cui scivolava; il motore lo scambiava per un muro |
| Secondo | Contatore dei segreti fermo a 3 su 4 nel livello che porta alla Camera | Due nicchie si aprono con Lumos, ma il segnalino di una era disattivato: non veniva mai contata |
| Secondo | Mira impossibile dopo alcune sequenze filmate, perché la telecamera restava agganciata | Un'impostazione della telecamera lasciata attiva dalla sequenza; la mira partiva allora sempre dallo stesso punto |
| Terzo | Contatore della biblioteca che mostra passaggi segreti inesistenti | Venivano contati quattro segnalini del parco, copiati insieme alla scenografia della sequenza iniziale |
| Terzo | Contatore delle corse con l'ippogrifo mal posizionato su uno schermo panoramico | La sua altezza era calcolata in base alla larghezza dello schermo |
| Terzo | Porte di Hogwarts che restano chiuse quando Harry si avvicina, soprattutto oltre i 100 fotogrammi al secondo | Il motore segnalava il contatto un po' troppo presto; il vero contatto, arrivato subito dopo, veniva rifiutato dalla porta |

## Giochi supportati in via sperimentale

Questi giochi non sono ancora dichiarati giocabili dagli emulatori ufficiali. Funzionano con le nostre versioni modificate.

| Gioco | Stato ufficiale | In HP Enhanced Collection |
|---|---|---|
| Anno 7, parti 1 e 2 (PlayStation 3) | «Ingame»: il gioco si avvia, ma non è considerato giocabile | Giocabili; la velocità dipende dal PC |
| Wonderbook, i due libri (PlayStation 3) | «Intro»: il gioco non supera l'introduzione | Installazione, calibrazione, videocamera e Move funzionano |
| Gioco Kinect (Xbox 360) | Kinect non supportato | Giocabile dall'inizio alla fine con un vero Kinect |

Stato rilevato nell'elenco di compatibilità di RPCS3 di novembre 2026 e, per Xenia, nella sua versione ufficiale.

## Le cartelle

| Cartella | Contenuto |
|---|---|
| Cartella di installazione | Il launcher, gli emulatori, le copertine, i trailer |
| Cartella della collezione, scelta da lei | I suoi giochi, ordinati per piattaforma |
| `Documents\Enhanced Collection Saves` | Tutti i salvataggi, per piattaforma e poi per gioco |

Il programma di installazione crea tutte queste cartelle. Disinstallare un gioco con Depulso non cancella mai i suoi salvataggi, e disinstallare il launcher non tocca né i giochi né i salvataggi. Si ricordi di copiare questa cartella prima di cambiare PC: contiene tutti i suoi progressi.

## Che cosa scarica il launcher

Al primo avvio preleva dai rispettivi editori i programmi che non ha il diritto, o motivo, di ridistribuire. Quando l'editore propone una versione fissa, l'impronta SHA-256 del file è scritta nel launcher e ogni file diverso viene rifiutato.

| Componente | Sito | Controllo |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Impronta fissa |
| Core mGBA, melonDS DS e PPSSPP, file di sistema di Dolphin | buildbot.libretro.com | Contenuto dell'archivio |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Impronta fissa |
| Ambiente Java di FreeJ2ME-Plus 1.53 | github.com | Impronta fissa |
| VLC 3.0.24 | download.videolan.org | Impronta fissa |
| yt-dlp, Deno | github.com | Impronta pubblicata con il file |
| FFmpeg 9.1 | github.com | Impronta fissa |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Impronta fissa |
| QuickTime 7.7.9 | apple.com | Impronta fissa |
| Visual C++ e DirectX 9 | download.microsoft.com | Firma di Microsoft |

I trailer dei giochi provengono da YouTube e restano sul suo PC; il launcher non li ridistribuisce.

Shockwave e QuickTime servono solo ai contenuti per PC dei DVD bonus. Vengono estratti nella cartella del launcher senza essere installati in Windows: né il browser né gli altri programmi li vedono.

## Formati accettati

- **Cartucce**: gba, gbc, gb, nds, ids, dsi
- **Dischi**: iso, bin e cue, img e ccd, mdf e mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube e Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Cellulare**: jar
- **Archivi**: zip, rar, 7z, anche in più volumi
- **Giochi PC su più CD**: dia l'immagine o l'archivio di uno qualsiasi, gli altri vengono trovati nella stessa cartella

Accio identifica il gioco dal contenuto, mai dal nome del file, poi ne confronta l'impronta con i database Redump, No-Intro, JARchive o GOG. Una copia per console assente da questi database può essere accettata; viene allora segnalata come non certificata.

Un gioco PC assente da questi database viene riconosciuto dai file che tutte le sue edizioni hanno in comune: mappe, musiche, texture, scenari. Accio indica allora se è autenticato, quando tutti questi file sono originali, oppure modificato. Le lingue vengono lette dal disco stesso: spagnolo, italiano, portoghese, inglese, francese, tedesco, olandese, danese, svedese, polacco, norvegese o russo, a seconda dell'edizione. Vengono lette anche quelle che il launcher non parla (ceco, ungherese, coreano…): un'edizione che non ne ha altre si avvia nella propria.

## Mod e pacchetti di texture

Accio analizza l'archivio di una mod prima di installarla. Trova il gioco a cui è destinata, controlla che non manchi nulla e chiede il suo consenso. I file del gioco originale vengono conservati: Depulso rimuove la mod e riporta il gioco allo stato precedente. I programmi di installazione contenuti nelle mod non vengono mai eseguiti.

Le mod create per i primi tre giochi Windows funzionano nella stragrande maggioranza: su 18 mod della comunità esaminate, 16 sono giocabili. Le altre due richiedono file provenienti da altre mod, assenti dal loro archivio.

## Privacy

- Nessun account, nessuna pubblicità, nessuna statistica d'uso.
- Il launcher non invia né l'elenco dei suoi giochi, né i suoi salvataggi, né informazioni sul suo PC.
- Si collega a internet solo per i download descritti sopra.
- L'agente di lettura dei dischi comunica solo con la sua rete locale, e solo quando lei lo avvia.
- WebView2 è un componente di Windows: segue le impostazioni di privacy del sistema.

## Avviso di Windows al primo avvio

Il programma non è firmato con un certificato a pagamento. Windows può quindi mostrare «PC protetto da Windows». Prima di continuare, verifichi che il file sia quello giusto: la sua impronta SHA-256 è riportata nella pagina di ogni versione.

```powershell
Get-FileHash .\nome_del_file.exe -Algorithm SHA256
```

Se l'impronta è diversa, non avvii il file.

Se è identica, possono presentarsi tre casi.

- **Appare una finestra blu.** Faccia clic su «Ulteriori informazioni», poi su «Esegui comunque».
- **Il file è scomparso: l'antivirus lo ha messo in quarantena.** Dipende dal PC: nelle nostre prove è successo su un computer su due. Apra «Sicurezza di Windows», poi «Cronologia della protezione», scelga il file, lo ripristini e ne verifichi l'impronta. Non serve disattivare l'antivirus né escludere un'intera cartella. Se il blocco si ripete, ce lo segnali indicando il nome della minaccia mostrato.
- **Il «Controllo intelligente delle app» (Smart App Control) rifiuta il programma.** Questa protezione di Windows 11, attiva solo su alcuni PC, blocca i programmi non firmati che non conosce, e Microsoft non prevede eccezioni per un singolo programma. Bisognerebbe disattivarla per tutto il PC, in «Sicurezza di Windows», «Controllo delle app e del browser». Ci rifletta prima: a seconda della versione di Windows, riattivarla può richiedere il ripristino del PC. Se tiene a questa protezione, la mantenga e installi il launcher su un altro computer.

## Limiti noti

- Tutte le versioni dei giochi per console, qualunque sia la loro regione, dovrebbero essere supportate. I giochi PC assenti dai database di riferimento vengono riconosciuti dal loro contenuto, e il launcher legge le loro lingue dal disco.
- La sezione DVD è certificata per le edizioni originali francesi dei DVD bonus, ma non per le loro altre localizzazioni.
- I collegamenti ai vecchi siti internet sono disattivati. Le demo dei videogiochi dell'epoca non si avviano: questi giochi si trovano in versione completa nella collezione.
- Per Harry Potter e la camera dei segreti su Windows, la versione a 64 bit di MetallicaFan212 e tutte le mod a essa associate purtroppo non sono ancora supportate: la volontà c'è, ma l'assenza del suo codice sorgente rende il compito tecnicamente complicato.
- Xbox, Xbox 360 e PlayStation 3: il risultato dipende dalla potenza del suo PC (processore, scheda grafica, memoria). Sono le console più impegnative da emulare.
- Wonderbook: il libro fisico è indispensabile, perché la videocamera deve riconoscerlo. Le nostre prove arrivano al momento in cui il gioco chiede questo libro; non abbiamo ancora potuto verificare il seguito.
- I giochi PC degli anni da 4 a 7 accettano solo controller Xbox e compatibili: è un limite dei giochi stessi.
