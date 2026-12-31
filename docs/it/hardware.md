# Hardware necessario

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · **Italiano** · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.it.md)

## Il computer

**Sistema: Windows 10 o Windows 11, 64 bit.** Il launcher è sviluppato su Windows 11. È progettato per funzionare anche su Windows 10, ma non vi è ancora stato provato su una macchina reale: i suoi riscontri sono benvenuti.

La potenza necessaria dipende dalle console a cui vuole giocare.

| Per giocare a | Processore | Scheda grafica | Memoria |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, cellulare, DVD bonus | 2 core recenti (dal 2016 in poi) | Grafica integrata compatibile con Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 core, istruzioni AVX2 | Scheda compatibile con Vulkan o Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 core o più | Scheda dedicata, livello NVIDIA GTX 980 Ti o superiore | 16 GB |

Sono indicazioni, non barriere: il launcher non blocca nulla. Derivano dalle nostre prove e dai requisiti pubblicati dagli emulatori ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). La maggior parte delle prove è stata svolta su un portatile modesto a 2 core, con grafica integrata e 12 GB di memoria: abbassare la risoluzione nella scheda «Visualizzazione» basta spesso a ritrovare la fluidità.

- **Spazio su disco**: circa 5 GB per il launcher e i suoi componenti. La collezione completa occupa circa 300 GB; può trovarsi su un altro disco.
- **Connessione a internet**: necessaria al primo avvio, poi per i trailer dei giochi. In seguito si gioca a tutto senza connessione.
- **Schermo**: fino al 4K.

## I suoi giochi

| Supporto | Come installarlo |
|---|---|
| Giochi PlayStation 1 e PlayStation 2, DVD bonus | Direttamente da un lettore CD/DVD, oppure da una copia |
| Tutti gli altri giochi | Da una copia del suo esemplare: immagine del disco, ROM o archivio zip, rar o 7z |

Il suo PC non ha un lettore? Un altro computer della stessa rete locale può leggere il disco al suo posto: Accio mette sul desktop un piccolo programma da copiarvi. Esegue solo letture.

Tutte le versioni dei giochi per console, qualunque sia la loro regione, dovrebbero essere supportate. I giochi PC assenti dai database di riferimento vengono riconosciuti dal loro contenuto, e il launcher legge le loro lingue dal disco.

La sezione DVD è certificata per le edizioni originali francesi dei DVD bonus, ma non per le loro altre localizzazioni.

## I file di sistema da fornire

Il launcher non fornisce alcun BIOS e non indica dove trovarne: provengono dalla sua console.

| Console | File | Necessario? |
|---|---|---|
| PlayStation 1 | file scph5500, scph5501 o scph5502 (.bin) | Indispensabile |
| PlayStation 2 | file BIOS della sua console (.bin) | Indispensabile |
| Xbox | due file: mcpx_1.0.bin e il BIOS flash (Complex 4627) | Indispensabile |
| PlayStation 3 | file PS3UPDAT.PUP (sito ufficiale di Sony) | Indispensabile; scaricabile gratuitamente da [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Per le altre console non è richiesto alcun file.

## Controller

Giochi PC degli anni da 1 a 3: tutti i controller sono accettati. Giochi PC degli anni da 4 a 7 (entrambe le parti): sono supportati solo i controller Xbox (e compatibili Xbox).

Controller GameCube originali: collegarli con un adattatore USB (tipo Mayflash) in modalità PC, poi installarli con Accio Controller. La modalità Wii U dell'adattatore non è supportata.

I giochi per console accettano tutti i controller riconosciuti da Windows. Installi il suo con **Accio Controller**: il launcher ne memorizza i pulsanti e li usa poi in tutti i giochi.

## Wii: Wiimote e Nunchuk

Giochi Wii: solo con veri Wii Remote (associati via Bluetooth o tramite una DolphinBar), con il loro Nunchuk quando il gioco lo richiede.

Si collegano in due modi:

- tramite il **Bluetooth** del PC, con **Accio Wiimote**, che si occupa dell'associazione;
- tramite una **Mayflash DolphinBar**. La DolphinBar deve essere collegata e impostata sulla modalità 4, esclusivamente: è lei che comunica direttamente con Dolphin.

Il puntatore ha bisogno di due sorgenti di luce infrarossa vicino allo schermo. La DolphinBar contiene le proprie; con il Bluetooth diretto, aggiunga una barra a infrarossi USB, oppure due candele.

## Xbox 360: Kinect

Harry Potter per Kinect (Xbox 360): è indispensabile un vero Kinect — Kinect per Xbox 360 con il suo alimentatore, oppure Kinect per Xbox One / per Windows con il suo adattatore USB. Una webcam non può sostituirlo.

**Accio Kinect** installa il driver, una volta per tutte.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): il controller PlayStation Move e la videocamera PlayStation Eye possono essere imitati con il mouse e una webcam, ma è consigliato l'hardware vero. Servono anche i libri Wonderbook fisici del gioco: la videocamera li riprende per dare vita alla storia.

- **Accio PlayStation Eye** installa la videocamera, una volta per tutte.
- **Accio Move** associa il controller al Bluetooth del PC. Il cavo USB serve ad associarlo e a ricaricarlo; poi si gioca senza fili.
- Il libro fisico resta indispensabile: nessun programma può sostituirlo.
