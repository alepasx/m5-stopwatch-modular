package dev.m5stopwatch.modular.data

import android.content.Context
import android.graphics.Bitmap
import android.net.Uri
import android.util.Base64
import dev.m5stopwatch.modular.badge.BadgeComposer
import dev.m5stopwatch.modular.media.PhoneMediaController
import dev.m5stopwatch.modular.transport.BleConnection
import dev.m5stopwatch.modular.relay.HomeRelay
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.*
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.security.MessageDigest

class DeviceRepository(val context: Context) {
    val connection = BleConnection(context)
    val privateStore = SecureStore(context)
    val phoneMedia = PhoneMediaController(context)
    private val scope=CoroutineScope(SupervisorJob()+Dispatchers.Main.immediate)
    private var lastMediaSignature = ""
    val status=MutableStateFlow(JSONObject())
    val config=MutableStateFlow(JSONObject())
    val modules=MutableStateFlow(JSONObject())
    val profile=MutableStateFlow(BadgeComposer.profile("Demo Maker","Open source enthusiast","Scan to explore my work","https://example.com"))
    val clocks=MutableStateFlow(JSONObject())
    val alarms=MutableStateFlow(JSONArray())
    val notes=MutableStateFlow(JSONArray())
    val gpio=MutableStateFlow(JSONObject())
    val mediaState: StateFlow<JSONObject> get() = phoneMedia.state
    val message=MutableStateFlow("")
    val busy=MutableStateFlow(false)
    val progress=MutableStateFlow(0f)
    val relayMessage=MutableStateFlow("Disabled")
    val localNotes get() = File(context.filesDir,"notes").apply { mkdirs() }
    init {
        scope.launch { connection.state.map { it.connected }.distinctUntilChanged().collect { connected ->
            if(connected) {
                phoneMedia.startObserving()
                perform("Synchronizing") { refresh();configureRelay();pushMediaState() }
            } else {
                phoneMedia.stopObserving()
                lastMediaSignature=""
            }
        } }
        scope.launch { connection.events.collect { event ->
            when(event.optString("event")) {
                "notes.changed" -> scope.launch { runCatching { notes.value=connection.request("notes.list").optJSONArray("notes") ?: JSONArray() } }
                "relay.request" -> scope.launch { handleRelay(event.optJSONObject("data") ?: event) }
                "media.command" -> scope.launch {
                    val data=event.optJSONObject("data") ?: JSONObject()
                    phoneMedia.execute(data.optString("command"),data.optString("source"))
                    delay(180)
                    pushMediaState(force=true)
                }
            }
        } }
        scope.launch { phoneMedia.state.drop(1).collectLatest { snapshot ->
            if(!connection.state.value.connected || busy.value) return@collectLatest
            val sig=mediaSignature(snapshot)
            if(sig==lastMediaSignature) return@collectLatest
            delay(200)
            if(connection.state.value.connected && !busy.value) pushMediaState()
        } }
    }
    fun perform(label: String, block: suspend () -> Unit) {
        if(busy.value) return
        scope.launch { busy.value=true;progress.value=0f;message.value=label
            try { block();message.value="Done" } catch(e: Exception) { if(e is CancellationException) throw e;message.value=e.message ?: "Operation failed" }
            finally { busy.value=false }
        }
    }
    suspend fun refresh() {
        status.value=connection.request("status")
        require(status.value.optInt("protocol")==1) { "Unsupported device protocol" }
        require(status.value.optBoolean("modular")) { "Install M5 StopWatch Modular firmware" }
        config.value=connection.request("config.get")
        modules.value=connection.request("modules.get")
        profile.value=connection.request("badge.profile.get")
        clocks.value=connection.request("clock.status")
        alarms.value=connection.request("alarms.get").optJSONArray("alarms") ?: JSONArray()
        notes.value=connection.request("notes.list").optJSONArray("notes") ?: JSONArray()
        runCatching { gpio.value=connection.request("gpio.get") }
    }
    fun refreshDevice()=perform("Refreshing") { refresh() }
    fun patch(data: JSONObject)=perform("Saving settings") { config.value=connection.request("config.patch",data);status.value=connection.request("status") }
    fun saveModules(ids: List<String>, startup: String)=perform("Saving pages") {
        connection.request("modules.set",JSONObject().put("enabled",JSONArray(ids)).put("startup",startup));modules.value=connection.request("modules.get")
    }
    fun openPage(id: String)=perform("Opening page") { connection.request("page.open",JSONObject().put("id",id)) }
    fun synchronizeTime()=perform("Synchronizing time") { connection.request("time.set",JSONObject().put("epoch",System.currentTimeMillis()/1000)) }
    fun clock(target: String,action: String,seconds: Int?=null)=perform("Updating clock") {
        val data=JSONObject().put("target",target).put("action",action);seconds?.let { data.put("seconds",it) }
        clocks.value=connection.request("clock.command",data)
    }
    fun saveAlarms(list: JSONArray)=perform("Saving alarms") { alarms.value=connection.request("alarms.set",JSONObject().put("alarms",list)).getJSONArray("alarms") }
    fun dismissAlarm()=perform("Stopping alarm") { connection.request("alarms.dismiss") }
    fun saveBadge(value: JSONObject,image: Bitmap?,accent: Int)=perform("Publishing badge") {
        BadgeComposer.validate(value)
        val bitmap=withContext(Dispatchers.Default) { BadgeComposer.card(value,image,accent) }
        val bytes=try { withContext(Dispatchers.Default) { BadgeComposer.encode(listOf(bitmap to 1000)) } } finally { bitmap.recycle() }
        uploadBadge(bytes,value)
        profile.value=connection.request("badge.profile.get")
        privateStore.put("last-badge",value.toString());privateStore.put("badge-accent",accent.toString())
        withContext(Dispatchers.IO) {
            val source=File(context.filesDir,"badge-source.png")
            if(image==null) source.delete() else source.outputStream().use {image.compress(Bitmap.CompressFormat.PNG,100,it)}
        }
        connection.request("output",JSONObject().put("action","badge.show"))
    }
    fun uploadGif(uri: Uri)=perform("Uploading GIF") {
        val bytes=withContext(Dispatchers.Default) { BadgeComposer.gif(context.contentResolver,uri) }
        val data=JSONObject(profile.value.toString()).put("card",false);uploadBadge(bytes,data)
        profile.value=connection.request("badge.profile.get")
        connection.request("output",JSONObject().put("action","badge.show"))
    }
    private suspend fun uploadBadge(bytes: ByteArray,profile: JSONObject) {
        val digest=bytes.copyOfRange(bytes.size-32,bytes.size).joinToString("") { "%02x".format(it) }
        var result=connection.request("badge.begin",JSONObject().put("bytes",bytes.size).put("digest",digest).put("profile",profile));var id=result.getString("upload")
        val offer=connection.request("badge.transfer",JSONObject().put("upload",id))
        if(offer.optBoolean("available")) {
            val fast=runCatching { withContext(Dispatchers.IO) { PinnedTransfer.exchange(offer,bytes) };connection.request("badge.commit",JSONObject().put("upload",id)) }
            if(fast.isSuccess) { progress.value=1f;return }
            connection.request("badge.cancel")
            result=connection.request("badge.begin",JSONObject().put("bytes",bytes.size).put("digest",digest).put("profile",profile));id=result.getString("upload")
        }
        try {
            var offset=0
            while(offset<bytes.size) {
                val end=minOf(offset+1536,bytes.size)
                connection.request("badge.write",JSONObject().put("upload",id).put("offset",offset).put("chunk",Base64.encodeToString(bytes.copyOfRange(offset,end),Base64.NO_WRAP)))
                offset=end;progress.value=offset.toFloat()/bytes.size
            }
            connection.request("badge.commit",JSONObject().put("upload",id))
        } catch(e: Exception) { withContext(NonCancellable) { runCatching { connection.request("badge.cancel") } };throw e }
    }
    fun showQr()=perform("Showing QR") { connection.request("badge.qr") }
    fun downloadNote(name: String)=perform("Downloading recording") {
        require(Regex("note-[0-9a-f]{16}\\.wav").matches(name))
        val temporary=File(localNotes,"$name.part");var offset=0;var total=1
        try {
            val offer=connection.request("notes.transfer",JSONObject().put("name",name))
            if(offer.optBoolean("available")) {
                val fast=runCatching { withContext(Dispatchers.IO) { PinnedTransfer.exchange(offer) } }
                if(fast.isSuccess) {
                    val bytes=fast.getOrThrow();require(bytes.size>=44 && bytes.copyOfRange(0,4).toString(Charsets.US_ASCII)=="RIFF")
                    withContext(Dispatchers.IO) { temporary.writeBytes(bytes) };check(temporary.renameTo(File(localNotes,name)));progress.value=1f;return@perform
                }
            }
            withContext(Dispatchers.IO) { temporary.outputStream() }.use { output ->
                while(offset<total) {
                    val reply=connection.request("notes.read",JSONObject().put("name",name).put("offset",offset).put("length",3072))
                    check(reply.getInt("offset")==offset);total=reply.getInt("total");require(total in 44..2_000_000)
                    val bytes=Base64.decode(reply.getString("audio"),Base64.NO_WRAP);check(bytes.isNotEmpty() && offset+bytes.size<=total)
                    withContext(Dispatchers.IO) { output.write(bytes) };offset+=bytes.size;progress.value=offset.toFloat()/total
                }
            }
            check(temporary.renameTo(File(localNotes,name))) { "Could not save recording" }
        } finally { temporary.delete() }
    }
    fun deleteDeviceNote(name: String)=perform("Deleting recording") { connection.request("notes.delete",JSONObject().put("name",name));notes.value=connection.request("notes.list").getJSONArray("notes") }
    suspend fun usb(data: JSONObject) {
        val session=connection.request("usb.status").getInt("session")
        connection.request("usb.input",data.put("session",session))
    }
    fun usbAction(data: JSONObject)=perform("Sending USB input") { usb(data) }
    suspend fun pollGpio() { if(!busy.value && connection.state.value.connected) runCatching { gpio.value=connection.request("gpio.get") } }
    fun gpioSet(data: JSONObject)=perform("Updating GPIO") { gpio.value=connection.request("gpio.set",data) }
    fun gpioBench(data: JSONObject)=perform("GPIO test board") { gpio.value=connection.request("gpio.bench",data) }
    fun gpioSafeOff()=gpioSet(JSONObject().put("action","safe_off"))
    fun gpioScanI2c()=perform("Scanning Grove I2C") { gpio.value=connection.request("gpio.i2c.scan") }
    fun gpioNeoPixel(data: JSONObject)=perform("Updating NeoPixel") { gpio.value=connection.request("gpio.neopixel",data) }
    fun gpioUart(data: JSONObject)=perform("Updating UART") { gpio.value=connection.request("gpio.uart",data) }
    private fun mediaSignature(s: JSONObject): String =
        "${s.optString("state")}|${s.optString("title")}|${s.optString("artist")}|${s.optString("app")}|${s.optString("source")}|${s.optJSONArray("sources")}|${s.optInt("volume")}|${s.optBoolean("muted")}|${s.optBoolean("rich")}"
    private suspend fun pushMediaState(force: Boolean=false) {
        if(!connection.state.value.connected) return
        val snapshot=phoneMedia.refreshState()
        val sig=mediaSignature(snapshot)
        if(!force && sig==lastMediaSignature) return
        runCatching { connection.request("media.state",snapshot);lastMediaSignature=sig }
    }
    fun phoneMediaAction(command: String,source: String="") {
        scope.launch {
            phoneMedia.execute(command,source)
            delay(150)
            pushMediaState(force=true)
        }
    }
    fun saveRelay(url: String,token: String,enabled: Boolean)=perform("Saving phone bridge") {
        HomeRelay.validateAccount(url,token)
        privateStore.put("relay",JSONObject().put("url",url).put("token",token).put("enabled",enabled).toString());configureRelay()
    }
    fun clearRelay()=perform("Disabling phone bridge") { privateStore.remove("relay");connection.request("relay.configure",JSONObject().put("enabled",false));relayMessage.value="Disabled" }
    private suspend fun configureRelay() {
        val account=privateStore.get("relay")?.let(::JSONObject)
        val enabled=account?.optBoolean("enabled")==true
        connection.request("relay.configure",JSONObject().put("enabled",enabled));relayMessage.value=if(enabled) "Ready while connected" else "Disabled"
    }
    private suspend fun handleRelay(event: JSONObject) {
        val account=privateStore.get("relay")?.let(::JSONObject) ?: return
        if(!account.optBoolean("enabled")) return
        val kind=event.optString("kind");val raw=event.optString("payload");val command=runCatching { JSONObject(raw) }.getOrNull() ?: return
        val result=try {
            relayMessage.value="Forwarding request"
            HomeRelay(account.getString("url"),account.getString("token")).perform(kind,raw,event.optInt("age_ms"),status.value.optString("mqtt_device_id"))
        } catch(e: Exception) { JSONObject().put("request",command.optLong("request")).put("success",false).put("state","unknown").put("entity",command.optString("entity")).put("error","Phone bridge failed; verify state before retrying").toString() }
        runCatching { connection.request("relay.reply",JSONObject().put("kind",kind).put("payload",result)) }
        relayMessage.value=if(JSONObject(result).optBoolean("success")) "Request completed" else "Check connection and entity state"
    }
}
fun JSONArray.objects(): List<JSONObject> = (0 until length()).mapNotNull { optJSONObject(it) }
fun JSONArray.strings(): List<String> = (0 until length()).map { getString(it) }
