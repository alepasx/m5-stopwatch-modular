package dev.m5stopwatch.modular

import dev.m5stopwatch.modular.input.GyroPointer
import dev.m5stopwatch.modular.input.PointerMotion
import org.junit.Assert.*
import org.junit.Test

class PointerMotionTest {
    @Test fun fractionalMotionSurvivesAndPacketMatchesFirmware() {
        val motion = PointerMotion()
        motion.add(0.6f, -0.6f, 10)
        assertNull(motion.packet(0x89abcdefL, 10))
        motion.add(0.6f, -0.6f, 20)
        assertArrayEquals(byteArrayOf(1, 0xef.toByte(), 0xcd.toByte(), 0xab.toByte(), 0x89.toByte(), 1, -1, 0),
            motion.packet(0x89abcdefL, 20))
        assertNull(motion.packet(1, 21))
    }
    @Test fun backlogIsBoundedAndNeverReplaysAfterPause() {
        val motion = PointerMotion()
        repeat(1_000) { motion.add(100f, -100f, 0) }
        repeat(2) {
            val bytes = motion.packet(2, 1)!!
            assertEquals(127.toByte(), bytes[5]); assertEquals((-127).toByte(), bytes[6])
        }
        assertNull(motion.packet(2, 2))
        motion.add(10f, 10f, 3); assertNull(motion.packet(2, 84))
        motion.add(50f, 50f, 100); motion.clear(); assertNull(motion.packet(3, 100))
        motion.add(Float.NaN, 10f, 100); assertNull(motion.packet(3, 100))
    }
    @Test fun staleInputIsDiscardedBeforeNewInputAndSessionsAreUnsigned() {
        val motion = PointerMotion()
        motion.add(100f, 0f, 0); motion.add(1f, 0f, 100)
        assertEquals(1.toByte(), motion.packet(0xffff_ffffL, 100)!![5])
        assertThrows(IllegalArgumentException::class.java) { motion.packet(-1, 100) }
    }
    @Test fun gyroDoesNotMoveAtRestAndStopsAcrossGapsOrReset() {
        val gyro = GyroPointer()
        assertNull(gyro.sample(1_000_000, 0f, 0f, 0, 1f))
        assertEquals(0f to 0f, gyro.sample(21_000_000, 0.01f, -0.01f, 0, 1f))
        assertNull(gyro.sample(500_000_000, 1f, 1f, 0, 1f))
        gyro.reset(); assertNull(gyro.sample(520_000_000, 1f, 1f, 0, 1f))
        assertNull(gyro.sample(540_000_000, Float.NaN, 0f, 0, 1f))
    }
    @Test fun gyroAxesFollowScreenRotationAndSensitivity() {
        fun step(rotation: Int, gain: Float): Pair<Float, Float> {
            val gyro = GyroPointer(); gyro.sample(1_000_000, 0f, 0f, rotation, gain)
            return gyro.sample(21_000_000, 1f, 0f, rotation, gain)!!
        }
        val portrait = step(0, 1f); val landscape = step(1, 1f)
        assertEquals(0f, portrait.first); assertTrue(portrait.second < 0)
        assertTrue(landscape.first < 0); assertEquals(0f, landscape.second)
        assertEquals(-portrait.second, step(2, 1f).second, 0.001f)
        assertEquals(portrait.second * 2f, step(0, 2f).second, 0.001f)
    }
    @Test fun remoteGripUsesYawAboutScreenNormal() {
        val gyro = GyroPointer()
        gyro.sample(1_000_000, 0f, 0f, 0, 1f, 0f, true)
        val delta = gyro.sample(21_000_000, 0f, 0f, 0, 1f, 1f, true)!!
        assertTrue(delta.first < 0); assertEquals(0f, delta.second)
    }

}
