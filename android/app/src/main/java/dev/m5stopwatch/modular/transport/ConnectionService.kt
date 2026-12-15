package dev.m5stopwatch.modular.transport
import android.app.*
import android.content.Intent
import android.os.IBinder
import androidx.core.app.NotificationCompat
import dev.m5stopwatch.modular.MainActivity
import dev.m5stopwatch.modular.R
class ConnectionService : Service() {
    override fun onCreate() {
        super.onCreate()
        getSystemService(NotificationManager::class.java).createNotificationChannel(NotificationChannel("device", "StopWatch connection", NotificationManager.IMPORTANCE_LOW))
        val open = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE)
        startForeground(1, NotificationCompat.Builder(this, "device").setSmallIcon(R.drawable.ic_watch).setContentTitle("M5 StopWatch").setContentText("Device connection active").setContentIntent(open).setOngoing(true).build())
    }
    override fun onBind(intent: Intent?): IBinder? = null
    override fun onStartCommand(intent: Intent?, flags: Int, id: Int) = START_NOT_STICKY
}
