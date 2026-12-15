package dev.m5stopwatch.modular.relay

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.util.Base64
import dev.m5stopwatch.modular.badge.readBytesLimited
import kotlinx.coroutines.*
import kotlinx.coroutines.channels.Channel
import okhttp3.*
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.net.URI
import java.util.UUID
import java.util.concurrent.TimeUnit

class HomeRelay(private val url: String, private val token: String) {
    companion object {
        fun validateAccount(url: String, token: String) {
            val uri=URI(url)
            require(uri.scheme=="https" && !uri.host.isNullOrEmpty() && uri.userInfo==null && uri.query==null && uri.fragment==null && !uri.path.contains("..") && url.length<=256 && token.isNotBlank() && token.length<=2048) { "Enter an HTTPS Home Assistant URL and token" }
        }
        fun validateEvent(kind: String, raw: String, ageMs: Int, now: Long=System.currentTimeMillis()/1000): JSONObject {
            require(kind in listOf("favorite","music","artwork") && raw.toByteArray().size<=2048 && ageMs in 0 until 12_000) { "Expired bridge request" }
            val data=JSONObject(raw);require(data.has("request"))
            when(kind) {
                "favorite" -> { require(Regex("[a-z0-9_]+\\.[a-z0-9_]+").matches(data.getString("entity")) && data.getString("entity").length<=96 && data.get("action") is Boolean)
                    if(data.has("brightness")) require(data.getBoolean("action") && data.getString("entity").startsWith("light.") && data.getInt("brightness") in 0..100)
                }
                "music" -> { val command=data.getString("command");require(command in listOf("refresh","play","pause","next","previous","volume_up","volume_down","mute","source","playlists","playlist"))
                    if(command=="source") require(data.getString("source").toByteArray().size in 1..128)
                    if(command=="playlist") require(Regex("spotify:playlist:[A-Za-z0-9]{22}").matches(data.getString("playlist")))
                    if(command=="playlists") require(data.getInt("offset") in 0..10000 && data.getInt("offset")%8==0)
                }
                "artwork" -> require(data.getString("url").length<=1280)
            }
            val changes=kind=="favorite" && data.getBoolean("action") || kind=="music" && data.getString("command") !in listOf("refresh","playlists")
            if(changes) require(data.has("sent_at") && now-data.getLong("sent_at") in 0..5) { "Stale action; check entity state before retrying" }
            return data
        }
    }
    private val client=OkHttpClient.Builder().connectTimeout(5,TimeUnit.SECONDS).readTimeout(8,TimeUnit.SECONDS).callTimeout(9,TimeUnit.SECONDS).followRedirects(false).followSslRedirects(false).retryOnConnectionFailure(false).build()
    suspend fun perform(kind: String,raw: String,ageMs: Int,device: String): String=withContext(Dispatchers.IO) {
        validateAccount(url,token);val command=validateEvent(kind,raw,ageMs)
        require(Regex("stopwatch_[0-9a-f]{12}").matches(device)) { "Invalid device identity" }
        if(kind=="artwork") return@withContext artwork(command)
        withTimeout(9_000) {
            val frames=Channel<JSONObject>(32)
            val endpoint=url.trimEnd('/')+"/api/websocket"
            val socket=client.newWebSocket(Request.Builder().url(endpoint).build(),object:WebSocketListener() {
                override fun onMessage(ws: WebSocket,text: String) { if(text.toByteArray().size>32*1024) { frames.close(IllegalArgumentException("Oversized bridge response"));ws.cancel() } else runCatching { frames.trySend(JSONObject(text)) } }
                override fun onFailure(ws: WebSocket,t: Throwable,response: Response?) { frames.close(IllegalStateException("Home Assistant connection failed")) }
                override fun onClosed(ws: WebSocket,code: Int,reason: String) { frames.close() }
            })
            fun send(value: JSONObject) { check(socket.send(value.toString())) { "Home Assistant socket closed" } }
            val topic="stopwatch/$device/$kind"
            fun publish(id: Int,target: String,payload: String) = send(JSONObject().put("id",id).put("type","call_service").put("domain","mqtt").put("service","publish").put("service_data",JSONObject().put("topic",target).put("payload",payload).put("qos",0).put("retain",false)))
            try {
                check(frames.receive().getString("type")=="auth_required")
                send(JSONObject().put("type","auth").put("access_token",token));check(frames.receive().getString("type")=="auth_ok") { "Invalid Home Assistant token" }
                send(JSONObject().put("id",1).put("type","subscribe_trigger").put("trigger",JSONObject().put("platform","mqtt").put("topic","$topic/result")))
                val subscribed=frames.receive();check(subscribed.optInt("id")==1 && subscribed.optBoolean("success")) { "MQTT bridge requires appropriate Home Assistant permissions" }
                val probe=JSONObject().put("relay_probe",UUID.randomUUID().toString()).toString()
                val probing=launch { for(id in 2..6) { publish(id,"$topic/result",probe);delay(250) } }
                try {
                    while(true) {
                        val frame=frames.receive();val trigger=frame.optJSONObject("event")?.optJSONObject("variables")?.optJSONObject("trigger")
                        if(trigger?.optString("topic")=="$topic/result" && trigger.optString("payload")==probe) break
                        if(frame.optInt("id") in 2..6 && frame.optString("type")=="result") check(frame.optBoolean("success"))
                    }
                } finally { probing.cancelAndJoin() }
                validateEvent(kind,raw,ageMs)
                publish(7,"$topic/request",raw) // State-changing requests are published once, never retried.
                while(true) {
                    val frame=frames.receive()
                    if(frame.optInt("id")==7 && frame.optString("type")=="result") check(frame.optBoolean("success")) { "Uncertain result; verify entity state" }
                    val trigger=frame.optJSONObject("event")?.optJSONObject("variables")?.optJSONObject("trigger") ?: continue
                    if(trigger.optString("topic")!="$topic/result") continue
                    val payload=trigger.optString("payload");if(payload.toByteArray().size>(if(kind=="favorite")2048 else 4096)) continue
                    val result=runCatching { JSONObject(payload) }.getOrNull() ?: continue
                    if(result.optLong("request",-1)==command.getLong("request") && result.has("success")) return@withTimeout payload
                }
                @Suppress("UNREACHABLE_CODE") error("Unreachable")
            } finally { socket.cancel();frames.close() }
        }
    }
    private fun artwork(command: JSONObject): String {
        val raw=command.getString("url");val source=URI(raw);require(source.userInfo==null && source.fragment==null && !raw.contains('\\'))
        val proxy=source.path.startsWith("/api/media_player_proxy/media_player.") && !source.path.contains("..") && source.query!=null
        val target=if(proxy) url.trimEnd('/')+source.rawPath+"?"+source.rawQuery else raw
        if(!proxy) require(source.scheme=="https" && source.port==-1 && source.host in listOf("i.scdn.co","image-cdn-ak.spotifycdn.com","image-cdn-fa.spotifycdn.com") && source.path.startsWith("/image/"))
        val request=Request.Builder().url(target).apply { if(proxy) header("Authorization","Bearer $token") }.build()
        val bytes=client.newCall(request).execute().use { response -> check(response.isSuccessful);requireNotNull(response.body).byteStream().use { it.readBytesLimited(384*1024) } }
        val options=BitmapFactory.Options().apply { inJustDecodeBounds=true };BitmapFactory.decodeByteArray(bytes,0,bytes.size,options)
        require(options.outWidth in 1..2048 && options.outHeight in 1..2048)
        val original=BitmapFactory.decodeByteArray(bytes,0,bytes.size) ?: error("Invalid image")
        val factor=minOf(188f/original.width,188f/original.height);val thumb=Bitmap.createScaledBitmap(original,maxOf(1,(original.width*factor).toInt()),maxOf(1,(original.height*factor).toInt()),true)
        try { for(quality in listOf(65,45,25,10)) {
            val jpeg=ByteArrayOutputStream().also { thumb.compress(Bitmap.CompressFormat.JPEG,quality,it) }.toByteArray()
            if(jpeg.size<=6000) return JSONObject().put("request",command.getLong("request")).put("success",true).put("jpeg",Base64.encodeToString(jpeg,Base64.NO_WRAP)).toString()
        } } finally { if(thumb!==original) thumb.recycle();original.recycle() }
        error("Artwork cannot fit the BLE limit")
    }
}
