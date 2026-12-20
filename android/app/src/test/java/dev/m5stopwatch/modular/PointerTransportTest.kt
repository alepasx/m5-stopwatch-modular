package dev.m5stopwatch.modular

import android.app.Application
import android.bluetooth.*
import android.os.Build
import android.os.Looper
import androidx.test.core.app.ApplicationProvider
import dev.m5stopwatch.modular.transport.BleConnection
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.test.*
import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config
import org.robolectric.shadows.ShadowBluetoothGatt
import org.robolectric.shadows.ShadowSystemClock
import org.robolectric.util.ReflectionHelpers
import java.time.Duration
import java.util.UUID

@OptIn(ExperimentalCoroutinesApi::class)
@RunWith(RobolectricTestRunner::class)
@Config(sdk = [28, 35])
class PointerTransportTest {
    private class Link {
        val context = ApplicationProvider.getApplicationContext<Application>()
        val connection = BleConnection(context)
        val gatt = ShadowBluetoothGatt.newInstance(context.getSystemService(BluetoothManager::class.java).adapter.getRemoteDevice("00:11:22:33:44:55"))
        val callback = ReflectionHelpers.getField<BluetoothGattCallback>(connection, "callback")
        val rx = BluetoothGattCharacteristic(UUID.fromString("75f3a101-9e9a-4b9c-9d73-c85f44e6a001"), BluetoothGattCharacteristic.PROPERTY_WRITE, BluetoothGattCharacteristic.PERMISSION_WRITE)
        val mouse = BluetoothGattCharacteristic(UUID.fromString("75f3a103-9e9a-4b9c-9d73-c85f44e6a001"), BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE, BluetoothGattCharacteristic.PERMISSION_WRITE)
        val writes = mutableListOf<UUID>()
        val payloads = mutableListOf<ByteArray>()
        init {
            BluetoothGattService(UUID.randomUUID(), BluetoothGattService.SERVICE_TYPE_PRIMARY).apply { addCharacteristic(rx); addCharacteristic(mouse) }
            shadowOf(gatt).setGattCallback(object : BluetoothGattCallback() {
                override fun onCharacteristicWrite(g: BluetoothGatt, c: BluetoothGattCharacteristic, status: Int) { writes += c.uuid; @Suppress("DEPRECATION") payloads += c.value.clone() }
            })
            ReflectionHelpers.setField(connection, "gatt", gatt)
            ReflectionHelpers.setField(connection, "rx", rx)
            ReflectionHelpers.setField(connection, "mouseRx", mouse)
            ReflectionHelpers.setField(connection, "mtu", 517)
            ReflectionHelpers.getField<MutableStateFlow<BleConnection.State>>(connection, "mutableState").value = BleConnection.State(connected = true)
        }
        fun ack(c: BluetoothGattCharacteristic) { callback.onCharacteristicWrite(gatt, c, 0); shadowOf(Looper.getMainLooper()).idle() }
        fun reply(id: Int = 1) {
            val bytes = "{\"id\":$id,\"ok\":true,\"data\":{}}\n".toByteArray()
            if (Build.VERSION.SDK_INT >= 33) callback.onCharacteristicChanged(gatt, rx, bytes)
            else { @Suppress("DEPRECATION") rx.value = bytes; @Suppress("DEPRECATION") callback.onCharacteristicChanged(gatt, rx) }
            shadowOf(Looper.getMainLooper()).idle()
        }
    }
    @Test fun motionSharesGattWriteSlotButDoesNotWaitForJsonReply() = runTest {
        Dispatchers.setMain(StandardTestDispatcher(testScheduler))
        val link = Link()
        try {
            val request = async { link.connection.request("usb.status") }; runCurrent()
            val pointer = launch { link.connection.sendMotion(byteArrayOf(1, 1, 0, 0, 0, 5, -2, 0)) }; runCurrent()
            assertEquals(listOf(link.rx.uuid), link.writes)
            link.ack(link.mouse); runCurrent() // An unrelated callback must not unlock RX.
            assertEquals(1, link.writes.size)
            link.ack(link.rx); runCurrent()
            assertEquals(listOf(link.rx.uuid, link.mouse.uuid), link.writes)
            assertTrue(request.isActive) // JSON reply still outstanding, pointer already written.
            link.ack(link.mouse); runCurrent(); assertTrue(pointer.isCompleted)
            link.reply(); runCurrent(); assertTrue(request.isCompleted)
        } finally { link.connection.disconnect(); Dispatchers.resetMain() }
    }
    @Test fun obsoleteMotionIsDroppedWhileWaitingForGattSlot() = runTest {
        Dispatchers.setMain(StandardTestDispatcher(testScheduler))
        val link = Link()
        try {
            val request = async { link.connection.request("usb.status") }; runCurrent()
            val pointer = launch { link.connection.sendMotion(byteArrayOf(1, 1, 0, 0, 0, 5, 0, 0)) }; runCurrent()
            ShadowSystemClock.advanceBy(Duration.ofMillis(100))
            link.ack(link.rx); runCurrent()
            assertTrue(pointer.isCompleted); assertEquals(listOf(link.rx.uuid), link.writes)
            link.reply(); runCurrent(); assertTrue(request.isCompleted)
        } finally { link.connection.disconnect(); Dispatchers.resetMain() }
    }
    @Test fun cancellingRequestFinishesItsJsonLineBeforeNextRequest() = runTest {
        Dispatchers.setMain(StandardTestDispatcher(testScheduler))
        val link = Link()
        ReflectionHelpers.setField(link.connection, "mtu", 23)
        try {
            val first = launch { link.connection.request("usb.status") }; runCurrent()
            first.cancel()
            var acknowledged = 0
            while (acknowledged < link.writes.size) { acknowledged++; link.ack(link.rx); runCurrent() }
            assertTrue(first.isCompleted); assertFalse(shadowOf(link.gatt).isClosed)
            assertTrue(link.payloads.size > 1)
            assertTrue(link.payloads.flatMap { it.toList() }.toByteArray().toString(Charsets.UTF_8).endsWith("\n"))
            val second = async { link.connection.request("usb.status") }; runCurrent()
            while (acknowledged < link.writes.size) { acknowledged++; link.ack(link.rx); runCurrent() }
            link.reply(2); runCurrent(); assertTrue(second.isCompleted)
        } finally { link.connection.disconnect(); Dispatchers.resetMain() }
    }

}
