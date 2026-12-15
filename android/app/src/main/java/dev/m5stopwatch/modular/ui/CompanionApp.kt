package dev.m5stopwatch.modular.ui

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.data.DeviceRepository

@OptIn(ExperimentalMaterial3Api::class)
@Composable fun CompanionApp(repo: DeviceRepository,scan: ()->Unit) {
    val colors=darkColorScheme(primary=Color(0xFF84B9FF),secondary=Color(0xFFB6E9DA),background=Color(0xFF101B2C),surface=Color(0xFF17263C))
    var selected by rememberSaveable { mutableIntStateOf(0) }
    val state by repo.connection.state.collectAsStateWithLifecycle()
    val busy by repo.busy.collectAsStateWithLifecycle();val message by repo.message.collectAsStateWithLifecycle();val progress by repo.progress.collectAsStateWithLifecycle()
    MaterialTheme(colorScheme=colors) {
        Scaffold(topBar={ TopAppBar(title={ Column { Text("M5 StopWatch",style=MaterialTheme.typography.titleLarge);Text(if(state.connected) tr("CONNECTED","CONNESSO") else tr("YOUR MODULAR COMPANION","IL TUO COMPANION MODULARE"),style=MaterialTheme.typography.labelSmall,color=colors.secondary) } }) },bottomBar={ NavigationBar {
            val names=listOf(tr("Device","Dispositivo"),tr("Pages","Pagine"),"Badge",tr("Tools","Strumenti"),tr("Settings","Impostazioni"))
            val icons=listOf(Icons.Outlined.Watch,Icons.Outlined.DashboardCustomize,Icons.Outlined.Badge,Icons.Outlined.Tune,Icons.Outlined.Settings)
            names.forEachIndexed { index,name -> NavigationBarItem(selected==index,{ selected=index },icon={ Icon(icons[index],name) },label={ Text(name,maxLines=1) }) }
        } }) { padding ->
            CompositionLocalProvider(LocalAvailable provides (state.connected && !busy)) {
                Column(Modifier.padding(padding).fillMaxSize().verticalScroll(rememberScrollState()).padding(horizontal=16.dp,vertical=12.dp),verticalArrangement=Arrangement.spacedBy(16.dp)) {
                    if(busy) { LinearProgressIndicator(modifier=Modifier.fillMaxWidth());if(progress>0f) Text("${(progress*100).toInt()}%",style=MaterialTheme.typography.labelMedium) }
                    if(message.isNotEmpty()) ErrorText(message)
                    when(selected) {
                        0 -> DeviceScreen(repo,scan)
                        1 -> PagesScreen(repo)
                        2 -> BadgeScreen(repo)
                        3 -> ToolsScreen(repo)
                        4 -> SettingsScreen(repo)
                    }
                    Spacer(Modifier.height(16.dp))
                }
            }
        }
    }
}
@Composable private fun DeviceScreen(repo: DeviceRepository,scan: ()->Unit) {
    val state by repo.connection.state.collectAsStateWithLifecycle();val status by repo.status.collectAsStateWithLifecycle()
    Section(tr("Made for your M5","Il tuo M5, come lo vuoi"),tr("Arrange your pages. Share your portfolio. Connect your home.","Organizza le pagine. Condividi il portfolio. Controlla casa.")) {
        Text(state.message)
        if(!state.connected) {
            Text(tr("On the M5, open System → Phone and enable the pairing code. Android will ask you to enter it.","Sull'M5 apri Sistema → Telefono e attiva il codice di abbinamento. Android ti chiederà di inserirlo."))
            Action(if(state.scanning) tr("Searching…","Ricerca…") else tr("Find StopWatch","Cerca StopWatch"),enabled=!state.scanning,onClick=scan)
            if(android.os.Build.VERSION.SDK_INT<=30) Text(tr("Android 9–11 also requires the system Location switch to be enabled for BLE scanning.","Su Android 9–11 attiva anche la posizione di sistema per la ricerca Bluetooth."),style=MaterialTheme.typography.bodySmall)
            state.devices.forEach { device -> OutlinedButton({ repo.connection.connect(device.address) },Modifier.fillMaxWidth()) { Text(device.name) } }
        } else {
            Text("${status.optInt("battery")}% · ${if(status.optBoolean("charging")) tr("Charging","In carica") else tr("Battery","Batteria")}",style=MaterialTheme.typography.headlineMedium)
            Text("Wi-Fi: ${status.optBoolean("wifi")} · MQTT: ${status.optBoolean("mqtt_connected")}")
            Action(tr("Refresh device","Aggiorna stato"),onClick=repo::refreshDevice)
            Action(tr("Sync date and time","Sincronizza data e ora"),onClick=repo::synchronizeTime)
            OutlinedButton({ repo.connection.disconnect() },Modifier.fillMaxWidth()) { Text(tr("Disconnect","Disconnetti")) }
        }
    }
    if(state.connected) Section(tr("Storage & diagnostics","Memoria e diagnostica")) {
        Text("${status.optLong("storage_used")/1024} / ${status.optLong("storage_total")/1024} KiB")
        Text("PSRAM: ${status.optLong("psram_free")/1024} KiB free")
        Text("RTC ${status.optBoolean("rtc")} · IMU ${status.optBoolean("imu")} · Mic ${status.optBoolean("microphone")}")
        Action(tr("Open diagnostics on M5","Apri Sistema sull'M5")) { repo.openPage("system") }
    }
}
