# nanoAdv

**NanoVNA a distanza col Cardputer: misuri l'antenna da dove vuoi, lo strumento resta dove serve.**
*Remote NanoVNA with the Cardputer: measure your antenna from anywhere — the instrument stays where it is needed.*

Firmware per **M5Stack Cardputer ADV** che comanda un **NanoVNA-H** collegato via USB-C e mette tutte le misure su una **pagina web** accessibile da smartphone, tablet o PC.
È la versione gemella e tascabile di [nanoTab](https://github.com/PaoloIU1OLR/NanoTab) (M5Stack Tab5): stessa pagina web, stesso controllo completo.

![nanoAdv](docs/nanoAdv_cover.png)

<p align="center">
  <img src="docs/web_swr.png" width="300" alt="Pagina web: grafico SWR e letture">
  &nbsp;&nbsp;
  <img src="docs/web_comandi.png" width="300" alt="Pagina web: bande e comandi dello sweep">
</p>
<p align="center"><i>La pagina web su iPhone (è la stessa di nanoTab) / The web page on an iPhone (same as nanoTab)</i></p>

### Foto / Photos

![Cardputer ADV collegato al NanoVNA-H](docs/foto_cardputer_nanovna.jpg)
<p align="center"><i>Cardputer ADV collegato via USB-C al NanoVNA-H / Cardputer ADV connected to the NanoVNA-H via USB-C</i></p>

<p align="center">
  <img src="docs/foto_schermo_cardputer.jpg" width="49%" alt="Schermo del Cardputer: stato NanoVNA, rete, password, indirizzo">
  <img src="docs/foto_pagina_web_pc.jpg" width="49%" alt="Pagina web nanoAdv sul PC">
</p>
<p align="center"><i>Lo schermo del Cardputer e la pagina web sul PC / The Cardputer screen and the web page on a PC</i></p>

🇬🇧 [English below](#english)

---

## 🇮🇹 Italiano

### L'idea: misure e prove a distanza

Il NanoVNA va collegato **direttamente al punto da misurare**: alla base dell'antenna, al balun in cima al palo, alla loop magnetica in giardino. Il Cardputer sta accanto a lui, piccolo e leggero. Tu resti dove ti serve, con lo smartphone in mano, e vedi in tempo reale SWR, impedenza e risonanza mentre accorci il filo o sposti il palo.

Così puoi:

- **Tarare un'antenna mentre la modifichi**, senza salire e scendere dalla scala per leggere lo schermo del NanoVNA.
- **Misurare al punto di alimentazione** e non in fondo a 20 m di cavo.
- **Lasciare lo strumento all'aperto** (verticale, loop, palo telescopico POTA) e controllarlo dal riparo.
- **Confrontare "prima" e "dopo"** con una traccia di riferimento.
- **Mostrare le misure a più persone** contemporaneamente.

### Cosa fa

**Schermo del Cardputer** — volutamente essenziale:
- schermata di avvio colorata
- NanoVNA **collegato / non collegato** (con la versione del firmware del NanoVNA)
- **rete WiFi** e **password** a cui collegarsi
- **indirizzo** della pagina web
- numero di dispositivi collegati (in modalità rete del Cardputer)

**Impostazioni sul Cardputer** (tasto **S** oppure **OK**)
- **nome e password** della rete creata dal Cardputer (password 8-63 caratteri, oppure vuota per rete aperta)
- **segnale acustico SWR** tipo sensore di parcheggio: bip sempre più fitti e acuti man mano che l'SWR scende, suono continuo quando l'antenna è accordata. Soglie impostabili (predefinite: bip sotto **3.0**, continuo sotto **1.2**) e volume da 1 a 10
- tasto **B**: bip acceso / spento al volo
- tasti nelle impostazioni: **;** e **.** scelgono, **OK** modifica, **,** e **/** cambiano i valori, **`** esce

**Pagina web** (smartphone, tablet, PC — nessuna app da installare)
- Grafici SWR, return loss, R / X / |Z| e carta di Smith, con cursore al tocco
- Risonanza, SWR minimo, impedenza, return loss, larghezza di banda a SWR 2 e 1.5
- Bande radioamatoriali da 160 m a 70 cm, più HF completo
- Comando completo dello sweep: inizio/fine, punti (fino a 1001), RUN/HOLD, misura singola, centra, zoom, sposta
- Traccia di riferimento per confrontare le modifiche
- Esportazione in **Touchstone .s1p**, **.csv** e **.png**
- Calibrazione guidata (OPEN / SHORT / LOAD / THRU)
- Console per inviare qualsiasi comando al NanoVNA
- Configurazione WiFi dal browser
- Funziona anche **senza internet**: il Cardputer crea la sua rete WiFi

### Hardware

| Componente | Note |
|---|---|
| M5Stack Cardputer ADV | ESP32-S3 |
| NanoVNA-H (2.8") | consigliato il firmware DiSlord recente; supportato anche il vecchio 0.2.x |
| Cavo / adattatore **USB-C OTG** | dalla porta USB-C del Cardputer al NanoVNA |

⚠️ Il Cardputer **non alimenta** il NanoVNA: accendilo con la sua batteria. Mentre il NanoVNA è collegato, la porta USB-C del Cardputer non ricarica.

### Installazione rapida (senza compilare)

Nella cartella [`bin/`](bin) trovi il firmware già compilato:

- **`nanoAdv_v0.5.bin`** — applicazione: copiala sulla microSD e installala con **M5Launcher**
- **`nanoAdv_v0.5_merged.bin`** (4 MB) — immagine completa da scrivere all'indirizzo `0x0` con esptool / M5Burner
- nella stessa cartella resta anche la versione precedente (v0.4)

### Compilazione

- Arduino IDE 2.x, scheda **M5Cardputer** (pacchetto M5Stack 3.3.x), partizione **Huge APP (3MB No OTA)**
- *USB CDC On Boot*: **Disabled** — *USB Mode*: **USB-OTG (TinyUSB)** (la porta USB-C serve al NanoVNA)
- Libreria: **M5Cardputer** (con M5Unified e M5GFX)
- Apri `nanoAdv/nanoAdv.ino`
- Per caricare dall'IDE, metti il Cardputer in modalità download (tieni premuto **G0** mentre lo accendi)

### Primo avvio

1. Accendi il NanoVNA e collegalo al Cardputer col cavo OTG.
2. Il Cardputer crea la rete WiFi **`nanoAdv`** (password **`nanovna73`**, modificabili dalle impostazioni), scritta anche sul suo schermo.
3. Collegati con il telefono e apri **http://192.168.4.1**.
4. Da **WiFi → Cerca reti** puoi inserire la rete di casa: dopo il riavvio la pagina è su **http://nanoadv.local** o sull'indirizzo IP mostrato sul Cardputer. Se la rete di casa non è raggiungibile (es. in uscita POTA), dopo 15 secondi il Cardputer torna da solo alla rete `nanoAdv`.

### Stato del progetto

🚧 **In sviluppo.** Versione attuale: **v0.5** — provata su Cardputer ADV + NanoVNA-H con firmware DiSlord.

**Novità v0.5:** schermata di avvio; impostazioni sul Cardputer (nome e password della rete, segnale acustico SWR con soglie e volume).

**v0.4:** l'intervallo impostato dalla pagina web viene applicato anche sullo schermo del NanoVNA; corretto lo sfasamento delle risposte all'avvio (versione mostrata come "NanoVNA Shell" e frequenze invertite).

---

<a name="english"></a>
## 🇬🇧 English

### The idea

Connect the NanoVNA **right at the point you want to measure** — antenna feedpoint, balun at the top of the mast, magnetic loop in the garden — with the small Cardputer beside it. You stay wherever you need to be and watch SWR, impedance and resonance live on your phone while you trim the wire or move the mast. Tune while adjusting, measure at the feedpoint instead of through a long coax run, leave the instrument outdoors (POTA!), compare before/after with a reference trace, share live readings with others.

nanoAdv is the pocket-size twin of [nanoTab](https://github.com/PaoloIU1OLR/NanoTab) (M5Stack Tab5): same web page, same full control.

### Features

**Cardputer screen** — deliberately minimal: colourful splash screen; NanoVNA **connected / not connected** (with its firmware version), **WiFi network** and **password** to join, **web page address**, number of connected clients in access point mode.

**Settings on the Cardputer** (**S** or **OK** key): **name and password** of the Cardputer's own WiFi network (8-63 characters, or empty for an open network); **SWR beeper** like a parking sensor — faster, higher beeps as SWR drops, steady tone when the antenna is tuned, adjustable thresholds (default: beeps below **3.0**, steady below **1.2**) and volume 1-10. Key **B** toggles the beeper. In settings: **;** **.** select, **OK** edit, **,** **/** change values, **`** exit.

**Web page** (phone, tablet, PC — no app needed): SWR, return loss, R / X / |Z| and Smith chart with touch cursor; resonance, minimum SWR, impedance, return loss, 2:1 and 1.5:1 bandwidth; ham band buttons 160 m – 70 cm plus full HF; full sweep control (start/stop, up to 1001 points, run/hold, single, center, zoom, shift); reference trace; **Touchstone .s1p**, **.csv** and **.png** export; guided calibration; raw NanoVNA command console; WiFi setup from the browser; works **offline** in access point mode.

### Hardware

M5Stack Cardputer ADV (ESP32-S3) · NanoVNA-H 2.8" (recent DiSlord firmware recommended, old 0.2.x supported) · **USB-C OTG** cable/adapter.
⚠️ The Cardputer does **not power** the NanoVNA: run it on its own battery.

### Quick install (no compiling)

Prebuilt firmware is in [`bin/`](bin): **`nanoAdv_v0.5.bin`** (app, for M5Launcher from microSD) and **`nanoAdv_v0.5_merged.bin`** (4 MB full image, flash at `0x0` with esptool / M5Burner). The previous version (v0.4) is kept in the same folder.

### Build

Arduino IDE 2.x, board **M5Cardputer** (M5Stack package 3.3.x), partition **Huge APP (3MB No OTA)**, *USB CDC On Boot* **Disabled**, *USB Mode* **USB-OTG (TinyUSB)**. Library: **M5Cardputer**. Open `nanoAdv/nanoAdv.ino`. To upload from the IDE, enter download mode (hold **G0** while powering on).

### First start

The Cardputer creates the WiFi network **`nanoAdv`** (password **`nanovna73`**, both changeable in settings), shown on its screen. Connect and open **http://192.168.4.1**. Use **WiFi → Cerca reti** to join your home network; then open **http://nanoadv.local** or the IP shown on the Cardputer. If the home network is not reachable, it falls back to its own network after 15 s.

### Status

🚧 **Work in progress** — current version **v0.5**, tested on Cardputer ADV + NanoVNA-H with DiSlord firmware.

**New in v0.5:** splash screen; settings on the Cardputer (WiFi name and password, SWR beeper with thresholds and volume).

**v0.4:** the range set from the web page is also applied to the NanoVNA's own screen; fixed a response misalignment at startup (version shown as "NanoVNA Shell" and reversed frequencies).

---

## Autore / Author

**Paolo IU1OLR** — [YouTube @iu1olr](https://youtube.com/@iu1olr) — GitHub [@PaoloIU1OLR](https://github.com/PaoloIU1OLR)

Se il progetto ti è utile, una donazione è sempre gradita / If you find it useful, donations are welcome: [paypal.me/PaoloRendano](https://paypal.me/PaoloRendano)

## Licenza / License

Uso **solo non commerciale** — vedi [LICENSE](LICENSE).
*Non-commercial use only — see [LICENSE](LICENSE).*
