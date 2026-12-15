package dev.m5stopwatch.modular

import android.Manifest
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.core.content.ContextCompat
import dev.m5stopwatch.modular.ui.CompanionApp

class MainActivity : ComponentActivity() {
    private val repository get()=(application as StopwatchApplication).repository
    private val permissions=registerForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) {
        if(bluetoothPermissions().all { permission -> ContextCompat.checkSelfPermission(this,permission)==PackageManager.PERMISSION_GRANTED }) repository.connection.scan()
        else repository.message.value="Bluetooth permissions are required to find and connect the M5"
    }
    private fun bluetoothPermissions()=if(Build.VERSION.SDK_INT>=31) arrayOf(Manifest.permission.BLUETOOTH_SCAN,Manifest.permission.BLUETOOTH_CONNECT) else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
    private fun scan() {
        val needed=bluetoothPermissions().filter { ContextCompat.checkSelfPermission(this,it)!=PackageManager.PERMISSION_GRANTED }.toMutableList()
        if(Build.VERSION.SDK_INT>=33 && ContextCompat.checkSelfPermission(this,Manifest.permission.POST_NOTIFICATIONS)!=PackageManager.PERMISSION_GRANTED) needed+=Manifest.permission.POST_NOTIFICATIONS
        if(needed.isEmpty()) repository.connection.scan() else permissions.launch(needed.toTypedArray())
    }
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent { CompanionApp(repository,::scan) }
    }
}
