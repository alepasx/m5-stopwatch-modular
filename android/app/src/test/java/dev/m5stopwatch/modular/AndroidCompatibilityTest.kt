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
    @Test @Config(sdk=[31]) fun automaticReconnectKeepsTheForegroundService() {
        val application=androidx.test.core.app.ApplicationProvider.getApplicationContext<android.app.Application>()
        val connection=dev.m5stopwatch.modular.transport.BleConnection(application)
        val shadow=org.robolectric.Shadows.shadowOf(application)
        connection.connect("00:11:22:33:44:55")
        assertNotNull(shadow.nextStartedService)
        val gatt=org.robolectric.util.ReflectionHelpers.getField<android.bluetooth.BluetoothGatt>(connection,"gatt")
        assertNotNull(gatt)
        val callback=org.robolectric.util.ReflectionHelpers.getField<android.bluetooth.BluetoothGattCallback>(connection,"callback")
        callback.onConnectionStateChange(gatt,0,android.bluetooth.BluetoothProfile.STATE_DISCONNECTED)
        org.robolectric.Shadows.shadowOf(android.os.Looper.getMainLooper()).idle()
        assertNull(shadow.nextStoppedService)
        org.robolectric.Shadows.shadowOf(android.os.Looper.getMainLooper()).idleFor(java.time.Duration.ofSeconds(3))
        assertNull(shadow.nextStartedService)
        connection.disconnect()
        assertNotNull(shadow.nextStoppedService)
    }
}
