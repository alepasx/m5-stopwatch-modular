package dev.m5stopwatch.modular.ui
import android.graphics.Bitmap
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.badge.BadgeComposer
import dev.m5stopwatch.modular.data.DeviceRepository
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import org.json.JSONObject

@Composable fun BadgeScreen(repo: DeviceRepository) {
    val profile by repo.profile.collectAsStateWithLifecycle()
    var name by remember(profile) { mutableStateOf(profile.optString("name")) }
    var first by remember(profile) { mutableStateOf(profile.optString("line1")) }
    var second by remember(profile) { mutableStateOf(profile.optString("line2")) }
    var url by remember(profile) { mutableStateOf(profile.optString("url")) }
    var seconds by remember(profile) { mutableStateOf(profile.optInt("qr_seconds",20).toString()) }
    var image by remember { mutableStateOf(android.graphics.BitmapFactory.decodeFile(java.io.File(repo.context.filesDir,"badge-source.png").absolutePath)) }
    var accent by remember {mutableIntStateOf(runCatching {repo.privateStore.get("badge-accent")?.toInt()}.getOrNull() ?: android.graphics.Color.rgb(132,185,255))}
    var preview by remember { mutableStateOf<Bitmap?>(null) };var error by remember { mutableStateOf("") }
    var showQr by remember { mutableStateOf(false) };val scope=rememberCoroutineScope()
    val picker=rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri -> if(uri!=null) scope.launch { runCatching { withContext(Dispatchers.IO) { BadgeComposer.loadImage(repo.context.contentResolver,uri) } }.onSuccess { image=it }.onFailure { error=it.message ?: "Image unavailable" } } }
    val gif=rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri -> if(uri!=null) repo.uploadGif(uri) }
    val value=remember(name,first,second,url,seconds) { BadgeComposer.profile(name,first,second,url,seconds.toIntOrNull() ?: 20) }
    LaunchedEffect(value, image,accent,showQr) {
        runCatching { withContext(Dispatchers.Default) { if(showQr) BadgeComposer.qr(url) else BadgeComposer.card(value,image,accent) } }
            .onSuccess { preview=it;error="" }.onFailure { error=it.message ?: "Invalid badge" }
    }
    Section(tr("Your introduction","La tua presentazione"),tr("Everything here is editable. The M5 keeps your badge and QR available without a connected phone.","Puoi modificare tutto. Badge e QR restano sull'M5 anche senza telefono collegato.")) {
        preview?.let { Image(it.asImageBitmap(),tr("Badge preview","Anteprima badge"),Modifier.size(250.dp).clip(CircleShape).align(androidx.compose.ui.Alignment.CenterHorizontally)) }
        Toggle(tr("Preview QR","Anteprima QR"),showQr,{ showQr=it })
        Editor(tr("Name","Nome"),name,{name=it});Editor(tr("First line","Prima riga"),first,{first=it});Editor(tr("Second line","Seconda riga"),second,{second=it})
        Editor(tr("Portfolio URL","URL portfolio"),url,{url=it});Editor(tr("QR duration (5–60 seconds)","Durata QR (5–60 secondi)"),seconds,{seconds=it},numeric=true)
        Row(horizontalArrangement=Arrangement.spacedBy(8.dp)) { listOf(0xFF84B9FF,0xFFB6E9DA,0xFFFFB36B,0xFFBCA6FF).forEach { color -> FilterChip(accent==color.toInt(),{accent=color.toInt()},{Text("●",color=androidx.compose.ui.graphics.Color(color))}) } }
        OutlinedButton({ picker.launch(arrayOf("image/*")) },Modifier.fillMaxWidth()) { Text(tr("Choose image","Scegli immagine")) }
        TextButton({ image=null }) { Text(tr("Remove selected image","Rimuovi immagine selezionata")) }
        ErrorText(error)
        Action(tr("Publish to M5","Invia all'M5"),enabled=LocalAvailable.current && error.isEmpty()) { repo.saveBadge(value,image,accent) }
        Action(tr("Show QR on M5","Mostra QR sull'M5"),onClick=repo::showQr)
    }
    Section(tr("Profiles & animation","Profili e animazioni")) {
        for(slot in listOf("personal","event")) Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.SpaceBetween) {
            Text(tr(if(slot=="personal") "Personal" else "Event",if(slot=="personal") "Personale" else "Evento"))
            TextButton({
                repo.privateStore.put("badge-$slot",JSONObject(value.toString()).put("editor_accent",accent).toString())
                val source=java.io.File(repo.context.filesDir,"badge-$slot.png")
                if(image==null) source.delete() else source.outputStream().use {image?.compress(Bitmap.CompressFormat.PNG,100,it)}
            }) { Text(tr("Save","Salva")) }
            TextButton({ runCatching { repo.privateStore.get("badge-$slot")?.let {
                val saved=JSONObject(it);accent=saved.optInt("editor_accent",accent);repo.profile.value=saved
                image=android.graphics.BitmapFactory.decodeFile(java.io.File(repo.context.filesDir,"badge-$slot.png").absolutePath)
            } }.onFailure { error="Profile unavailable" } }) { Text(tr("Load","Carica")) }
        }
        Text(tr("GIF mode displays your animation instead of the introduction card. Sending a card restores portfolio mode.","La modalità GIF mostra l'animazione al posto della presentazione. Invia di nuovo un badge per ripristinare il portfolio."))
        Action(tr("Upload GIF","Carica GIF")) { gif.launch(arrayOf("image/gif")) }
    }
}
