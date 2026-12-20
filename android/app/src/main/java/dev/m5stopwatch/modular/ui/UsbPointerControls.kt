package dev.m5stopwatch.modular.ui

import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.view.WindowManager
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.LifecycleResumeEffect
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import dev.m5stopwatch.modular.data.DeviceRepository
import dev.m5stopwatch.modular.input.GyroPointer
import dev.m5stopwatch.modular.input.UsbPointerSession
import kotlinx.coroutines.launch

@OptIn(ExperimentalLayoutApi::class)
@Composable fun UsbPointerControls(repo: DeviceRepository) {
    val context = LocalContext.current
    val manager = remember(context) { context.getSystemService(SensorManager::class.java) }
    val gyro = remember(manager) { manager?.getDefaultSensor(Sensor.TYPE_GYROSCOPE) }
    val windows = remember(context) { context.getSystemService(WindowManager::class.java) }
    val pointer = remember(repo) { UsbPointerSession(repo.connection) }
    val filter = remember { GyroPointer() }
    val scope = rememberCoroutineScope()
    val connected by repo.connection.state.collectAsStateWithLifecycle()
    val state by pointer.state.collectAsStateWithLifecycle()
    var airMode by rememberSaveable { mutableStateOf(false) }
    var sensitivity by rememberSaveable { mutableFloatStateOf(1f) }
    val currentSensitivity by rememberUpdatedState(sensitivity)
    var remoteGrip by rememberSaveable { mutableStateOf(true) }
    var held by remember { mutableStateOf(false) }
    var resumed by remember { mutableStateOf(false) }
    var sensorError by remember { mutableStateOf(false) }

    LifecycleResumeEffect(connected.connected, pointer) {
        resumed = true
        val job = if (connected.connected) scope.launch { pointer.run() } else null
        onPauseOrDispose {
            resumed = false; held = false; job?.cancel(); pointer.stop(); filter.reset()
        }
    }
    DisposableEffect(airMode, held, resumed, state.ready, gyro, remoteGrip) {
        filter.reset(); pointer.clear()
        val listener = object : SensorEventListener {
            override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit
            override fun onSensorChanged(event: SensorEvent) {
                @Suppress("DEPRECATION") val rotation = windows.defaultDisplay.rotation
                filter.sample(event.timestamp, event.values[0], event.values[1], rotation, currentSensitivity, event.values[2], remoteGrip)?.let {
                    pointer.add(it.first, it.second)
                }
            }
        }
        if (airMode && held && resumed && state.ready && gyro != null)
            sensorError = manager?.registerListener(listener, gyro, 20_000) != true
        onDispose { manager?.unregisterListener(listener); filter.reset(); pointer.clear() }
    }
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        FilterChip(!airMode, { held = false; airMode = false }, { Text("Touchpad") })
        FilterChip(airMode, { held = false; airMode = true }, { Text("Air mouse") }, enabled = gyro != null)
    }
    Text(tr("Sensitivity", "Sensibilità") + ": %.1f×".format(sensitivity))
    Slider(sensitivity, { sensitivity = it }, valueRange = 0.25f..3f)
    if (!state.ready) Text(tr("Open USB Bridge on the M5 and connect it to the PC with a data cable.",
        "Apri Ponte USB sull'M5 e collegalo al PC con un cavo dati."))
    if (gyro == null) Text(tr("This phone has no gyroscope: use the touchpad.",
        "Il telefono non ha il giroscopio: usa il touchpad."))
    if (sensorError) Text(tr("Could not start the gyroscope. Release and try again.",
        "Impossibile avviare il giroscopio. Rilascia e riprova."))

    if (!airMode) {
        Surface(Modifier.fillMaxWidth().height(180.dp).pointerInput(state.ready, sensitivity) {
            detectDragGestures(onDragCancel = { pointer.clear() }) { change, amount ->
                change.consume()
                if (state.ready) pointer.add(amount.x * sensitivity, amount.y * sensitivity)
            }
        }, color = MaterialTheme.colorScheme.surfaceVariant, shape = MaterialTheme.shapes.large) {
            Box(contentAlignment = Alignment.Center) { Text(tr("Drag to move the pointer", "Trascina per muovere il puntatore")) }
        }
    } else {
        Toggle(tr("Remote grip (screen facing up)", "Impugnatura telecomando (schermo verso l'alto)"), remoteGrip,
            { held = false; remoteGrip = it })
        Text(tr("Hold below and aim by rotating your phone. Release to reposition without moving the cursor.",
            "Tieni premuta l'area e punta ruotando il telefono. Rilascia per riposizionarti senza muovere il cursore."))
        Surface(Modifier.fillMaxWidth().height(160.dp).pointerInput(state.ready) {
            detectTapGestures(onPress = {
                if (state.ready) {
                    held = true
                    try { tryAwaitRelease() } finally { held = false }
                }
            })
        }, color = if (held) MaterialTheme.colorScheme.primaryContainer else MaterialTheme.colorScheme.surfaceVariant,
            shape = MaterialTheme.shapes.large) {
            Box(contentAlignment = Alignment.Center) { Text(if (held) tr("Pointing…", "Puntatore attivo…") else
                tr("Hold to point", "Tieni premuto per puntare")) }
        }
        OutlinedButton({ held = false; filter.reset(); pointer.clear() }) {
            Text(tr("Stop / recenter", "Ferma / ricentra"))
        }
    }
}
