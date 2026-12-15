package dev.m5stopwatch.modular.badge
import android.graphics.*
import android.graphics.drawable.AnimatedImageDrawable
import android.content.ContentResolver
import android.net.Uri
import android.os.Build
import com.google.zxing.BarcodeFormat
import com.google.zxing.EncodeHintType
import com.google.zxing.qrcode.QRCodeWriter
import java.io.ByteArrayOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.security.MessageDigest
import java.util.zip.DeflaterOutputStream
import org.json.JSONObject

object BadgeComposer {
    const val side = 466
    fun profile(name: String, first: String, second: String, url: String, seconds: Int = 20) = JSONObject().put("name", name).put("line1", first).put("line2", second).put("url", url).put("qr_seconds", seconds).put("card", true)
    fun validate(profile: JSONObject) {
        for ((key, limit) in listOf("name" to 48, "line1" to 96, "line2" to 96, "url" to 192)) {
            val text = profile.getString(key)
            require(text.toByteArray(Charsets.UTF_8).size <= limit && text.none { it.code < 32 }) { "$key is too long or contains control characters" }
        }
        require(profile.getString("name").isNotBlank()) { "Enter a name" }
        val uri = java.net.URI(profile.getString("url"))
        require(uri.scheme in listOf("https", "http") && !uri.host.isNullOrBlank() && uri.userInfo == null) { "Enter a valid portfolio URL" }
        require(profile.getInt("qr_seconds") in 5..60)
    }
    fun loadImage(resolver: ContentResolver, uri: Uri): Bitmap {
        val source = ImageDecoder.createSource(resolver, uri)
        return ImageDecoder.decodeBitmap(source) { decoder, info, _ ->
            val factor = minOf(1f, 1024f / maxOf(info.size.width, info.size.height))
            decoder.setTargetSize(maxOf(1, (info.size.width * factor).toInt()), maxOf(1, (info.size.height * factor).toInt()))
            decoder.allocator = ImageDecoder.ALLOCATOR_SOFTWARE
        }
    }
    fun card(profile: JSONObject, image: Bitmap?, accent: Int = Color.rgb(132, 185, 255)): Bitmap {
        validate(profile)
        val bitmap = Bitmap.createBitmap(side, side, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bitmap);canvas.drawColor(Color.rgb(16, 27, 44))
        val paint = Paint(Paint.ANTI_ALIAS_FLAG)
        if (image != null) {
            canvas.save();canvas.clipPath(Path().apply { addCircle(233f, 146f, 71f, Path.Direction.CW) })
            val size = minOf(image.width, image.height);val x = (image.width - size) / 2;val y = (image.height - size) / 2
            canvas.drawBitmap(image, Rect(x, y, x + size, y + size), RectF(162f, 75f, 304f, 217f), paint);canvas.restore()
        } else { paint.color = accent;canvas.drawCircle(233f, 146f, 64f, paint);paint.color = Color.rgb(16,27,44);paint.textAlign = Paint.Align.CENTER;paint.textSize = 52f;paint.typeface = Typeface.DEFAULT_BOLD;canvas.drawText(profile.getString("name").take(1).uppercase(),233f,164f,paint) }
        fun text(value: String, y: Float, size: Float, color: Int, bold: Boolean = false) {
            paint.color=color;paint.typeface=if(bold) Typeface.DEFAULT_BOLD else Typeface.DEFAULT;paint.textAlign=Paint.Align.CENTER;paint.textSize=size
            while(paint.measureText(value)>330 && paint.textSize>12) paint.textSize-=1
            canvas.drawText(value,233f,y,paint)
        }
        text(profile.getString("name"),273f,34f,Color.WHITE,true)
        text(profile.getString("line1"),319f,23f,Color.rgb(190,207,230))
        text(profile.getString("line2"),352f,23f,Color.rgb(190,207,230))
        text("MY PORTFOLIO",401f,17f,accent)
        return bitmap
    }
    fun qr(url: String): Bitmap {
        val matrix=QRCodeWriter().encode(url,BarcodeFormat.QR_CODE,320,320,mapOf(EncodeHintType.MARGIN to 4,EncodeHintType.ERROR_CORRECTION to com.google.zxing.qrcode.decoder.ErrorCorrectionLevel.M))
        return Bitmap.createBitmap(matrix.width,matrix.height,Bitmap.Config.ARGB_8888).apply { for(y in 0 until height) for(x in 0 until width) setPixel(x,y,if(matrix[x,y]) Color.BLACK else Color.WHITE) }
    }
    /** SWB1: full RGB565 frames compressed separately with zlib and a trailing SHA-256. */
    private fun compressed(bitmap: Bitmap): ByteArray {
        require(bitmap.width==side && bitmap.height==side)
        val bytes=ByteArray(side*side*2);val pixels=IntArray(side*side);bitmap.getPixels(pixels,0,side,0,0,side,side)
        for(i in pixels.indices) {val c=pixels[i];val rgb=((Color.red(c) shr 3) shl 11) or ((Color.green(c) shr 2) shl 5) or (Color.blue(c) shr 3);bytes[i*2]=(rgb and 255).toByte();bytes[i*2+1]=(rgb shr 8).toByte()}
        return ByteArrayOutputStream().also {out -> DeflaterOutputStream(out).use {it.write(bytes)}}.toByteArray()
    }
    fun encode(frames: List<Pair<Bitmap,Int>>): ByteArray = pack(frames.map {compressed(it.first) to it.second})
    private fun pack(frames: List<Pair<ByteArray,Int>>): ByteArray {
        require(frames.size in 1..120 && frames.sumOf {it.second}<=15000 && frames.all {it.second in 100..15000})
        val size=16+12*frames.size+frames.sumOf {it.first.size}+32;require(size<=3*1024*1024)
        val buffer=ByteBuffer.allocate(size).order(ByteOrder.LITTLE_ENDIAN)
        buffer.put("SWB1".toByteArray());buffer.putShort(side.toShort());buffer.putShort(side.toShort());buffer.putShort(frames.size.toShort());buffer.putShort(0);buffer.putInt(size)
        var offset=16+12*frames.size
        frames.forEach { (bytes,duration) -> buffer.putInt(offset);buffer.putInt(bytes.size);buffer.putInt(duration);offset+=bytes.size }
        frames.forEach {buffer.put(it.first)}
        buffer.put(MessageDigest.getInstance("SHA-256").digest(buffer.array().copyOfRange(0,size-32)))
        return buffer.array()
    }
    fun gif(resolver: ContentResolver, uri: Uri): ByteArray {
        val movie = resolver.openInputStream(uri).use { stream -> requireNotNull(stream); val bytes=stream.readBytesLimited(8*1024*1024);Movie.decodeByteArray(bytes,0,bytes.size) } ?: error("Unsupported GIF")
        require(movie.width() in 1..2048 && movie.height() in 1..2048)
        val duration=movie.duration().coerceIn(100,15_000);val interval=maxOf(100,(duration+119)/120)
        val frames=mutableListOf<Pair<ByteArray,Int>>()
        for(time in 0 until duration step interval) {
            movie.setTime(time);val bitmap=Bitmap.createBitmap(side,side,Bitmap.Config.ARGB_8888);val canvas=Canvas(bitmap);canvas.drawColor(Color.BLACK)
            val scale=minOf(side.toFloat()/movie.width(),side.toFloat()/movie.height());canvas.translate((side-movie.width()*scale)/2,(side-movie.height()*scale)/2);canvas.scale(scale,scale);movie.draw(canvas,0f,0f)
            val frame=try {compressed(bitmap)} finally {bitmap.recycle()}
            frames+=frame to minOf(interval,duration-time).coerceAtLeast(100)
            require(frames.sumOf {it.first.size}<=3*1024*1024) {"Animation exceeds 3 MiB"}
        }
        while(frames.sumOf {it.second}>15000) frames.removeAt(frames.lastIndex)
        return pack(frames)
    }
}
fun java.io.InputStream.readBytesLimited(limit: Int): ByteArray {
    val out=ByteArrayOutputStream();val buffer=ByteArray(8192)
    while(true) { val n=read(buffer);if(n<0) break;require(out.size()+n<=limit) { "File too large" };out.write(buffer,0,n) }
    return out.toByteArray()
}
