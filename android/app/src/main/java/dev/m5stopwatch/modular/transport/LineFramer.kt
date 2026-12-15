package dev.m5stopwatch.modular.transport

import java.io.ByteArrayOutputStream
import java.nio.ByteBuffer
import java.nio.charset.CodingErrorAction

/** Notifications can split JSON anywhere, including inside a UTF-8 character. */
class LineFramer(private val limit: Int = 24_576) {
    private val pending = ByteArrayOutputStream()
    fun reset() = pending.reset()
    fun accept(bytes: ByteArray): List<String> {
        val lines = mutableListOf<String>()
        for (byte in bytes) {
            if (byte == 0.toByte() || pending.size() >= limit) {
                reset(); throw IllegalArgumentException("Invalid or oversized BLE message")
            }
            if (byte == 10.toByte()) {
                if (pending.size() == 0) continue
                val decoder = Charsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                lines += decoder.decode(ByteBuffer.wrap(pending.toByteArray())).toString()
                reset()
            } else pending.write(byte.toInt())
        }
        return lines
    }
}
