package dev.m5stopwatch.modular
import org.junit.Test
import org.junit.Assert.*
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
class AndroidCompatibilityTest {
    @Test @Config(sdk=[28]) fun launchesOnAndroid9() {
        val controller=Robolectric.buildActivity(MainActivity::class.java).setup()
        try {assertFalse(controller.get().isFinishing)} finally {controller.pause().stop().destroy()}
    }
    @Test @Config(sdk=[35]) fun launchesOnAndroid15() {
        val controller=Robolectric.buildActivity(MainActivity::class.java).setup()
        try {assertFalse(controller.get().isFinishing)} finally {controller.pause().stop().destroy()}
    }
    @Test @Config(sdk=[28]) fun badgeRgb565FixtureIsCompatibleWithFirmware() {
        val image=android.graphics.Bitmap.createBitmap(466,466,android.graphics.Bitmap.Config.ARGB_8888)
        for(y in 0 until 466) for(x in 0 until 466) image.setPixel(x,y,when { y<233 && x<233 -> android.graphics.Color.RED;y<233 -> android.graphics.Color.GREEN;x<233 -> android.graphics.Color.BLUE;else -> android.graphics.Color.WHITE })
        val bytes=dev.m5stopwatch.modular.badge.BadgeComposer.encode(listOf(image to 1000))
        assertEquals("SWB1",bytes.copyOfRange(0,4).toString(Charsets.US_ASCII))
        assertArrayEquals(java.security.MessageDigest.getInstance("SHA-256").digest(bytes.copyOfRange(0,bytes.size-32)),bytes.copyOfRange(bytes.size-32,bytes.size))
        val output=java.io.File("build/badge-fixture.swb");output.parentFile?.mkdirs();output.writeBytes(bytes)
        image.recycle()
    }
}
