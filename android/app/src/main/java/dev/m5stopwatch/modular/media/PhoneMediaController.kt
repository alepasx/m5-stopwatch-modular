package dev.m5stopwatch.modular.media

import android.content.ComponentName
import android.content.Context
import android.content.pm.PackageManager
import android.media.AudioManager
import android.media.MediaMetadata
import android.media.session.MediaController
import android.media.session.MediaSessionManager
import android.media.session.PlaybackState
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.provider.Settings
import android.view.KeyEvent
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.json.JSONArray
import org.json.JSONObject
import java.util.Locale

class PhoneMediaController(private val context: Context) {
    companion object {
        private val knownApps = mapOf(
            "com.spotify.music" to "Spotify",
            "com.spotify.lite" to "Spotify",
            "org.videolan.vlc" to "VLC",
            "com.google.android.youtube" to "YouTube",
            "com.google.android.apps.youtube.music" to "YT Music",
            "com.android.chrome" to "Chrome",
            "org.mozilla.firefox" to "Firefox",
            "com.brave.browser" to "Brave"
        )

        fun friendlyAppName(packageName: String, label: String? = null): String {
            knownApps[packageName]?.let { return it }
            val trimmed = label?.trim().orEmpty()
            if (trimmed.isNotEmpty()) return trimmed.take(24)
            val tail = packageName.substringAfterLast('.').trim()
            if (tail.isEmpty()) return "Phone"
            return tail.replaceFirstChar { if (it.isLowerCase()) it.titlecase(Locale.ROOT) else it.toString() }.take(24)
        }

        fun computePositionMs(
            positionMs: Long,
            lastUpdateElapsedMs: Long,
            nowElapsedMs: Long,
            speed: Float,
            playing: Boolean,
            durationMs: Long
        ): Long {
            val clampedPos = positionMs.coerceAtLeast(0L)
            val updated = if (playing && lastUpdateElapsedMs > 0L && nowElapsedMs >= lastUpdateElapsedMs) {
                val mult = if (speed > 0f && speed <= 4f) speed else 1f
                clampedPos + ((nowElapsedMs - lastUpdateElapsedMs) * mult).toLong()
            } else {
                clampedPos
            }
            return if (durationMs > 0L) updated.coerceIn(0L, durationMs) else 0L
        }
    }

    private val handler = Handler(Looper.getMainLooper())
    private val listenerComponent = ComponentName(context, MediaListenerService::class.java)
    private val audioManager get() = runCatching { context.getSystemService(AudioManager::class.java) }.getOrNull()
    private val sessionManager get() = runCatching { context.getSystemService(MediaSessionManager::class.java) }.getOrNull()
    private val mutableState = MutableStateFlow(JSONObject())
    val state: StateFlow<JSONObject> = mutableState.asStateFlow()

    private var observing = false
    private var listenerRegistered = false
    private var selectedPackage: String? = null
    private val labelToPackage = mutableMapOf<String, String>()
    private val watchedControllers = mutableListOf<Pair<MediaController, MediaController.Callback>>()

    private val sessionsListener = MediaSessionManager.OnActiveSessionsChangedListener { controllers ->
        syncControllerCallbacks(controllers ?: emptyList())
        refreshState()
    }

    init {
        mutableState.value = snapshot()
    }

    fun hasNotificationAccess(): Boolean = runCatching {
        val enabled = Settings.Secure.getString(context.contentResolver, "enabled_notification_listeners") ?: return@runCatching false
        val flattened = listenerComponent.flattenToString()
        val shortName = listenerComponent.flattenToShortString()
        enabled.split(':').any { it == flattened || it == shortName }
    }.getOrDefault(false)

    fun startObserving() {
        observing = true
        if (!listenerRegistered && hasNotificationAccess()) {
            runCatching {
                val manager = sessionManager
                if (manager != null) {
                    manager.addOnActiveSessionsChangedListener(sessionsListener, listenerComponent, handler)
                    syncControllerCallbacks(manager.getActiveSessions(listenerComponent))
                    listenerRegistered = true
                }
            }
        }
        refreshState()
    }

    fun stopObserving() {
        observing = false
        listenerRegistered = false
        runCatching { sessionManager?.removeOnActiveSessionsChangedListener(sessionsListener) }
        clearControllerCallbacks()
    }

    fun refreshState(): JSONObject {
        val next = snapshot()
        mutableState.value = next
        return next
    }

    fun snapshot(): JSONObject {
        val audio = audioManager
        val volumePercent = runCatching {
            if (audio == null) -1 else {
                val max = audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC)
                val cur = audio.getStreamVolume(AudioManager.STREAM_MUSIC)
                if (max > 0) ((cur * 100f) / max).toInt().coerceIn(0, 100) else 0
            }
        }.getOrDefault(-1)
        val muted = runCatching { audio?.isStreamMute(AudioManager.STREAM_MUSIC) ?: false }.getOrDefault(false)
        val rich = hasNotificationAccess()
        val controllers = activeControllers()

        if (!rich) {
            val active = runCatching { audio?.isMusicActive ?: false }.getOrDefault(false)
            return JSONObject()
                .put("state", if (active) "playing" else "idle")
                .put("title", "")
                .put("artist", "")
                .put("app", "")
                .put("source", "")
                .put("sources", JSONArray())
                .put("position_ms", 0)
                .put("duration_ms", 0)
                .put("volume", volumePercent)
                .put("muted", muted)
                .put("rich", false)
                .put("can_play", true)
                .put("can_pause", true)
                .put("can_next", true)
                .put("can_previous", true)
                .put("can_volume", true)
                .put("can_mute", true)
        }

        labelToPackage.clear()
        val sourceLabels = mutableListOf<String>()
        for (controller in controllers) {
            val label = uniqueLabel(appLabel(controller.packageName), sourceLabels)
            if (sourceLabels.size < 12) {
                sourceLabels.add(label)
                labelToPackage[label] = controller.packageName
            }
        }

        val current = chooseController(controllers)
        if (current == null) {
            return JSONObject()
                .put("state", "idle")
                .put("title", "")
                .put("artist", "")
                .put("app", "")
                .put("source", "")
                .put("sources", JSONArray(sourceLabels))
                .put("position_ms", 0)
                .put("duration_ms", 0)
                .put("volume", volumePercent)
                .put("muted", muted)
                .put("rich", true)
                .put("can_play", true)
                .put("can_pause", true)
                .put("can_next", true)
                .put("can_previous", true)
                .put("can_volume", true)
                .put("can_mute", true)
        }

        selectedPackage = current.packageName
        val app = appLabel(current.packageName)
        val source = labelToPackage.entries.firstOrNull { it.value == current.packageName }?.key ?: app
        val playback = current.playbackState
        val metadata = current.metadata
        val stateCode = playback?.state ?: PlaybackState.STATE_NONE
        val playing = stateCode == PlaybackState.STATE_PLAYING || stateCode == PlaybackState.STATE_BUFFERING
        val stateStr = when {
            playing -> "playing"
            stateCode == PlaybackState.STATE_PAUSED || stateCode == PlaybackState.STATE_STOPPED -> "paused"
            else -> "idle"
        }
        val title = firstText(metadata, MediaMetadata.METADATA_KEY_DISPLAY_TITLE, MediaMetadata.METADATA_KEY_TITLE).take(256)
        val artist = firstText(
            metadata,
            MediaMetadata.METADATA_KEY_ARTIST,
            MediaMetadata.METADATA_KEY_ALBUM_ARTIST,
            MediaMetadata.METADATA_KEY_DISPLAY_SUBTITLE
        ).take(256)
        val duration = (metadata?.getLong(MediaMetadata.METADATA_KEY_DURATION) ?: 0L).coerceIn(0L, 604_800_000L)
        val position = if (playback != null) {
            computePositionMs(
                playback.position,
                playback.lastPositionUpdateTime,
                SystemClock.elapsedRealtime(),
                playback.playbackSpeed,
                stateCode == PlaybackState.STATE_PLAYING,
                duration
            )
        } else 0L
        val actions = playback?.actions ?: 0L
        val canPlay = actions == 0L || (actions and (PlaybackState.ACTION_PLAY or PlaybackState.ACTION_PLAY_PAUSE)) != 0L
        val canPause = actions == 0L || (actions and (PlaybackState.ACTION_PAUSE or PlaybackState.ACTION_PLAY_PAUSE)) != 0L
        val canNext = actions == 0L || (actions and PlaybackState.ACTION_SKIP_TO_NEXT) != 0L
        val canPrev = actions == 0L || (actions and PlaybackState.ACTION_SKIP_TO_PREVIOUS) != 0L

        return JSONObject()
            .put("state", stateStr)
            .put("title", title)
            .put("artist", artist)
            .put("app", app.take(64))
            .put("source", source.take(128))
            .put("sources", JSONArray(sourceLabels))
            .put("position_ms", position)
            .put("duration_ms", duration)
            .put("volume", volumePercent)
            .put("muted", muted)
            .put("rich", true)
            .put("can_play", canPlay)
            .put("can_pause", canPause)
            .put("can_next", canNext)
            .put("can_previous", canPrev)
            .put("can_volume", true)
            .put("can_mute", true)
    }

    fun execute(command: String, source: String = ""): JSONObject {
        when (command) {
            "refresh" -> return refreshState()
            "source" -> {
                val pkg = labelToPackage[source]
                if (pkg != null) selectedPackage = pkg
                return refreshState()
            }
            "volume_up" -> {
                runCatching { audioManager?.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_RAISE, 0) }
                return refreshState()
            }
            "volume_down" -> {
                runCatching { audioManager?.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_LOWER, 0) }
                return refreshState()
            }
            "mute" -> {
                runCatching { audioManager?.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_TOGGLE_MUTE, 0) }
                return refreshState()
            }
        }

        val controller = chooseController(activeControllers())
        if (controller != null) {
            val controls = controller.transportControls
            val playing = controller.playbackState?.state == PlaybackState.STATE_PLAYING
            runCatching {
                when (command) {
                    "play" -> controls.play()
                    "pause" -> controls.pause()
                    "toggle" -> if (playing) controls.pause() else controls.play()
                    "next" -> controls.skipToNext()
                    "previous" -> controls.skipToPrevious()
                }
            }
        } else {
            val keyCode = when (command) {
                "play" -> KeyEvent.KEYCODE_MEDIA_PLAY
                "pause" -> KeyEvent.KEYCODE_MEDIA_PAUSE
                "toggle" -> KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE
                "next" -> KeyEvent.KEYCODE_MEDIA_NEXT
                "previous" -> KeyEvent.KEYCODE_MEDIA_PREVIOUS
                else -> 0
            }
            if (keyCode != 0) dispatchMediaKey(keyCode)
        }
        return refreshState()
    }

    private fun dispatchMediaKey(keyCode: Int) {
        val audio = audioManager ?: return
        runCatching {
            audio.dispatchMediaKeyEvent(KeyEvent(KeyEvent.ACTION_DOWN, keyCode))
            audio.dispatchMediaKeyEvent(KeyEvent(KeyEvent.ACTION_UP, keyCode))
        }
    }

    private fun activeControllers(): List<MediaController> = runCatching {
        if (!hasNotificationAccess()) emptyList() else sessionManager?.getActiveSessions(listenerComponent) ?: emptyList()
    }.getOrDefault(emptyList())

    private fun chooseController(controllers: List<MediaController>): MediaController? {
        if (controllers.isEmpty()) return null
        selectedPackage?.let { pkg -> controllers.firstOrNull { it.packageName == pkg }?.let { return it } }
        controllers.firstOrNull { it.playbackState?.state == PlaybackState.STATE_PLAYING }?.let { return it }
        return controllers.firstOrNull()
    }

    private fun syncControllerCallbacks(controllers: List<MediaController>) {
        clearControllerCallbacks()
        for (controller in controllers.take(6)) {
            val callback = object : MediaController.Callback() {
                override fun onPlaybackStateChanged(state: PlaybackState?) { refreshState() }
                override fun onMetadataChanged(metadata: MediaMetadata?) { refreshState() }
                override fun onAudioInfoChanged(info: MediaController.PlaybackInfo) { refreshState() }
            }
            runCatching {
                controller.registerCallback(callback, handler)
                watchedControllers.add(controller to callback)
            }
        }
    }

    private fun clearControllerCallbacks() {
        for ((controller, callback) in watchedControllers) {
            runCatching { controller.unregisterCallback(callback) }
        }
        watchedControllers.clear()
    }

    private fun appLabel(packageName: String): String {
        val pmLabel = runCatching {
            val pm = context.packageManager
            val info = if (Build.VERSION.SDK_INT >= 33) {
                pm.getApplicationInfo(packageName, PackageManager.ApplicationInfoFlags.of(0))
            } else {
                @Suppress("DEPRECATION")
                pm.getApplicationInfo(packageName, 0)
            }
            pm.getApplicationLabel(info).toString()
        }.getOrNull()
        return friendlyAppName(packageName, pmLabel)
    }

    private fun uniqueLabel(base: String, existing: List<String>): String {
        if (base !in existing) return base
        var idx = 2
        while ("$base ($idx)" in existing) idx++
        return "$base ($idx)".take(64)
    }

    private fun firstText(metadata: MediaMetadata?, vararg keys: String): String {
        if (metadata == null) return ""
        for (key in keys) {
            val value = metadata.getString(key)?.trim()
            if (!value.isNullOrEmpty()) return value
        }
        return ""
    }
}
