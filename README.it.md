# M5 StopWatch Modular

[English](README.md)

<p align="center"><img src="assets/hero.png" alt="M5 StopWatch Modular" width="100%"></p>

Firmware per **M5Stack StopWatch C152** e companion nativo **Android 9+**. **v1.0.0** porta launcher modulare, app e banco elettronico nel canale stabile. La batteria resta una stima da tensione, l'autonomia non è misurata e Key/FIDO è esclusa dalla build normale (solo LAB). Le prove fisiche ancora necessarie sono elencate in [Status](docs/STATUS.md). Il banner sopra unisce una foto dell'hardware a un render della schermata Home del firmware; il progetto non è un prodotto ufficiale M5Stack.

## Anteprima di sviluppo: puntatore USB

Questo branch prepara **1.1.0-beta.1**: touchpad USB più rapido e air mouse tramite giroscopio in Android **Tools → USB**. L'ultima stabile pubblicata resta v1.0.0; servono prove di latenza e sensori con telefono/M5/PC reali. [Istruzioni e impugnature](docs/USB-POINTER.md).

## Installazione rapida

Scarica i file da [release v1.0.0 → Assets](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v1.0.0). Se la repository è privata, accedi prima a GitHub. Collega l'M5 tramite un cavo USB dati e sostituisci la porta se necessario:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install esptool==5.1.2
mkdir -p backups
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 read-flash 0 0x1000000 backups/original-flash.bin
# Solo prima installazione da un altro firmware:
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0 m5-stopwatch-modular-1.0.0-factory.bin
```

Per aggiornare un'installazione Modular con partizioni corrispondenti e app0, usa invece il solo firmware senza cancellare impostazioni o archivio:

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 m5-stopwatch-modular-1.0.0-firmware.bin
```

Su Windows usa `.venv\Scripts\python.exe`. Non usare l'immagine factory per gli aggiornamenti ordinari. Per problemi di reset/connessione, recupero, comandi completi e build consulta [COMMANDS.md](docs/COMMANDS.md). Archivio e suoni si inizializzano al primo avvio.

Sul telefono apri **`m5-stopwatch-modular-1.0.0.apk`**: è una **release firmata, non debuggabile**, con chiave privata esclusa da Git. Il certificato pubblico è allegato alla release. Per passare dalla vecchia APK debug devi esportare i dati dell'app, disinstallarla e installare la release; gli aggiornamenti ufficiali successivi manterranno la stessa firma. Poi apri **Sistema → Telefono** sull'M5 e abbina il companion.

## Realizzato con

ESP32-S3, Arduino-ESP32 **3.3.7**, PIOArduino **55.03.37**, M5Unified **0.2.27**, M5GFX **0.2.34**, ArduinoJson **7.4.2**, Kotlin e Jetpack Compose, SDK Android **35**, JDK **21**. La release include `BUILD-INFO.json`, `INSTALL.txt`, certificato pubblico e checksum SHA-256.

## Cosa puoi fare

- Attivare, nascondere e riordinare le pagine dall'app; scegliere quella iniziale.
- Modificare nome, due righe, immagine e URL del portfolio. Il badge alterna la presentazione a un QR a tutto schermo, anche senza telefono collegato.
- Usare quadranti, cronometro con 100 giri ed esportazione CSV, timer, sveglie settimanali e Pomodoro.
- Collegare Home Assistant tramite Wi-Fi/MQTT o ponte HTTPS Android, gestire preferiti e controllare media generici su telefono Android via BLE, PC via USB-C o Home Assistant (Spotify, VLC, YouTube, YT Music).
- Registrare, scaricare, ascoltare e condividere note vocali; trascriverle offline importando un modello Vosk.
- Usare l'M5 come telecomando presentazioni Bluetooth/USB-C o ponte USB per mouse, tastiera e tasti media PC.
- Usare GPIO: I/O, PWM/servo, grafico ADC1, scanner I2C, NeoPixel e UART. Logica a 3,3V; uscite e Grove 5V si spengono all'uscita dalla pagina, salvo BG.
- Aggiungere pagine native indipendenti: IMU, spettro audio e ruota casuale sono già disponibili come moduli facoltativi.

## Build da sorgente

```sh
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0
.venv/bin/pio run -d firmware -e stopwatch
```

Prima del primo flash esegui il backup: le partizioni dei progetti originali sono diverse. La guida [Setup](docs/SETUP.md) descrive caricamento, ripristino e inizializzazione dell'archivio. Gli aggiornamenti ordinari non richiedono cancellazione della flash o del filesystem.

Per Android servono JDK 21 e SDK 35:

```sh
cd android
./gradlew assembleDebug
```

L'APK installabile è `android/app/build/outputs/apk/debug/app-debug.apk`. Sull'M5 apri **Sistema → Telefono**, attiva l'abbinamento e inserisci il codice nella finestra di sistema Android. Dall'app puoi poi gestire pagine, badge, strumenti e impostazioni.

## Banco elettronico e movimento

La v1 include buzzer, LED RGB a quattro piedini con anodo/catodo comune, misure approssimative di resistenze e diodi con circuito esterno, lettura DHT11/DHT22, SHT3x, AHT20 e BH1750, livelli digitali/analogici e infrarossi. Servono componenti esterni adatti: consulta [collegamenti e limiti](docs/TEST-BOARD.md). Non è un multimetro calibrato né un lettore universale di sensori digitali.

La pagina IMU offre livella, zero relativo e bias del giroscopio salvati, accelerazione in g/m/s² e una stima senza gravità. Velocità e altitudine affidabili richiedono sorgenti esterne. Scorri dall'alto → **Power** per spegnere lo schermo, riavviare o arrestare con conferma. L'[audit firmware](docs/FIRMWARE-AUDIT.md) descrive risorse, calibrazione e prove mancanti.

Slide Bluetooth usa abbinamento JustWorks e non impone ancora la cifratura prima dell'invio dei tasti: è adatto ai comandi di presentazione, non all'invio di segreti.

## Personalizzazione e privacy

I moduli inclusi nel firmware si gestiscono dall'app senza ricompilare. Per aggiungere nuovo codice nativo basta un modulo e la sua registrazione: [guida ai moduli](docs/MODULES.md). Timer, sveglie e registrazioni sono servizi indipendenti dalla pagina aperta.

I dati personali di sviluppo restano in `.env`, ignorato da Git. `.env.example` contiene esclusivamente esempi fittizi. Foto, backup, chiavi di firma ed esportazioni restano in percorsi privati. L'app conserva i propri dati nell'archivio privato e protegge le credenziali tramite Keystore. Leggi [Privacy](docs/PRIVACY.md).

Per i prossimi interventi: [priorità dopo la v1](docs/ROADMAP.md), con misure della batteria, sicurezza Slide Bluetooth e prove hardware.

## Sviluppo

```sh
python3 -m pip install -r firmware/requirements-dev.txt
python3 tools/verify.py --firmware
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

Le prove automatiche e le verifiche fisiche sono distinte: consulta [Status](docs/STATUS.md). La chiave FIDO resta sperimentale e disattivata nella build normale. OTA dal companion e pubblicazione Play Store non sono inclusi.

Contributi benvenuti: [Contributing](CONTRIBUTING.md). Il codice originale è MIT; dipendenze e codice importato mantengono le proprie licenze e attribuzioni. Riferimenti: [StopWatch](https://github.com/skfallin/StopWatch), [UserDemo](https://github.com/m5stack/M5StopWatch-UserDemo), [provenienza](docs/UPSTREAM.md), [licenze terze parti](docs/THIRD_PARTY.md).
