package dev.m5stopwatch.modular.input

import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.abs
import kotlin.math.exp
import kotlin.math.sign

/** Fractional deltas, bounded backlog and expiry: never replay an old gesture. */
class PointerMotion {
    private var x = 0f
    private var y = 0f
    private var lastInput = Long.MIN_VALUE
    fun clear() { x = 0f; y = 0f; lastInput = Long.MIN_VALUE }
    fun add(dx: Float, dy: Float, nowMs: Long) {
        if (!dx.isFinite() || !dy.isFinite()) return
        if (lastInput != Long.MIN_VALUE && nowMs - lastInput > 80) clear()
        x = (x + dx).coerceIn(-254f, 254f); y = (y + dy).coerceIn(-254f, 254f)
        lastInput = nowMs
    }
    fun packet(session: Long, nowMs: Long): ByteArray? {
        require(session in 0..0xffff_ffffL)
        if (lastInput == Long.MIN_VALUE || nowMs - lastInput > 80) { clear(); return null }
        val dx = x.toInt().coerceIn(-127, 127); val dy = y.toInt().coerceIn(-127, 127)
        if (dx == 0 && dy == 0) return null
        x -= dx; y -= dy
        return ByteBuffer.allocate(8).order(ByteOrder.LITTLE_ENDIAN)
            .put(1.toByte()).putInt(session.toInt()).put(dx.toByte()).put(dy.toByte()).put(0.toByte()).array()
    }
}

/** Relative air mouse: calibrated Android gyro rates, not double-integrated position. */
class GyroPointer {
    private var timestamp = 0L
    private var horizontal = 0f
    private var vertical = 0f
    fun reset() { timestamp = 0; horizontal = 0f; vertical = 0f }
    fun sample(ns: Long, wx: Float, wy: Float, rotation: Int, sensitivity: Float, wz: Float = 0f, screenUp: Boolean = false): Pair<Float, Float>? {
        if (ns <= 0 || !wx.isFinite() || !wy.isFinite() || !wz.isFinite() || !sensitivity.isFinite()) { reset(); return null }
        val previous = timestamp; timestamp = ns
        if (previous == 0L || ns <= previous || ns - previous > 100_000_000L) {
            horizontal = 0f; vertical = 0f; return null
        }
        val dt = (ns - previous) / 1_000_000_000f
        val (screenX, screenY) = when (rotation) {
            1 -> -wy to wx
            2 -> -wx to -wy
            3 -> wy to -wx
            else -> wx to wy
        }
        fun quiet(rate: Float) = sign(rate) * (abs(rate) - 0.015f).coerceAtLeast(0f)
        val alpha = 1f - exp(-dt / 0.025f)
        horizontal += alpha * (quiet(if (screenUp) -wz else -screenY) - horizontal)
        vertical += alpha * (quiet(-screenX) - vertical)
        val scale = 900f * sensitivity.coerceIn(0.25f, 3f) * dt
        return horizontal * scale to vertical * scale
    }
}
