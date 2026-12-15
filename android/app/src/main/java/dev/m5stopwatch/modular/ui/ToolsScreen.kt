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
    val names=listOf(tr("Clock","Tempo"),tr("Media","Media"),tr("Notes","Note"),tr("Home","Casa"),tr("USB","USB"))
    FlowRow(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) { names.forEachIndexed { index,name -> FilterChip(tab==index,{tab=index},{Text(name)}) } }
    when(tab) { 0->ClockScreen(repo);1->MediaScreen(repo);2->NotesScreen(repo);3->HomeScreen(repo);4->UsbScreen(repo) }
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
