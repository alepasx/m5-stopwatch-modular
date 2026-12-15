package dev.m5stopwatch.modular.ui

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.data.*
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONArray
import org.json.JSONObject
import dev.m5stopwatch.modular.badge.readBytesLimited

@Composable fun SettingsScreen(repo: DeviceRepository) {
    val config by repo.config.collectAsStateWithLifecycle();val busy by repo.busy.collectAsStateWithLifecycle()
    var language by remember(config) {mutableStateOf(config.optString("language","en"))}
    var zone by remember(config) {mutableStateOf(config.optString("time_zone","UTC"))}
    var brightness by remember(config) {mutableFloatStateOf(config.optInt("brightness",160).toFloat())}
    var volume by remember(config) {mutableFloatStateOf(config.optInt("volume",80).toFloat())}
    var vibration by remember(config) {mutableFloatStateOf(config.optInt("vibration",120).toFloat())}
    var timeout by remember(config) {mutableStateOf(config.optInt("screen_timeout",60).toString())}
    var dnd by remember(config) {mutableStateOf(config.optBoolean("do_not_disturb"))}
    var ssid by remember(config) {mutableStateOf(config.optString("ssid"))};var wifiPassword by remember {mutableStateOf("")}
    var haUrl by remember(config) {mutableStateOf(config.optString("ha_url"))};var haToken by remember {mutableStateOf("")}
    var mqttHost by remember(config) {mutableStateOf(config.optString("mqtt_host"))};var mqttPort by remember(config) {mutableStateOf(config.optInt("mqtt_port",1883).toString())}
    var mqttUser by remember(config) {mutableStateOf(config.optString("mqtt_user"))};var mqttPassword by remember {mutableStateOf("")}
    var mqttTls by remember(config) {mutableStateOf(config.optBoolean("mqtt_tls"))};var mqttCa by remember(config) {mutableStateOf(config.optString("mqtt_ca"))}
    var haCa by remember(config) {mutableStateOf(config.optString("ha_ca"))}
    var favorites by remember(config) {mutableStateOf<List<Pair<String,String>>>(config.optJSONArray("favorites")?.objects()?.map {it.optString("label") to it.optString("entity")} ?: emptyList())}
    var favoritesMqtt by remember(config) {mutableStateOf(config.optBoolean("favorites_mqtt"))}
    val savedRelay=remember {runCatching {repo.privateStore.get("relay")?.let(::JSONObject)}.getOrNull()}
    var relayUrl by remember {mutableStateOf(savedRelay?.optString("url") ?: "")};var relayToken by remember {mutableStateOf(savedRelay?.optString("token") ?: "")}
    var relayEnabled by remember {mutableStateOf(savedRelay?.optBoolean("enabled") ?: false)}
    Section(tr("Home menu & status bar","Menu Home e barra di stato"),tr("Switch watch launcher layout, status bar style and physical button behavior on the go.","Cambia al volo stile del menu Home, barra di stato e comportamento dei tasti fisici.")) {
        val currentLayout=config.optString("home_layout","grid")
        val currentStatus=config.optString("status_style","minimal")
        val currentButtons=config.optString("home_buttons","next_open")
        Text(tr("Home layout","Layout Home"),style=MaterialTheme.typography.titleMedium)
        val layouts=listOf(
            listOf("grid" to tr("Grid","Griglia"),"carousel" to tr("Carousel","Carosello")),
            listOf("list" to tr("List","Lista"),"radial" to tr("Radial","Ghiera"))
        )
        layouts.forEach { pair ->
            Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                pair.forEach { (id,label) ->
                    FilterChip(currentLayout==id,{repo.patch(JSONObject().put("home_layout",id))},{Text(label)},Modifier.weight(1f),enabled=LocalAvailable.current && !busy)
                }
            }
        }
        Text(tr("Status bar","Barra di stato"),style=MaterialTheme.typography.titleMedium)
        val statuses=listOf(
            listOf("minimal" to tr("Minimal","Minimale"),"pill" to tr("Pill","Pillola")),
            listOf("arc" to tr("Arc","Arco"))
        )
        statuses.forEach { pair ->
            Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.spacedBy(8.dp)) {
                pair.forEach { (id,label) ->
                    FilterChip(currentStatus==id,{repo.patch(JSONObject().put("status_style",id))},{Text(label)},Modifier.weight(1f),enabled=LocalAvailable.current && !busy)
                }
            }
        }
        Text(tr("Home buttons","Tasti Home"),style=MaterialTheme.typography.titleMedium)
        listOf("next_open" to tr("A Next · B Open","A Avanti · B Apri"),"prev_next" to tr("A/B Browse · Tap","A/B Scorri · Tap")).forEach { (id,label) ->
            FilterChip(currentButtons==id,{repo.patch(JSONObject().put("home_buttons",id))},{Text(label)},Modifier.fillMaxWidth(),enabled=LocalAvailable.current && !busy)
        }
    }
    Section(tr("Display, sound & time","Display, suoni e ora")) {
        Toggle(tr("Do not disturb","Non disturbare"),dnd,{dnd=it})
        Text(tr("Brightness","Luminosità")+" ${brightness.toInt()}");Slider(brightness,{brightness=it},valueRange=16f..255f)
        Text(tr("Interface volume","Volume interfaccia")+" ${volume.toInt()}");Slider(volume,{volume=it},valueRange=0f..200f)
        Text(tr("Vibration","Vibrazione")+" ${vibration.toInt()}");Slider(vibration,{vibration=it},valueRange=0f..255f)
        Editor(tr("Screen timeout (15–300 s)","Spegnimento display (15–300 s)"),timeout,{timeout=it},numeric=true)
        Row {FilterChip(language=="en",{language="en"},{Text("English")});FilterChip(language=="it",{language="it"},{Text("Italiano")})}
        Editor(tr("Time zone","Fuso orario"),zone,{zone=it})
        config.optJSONArray("time_zones")?.strings()?.forEach { id -> TextButton({zone=id}) {Text(id)} }
        Action(tr("Save preferences","Salva preferenze")) {repo.patch(JSONObject().put("brightness",brightness.toInt()).put("volume",volume.toInt()).put("vibration",vibration.toInt()).put("do_not_disturb",dnd).put("screen_timeout",timeout.toIntOrNull() ?: 0).put("language",language).put("time_zone",zone))}
        Text(tr("Clock face","Quadrante"),style=MaterialTheme.typography.titleMedium)
        listOf("digital","analog","halo","duo","orbit","segments").forEach {face -> Action(face) {repo.patch(JSONObject().put("clock_face",face))}}
        Action(tr("Keep clock awake","Orologio sempre visibile")) {repo.patch(JSONObject().put("clock_keep_awake",!config.optBoolean("clock_keep_awake")))}
        Toggle(tr("Keep badge awake","Badge sempre visibile"),config.optJSONObject("badge")?.optBoolean("keep_awake") ?: false,{value -> val badge=JSONObject(config.optJSONObject("badge")?.toString() ?: "{}");badge.put("keep_awake",value);repo.patch(JSONObject().put("badge",badge))},enabled=LocalAvailable.current)
        listOf("lime","buttons","orange","violet","cyan","rose").forEach {theme -> TextButton({repo.patch(JSONObject().put("color_theme",theme))},enabled=LocalAvailable.current) {Text(theme)} }
    }
    Section(tr("Wi-Fi","Wi-Fi"),tr("Connects the M5 directly to a 2.4 GHz network. Leave password empty to keep the saved one.","Collega l'M5 a una rete 2,4 GHz. Lascia vuota la password per conservare quella salvata.")) {
        Editor("SSID",ssid,{ssid=it});Editor(tr("Password","Password"),wifiPassword,{wifiPassword=it},secret=true)
        Action(tr("Save Wi-Fi","Salva Wi-Fi")) {repo.patch(JSONObject().put("ssid",ssid).put("wifi_password",wifiPassword));wifiPassword=""}
    }
    Section("Home Assistant / MQTT",tr("Use your own installation. Blank secret fields preserve saved values.","Usa la tua installazione. I campi segreti vuoti conservano i valori già salvati.")) {
        Editor("Home Assistant URL",haUrl,{haUrl=it});Editor(tr("Access token","Token di accesso"),haToken,{haToken=it},secret=true)
        Editor("Home Assistant CA (PEM)",haCa,{haCa=it},multiline=true)
        Editor(tr("MQTT host","Host MQTT"),mqttHost,{mqttHost=it});Editor(tr("MQTT port","Porta MQTT"),mqttPort,{mqttPort=it},numeric=true)
        Editor(tr("MQTT username","Utente MQTT"),mqttUser,{mqttUser=it});Editor(tr("MQTT password","Password MQTT"),mqttPassword,{mqttPassword=it},secret=true)
        Toggle("MQTT TLS",mqttTls,{mqttTls=it});Editor("MQTT CA (PEM)",mqttCa,{mqttCa=it},multiline=true)
        Toggle(tr("Favorites managed through MQTT blueprints","Preferiti gestiti dai blueprint MQTT"),favoritesMqtt,{favoritesMqtt=it})
        favorites.forEachIndexed { index,item ->
            Editor(tr("Favorite name","Nome preferito"),item.first,{text -> favorites=favorites.mapIndexed {i,value -> if(i==index) text to value.second else value}})
            Editor(tr("Entity ID","ID entità"),item.second,{text -> favorites=favorites.mapIndexed {i,value -> if(i==index) value.first to text else value}})
            TextButton({favorites=favorites.filterIndexed {i,_ -> i!=index}}) {Text(tr("Remove favorite","Rimuovi preferito"))}
        }
        OutlinedButton({if(favorites.size<8) favorites=favorites+("" to "")},Modifier.fillMaxWidth(),enabled=favorites.size<8) {Text(tr("Add favorite","Aggiungi preferito"))}
        Action(tr("Save integration","Salva integrazione")) {repo.patch(JSONObject().put("ha_url",haUrl).put("ha_token",haToken).put("ha_ca",haCa).put("mqtt_host",mqttHost).put("mqtt_port",mqttPort.toIntOrNull() ?: 0).put("mqtt_user",mqttUser).put("mqtt_password",mqttPassword).put("mqtt_tls",mqttTls).put("mqtt_ca",mqttCa).put("favorites_mqtt",favoritesMqtt).put("favorites",JSONArray(favorites.map {JSONObject().put("label",it.first).put("entity",it.second)})));haToken="";mqttPassword=""}
    }
    Section(tr("Phone bridge","Ponte tramite telefono"),tr("Optional HTTPS bridge for Home Assistant when the M5 cannot reach Wi-Fi. Android displays an ongoing connection notification.","Ponte HTTPS facoltativo quando l'M5 non raggiunge il Wi-Fi. Android mostra una notifica per la connessione attiva.")) {
        Editor("HTTPS URL",relayUrl,{relayUrl=it});Editor(tr("Bridge token","Token ponte"),relayToken,{relayToken=it},secret=true)
        Toggle(tr("Enable bridge","Abilita ponte"),relayEnabled,{relayEnabled=it})
        Action(tr("Save phone bridge","Salva ponte telefono")) {repo.saveRelay(relayUrl,relayToken,relayEnabled)}
        Action(tr("Disable and remove bridge credentials","Disabilita e rimuovi credenziali ponte"),onClick=repo::clearRelay)
    }
    Section(tr("Backup & restore","Backup e ripristino"),tr("Exports preferences, page layout, alarms and badge text. Passwords, network/account identifiers, photos and recordings are excluded.","Esporta preferenze, pagine, sveglie e testi del badge. Password, identificativi di rete/account, foto e registrazioni sono esclusi.")) {
        val export=rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("application/json")) {uri -> if(uri!=null) repo.perform("Exporting preferences") {
            val clean=JSONObject(config.toString());listOf("ssid","ha_url","ha_ca","mqtt_host","mqtt_user","mqtt_ca","favorites","time_zones","wifi_password_saved","ha_token_saved","mqtt_password_saved").forEach(clean::remove)
            val data=JSONObject().put("format",1).put("preferences",clean).put("badge",repo.profile.value).put("alarms",repo.alarms.value)
            withContext(Dispatchers.IO) {repo.context.contentResolver.openOutputStream(uri)?.writer()?.use {it.write(data.toString(2))}}
        }}
        val restore=rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) {uri -> if(uri!=null) repo.perform("Restoring preferences") {
            val text=withContext(Dispatchers.IO) {repo.context.contentResolver.openInputStream(uri)?.use {it.readBytesLimited(32768)}?.toString(Charsets.UTF_8)} ?: error("Cannot read backup")
            val data=JSONObject(text);require(data.getInt("format")==1)
            val allowed=setOf("language","time_zone","home_apps","startup_page","brightness","volume","note_volume","do_not_disturb","sound_pack","color_theme","home_layout","status_style","home_buttons","presentation_page_keys","clock_face","clock_keep_awake","timer_seconds","badge","vibration","screen_timeout","mqtt_port","mqtt_tls","favorites_mqtt")
            val patch=data.getJSONObject("preferences");require(patch.keys().asSequence().all {it in allowed}) {"Backup contains unsupported settings"}
            repo.connection.request("config.patch",patch);repo.connection.request("badge.profile.set",data.getJSONObject("badge"));repo.connection.request("alarms.set",JSONObject().put("alarms",data.getJSONArray("alarms")));repo.refresh()
        }}
        Action(tr("Export preferences","Esporta preferenze")) {export.launch("stopwatch-preferences.json")}
        Action(tr("Import preferences","Importa preferenze")) {restore.launch(arrayOf("application/json"))}
    }
    Section(tr("About","Informazioni")) {Text("M5 StopWatch Modular · 0.1.0-beta.1\nAndroid 9+ · Open-source companion\nFirmware: StopWatch + UserDemo references");Text(tr("Personal configuration stays in private app storage. Development .env files are never packaged.","La configurazione personale resta nell'archivio privato dell'app. I file .env di sviluppo non vengono distribuiti."))}
}
