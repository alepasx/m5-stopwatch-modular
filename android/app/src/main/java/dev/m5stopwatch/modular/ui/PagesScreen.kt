package dev.m5stopwatch.modular.ui
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.data.*

@Composable fun PagesScreen(repo: DeviceRepository) {
    val data by repo.modules.collectAsStateWithLifecycle()
    var enabled by remember(data) { mutableStateOf(data.optJSONArray("enabled")?.strings() ?: emptyList()) }
    var startup by remember(data) { mutableStateOf(data.optString("startup","launcher")) }
    val catalog=data.optJSONArray("modules")?.objects() ?: emptyList()
    Section(tr("Your pages","Le tue pagine"),tr("Enable, hide and reorder the installed modules. System stays available for recovery.","Attiva, nascondi e riordina i moduli installati. Sistema resta disponibile per il recupero.")) {
        enabled.forEachIndexed { index,id ->
            val name=catalog.find { it.optString("id")==id }?.optString("name") ?: id
            Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.SpaceBetween) {
                Text(name,Modifier.weight(1f));TextButton({ if(index>0) enabled=enabled.toMutableList().apply { add(index-1,removeAt(index)) } },enabled=index>0) { Text("↑") }
                TextButton({ if(index<enabled.lastIndex) enabled=enabled.toMutableList().apply { add(index+1,removeAt(index)) } },enabled=index<enabled.lastIndex) { Text("↓") }
            }
        }
        HorizontalDivider()
        catalog.forEach { module -> val id=module.getString("id");Toggle(module.getString("name"),id in enabled,{ checked ->
            enabled=if(checked) enabled+id else enabled-id
            if(startup !in enabled) startup="launcher"
        },enabled=!module.optBoolean("required")) }
        Text(tr("Start with","Pagina all'avvio"),style=MaterialTheme.typography.titleMedium)
        Row { RadioButton(startup=="launcher",{ startup="launcher" });Text("Launcher",Modifier.padding(top=12.dp)) }
        enabled.forEach { id -> Row { RadioButton(startup==id,{ startup=id });Text(catalog.find { it.optString("id")==id }?.optString("name") ?: id,Modifier.padding(top=12.dp)) } }
        Action(tr("Save page layout","Salva disposizione")) { repo.saveModules(enabled,startup) }
    }
}
