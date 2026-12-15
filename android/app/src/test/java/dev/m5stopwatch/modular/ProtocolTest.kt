package dev.m5stopwatch.modular
import dev.m5stopwatch.modular.transport.LineFramer
import dev.m5stopwatch.modular.relay.HomeRelay
import org.junit.Assert.*
import org.junit.Test

class ProtocolTest {
    @Test fun splitUtf8AndCoalescedMessages() {
        val frame=LineFramer();val message="{\"name\":\"Caffè ☕\"}\n{\"event\":\"notes.changed\"}\n".toByteArray()
        for(split in 1 until message.size) {
            frame.reset();val lines=frame.accept(message.copyOfRange(0,split))+frame.accept(message.copyOfRange(split,message.size))
            assertEquals(listOf("{\"name\":\"Caffè ☕\"}","{\"event\":\"notes.changed\"}"),lines)
        }
    }
    @Test fun bytewisePackets() {
        val frame=LineFramer();val lines="{\"id\":1}\n{\"id\":2}\n".toByteArray().flatMap {frame.accept(byteArrayOf(it))}
        assertEquals(2,lines.size)
    }
    @Test fun rejectsOversizedInputAndCanReset() {
        val frame=LineFramer(8)
        assertThrows(IllegalArgumentException::class.java) {frame.accept("123456789".toByteArray())}
        assertEquals(listOf("{}"),frame.accept("{}\n".toByteArray()))
    }
    @Test fun rejectsEmbeddedNull() {assertThrows(IllegalArgumentException::class.java) {LineFramer().accept(byteArrayOf(123,0,125,10))}}
    @Test fun rejectsMalformedUtf8() {assertThrows(java.nio.charset.CharacterCodingException::class.java) {LineFramer().accept(byteArrayOf(0xc3.toByte(),0x28,10))}}
    @Test fun expiredCommandsNeverReplay() {
        val data="{\"request\":1,\"entity\":\"light.demo\",\"action\":true,\"sent_at\":94}"
        assertThrows(IllegalArgumentException::class.java) {HomeRelay.validateEvent("favorite",data,0,100)}
        assertEquals(1,HomeRelay.validateEvent("favorite",data,0,99).getInt("request"))
        assertThrows(IllegalArgumentException::class.java) {HomeRelay.validateEvent("favorite",data,12000,99)}
    }
    @Test fun bridgeRejectsCredentialBearingUrlAndCleartext() {
        for(url in listOf("http://example.com","https://user:pass@example.com","https://example.com/?token=x","https://example.com/#fragment"))
            assertThrows(IllegalArgumentException::class.java) {HomeRelay.validateAccount(url,"demo-token")}
        HomeRelay.validateAccount("https://example.com/ha","demo-token")
    }
    @Test fun onlyLightsAcceptBrightness() {
        assertThrows(IllegalArgumentException::class.java) {HomeRelay.validateEvent("favorite","{\"request\":1,\"entity\":\"switch.demo\",\"action\":true,\"brightness\":50,\"sent_at\":100}",0,100)}
        HomeRelay.validateEvent("favorite","{\"request\":1,\"entity\":\"light.demo\",\"action\":true,\"brightness\":50,\"sent_at\":100}",0,100)
    }
    @Test fun rejectsUnsupportedMusicAndMalformedPlaylist() {
        for(command in listOf("{\"request\":1,\"command\":\"delete\"}","{\"request\":1,\"command\":\"playlists\",\"offset\":3}","{\"request\":1,\"command\":\"playlist\",\"playlist\":\"https://example.com\"}"))
            assertThrows(IllegalArgumentException::class.java) {HomeRelay.validateEvent("music",command,0,100)}
    }
    @Test fun firmwarePortfolioQrCanBeDecoded() {
        val file=java.io.File("build/firmware-qr.pgm")
        org.junit.Assume.assumeTrue("Generate the firmware QR fixture with tools/verify.py",file.isFile)
        val input=file.inputStream().buffered()
        fun line(): String {val out=java.io.ByteArrayOutputStream();while(true){val b=input.read();if(b==-1 || b==10) return out.toString("US-ASCII");out.write(b)}}
        assertEquals("P5",line());assertEquals("466 466",line());assertEquals("255",line())
        val bytes=input.readBytes();input.close();assertEquals(466*466,bytes.size)
        val source=com.google.zxing.PlanarYUVLuminanceSource(bytes,466,466,0,0,466,466,false)
        val bitmap=com.google.zxing.BinaryBitmap(com.google.zxing.common.HybridBinarizer(source))
        val result=com.google.zxing.MultiFormatReader().decode(bitmap)
        assertEquals("https://example.com/"+"x".repeat(172),result.text)
    }
}
