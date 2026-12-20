package dev.m5stopwatch.modular.input

import android.os.SystemClock
import dev.m5stopwatch.modular.transport.BleConnection
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow

/** One pump per visible/resumed USB screen. No per-event JSON or coroutine queue. */
class UsbPointerSession(private val connection: BleConnection) {
    data class State(val ready: Boolean = false, val message: String = "")
    private val mutableState = MutableStateFlow(State())
    val state = mutableState.asStateFlow()
    private val motion = PointerMotion()
    private var generation = 0
    private var session: Long? = null
    private var checkedAt = 0L
    fun add(x: Float, y: Float) {
        if (mutableState.value.ready) motion.add(x, y, SystemClock.elapsedRealtime())
    }
    fun clear() = motion.clear()
    fun stop() {
        generation++; session = null; motion.clear(); mutableState.value = State()
        connection.pointerPriority(false)
    }
    suspend fun run(): Unit = coroutineScope {
        val token = ++generation
        connection.pointerPriority(true)
        try {
            launch {
                while (isActive && generation == token) {
                    try {
                        val status = connection.request("usb.status")
                        val next = if (status.optBoolean("ready") && connection.supportsPointer)
                            status.getLong("session") else null
                        if (next != session) motion.clear()
                        session = next; checkedAt = SystemClock.elapsedRealtime()
                        mutableState.value = State(next != null, if (next != null) "" else
                            "Open USB Bridge on the M5 and connect its USB data cable")
                    } catch (e: CancellationException) { throw e }
                    catch (_: Exception) {
                        session = null; motion.clear(); mutableState.value = State(false, "Pointer connection unavailable")
                    }
                    delay(1_000)
                }
            }
            while (isActive && generation == token) {
                val now = SystemClock.elapsedRealtime()
                val current = session
                if (current != null && now - checkedAt <= 1_500) {
                    motion.packet(current, now)?.let { packet ->
                        try { connection.sendMotion(packet) }
                        catch (e: CancellationException) { throw e }
                        catch (_: Exception) { session = null; motion.clear(); mutableState.value = State(false, "Pointer paused; checking connection…") }
                    }
                } else {
                    motion.clear()
                    if (current != null) mutableState.value = State(false, "Checking USB session…")
                }
                delay(16)
            }
        } finally { if (generation == token) stop() }
    }
}
