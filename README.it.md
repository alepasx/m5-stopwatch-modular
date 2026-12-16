# M5 StopWatch Modular

[English](README.md)

<p align="center"><img src="assets/hero.svg" alt="M5 StopWatch Modular" width="100%"></p>

Firmware per **M5Stack StopWatch C152** e companion nativo **Android 9+**, con launcher ispirato alla UserDemo e servizi derivati da StopWatch. Il progetto è in fase **alpha**: lo stato delle verifiche è indicato in [STATUS](docs/STATUS.md). L'immagine iniziale è un'anteprima del design.

## Build di test GPIO

Il branch `test/gpio-workbench` contiene firmware e app **0.1.0-gpio-test.1**. Scarica l'APK dalla [prerelease di test](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v0.1.0-gpio-test.1): dal telefono apri **Assets** e tocca il file `.apk`. La repository è privata: accedi prima a GitHub.

Include **GPIO** sull'orologio e **Tools → GPIO** nell'app: I/O, impulsi, PWM/servo, grafico ADC1, scanner I2C, NeoPixel e UART. Le uscite e i 5V Grove si spengono uscendo dalla pagina, salvo attivazione di **BG**. I GPIO accettano solo logica a 3,3V; i segnali esterni devono ancora essere verificati sul dispositivo.

La pagina **Slide** permette l'abbinamento diretto al PC come tastiera Bluetooth (`<nome dispositivo> Slide`), scollegando temporaneamente il companion Android. Include inoltre correzioni per caricamento badge, inizializzazione memoria e suoni Microclick. Il branch `main` resta separato.

## Cosa puoi fare

- Attivare, nascondere e riordinare le pagine dall'app; scegliere quella iniziale.
- Modificare nome, due righe, immagine e URL del portfolio. Il badge alterna la presentazione a un QR a tutto schermo, anche senza telefono collegato.
- Usare quadranti, cronometro con 100 giri ed esportazione CSV, timer, sveglie settimanali e Pomodoro.
- Collegare Home Assistant tramite Wi-Fi/MQTT o ponte HTTPS Android, gestire preferiti e controllare media generici su telefono Android via BLE, PC via USB-C o Home Assistant (Spotify, VLC, YouTube, YT Music).
- Registrare, scaricare, ascoltare e condividere note vocali; trascriverle offline importando un modello Vosk.
- Usare l'M5 come telecomando presentazioni o ponte USB per mouse, tastiera e tasti media PC.
- Aggiungere pagine native indipendenti: IMU, spettro audio e ruota casuale sono già disponibili come moduli facoltativi.

## Installazione

```sh
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0
.venv/bin/pio run -d firmware -e stopwatch
```

Prima del primo flash esegui il backup: le partizioni dei progetti originali sono diverse. La guida [Setup](docs/SETUP.md) descrive caricamento, ripristino e inizializzazione dell'archivio. Gli aggiornamenti ordinari non richiedono cancellazione della flash o del filesystem.

Per Android servono JDK 17 o 21 e SDK 35:

```sh
cd android
./gradlew assembleDebug
```

L'APK installabile è `android/app/build/outputs/apk/debug/app-debug.apk`. Sull'M5 apri **Sistema → Telefono**, attiva l'abbinamento e inserisci il codice nella finestra di sistema Android. Dall'app puoi poi gestire pagine, badge, strumenti e impostazioni.

## Personalizzazione e privacy

I moduli inclusi nel firmware si gestiscono dall'app senza ricompilare. Per aggiungere nuovo codice nativo basta un modulo e la sua registrazione: [guida ai moduli](docs/MODULES.md). Timer, sveglie e registrazioni sono servizi indipendenti dalla pagina aperta.

I dati personali di sviluppo restano in `.env`, ignorato da Git. `.env.example` contiene esclusivamente esempi fittizi. Foto, backup, chiavi di firma ed esportazioni restano in percorsi privati. L'app conserva i propri dati nell'archivio privato e protegge le credenziali tramite Keystore. Leggi [Privacy](docs/PRIVACY.md).

## Sviluppo

```sh
python3 tools/verify.py --firmware
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

Le prove automatiche e le verifiche fisiche sono distinte: consulta [Status](docs/STATUS.md). La chiave FIDO resta sperimentale e disattivata nella build normale. OTA dal companion e pubblicazione Play Store non sono inclusi.

Contributi benvenuti: [Contributing](CONTRIBUTING.md). Il codice originale è MIT; dipendenze e codice importato mantengono le proprie licenze e attribuzioni. Riferimenti: [StopWatch](https://github.com/skfallin/StopWatch), [UserDemo](https://github.com/m5stack/M5StopWatch-UserDemo), [provenienza](docs/UPSTREAM.md), [licenze terze parti](docs/THIRD_PARTY.md).
