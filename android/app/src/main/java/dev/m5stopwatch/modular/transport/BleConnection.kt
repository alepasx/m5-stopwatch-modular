package dev.m5stopwatch.modular.transport

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.*
import android.bluetooth.le.*
import android.content.*
import android.os.*
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.*
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import org.json.JSONObject
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap

@Suppress("DEPRECATION")
@SuppressLint("MissingPermission")
class BleConnection(private val context: Context) {
    data class Device(val name: String, val address: String)
    data class State(val message: String = "Disconnected", val connected: Boolean = false, val scanning: Boolean = false, val devices: List<Device> = emptyList())
    private val adapter get() = context.getSystemService(BluetoothManager::class.java).adapter
    private val handler = Handler(Looper.getMainLooper())
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val mutableState = MutableStateFlow(State())
    val state: StateFlow<State> = mutableState.asStateFlow()
    private val mutableEvents = MutableSharedFlow<JSONObject>(extraBufferCapacity = 32)
    val events = mutableEvents.asSharedFlow()
    private var gatt: BluetoothGatt? = null
    private var rx: BluetoothGattCharacteristic? = null
    private var tx: BluetoothGattCharacteristic? = null
    private var mouseRx: BluetoothGattCharacteristic? = null
    private val writeLock = Mutex()
    private var writingId: UUID? = null
    private var mtu = 23
    private var nextId = 1
    private val requests = ConcurrentHashMap<Int, CompletableDeferred<JSONObject>>()
    private val requestLock = Mutex()
    private var writeCompletion: CompletableDeferred<Unit>? = null
    private val framer = LineFramer()
    private var selectedAddress: String? = null
    private var reconnect = false
    private var generation=0L
    private var retryCount=0
    private var timeout: Runnable? = null
    private val serviceId = UUID.fromString("75f3a100-9e9a-4b9c-9d73-c85f44e6a001")
    private val rxId = UUID.fromString("75f3a101-9e9a-4b9c-9d73-c85f44e6a001")
    private val txId = UUID.fromString("75f3a102-9e9a-4b9c-9d73-c85f44e6a001")
    private val mouseId = UUID.fromString("75f3a103-9e9a-4b9c-9d73-c85f44e6a001")
    private val cccd = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    private fun update(message: String, ready: Boolean = false) { mutableState.value = mutableState.value.copy(message = message, connected = ready) }
    private val scan = object : ScanCallback() {
        override fun onScanResult(type: Int, result: ScanResult) {
            val address = result.device.address
            val name = result.scanRecord?.deviceName ?: result.device.name ?: "M5 StopWatch"
            if (mutableState.value.devices.none { it.address == address }) mutableState.value = mutableState.value.copy(devices = mutableState.value.devices + Device(name, address))
        }
        override fun onScanFailed(error: Int) { stopScan(); update("Scan failed ($error). Check Bluetooth and permissions.") }
    }
    fun scan() {
        if (adapter == null || !adapter.isEnabled) { update("Enable Bluetooth first"); return }
        stopScan()
        mutableState.value = mutableState.value.copy(devices = emptyList(), scanning = true, message = "Searching for StopWatch…")
        try {
            adapter.bluetoothLeScanner.startScan(listOf(ScanFilter.Builder().setServiceUuid(ParcelUuid(serviceId)).build()), ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), scan)
            handler.postDelayed({ stopScan() }, 15_000)
        } catch (_: SecurityException) { stopScan(); update("Grant nearby-device permissions") }
    }
    fun stopScan() { try { adapter?.bluetoothLeScanner?.stopScan(scan) } catch (_: SecurityException) {} ;mutableState.value = mutableState.value.copy(scanning = false) }
    private val bondReceiver = object : BroadcastReceiver() {
        override fun onReceive(c: Context, intent: Intent) {
            val device = if (Build.VERSION.SDK_INT >= 33) intent.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE, BluetoothDevice::class.java) else @Suppress("DEPRECATION") intent.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE)
            if (device?.address != selectedAddress) return
            when (intent.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, BluetoothDevice.BOND_NONE)) {
                BluetoothDevice.BOND_BONDED -> { update("Discovering secure services…"); gatt?.discoverServices() }
                BluetoothDevice.BOND_NONE -> { reconnect = false; disconnect(); update("Pairing cancelled. Open pairing on the M5 and retry.") }
            }
        }
    }
    init { if (Build.VERSION.SDK_INT >= 33) context.registerReceiver(bondReceiver, IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED), Context.RECEIVER_EXPORTED) else @Suppress("UnspecifiedRegisterReceiverFlag") context.registerReceiver(bondReceiver, IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED)) }
    fun connect(address: String, automatic: Boolean=false) {
        if(!automatic) retryCount=0
        disconnect(stopForeground=false); selectedAddress = address; reconnect = true; stopScan(); update("Connecting…")
        // Keep the existing foreground service through automatic reconnects. Restarting
        // it from a background GATT callback is restricted on Android 12 and newer.
        if(!automatic) context.startForegroundService(Intent(context, ConnectionService::class.java))
        val device = adapter.getRemoteDevice(address)
        gatt = device.connectGatt(context, false, callback, BluetoothDevice.TRANSPORT_LE)
        timeout = Runnable { if (!state.value.connected) { reconnect = false; disconnect(); update("Connection timed out. Check pairing on the M5.") } }.also { handler.postDelayed(it, 45_000) }
    }
    fun disconnect(stopForeground: Boolean=true) {
        generation++;reconnect = false; timeout?.let { handler.removeCallbacks(it) };timeout = null
        gatt?.disconnect();gatt?.close();gatt = null;rx = null;tx = null;mouseRx = null;framer.reset();mtu = 23
        requests.values.forEach { it.completeExceptionally(IllegalStateException("Device disconnected")) };requests.clear()
        writeCompletion?.completeExceptionally(IllegalStateException("Device disconnected"));writeCompletion = null
        update("Disconnected");if(stopForeground) context.stopService(Intent(context, ConnectionService::class.java))
    }
    suspend fun request(op: String, data: JSONObject = JSONObject()): JSONObject = requestLock.withLock {
        check(state.value.connected) { "Connect your StopWatch first" }
        val expectedGeneration = generation
        val id = nextId++; val response = CompletableDeferred<JSONObject>();requests[id] = response
        val bytes = (JSONObject().put("id", id).put("op", op).put("data", data).toString() + "\n").toByteArray(Charsets.UTF_8)
        require(bytes.size <= 12_288) { "Request too large" }
        try {
            withTimeout(20_000) {
                withContext(Dispatchers.Main.immediate + NonCancellable) {
                    try {
                        withTimeout(20_000) {
                            var offset = 0
                            while (offset < bytes.size) {
                                check(generation == expectedGeneration) { "Device connection changed" }
                                val part = bytes.copyOfRange(offset, minOf(bytes.size, offset + minOf(512, mtu - 3)))
                                write(checkNotNull(rx), part, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT, expectedGeneration)
                                offset += part.size
                            }
                        }
                    } catch (e: Exception) {
                        // A partial JSON line cannot be retried on the same link.
                        if (generation == expectedGeneration) disconnect()
                        throw e
                    }
                }
                val reply = response.await()
                check(reply.optBoolean("ok")) { reply.optString("error", "Request failed") }
                reply.optJSONObject("data") ?: JSONObject()
            }
        } finally { requests.remove(id) }
    }
    val supportsPointer: Boolean get() = mouseRx != null

    fun pointerPriority(active: Boolean) {
        gatt?.requestConnectionPriority(if (active) BluetoothGatt.CONNECTION_PRIORITY_HIGH else BluetoothGatt.CONNECTION_PRIORITY_BALANCED)
    }

    suspend fun sendMotion(packet: ByteArray) {
        require(packet.size == 8 && packet[0] == 1.toByte())
        check(state.value.connected) { "Device disconnected" }
        write(checkNotNull(mouseRx) { "Update firmware for the fast pointer channel" }, packet,
            BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE, generation, SystemClock.elapsedRealtime() + 80)
    }

    // Android permits one outstanding GATT write. Pointer packets share this short
    // lock with JSON chunks, but never wait for the JSON request/reply round trip.
    private suspend fun write(characteristic: BluetoothGattCharacteristic, bytes: ByteArray, type: Int, expectedGeneration: Long, deadline: Long = Long.MAX_VALUE) {
        withContext(Dispatchers.Main.immediate) {
            writeLock.withLock {
                check(generation == expectedGeneration) { "Device connection changed" }
                if (SystemClock.elapsedRealtime() > deadline) return@withLock
                val activeGatt = checkNotNull(gatt)
                val written = CompletableDeferred<Unit>()
                writeCompletion = written; writingId = characteristic.uuid
                try {
                    val accepted = if (Build.VERSION.SDK_INT >= 33)
                        activeGatt.writeCharacteristic(characteristic, bytes, type) == BluetoothStatusCodes.SUCCESS
                    else {
                        characteristic.value = bytes; characteristic.writeType = type
                        activeGatt.writeCharacteristic(characteristic)
                    }
                    check(accepted) { "Bluetooth write rejected" }
                    // Finish the local-stack callback even if a screen is closed;
                    // otherwise a late callback could complete a subsequent write.
                    withContext(NonCancellable) {
                        try { withTimeout(6_000) { written.await() } }
                        catch (e: TimeoutCancellationException) { disconnect(); throw e }
                    }
                } finally {
                    if (writeCompletion === written) { writeCompletion = null; writingId = null }
                }
            }
        }
    }

    private fun receive(bytes: ByteArray) {
        try { for (line in framer.accept(bytes)) {
            val json = JSONObject(line)
            if (json.has("event")) mutableEvents.tryEmit(json)
            else requests[json.optInt("id")]?.complete(json)
        } } catch (_: Exception) { disconnect();update("Invalid message from device") }
    }
    private val callback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) { handler.post {
            if (g != gatt) return@post
            if (status == BluetoothGatt.GATT_SUCCESS && newState == BluetoothProfile.STATE_CONNECTED) {
                update("Negotiating connection…")
                if (!g.requestMtu(517)) prepare(g)
            } else {
                val retry = reconnect && retryCount<3;val address = selectedAddress
                disconnect(stopForeground=!retry);update("Connection lost ($status)")
                if (retry && address != null) { retryCount++;val expected=generation;handler.postDelayed({ if(generation==expected) connect(address,true) },3_000L*retryCount) }
            }
        } }
        override fun onMtuChanged(g: BluetoothGatt, size: Int, status: Int) { handler.post { if (g == gatt) { mtu = if (status == 0) size else 23;prepare(g) } } }
        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) { handler.post {
            if (g != gatt) return@post
            if (status != 0) { disconnect();update("Service discovery failed");return@post }
            val service = g.getService(serviceId);rx = service?.getCharacteristic(rxId);tx = service?.getCharacteristic(txId);mouseRx = service?.getCharacteristic(mouseId)
            val notify = tx;val descriptor = notify?.getDescriptor(cccd)
            if (rx == null || notify == null || descriptor == null) { disconnect();update("Incompatible firmware");return@post }
            if(!g.setCharacteristicNotification(notify,true)) {disconnect();update("Could not enable device notifications");return@post}
            if (Build.VERSION.SDK_INT >= 33) g.writeDescriptor(descriptor, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
            else { descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE;@Suppress("DEPRECATION") g.writeDescriptor(descriptor) }
        } }
        override fun onDescriptorWrite(g: BluetoothGatt, descriptor: BluetoothGattDescriptor, status: Int) { handler.post {
            if (g != gatt) return@post
            if (status == 0) { retryCount=0;timeout?.let { handler.removeCallbacks(it) };update("Connected securely", true) }
            else { disconnect();update("Pairing or subscription failed ($status)") }
        } }
        override fun onCharacteristicWrite(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) { handler.post { if (g == gatt && characteristic.uuid == writingId) { if (status == 0) writeCompletion?.complete(Unit) else writeCompletion?.completeExceptionally(IllegalStateException("BLE write failed ($status)")) } } }
        @Deprecated("Legacy callback") override fun onCharacteristicChanged(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic) { @Suppress("DEPRECATION") val bytes = characteristic.value?.clone() ?: return;handler.post { if (g == gatt) receive(bytes) } }
        override fun onCharacteristicChanged(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, value: ByteArray) { handler.post { if (g == gatt) receive(value) } }
    }
    private fun prepare(g: BluetoothGatt) {
        if (g.device.bondState == BluetoothDevice.BOND_NONE) { update("Enter the pairing code shown on the M5");g.device.createBond() }
        else if (g.device.bondState == BluetoothDevice.BOND_BONDED) { update("Discovering services…");g.discoverServices() }
    }
}
