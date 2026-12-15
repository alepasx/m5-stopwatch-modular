# M5 StopWatch Modular — piano da verificare

Data: 15 dicembre 2026. Stato: proposta, implementazione da iniziare dopo la revisione dell'utente.

## Obiettivo e scelte concordate

Un firmware per M5Stack StopWatch con interfaccia nello stile della UserDemo, pagine indipendenti e tutte le funzioni dei progetti di riferimento, gestibile con una nuova app Android.

- Android **9 o superiore**, quindi `minSdk 28`; nessun vincolo a una marca specifica.
- Nuova repo GitHub **privata inizialmente**; nome proposto: `m5-stopwatch-modular`.
- Destinazione finale **open source**, con README GitHub curato e documentazione pubblicabile fin dall'inizio.
- Qualsiasi dato personale o credenziale di sviluppo resta nella configurazione `.env` privata, esclusa da Git tramite `.gitignore`; nel repository entrano soltanto esempi fittizi.
- Nome, presentazione, immagine e URL del portfolio modificabili dall'app; contenuti dimostrativi iniziali, nessun dato personale obbligatorio per sviluppare.
- Le tre repo originali restano riferimenti separati. La nuova implementazione avrà la propria cartella e storia Git.
- Questa fase produce soltanto il piano: nessun flash, modifica ai firmware o pubblicazione.

## Riscontro sui sorgenti

| Progetto e revisione locale | Cosa offre | Impiego previsto |
| --- | --- | --- |
| `M5StopWatch-UserDemo`, `83de653` | ESP-IDF, LVGL 9, Mooncake, app separate, launcher, quadranti, cronometro, sveglie, badge, IMU, FFT, FluidBox, ruota casuale, impostazioni | Riferimento visivo e riuso delle viste e dei componenti compatibili |
| `StopWatch`, `9b662d0` | Arduino/PlatformIO, M5Unified, Home Assistant/MQTT, Spotify, BLE autenticato, note vocali, badge/GIF, timer, Focus, USB e companion iOS | Base dei servizi e dei protocolli; separazione della navigazione oggi concentrata in `src/main.cpp` |
| `M5Stopwatch-DIY-Badge`, `c462888` | Biglietto da visita, QR separato, editor, temi e accorgimenti AMOLED | Riferimento funzionale per il nuovo modulo Badge |

Le prime due repo dichiarano MIT. Non è emersa una licenza generale del codice originale DIY Badge: ricreare autonomamente le funzioni desiderate senza copiarne sorgenti o risorse privi di licenza esplicita. Conservare attribuzioni e licenze anche per font, suoni, FluidBox e componenti terzi.

L'app di `StopWatch` è SwiftUI per iPhone: Android richiede un client nuovo, riutilizzando il contratto del protocollo, non il codice Apple.

## Architettura firmware proposta

**Base funzionale: StopWatch, con nuova interfaccia LVGL ispirata alla UserDemo e adattamento delle viste riutilizzabili.** Conservare inizialmente toolchain e versioni della base, evitando aggiornamenti gratuiti delle dipendenze durante il porting.

La prima fase deve dimostrare la convivenza di LVGL, M5Unified, BLE, audio e USB. Non avviare due HAL concorrenti: display, touch, I2C, audio e alimentazione avranno un solo proprietario. Il codice della UserDemo che usa `GetHAL()` richiederà adattatori; non basta unire le cartelle. Valutare Mooncake nel prototipo per riusare il ciclo di vita delle app, mantenendo un contratto di modulo indipendente dalla scelta.

Se il porting sulla base Arduino incontra un limite concreto di configurazione, valutare ESP-IDF con Arduino come componente e registrare la decisione tecnica prima di proseguire. Anche quella strada richiede verifica delle versioni e del supporto TinyUSB; non è una compatibilità già dimostrata.

Struttura prevista nella nuova repo:

```text
firmware/
  core/                 avvio, navigazione, registro moduli, eventi
  platform/             adattamento M5Unified, display, input, audio, energia
  services/             tempo, sveglie, registrazione, BLE, rete, storage, USB
  modules/              una cartella per ogni pagina o app
  ui/                   tema, widget comuni, animazioni, font
android/                app Kotlin e moduli funzionali
protocol/               specifica, schemi ed esempi condivisi
home_assistant/         blueprint e istruzioni
tools/                  build, backup e ripristino
tests/                  verifiche dei contratti e delle logiche
docs/                   uso, sviluppo di moduli e matrice delle funzioni
.github/workflows/      compilazione e controlli automatici
```

### Cosa significa modulare

- Ogni modulo dichiara ID stabile, titolo, icona, impostazioni e servizi richiesti.
- Ogni pagina gestisce apertura, eventi, aggiornamento e chiusura, rilasciando viste, timer grafici e sottoscrizioni.
- Il launcher legge il registro: aggiungere una pagina non richiede modificare una catena di `switch` in `main.cpp`.
- Dall'app si possono abilitare, nascondere e riordinare i moduli inclusi nel firmware, scegliere pagina iniziale, tema e scorciatoie.
- Le preferenze si salvano sul dispositivo e sopravvivono al riavvio. Configurazioni con moduli assenti vengono validate e riportate a una destinazione disponibile.
- Da sorgente si possono escludere moduli dalla compilazione per risparmiare flash. Nascondere una pagina dall'app non libera lo spazio del suo codice compilato.
- Le nuove pagine native richiedono un aggiornamento firmware; i layout Badge, invece, sono dati modificabili senza ricompilare.
- Timer, sveglie, cronometro e registrazione sono servizi: cambiare pagina non li interrompe. Rimuovere una vista non cancella i suoi dati; eventuali cancellazioni sono azioni esplicite.
- La gestione dei conflitti fra microfono, FFT, riproduzione, notifiche e vibrazione è centralizzata. Le pagine non accedono liberamente a risorse audio già occupate.
- Sistema e recupero restano raggiungibili anche con una configurazione del launcher errata.

## Funzioni da includere

| Area | Contenuto previsto |
| --- | --- |
| Launcher e sistema | Stile UserDemo, navigazione touch e pulsanti, animazioni, batteria, luminosità, volume, vibrazione, standby, non disturbare, Wi-Fi, lingua e fuso |
| Orologio | Quadranti della demo, data e RTC, sincronizzazione dal telefono, fuso e ora legale |
| Cronometro | Avvio, pausa, reset, giri con storico più ampio delle tre voci della base StopWatch, consultabile e scaricabile dall'app |
| Timer e sveglie | Timer, più sveglie persistenti, notifiche sonore e vibrazione; comportamento con schermo spento verificato sul dispositivo |
| Focus | Pomodoro e impostazioni delle sessioni già presenti in StopWatch |
| Badge | Presentazione con immagine, testi e QR portfolio; foto/GIF della base, orientamento, temi e modifica da Android |
| Home Assistant | MQTT discovery, preferiti, stato entità, luci e luminosità, scene/script, blueprint; accesso diretto Wi-Fi e ponte attraverso Android |
| Musica | Spotify tramite Home Assistant, controlli, informazioni, playlist e copertine già supportate dalla base |
| Note vocali | Registrazione, elenco, ascolto, trasferimento, archivio Android, condivisione e trascrizione |
| USB | Telecomando presentazioni autonomo; mouse, scorrimento e tastiera dal telefono tramite M5 collegato al computer; layout US/italiano |
| App della demo | IMU, FFT, FluidBox e ruota casuale come moduli facoltativi |
| Diagnostica e portale | Test hardware, memoria, storage, radio e portale Wi-Fi locale per configurazione di recupero |
| FIDO LAB | Conservare come modulo/build sperimentale disattivata normalmente, rispettando i limiti già documentati dalla base |

Mantenere italiano e inglese. La matrice delle funzioni dovrà distinguere: portata, verificata con test automatici, verificata su M5, verificata con telefono e servizi reali. Nessuna funzione della base va considerata già validata nel nuovo firmware.

## Badge configurabile

Flusso iniziale: **presentazione → QR a tutto schermo → ritorno alla presentazione** con pulsante o touch. Il QR codifica direttamente l'URL configurato del portfolio e funziona senza telefono collegato; aprire il sito richiede la normale connettività del telefono che lo scansiona.

L'editor Android permette di modificare nome, due righe di testo, immagine/avatar, URL, colori e durata della pagina QR; mostra un'anteprima circolare e permette di inviare e rileggere il profilo. Preset semplici per alternare badge personale e badge per eventi. URL dimostrativo esplicitamente riconoscibile finché non viene sostituito.

Il firmware genera il QR dai dati salvati: moduli a pixel interi, margine bianco adeguato e contrasto alto. La luminosità aumenta temporaneamente durante la scansione, poi torna al valore precedente. Layout e dimensioni devono rispettare l'area circolare. Prevedere attenuazione e piccoli spostamenti per le pagine statiche, mantenendo fermo il QR mentre viene letto.

Trasferimenti di profili e immagini con limiti di dimensione e verifica integrità; pubblicazione atomica o ritorno al profilo precedente in caso di interruzione. Nessuna ricompilazione per cambiare testi, foto o sito.

## App Android 9+

App nativa **Kotlin + Jetpack Compose**, `minSdk 28`, SDK di compilazione e dipendenze stabili fissati all'avvio dello sviluppo. APK installabile direttamente; pubblicazione sul Play Store separata da questo lavoro.

Schermate previste: dispositivo e connessione; gestione pagine; editor Badge; orologio/timer/sveglie; Home Assistant e musica; note vocali; telecomando USB; impostazioni, backup e diagnostica. Architettura per funzionalità con trasporto BLE comune, repository di dati e modelli di stato separati dalle viste.

- Pairing con codice mostrato sul M5, bonding e collegamento cifrato. Riconnessione e rimozione dell'abbinamento.
- Permessi e funzionamento BLE specifici per versione: Android 9–11 e Android 12+ richiedono percorsi diversi. Valutare Companion Device Manager e servizio di connessione secondo le API disponibili.
- Protocollo JSON/BLE esistente, messaggi frammentati e ricomposti, coda delle operazioni GATT, timeout, ID richiesta e controllo versione/capacità.
- Compatibilità delle operazioni attuali; nuove operazioni per registro moduli, badge strutturato, sveglie e comando dei timer, tutte documentate. Non assumere che queste ultime esistano già.
- Trasferimenti di file via BLE e HTTPS locale con identità del dispositivo verificata e ticket temporanei, riusando il modello della base.
- Ponte Home Assistant attraverso il telefono con stato visibile e credenziali protette tramite Android Keystore. Verifica dell'esito prima di ripetere comandi con effetti reali.
- Backup/esportazione della personalizzazione senza includere automaticamente password e token.
- Note ascoltabili e condivisibili su tutte le versioni supportate. La trascrizione di registrazioni importate richiede un motore adatto: valutare un modello locale opzionale compatibile con API 28. Il solo riconoscimento vocale locale di sistema non offre copertura uniforme da Android 9. Documentare spazio, prestazioni e lingua del motore scelto; nessun invio cloud automatico.

La connessione a telefono bloccato richiede prove: i limiti Android e le politiche di risparmio delle diverse marche impediscono di garantire a priori un ponte sempre attivo. L'app deve mostrare stato, errori e percorso di riconnessione.

## Fasi e criteri di completamento

1. **Fondazioni e prototipo di integrazione.** Creare la nuova cartella/repo locale, inventario completo delle funzioni e licenze, build riproducibili delle basi necessarie. Integrare una pagina LVGL e il registro con i servizi StopWatch. Misurare flash, RAM/PSRAM e reattività. Risultato: build e avvio reali, navigazione di prova, BLE/audio/USB senza doppia inizializzazione dell'hardware; decisione documentata sulla toolchain.
2. **Firmware modulare e funzioni autonome.** Launcher, impostazioni, tempo, cronometro, timer, sveglie, Focus, diagnostica e app della demo. Risultato: moduli aggiungibili/escludibili dal registro, funzioni temporali operative cambiando pagina, pulsanti e persistenza verificati.
3. **Android e Badge.** Pairing, configurazione, elenco e ordine pagine, editor testi/immagine/URL e QR sul M5. Risultato: percorso completo da installazione APK a salvataggio, riavvio, rilettura e scansione del portfolio; prove di trasferimento interrotto.
4. **Integrazioni complete.** Home Assistant, Spotify, note e trascrizione, USB Bridge/Slide e portale. Risultato: parità funzionale documentata, prove di disconnessione e riconnessione, verifica su servizi reali quando disponibili.
5. **Stabilizzazione e consegna GitHub.** Test firmware/protocollo/Android, CI, documentazione per creare un modulo, APK e binari con checksum e istruzioni di ripristino. Creare e popolare la repo GitHub privata con attribuzioni e configurazioni di esempio. Preparare README e materiali per il successivo rilascio open source.

Le fasi sono incrementali: si mostrano risultati utilizzabili durante lo sviluppo; l'obiettivo finale resta l'intero perimetro, non soltanto un badge o un prototipo Android. Le stime attendibili dipendono dal primo prototipo, soprattutto per grafica concorrente con BLE/audio e dimensione del firmware.

## README GitHub e preparazione open source

Preparare un README principale presentabile in inglese e una versione italiana collegata, coerenti con il prodotto realmente implementato. Includere presentazione breve, immagini delle schermate con dati dimostrativi, funzioni e stato effettivo, hardware supportato, Android 9+, installazione firmware/APK, primo abbinamento, personalizzazione Badge, Home Assistant, esempio per aggiungere una pagina, compilazione, verifiche e roadmap. Badge CI e link alle release devono puntare a risorse effettivamente esistenti.

Aggiungere licenza MIT per il codice originale compatibile, attribuzioni upstream e avvisi delle dipendenze, guida ai contributi, istruzioni per segnalare problemi e documentazione della configurazione privata. La repo rimane privata inizialmente, come concordato; prepararla per l'open source non cambia automaticamente la sua visibilità.

### Dati personali e segreti

- Creare `.gitignore` e `.env.example` prima di introdurre configurazioni personali. Ignorare `.env`, `.env.*` e mantenere versionato soltanto `.env.example`, con valori fittizi e descrizione delle variabili.
- Nome, contatti, URL portfolio, indirizzi dell'installazione domestica e credenziali eventualmente usati nello sviluppo provengono dal `.env` locale; nessun valore personale nei sorgenti, fixture, README o impostazioni di default pubbliche.
- Le immagini personali e gli altri file binari non possono essere conservati dentro un `.env`: salvarli fuori dal repository o in una directory privata ignorata, indicandone i percorsi nel `.env`. Lo stesso vale per backup flash, note vocali, esportazioni, log sensibili e materiale di firma Android.
- I dati inseriti dall'utente nell'app vengono conservati nello spazio privato dell'app e sul M5 secondo necessità; le credenziali Android sono protette tramite Keystore. Il `.env` serve allo sviluppo locale e non viene distribuito dentro APK o firmware pubblici.
- Asset o configurazioni generate a partire da dati personali restano esclusi da Git e dagli artifact pubblici. CI, screenshot e release usano dati dimostrativi e build senza personalizzazioni private.
- I segreti necessari alla CI vanno nel sistema di secrets di GitHub, non nei file del workflow. Evitare stampe di variabili e valori sensibili nei log.
- Prima di commit, push e futura apertura pubblica, controllare contenuti versionati, storico e artifact. `.gitignore` non rimuove file già tracciati: eventuali valori personali presenti richiedono rimozione effettiva; le credenziali esposte vanno anche revocate o sostituite.

## Verifiche e uso del dispositivo

La porta `/dev/ttyACM0` esiste ed è accessibile all'utente corrente. La descrizione USB indica un'interfaccia Espressif JTAG/seriale; modello, dimensione flash e firmware installato devono ancora essere confermati direttamente. Non sono stati aperti la seriale o il bootloader durante questa pianificazione.

Prima del primo flash autorizzato dalla fase di implementazione: identificare il chip e la tabella partizioni, salvare una copia leggibile della flash e le istruzioni di ripristino fuori dalla repo. Le tabelle UserDemo e StopWatch sono diverse: non assumere che la prima installazione conservi automaticamente file e impostazioni. Se la flash non fosse leggibile o il recupero dei dati richiedesse una scelta distruttiva, riportare il limite prima di procedere.

Preferire inizialmente la tabella StopWatch per evitare di cambiare i suoi servizi di storage; confermare che il nuovo firmware rientri nello slot da 4 MiB. Se non basta, valutare riduzione degli asset/moduli e solo successivamente una nuova tabella con migrazione esplicita. La presenza di slot OTA non equivale a un aggiornamento OTA implementato.

Verifiche richieste:

- Test mirati su registro, navigazione, migrazioni, tempo, sveglie, parser BLE, integrità e interruzioni dei trasferimenti.
- Build Android e verifiche su emulatori API 28 e versioni successive, inclusi i cambi di permessi da API 31; prove UI e di persistenza con dispositivo simulato.
- Su M5: touch, pulsanti, display circolare, RTC, vibrazione, audio, IMU, Wi-Fi/BLE, USB, standby e riavvio.
- Su telefono reale: bonding, riconnessione, trasferimenti grandi, ponte a schermo bloccato e QR letto da fotocamera. Gli emulatori non sostituiscono questi test radio.
- Home Assistant/Spotify: entità e comandi veri, broker non raggiungibile, passaggio al ponte e risposta incerta senza duplicare scene/script.
- Verifica della memoria con moduli attivi e servizi concorrenti; misure di autonomia riportate solo se realmente effettuate.

## Disponibilità e dati necessari in seguito

- Sono presenti PlatformIO, esptool, Java e ADB; è presente anche `/opt/esp-idf`, ma il suo ambiente/versione non sono stati verificati. Non è stato individuato un SDK Android nelle posizioni controllate; preparare una toolchain dedicata. Nessun telefono Android risulta attualmente collegato via ADB.
- `gh` è installato ma non autenticato: per creare la repo servirà collegare l'account GitHub con il flusso di autenticazione previsto, senza incollare token in chat. Non serve per iniziare lo sviluppo locale.
- Nessun URL o contenuto personale necessario ora: si configura tutto dall'app, come richiesto.
- Home Assistant e Spotify possono partire con configurazione dimostrativa e test simulati. Per certificarli serviranno poi un'istanza HA, le entità da controllare e, per la musica, l'integrazione Spotify funzionante; credenziali inserite tramite il percorso dedicato o nell'app.
- Per certificare Android su hardware servirà almeno un telefono fisico disponibile in una fase successiva. La compatibilità progettata resta Android 9+, indipendente dal modello utilizzato per quella prova.

OTA dall'app, notifiche generiche del telefono e nuove funzioni oltre quelle dei tre riferimenti non sono implicite nella parità richiesta: eventuali estensioni andranno aggiunte esplicitamente al piano.

## Riferimenti tecnici consultati

- [Arduino come componente ESP-IDF](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html): possibile alternativa di integrazione, da verificare con versioni fissate e TinyUSB.
- [Permessi Bluetooth Android](https://developer.android.com/develop/connectivity/bluetooth/bt-permissions): differenze fra versioni Android.
- [Associazione companion Android](https://developer.android.com/develop/connectivity/bluetooth/companion-device-pairing): associazione gestita dal sistema.
- [Comunicazione BLE in background](https://developer.android.com/develop/connectivity/bluetooth/ble/background): opzioni e limiti del collegamento in background.
- [SpeechRecognizer](https://developer.android.com/reference/android/speech/SpeechRecognizer): disponibilità delle API di riconoscimento e necessità di verificare il supporto sul dispositivo.
