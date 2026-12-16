package dev.m5stopwatch.modular.ui

import android.content.Intent
import android.media.MediaPlayer
import android.provider.Settings
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Modifier
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.dp
import androidx.core.content.FileProvider
import androidx.lifecycle.compose.LifecycleResumeEffect
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.data.*
import kotlinx.coroutines.*
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.Locale

@OptIn(ExperimentalLayoutApi::class)
@Composable fun ToolsScreen(repo: DeviceRepository) {
    var tab by rememberSaveable { mutableIntStateOf(0) }
    val names=listOf(tr("Clock","Tempo"),tr("Media","Media"),tr("Notes","Note"),tr("Home","Casa"),tr("USB","USB"),tr("GPIO","GPIO"))
    FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) { names.forEachIndexed { index,name -> FilterChip(tab==index,{tab=index},{Text(name)}) } }
    when(tab) { 0->ClockScreen(repo);1->MediaScreen(repo);2->NotesScreen(repo);3->HomeScreen(repo);4->UsbScreen(repo);5->GpioScreen(repo) }
}
@OptIn(ExperimentalLayoutApi::class)
@Composable private fun ClockScreen(repo: DeviceRepository) {
    val clock by repo.clocks.collectAsStateWithLifecycle();val alarms by repo.alarms.collectAsStateWithLifecycle()
    var seconds by rememberSaveable { mutableStateOf("300") }
    var alarmList by remember(alarms) { mutableStateOf(alarms.objects().map { JSONObject(it.toString()) }) }
    var hour by rememberSaveable { mutableStateOf("8") };var minute by rememberSaveable { mutableStateOf("0") }
    val connected by repo.connection.state.collectAsStateWithLifecycle()
    LaunchedEffect(connected.connected) { while(connected.connected && isActive) { if(!repo.busy.value) runCatching { repo.clocks.value=repo.connection.request("clock.status") };delay(1000) } }
    fun duration(ms: Long): String { val s=ms/1000;return String.format(Locale.ROOT,"%02d:%02d:%02d",s/3600,(s/60)%60,s%60) }
    Section(tr("Stopwatch","Cronometro")) {
        Text(duration(clock.optLong("stopwatch_ms")),style=MaterialTheme.typography.displaySmall)
        Action(if(clock.optBoolean("stopwatch_running")) tr("Pause","Pausa") else tr("Start / Resume","Avvia / Riprendi")) { repo.clock("stopwatch","toggle") }
        Action(tr("Mark lap","Segna giro")) { repo.clock("stopwatch","lap") }
        Action(tr("Reset","Azzera")) { repo.clock("stopwatch","reset") }
        clock.optJSONArray("laps")?.objects()?.take(100)?.forEach { lap -> Text("${lap.optInt("number")}   ${duration(lap.optLong("split_ms"))}.${(lap.optLong("split_ms")%1000)/10}") }
        val export=rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("text/csv")) { uri -> if(uri!=null) repo.perform("Exporting laps") { withContext(Dispatchers.IO) {
            repo.context.contentResolver.openOutputStream(uri)?.writer()?.use { out -> out.write("lap,split_ms\n");clock.optJSONArray("laps")?.objects()?.reversed()?.forEach { out.write("${it.optInt("number")},${it.optLong("split_ms")}\n") } }
        } } }
        OutlinedButton({export.launch("stopwatch-laps.csv")},Modifier.fillMaxWidth()) { Text(tr("Export CSV","Esporta CSV")) }
    }
    Section("Timer") {
        Text(duration(clock.optLong("timer_remaining_ms")),style=MaterialTheme.typography.displaySmall)
        Editor(tr("Seconds","Secondi"),seconds,{seconds=it},numeric=true)
        Action(tr("Set duration","Imposta durata")) { repo.clock("timer","set",seconds.toIntOrNull() ?: 0) }
        Action(tr("Start / Pause","Avvia / Pausa")) { repo.clock("timer","toggle") };Action(tr("Reset","Azzera")) { repo.clock("timer","reset") }
    }
    Section("Focus / Pomodoro") {
        Text(duration(clock.optLong("focus_remaining_ms")),style=MaterialTheme.typography.displaySmall)
        Text(tr("Completed sessions: ","Sessioni completate: ")+clock.optInt("focus_sessions"))
        Action(tr("Start / Pause","Avvia / Pausa")) { repo.clock("focus","toggle") };Action(tr("Reset","Azzera")) { repo.clock("focus","reset") }
        Action(tr("Show Focus on M5","Mostra Focus sull'M5")) { repo.openPage("focus") }
    }
    Section(tr("Alarms","Sveglie"),tr("Weekdays use Monday as the first day. Alarms work while the screen is off; the M5 must remain powered on.","Il primo giorno è lunedì. Le sveglie funzionano a schermo spento; l'M5 deve restare acceso.")) {
        alarmList.forEachIndexed { index,alarm ->
            Toggle(String.format(Locale.ROOT,"%02d:%02d",alarm.optInt("hour"),alarm.optInt("minute")),alarm.optBoolean("enabled"),{ enabled -> alarmList=alarmList.mapIndexed { i,item -> if(i==index) JSONObject(item.toString()).put("enabled",enabled) else item } })
            FlowRow(horizontalArrangement=Arrangement.spacedBy(4.dp)) { (if(Locale.getDefault().language=="it") listOf("L","M","M","G","V","S","D") else listOf("M","T","W","T","F","S","S")).forEachIndexed { day,label ->
                val active=alarm.optInt("days") and (1 shl day)!=0
                FilterChip(active,{ val days=alarm.optInt("days") xor (1 shl day);if(days!=0) alarmList=alarmList.mapIndexed { i,item -> if(i==index) JSONObject(item.toString()).put("days",days) else item } },{Text(label)})
            } }
            TextButton({alarmList=alarmList.filterIndexed { i,_ -> i!=index }}) {Text(tr("Remove alarm","Rimuovi sveglia"))}
        }
        Editor(tr("Hour (0–23)","Ora (0–23)"),hour,{hour=it},numeric=true);Editor(tr("Minute (0–59)","Minuto (0–59)"),minute,{minute=it},numeric=true)
        OutlinedButton({ val h=hour.toIntOrNull();val m=minute.toIntOrNull();if(h!=null && m!=null && h in 0..23 && m in 0..59 && alarmList.size<16) alarmList=alarmList+JSONObject().put("hour",h).put("minute",m).put("days",127).put("enabled",true) else repo.message.value="Invalid time or too many alarms" },Modifier.fillMaxWidth()) {Text(tr("Add alarm","Aggiungi sveglia"))}
        Action(tr("Save alarms","Salva sveglie")) {repo.saveAlarms(JSONArray(alarmList))};Action(tr("Stop ringing alarm","Ferma sveglia"),onClick=repo::dismissAlarm)
    }
}
@Composable private fun NotesScreen(repo: DeviceRepository) {
    val notes by repo.notes.collectAsStateWithLifecycle();val busy by repo.busy.collectAsStateWithLifecycle()
    var playback by remember { mutableStateOf<MediaPlayer?>(null) };var transcript by remember { mutableStateOf("") };var delete by remember { mutableStateOf<String?>(null) }
    val transcriber=remember { OfflineTranscriber(repo.context) };var modelReady by remember { mutableStateOf(transcriber.ready()) }
    val modelPicker=rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri -> if(uri!=null) repo.perform("Installing offline speech model") {transcriber.importModel(uri);modelReady=transcriber.ready()} }
    DisposableEffect(Unit) {onDispose {playback?.release()}}
    Section(tr("Voice notes","Note vocali"),tr("Hold B on the M5 to record. Downloads preserve the original on the watch.","Tieni premuto B sull'M5 per registrare. Scaricare una nota conserva l'originale sull'orologio.")) {
        Action(tr("Start recording on M5","Avvia registrazione sull'M5")) {repo.perform("Starting recording") {repo.connection.request("notes.record",JSONObject().put("action","start"))}}
        Action(tr("Stop recording","Ferma registrazione")) {repo.perform("Saving recording") {repo.connection.request("notes.record",JSONObject().put("action","stop"))}}
        notes.objects().forEach { note ->
            val name=note.getString("name");Text("$name · ${note.optInt("seconds")} s",style=MaterialTheme.typography.bodySmall)
            Action(tr("Download","Scarica")) {repo.downloadNote(name)}
            TextButton({delete=name}) {Text(tr("Delete from M5","Elimina dall'M5"))}
        }
        if(notes.length()==0) Text(tr("No recordings on M5","Nessuna registrazione sull'M5"))
    }
    if(delete!=null) AlertDialog(onDismissRequest={delete=null},title={Text(tr("Delete recording?","Eliminare la registrazione?"))},text={Text(delete!!)},confirmButton={TextButton({repo.deleteDeviceNote(delete!!);delete=null}){Text(tr("Delete","Elimina"))}},dismissButton={TextButton({delete=null}){Text(tr("Cancel","Annulla"))}})
    Section(tr("Local archive","Archivio sul telefono")) {
        val files=remember(notes,busy) {repo.localNotes.listFiles()?.filter {it.extension=="wav"}?.sortedByDescending {it.lastModified()} ?: emptyList()}
        files.forEach { file ->
            Text(file.name,style=MaterialTheme.typography.bodySmall)
            Row {
                TextButton({playback?.release();playback=MediaPlayer().apply {setDataSource(file.absolutePath);prepare();start()}}) {Text(tr("Play","Ascolta"))}
                TextButton({playback?.release();playback=null}) {Text(tr("Stop","Ferma"))}
                TextButton({val uri=FileProvider.getUriForFile(repo.context,repo.context.packageName+".files",file);repo.context.startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("audio/wav").putExtra(Intent.EXTRA_STREAM,uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION),tr("Share recording","Condividi nota")).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))}) {Text(tr("Share","Condividi"))}
            }
            OutlinedButton({repo.perform("Transcribing offline") {transcript=transcriber.transcribe(file)}},enabled=!busy && modelReady) {Text(tr("Transcribe offline","Trascrivi offline"))}
            val saved=File(file.parentFile,file.nameWithoutExtension+".txt");if(saved.isFile) Text(saved.readText(),style=MaterialTheme.typography.bodyMedium)
        }
        if(transcript.isNotBlank()) Text(transcript)
    }
    Section(tr("Offline speech model","Modello vocale offline"),tr("Import a Vosk language-model ZIP once. Recordings stay on your phone; no cloud transcription is used.","Importa una volta un modello Vosk nella lingua desiderata. Le registrazioni restano sul telefono; la trascrizione non usa il cloud.")) {
        Text(if(modelReady) tr("Model installed","Modello installato") else tr("No language model installed","Nessun modello installato"))
        Action(tr("Import model ZIP","Importa ZIP modello"),enabled=!busy) {modelPicker.launch(arrayOf("application/zip","application/octet-stream"))}
    }
}
@OptIn(ExperimentalLayoutApi::class)
@Composable private fun MediaScreen(repo: DeviceRepository) {
    val config by repo.config.collectAsStateWithLifecycle()
    val busy by repo.busy.collectAsStateWithLifecycle()
    val media by repo.mediaState.collectAsStateWithLifecycle()
    var haMedia by remember { mutableStateOf(JSONObject()) }
    var richAccess by remember { mutableStateOf(repo.phoneMedia.hasNotificationAccess()) }
    LifecycleResumeEffect(Unit) {
        richAccess=repo.phoneMedia.hasNotificationAccess()
        if(repo.connection.state.value.connected) repo.phoneMedia.startObserving()
        repo.phoneMedia.refreshState()
        onPauseOrDispose {}
    }
    val currentTarget=config.optString("media_target","auto")
    Section(tr("Phone Media","Media Telefono"),tr("Controls Spotify, VLC, YouTube, YT Music and any active Android player directly from the M5 over BLE.","Controlla Spotify, VLC, YouTube, YT Music e qualsiasi lettore attivo su Android direttamente dall'M5 via BLE.")) {
        val app=media.optString("app").ifBlank { tr("Phone","Telefono") }
        val title=media.optString("title").ifBlank { tr("No active metadata","Nessun titolo attivo") }
        val artist=media.optString("artist")
        val vol=media.optInt("volume",-1)
        Text("$app · ${media.optString("state","idle")}${if(vol>=0) " · Vol $vol%" else ""}",style=MaterialTheme.typography.titleMedium)
        Text(title,style=MaterialTheme.typography.bodyLarge)
        if(artist.isNotBlank()) Text(artist,style=MaterialTheme.typography.bodySmall)
        Text(if(richAccess) tr("Media info access granted: live titles and player switching active.","Accesso info media attivo: titoli live e cambio lettore abilitati.") else tr("Grant Notification Access to show live track titles and switch between Spotify, VLC and YouTube.","Attiva l'accesso alle notifiche per mostrare titoli live e scegliere tra Spotify, VLC e YouTube."),style=MaterialTheme.typography.bodySmall)
        OutlinedButton({
            runCatching { repo.context.startActivity(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
        },Modifier.fillMaxWidth()) {
            Text(tr("Enable media info access","Attiva accesso info media"))
        }
        val sources=media.optJSONArray("sources")?.strings() ?: emptyList()
        if(sources.isNotEmpty()) {
            Text(tr("Active players","Lettori attivi"),style=MaterialTheme.typography.titleMedium)
            FlowRow(horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                sources.forEach { source ->
                    FilterChip(media.optString("source")==source,{ repo.phoneMediaAction("source",source) },{ Text(source) })
                }
            }
        }
        Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
            OutlinedButton({ repo.phoneMediaAction("previous") },Modifier.weight(1f)) { Text(tr("Prev","Prec")) }
            Button({ repo.phoneMediaAction("toggle") },Modifier.weight(1f)) { Text(tr("Play / Pause","Play / Pausa")) }
            OutlinedButton({ repo.phoneMediaAction("next") },Modifier.weight(1f)) { Text(tr("Next","Succ")) }
        }
        Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
            OutlinedButton({ repo.phoneMediaAction("volume_down") },Modifier.weight(1f)) { Text("Vol −") }
            OutlinedButton({ repo.phoneMediaAction("mute") },Modifier.weight(1f)) { Text(tr("Mute","Muto")) }
            OutlinedButton({ repo.phoneMediaAction("volume_up") },Modifier.weight(1f)) { Text("Vol +") }
        }
        Action(tr("Sync to M5","Sincronizza su M5")) { richAccess=repo.phoneMedia.hasNotificationAccess(); repo.phoneMediaAction("refresh") }
        Text(tr("Watch Media Mode","Modalità Media orologio"),style=MaterialTheme.typography.titleMedium)
        val modes=listOf("auto" to tr("Auto","Auto"),"phone" to tr("Phone","Telefono"),"usb" to "USB PC","ha" to "HA")
        FlowRow(horizontalArrangement=Arrangement.spacedBy(8.dp)) {
            modes.forEach { (id,label) ->
                FilterChip(currentTarget==id,{ repo.patch(JSONObject().put("media_target",id)) },{ Text(label) },enabled=LocalAvailable.current && !busy)
            }
        }
        Action(tr("Open Media on M5","Apri Media sull'M5")) { repo.openPage("media") }
    }
    Section(tr("PC Media over USB-C","Media PC via USB-C"),tr("When M5 Media is in USB PC or Auto mode and plugged into a computer, its buttons send native HID media keys for desktop Spotify, VLC, YouTube and YT Music.","Quando Media è in USB PC o Auto ed è collegato al computer, i tasti inviano comandi media HID nativi a Spotify, VLC, YouTube e YT Music desktop.")) {
        Text(tr("Switch to USB mode or plug M5 into your computer with a data cable.","Usa modalità USB oppure collega l'M5 al computer con un cavo dati."))
    }
    Section(tr("Home Assistant Media","Media Home Assistant"),tr("Optional fallback for Home Assistant media_player integrations over MQTT or Phone bridge.","Controllo facoltativo per entità media_player in Home Assistant tramite MQTT o ponte telefono.")) {
        Text(haMedia.optString("title",tr("No HA playback information","Nessuna informazione da Home Assistant")),style=MaterialTheme.typography.titleMedium)
        Text(haMedia.optString("artist"))
        Action(tr("Refresh HA player","Aggiorna lettore HA")) { repo.perform("Refreshing HA media") { repo.connection.request("music.command",JSONObject().put("command","refresh"));delay(800);haMedia=repo.connection.request("music.get") } }
        for(command in listOf("previous","play","pause","next","volume_down","mute","volume_up")) Action(command.replace('_',' ').replaceFirstChar { it.uppercase() }) {
            repo.perform("Sending HA media command") { repo.connection.request("music.command",JSONObject().put("command",command));delay(500);haMedia=repo.connection.request("music.get") }
        }
        haMedia.optJSONArray("sources")?.strings()?.forEach { source -> Action(source) { repo.perform("Changing output") { repo.connection.request("music.command",JSONObject().put("command","source").put("source",source)) } } }
        fun playlists(offset: Int) { repo.perform("Loading playlists") { repo.connection.request("music.command",JSONObject().put("command","playlists").put("offset",offset));delay(800);haMedia=repo.connection.request("music.get") } }
        Action(tr("Load playlists","Carica playlist")) { playlists(0) }
        haMedia.optJSONArray("playlists")?.objects()?.forEach { playlist -> Action(playlist.optString("name")) { repo.perform("Playing playlist") { repo.connection.request("music.command",JSONObject().put("command","playlist").put("playlist",playlist.getString("uri"))) } } }
        val offset=haMedia.optInt("playlist_offset");val total=haMedia.optInt("playlist_total")
        if(offset>0) Action(tr("Previous playlists","Playlist precedenti")) { playlists((offset-8).coerceAtLeast(0)) }
        if(offset+8<total) Action(tr("Next playlists","Playlist successive")) { playlists(offset+8) }
    }
}
@Composable private fun HomeScreen(repo: DeviceRepository) {
    val config by repo.config.collectAsStateWithLifecycle();val status by repo.status.collectAsStateWithLifecycle();val bridge by repo.relayMessage.collectAsStateWithLifecycle()
    Section(tr("Home Assistant","Home Assistant")) {
        Text("MQTT: ${status.optBoolean("mqtt_connected")} · ${status.optString("connection_route","offline")}")
        Text("Phone bridge: $bridge")
        config.optJSONArray("favorites")?.objects()?.forEachIndexed { index,favorite ->
            Text(favorite.optString("label"),style=MaterialTheme.typography.titleMedium)
            Text(favorite.optString("entity"),style=MaterialTheme.typography.bodySmall)
            val state=status.optJSONArray("favorites")?.optJSONObject(index)
            Text(state?.optString("state") ?: "unknown")
            if(favorite.optString("entity").startsWith("light.")) {
                var level by remember(favorite.optString("entity")) {mutableFloatStateOf((state?.optInt("brightness",100) ?: 100).coerceIn(0,100).toFloat())}
                Slider(level,{level=it},valueRange=0f..100f)
                Action(tr("Set brightness","Imposta luminosità")) {repo.perform("Changing brightness") {repo.connection.request("home.level",JSONObject().put("index",index).put("brightness",level.toInt()));repo.status.value=repo.connection.request("status")}}
            }
            Action(tr("Open on M5","Apri sull'M5")) {repo.openPage("home")}
            Action(tr("Activate once","Attiva una volta")) {repo.perform("Sending home command") {repo.connection.request("home.favorite",JSONObject().put("index",index))}}
        }
    }
}
@Composable private fun UsbScreen(repo: DeviceRepository) {
    var text by rememberSaveable {mutableStateOf("")};var italian by rememberSaveable {mutableStateOf(true)}
    val scope=rememberCoroutineScope();val connected by repo.connection.state.collectAsStateWithLifecycle()
    Section(tr("USB remote","Telecomando USB"),tr("Connect the M5 to your computer with a data cable, then open USB Bridge. Slide mode also works without the phone.","Collega l'M5 al computer con un cavo dati, poi apri Ponte USB. La modalità Slide funziona anche senza telefono.")) {
        Action(tr("Open USB Bridge","Apri Ponte USB")) {repo.openPage("usb")}
        Surface(Modifier.fillMaxWidth().height(180.dp).pointerInput(connected.connected) {
            var pending: Job?=null
            detectDragGestures { change,amount -> change.consume()
                if(connected.connected && pending?.isActive!=true) pending=scope.launch {runCatching {repo.usb(JSONObject().put("kind","move").put("x",amount.x.toInt().coerceIn(-127,127)).put("y",amount.y.toInt().coerceIn(-127,127)).put("wheel",0))}}
            }
        },color=MaterialTheme.colorScheme.surfaceVariant,shape=MaterialTheme.shapes.large) {Box(contentAlignment=androidx.compose.ui.Alignment.Center) {Text(tr("Drag to move the pointer","Trascina per muovere il puntatore"))}}
        for(button in listOf("left","right")) Action(tr("$button click","Clic $button")) {repo.usbAction(JSONObject().put("kind","click").put("button",button))}
        for(wheel in listOf(-3,3)) Action(if(wheel<0) tr("Scroll down","Scorri giù") else tr("Scroll up","Scorri su")) {repo.usbAction(JSONObject().put("kind","move").put("x",0).put("y",0).put("wheel",wheel))}
        Editor(tr("Type on computer","Scrivi sul computer"),text,{text=it.take(96)});Toggle(tr("Italian keyboard layout","Layout tastiera italiano"),italian,{italian=it})
        Action(tr("Send text","Invia testo")) {repo.usbAction(JSONObject().put("kind","text").put("layout",if(italian) "it" else "us").put("text",text))}
        for(key in listOf("left","right","enter","escape","backspace")) Action(key) {repo.usbAction(JSONObject().put("kind","key").put("key",key))}
        Text(tr("PC media keys","Tasti media PC"),style=MaterialTheme.typography.titleMedium)
        for(media in listOf("previous","play_pause","next","volume_down","mute","volume_up")) Action(media.replace('_',' ')) {repo.usbAction(JSONObject().put("kind","media").put("media",media))}
        Action(tr("Open standalone Slide mode","Apri modalità Slide autonoma")) {repo.openPage("slides")}
    }
}

private data class DefaultGpioPin(val gpio: Int, val name: String, val location: String, val adc1: Boolean)
private val defaultGpioPins = listOf(
    DefaultGpioPin(3,"G3","Right",true), DefaultGpioPin(4,"G4","Right",true),
    DefaultGpioPin(5,"G5","Right",true), DefaultGpioPin(6,"G6","Right",true),
    DefaultGpioPin(7,"G7","Right",true), DefaultGpioPin(8,"G8","Right",true),
    DefaultGpioPin(9,"G9","Left",true), DefaultGpioPin(10,"G10","Grove SDA",true),
    DefaultGpioPin(11,"G11","Grove SCL",false), DefaultGpioPin(43,"G43","Left TX0",false),
    DefaultGpioPin(44,"G44","Left RX0",false)
)

@OptIn(ExperimentalLayoutApi::class)
@Composable private fun GpioScreen(repo: DeviceRepository) {
    val gpioState by repo.gpio.collectAsStateWithLifecycle()
    val connected by repo.connection.state.collectAsStateWithLifecycle()
    val busy by repo.busy.collectAsStateWithLifecycle()
    val pollingScope=rememberCoroutineScope()
    LifecycleResumeEffect(connected.connected) {
        val job=pollingScope.launch {
            while(connected.connected && isActive) {
                repo.pollGpio()
                delay(1500)
            }
        }
        onPauseOrDispose { job.cancel() }
    }

    val pins = remember(gpioState) {
        val raw = gpioState.optJSONArray("pins")?.objects()
        if(raw.isNullOrEmpty()) defaultGpioPins.map { JSONObject().put("gpio",it.gpio).put("name",it.name).put("location",it.location).put("adc1",it.adc1).put("mode","input").put("level",false).put("freq",1000).put("duty",50).put("angle",90).put("mv",0) }
        else raw
    }
    var selectedGpio by rememberSaveable { mutableIntStateOf(3) }
    val activePin = pins.firstOrNull { it.optInt("gpio")==selectedGpio } ?: pins.first()
    val curMode = activePin.optString("mode","input")
    val curFreq = activePin.optInt("freq",1000)
    val curDuty = activePin.optInt("duty",50)
    val curAngle = activePin.optInt("angle",90)
    val curMv = activePin.optInt("mv",0)
    val curLevel = activePin.optBoolean("level",false)
    val ext5v = gpioState.optBoolean("ext5v",false)
    val keepActive = gpioState.optBoolean("keep_active",false)

    Section(tr("Power & Safety","Alimentazione e Sicurezza"),tr("Outputs and Grove 5V default to Safe-Off when exiting the GPIO page unless Keep Active is enabled.","Uscite e Grove 5V si disattivano automaticamente all'uscita dalla pagina GPIO salvo attivazione in background.")) {
        Action(tr("Open GPIO on M5","Apri GPIO sull'M5")) { repo.openPage("gpio") }
        Toggle(tr("Grove 5V output","Uscita Grove 5V"),ext5v,{ repo.gpioSet(JSONObject().put("ext5v",it)) },enabled=LocalAvailable.current && !busy)
        Toggle(tr("Keep active in background","Mantieni attivo in background"),keepActive,{ repo.gpioSet(JSONObject().put("keep_active",it)) },enabled=LocalAvailable.current && !busy)
        Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
            Button({ repo.gpioSafeOff() },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(tr("Safe Off All","Spegni tutto")) }
            OutlinedButton({ repo.refreshDevice() },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(tr("Refresh","Aggiorna")) }
        }
    }

    val deviceStatus by repo.status.collectAsStateWithLifecycle()
    Section(tr("Device resources","Risorse dispositivo"),tr("Manual snapshot; refresh wakes the CPU. Clock residency is not current draw.","Istantanea manuale; aggiorna risveglia la CPU. Il tempo alle frequenze non misura la corrente.")) {
        val memory=deviceStatus.optJSONObject("memory")
        val profile=deviceStatus.optJSONObject("power_profile")
        if(memory==null) Text(tr("Profiling telemetry requires updated firmware.","La telemetria richiede il firmware aggiornato."))
        else {
            Text("RAM free: ${memory.optLong("internal_free")/1024} KiB · min: ${memory.optLong("internal_min_free")/1024} KiB")
            Text("Largest RAM block: ${memory.optLong("internal_largest_block")/1024} KiB")
            Text("PSRAM free: ${memory.optLong("psram_free")/1024} KiB · min: ${memory.optLong("psram_min_free")/1024} KiB")
            Text("Status task stack min free: ${memory.optLong("status_task_stack_min_free_bytes")} B")
            Text("CPU: ${memory.optInt("cpu_mhz")} MHz · Mic: ${memory.optBoolean("mic_running")}")
            Text("Battery: ${deviceStatus.optInt("battery_mv")} mV")
            if(profile!=null) Text("80 MHz: ${profile.optLong("idle_80mhz_ms")/1000}s · 240 MHz: ${profile.optLong("boost_240mhz_ms")/1000}s")
        }
        Action(tr("Refresh device diagnostics","Aggiorna diagnostica")) { repo.refreshDevice() }
    }

    BenchControls(repo,gpioState,pins,selectedGpio)

    Section(tr("Buzzer / tone output","Buzzer / uscita tono"),tr("Passive piezo or amplifier input only; do not connect a speaker directly. Selected GPIO: ","Solo piezo passivo o ingresso amplificatore; non collegare uno speaker direttamente. GPIO selezionato: ")+selectedGpio) {
        var toneHz by rememberSaveable { mutableIntStateOf(1000) }
        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            listOf(440,1000,2000,4000).forEach { hz -> FilterChip(toneHz==hz,{ toneHz=hz },{ Text("$hz Hz") }) }
        }
        Action(tr("Play 500 ms","Suona 500 ms")) { repo.gpioSet(JSONObject().put("pin",selectedGpio).put("tone_hz",toneHz).put("tone_ms",500)) }
        Action(tr("Stop tone / release pin","Ferma tono / libera pin")) { repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode","input")) }
    }

    Section(tr("Pin Workbench","Banco Pin (G3–G11, G43, G44)"),tr("3.3 V logic only. USB (G19/G20) and BOOT (G0) stay locked.","Solo logica 3.3 V. USB (G19/G20) e BOOT (G0) restano bloccati.")) {
        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            pins.forEach { p ->
                val num = p.optInt("gpio")
                FilterChip(selectedGpio==num,{ selectedGpio=num },{ Text(p.optString("name","G$num")) })
            }
        }
        val stateText = if(curMode=="adc") "$curMv mV" else if(curLevel) "HIGH (1)" else "LOW (0)"
        Text("${activePin.optString("name")} · ${activePin.optString("location")} · $curMode · $stateText",style=MaterialTheme.typography.titleMedium)

        val modes = buildList {
            add("input" to "Input"); add("input_pullup" to "Pull-Up"); add("input_pulldown" to "Pull-Down")
            add("output" to "Output"); add("pwm" to "PWM"); add("servo" to "Servo")
            if(activePin.optBoolean("adc1",false)) add("adc" to "ADC1")
        }
        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            modes.forEach { (id,label) ->
                FilterChip(curMode==id,{ repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode",id)) },{ Text(label) },enabled=LocalAvailable.current && !busy)
            }
        }

        when(curMode) {
            "output" -> {
                Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                    OutlinedButton({ repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode","output").put("level",true)) },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(tr("Set HIGH","Metti HIGH")) }
                    OutlinedButton({ repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode","output").put("level",false)) },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(tr("Set LOW","Metti LOW")) }
                }
                Action(tr("Pulse 200 ms","Impulso 200 ms")) { repo.gpioSet(JSONObject().put("pin",selectedGpio).put("pulse_ms",200)) }
            }
            "pwm" -> {
                var pwmFreq by remember(selectedGpio,curFreq) { mutableIntStateOf(curFreq) }
                var pwmDuty by remember(selectedGpio,curDuty) { mutableFloatStateOf(curDuty.toFloat()) }
                FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
                    listOf(100,500,1000,5000,20000).forEach { f -> FilterChip(pwmFreq==f,{ pwmFreq=f },{ Text("${f}Hz") }) }
                }
                Text("Duty: ${pwmDuty.toInt()}%")
                Slider(pwmDuty,{ pwmDuty=it },valueRange=0f..100f)
                Action(tr("Apply PWM","Applica PWM")) { repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode","pwm").put("freq",pwmFreq).put("duty",pwmDuty.toInt())) }
            }
            "servo" -> {
                var servoAngle by remember(selectedGpio,curAngle) { mutableFloatStateOf(curAngle.toFloat()) }
                Text("${tr("Angle","Angolo")}: ${servoAngle.toInt()}° (50 Hz)")
                Slider(servoAngle,{ servoAngle=it },valueRange=0f..180f)
                FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                    listOf(0,90,180).forEach { a -> FilterChip(servoAngle.toInt()==a,{ servoAngle=a.toFloat() },{ Text("${a}°") }) }
                }
                Action(tr("Apply Servo","Applica Servo")) { repo.gpioSet(JSONObject().put("pin",selectedGpio).put("mode","servo").put("angle",servoAngle.toInt())) }
            }
            "adc" -> {
                Text(String.format(Locale.ROOT,"%.2f V (%d mV)",curMv/1000f,curMv),style=MaterialTheme.typography.titleMedium)
                LinearProgressIndicator(progress={ (curMv/3300f).coerceIn(0f,1f) },modifier=Modifier.fillMaxWidth())
            }
        }
    }

    Section(tr("Grove I2C Scanner","Scanner I2C Grove"),tr("Detects devices on G10 (SDA) / G11 (SCL). Enable Grove 5V above if powering a module.","Rileva dispositivi su G10 (SDA) / G11 (SCL). Attiva Grove 5V sopra se necessario.")) {
        Action(tr("Scan I2C bus","Scansiona bus I2C")) { repo.gpioScanI2c() }
        val i2cList = gpioState.optJSONArray("i2c")?.objects() ?: emptyList()
        if(!gpioState.optBoolean("i2c_scanned",false)) Text(tr("Tap Scan I2C bus to probe G10/G11.","Premi Scansiona bus I2C per verificare G10/G11."),style=MaterialTheme.typography.bodySmall)
        else if(i2cList.isEmpty()) Text(tr("No I2C device detected.","Nessun dispositivo I2C rilevato."),style=MaterialTheme.typography.bodySmall)
        else i2cList.forEach { dev -> Text("${dev.optString("hex")} · ${dev.optString("guess")}",style=MaterialTheme.typography.bodyMedium) }
    }

    Section(tr("WS2812B / NeoPixel Tester","Tester WS2812B / NeoPixel")) {
        val neoObj = gpioState.optJSONObject("neo")
        var neoPin by rememberSaveable { mutableIntStateOf(neoObj?.optInt("pin",10) ?: 10) }
        var neoCountText by rememberSaveable { mutableStateOf((neoObj?.optInt("count",8) ?: 8).toString()) }
        var neoBright by rememberSaveable { mutableFloatStateOf((neoObj?.optInt("brightness",48) ?: 48).toFloat()) }
        var neoEffect by rememberSaveable { mutableStateOf(neoObj?.optString("effect","off") ?: "off") }
        var neoR by rememberSaveable { mutableIntStateOf(neoObj?.optInt("r",0) ?: 0) }
        var neoG by rememberSaveable { mutableIntStateOf(neoObj?.optInt("g",255) ?: 255) }
        var neoB by rememberSaveable { mutableIntStateOf(neoObj?.optInt("b",128) ?: 128) }

        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            pins.forEach { p ->
                val num = p.optInt("gpio")
                FilterChip(neoPin==num,{ neoPin=num },{ Text("G$num") })
            }
        }
        Editor(tr("LED count (1–60)","Numero LED (1–60)"),neoCountText,{ neoCountText=it },numeric=true)
        Text("${tr("Brightness","Luminosità")}: ${(neoBright.toInt()*100)/255}%")
        Slider(neoBright,{ neoBright=it },valueRange=0f..255f)
        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            listOf("off" to "Off","solid" to "Solid","rainbow" to "Rainbow","chase" to "Chase").forEach { (id,label) ->
                FilterChip(neoEffect==id,{ neoEffect=id },{ Text(label) })
            }
        }
        val swatches = listOf(
            Triple("Red",255,40) to 40, Triple("Green",40,255) to 80, Triple("Blue",60,120) to 255,
            Triple("Cyan",0,255) to 180, Triple("Amber",255,180) to 20, Triple("Purple",180,80) to 255, Triple("White",255,255) to 255
        )
        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            swatches.forEach { (rgb,blue) ->
                val (label,rVal,gVal) = rgb
                FilterChip(neoR==rVal && neoG==gVal && neoB==blue,{ neoR=rVal; neoG=gVal; neoB=blue; if(neoEffect=="off") neoEffect="solid" },{ Text(label) })
            }
        }
        Action(tr("Apply NeoPixel","Applica NeoPixel")) {
            val count = (neoCountText.toIntOrNull() ?: 8).coerceIn(1,60)
            repo.gpioNeoPixel(JSONObject().put("pin",neoPin).put("count",count).put("brightness",neoBright.toInt()).put("r",neoR).put("g",neoG).put("b",neoB).put("effect",neoEffect))
        }
    }

    Section(tr("Pocket UART Serial Monitor","Monitor Seriale UART"),tr("Serial1 monitor on G43 (TX) / G44 (RX).","Monitor Serial1 su G43 (TX) / G44 (RX).")) {
        val uartObj = gpioState.optJSONObject("uart")
        val uartActive = uartObj?.optBoolean("active",false) == true
        var uartBaud by rememberSaveable { mutableIntStateOf(uartObj?.optInt("baud",115200) ?: 115200) }
        var uartText by rememberSaveable { mutableStateOf("") }

        FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(6.dp)) {
            listOf(9600,19200,38400,57600,115200).forEach { b -> FilterChip(uartBaud==b,{ uartBaud=b },{ Text("$b") }) }
        }
        Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
            Button({
                val payload = JSONObject().put("action",if(uartActive) "stop" else "start")
                if(!uartActive) payload.put("baud",uartBaud)
                repo.gpioUart(payload)
            },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(if(uartActive) tr("Stop UART","Ferma UART") else tr("Start UART","Avvia UART")) }
            OutlinedButton({ repo.gpioUart(JSONObject().put("action","clear")) },Modifier.weight(1f),enabled=LocalAvailable.current && !busy) { Text(tr("Clear log","Pulisci")) }
        }
        val uartBytes = uartObj?.optLong("bytes",0) ?: 0L
        val lines = uartObj?.optJSONArray("lines")?.strings() ?: emptyList()
        Text("${if(uartActive) "Listening" else "Stopped"} · ${uartObj?.optInt("baud",uartBaud) ?: uartBaud} baud · $uartBytes B",style=MaterialTheme.typography.bodySmall)
        Surface(Modifier.fillMaxWidth(),color=MaterialTheme.colorScheme.surfaceVariant,shape=MaterialTheme.shapes.medium) {
            Column(Modifier.padding(12.dp),verticalArrangement=Arrangement.spacedBy(4.dp)) {
                if(lines.isEmpty()) Text(tr("No serial lines received yet.","Nessuna riga seriale ricevuta."),style=MaterialTheme.typography.bodySmall)
                else lines.forEach { Text(it,style=MaterialTheme.typography.bodySmall) }
            }
        }
        Editor(tr("UART text","Testo UART"),uartText,{ uartText=it.take(128) })
        Action(tr("Send UART","Invia UART")) { repo.gpioUart(JSONObject().put("action","send").put("text",uartText)) }
    }
}
