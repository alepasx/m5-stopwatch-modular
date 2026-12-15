package dev.m5stopwatch.modular.data
import android.util.Base64
import dev.m5stopwatch.modular.badge.readBytesLimited
import okhttp3.*
import okhttp3.RequestBody.Companion.toRequestBody
import okhttp3.MediaType.Companion.toMediaType
import org.json.JSONObject
import java.security.SecureRandom
import java.security.cert.X509Certificate
import java.util.concurrent.TimeUnit
import javax.net.ssl.*

/** A per-offer client trusting only the certificate received over bonded, encrypted BLE. */
object PinnedTransfer {
    fun exchange(offer: JSONObject,upload: ByteArray?=null): ByteArray {
        require(offer.getBoolean("available"))
        val host=offer.getString("host");require(Regex("(?:[0-9]{1,3}\\.){3}[0-9]{1,3}").matches(host) && host.split('.').all { it.toInt() in 0..255 })
        require(offer.getInt("port")==8443 && Regex("[0-9a-f]{64}").matches(offer.getString("ticket")))
        val expected=Base64.decode(offer.getString("certificate"),Base64.NO_WRAP)
        val trust=object:X509TrustManager {
            override fun getAcceptedIssuers(): Array<X509Certificate> = emptyArray()
            override fun checkClientTrusted(chain: Array<out X509Certificate>?,authType: String?) { throw java.security.cert.CertificateException("Client certificates unsupported") }
            override fun checkServerTrusted(chain: Array<out X509Certificate>?,authType: String?) { if(chain?.size!=1 || !java.security.MessageDigest.isEqual(chain[0].encoded,expected)) throw java.security.cert.CertificateException("Device certificate changed") }
        }
        val tls=SSLContext.getInstance("TLS").apply { init(null,arrayOf(trust),SecureRandom()) }
        val client=OkHttpClient.Builder().sslSocketFactory(tls.socketFactory,trust).hostnameVerifier { hostname,_ -> hostname==host }
            .followRedirects(false).followSslRedirects(false).retryOnConnectionFailure(false).connectTimeout(5,TimeUnit.SECONDS).readTimeout(10,TimeUnit.SECONDS).callTimeout(20,TimeUnit.SECONDS).build()
        val route=if(upload==null) "note" else "badge"
        val request=Request.Builder().url("https://$host:8443/$route").header("Authorization","Bearer "+offer.getString("ticket"))
            .apply { if(upload!=null) post(upload.toRequestBody("application/octet-stream".toMediaType())) }.build()
        return client.newCall(request).execute().use { response -> check(response.code==200) { "Local transfer failed" };requireNotNull(response.body).byteStream().use { it.readBytesLimited(2_000_000) } }
    }
}
