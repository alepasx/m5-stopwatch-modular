package dev.m5stopwatch.modular
import android.app.Application
import dev.m5stopwatch.modular.data.DeviceRepository
class StopwatchApplication : Application() {
    val repository by lazy { DeviceRepository(this) }
}
