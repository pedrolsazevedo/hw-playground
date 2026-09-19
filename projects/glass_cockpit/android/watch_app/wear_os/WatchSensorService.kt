// ============================================================
// Glass Cockpit — Galaxy Watch 4 Wear OS Sensor Service
// ============================================================
// Project: Wear OS app (Android Studio)
// Min SDK: API 30 (Wear OS 3.0)
//
// Add to AndroidManifest.xml:
//   <uses-feature android:name="android.hardware.sensor.accelerometer" />
//   <uses-feature android:name="android.hardware.sensor.gyroscope" />
//   <service android:name=".WatchSensorService" android:exported="true" />
//
// Add to build.gradle (app):
//   implementation "com.google.android.gms:play-services-wearable:18.1.0"
// ============================================================

package com.glasscockpit.watch

import android.app.Service
import android.content.Intent
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.IBinder
import android.util.Log
import com.google.android.gms.wearable.MessageClient
import com.google.android.gms.wearable.NodeClient
import com.google.android.gms.wearable.Wearable

class WatchSensorService : Service(), SensorEventListener {

    private lateinit var sensorManager: SensorManager
    private lateinit var messageClient: MessageClient
    private lateinit var nodeClient: NodeClient

    private var phoneNodeId: String? = null

    // Throttle to ~50Hz (20ms between sends)
    private var lastAccelSend = 0L
    private var lastGyroSend  = 0L
    private val SEND_INTERVAL_MS = 20L

    companion object {
        const val TAG = "GlassCockpit"
        const val MSG_PATH = "/imu_data"
    }

    override fun onCreate() {
        super.onCreate()
        messageClient = Wearable.getMessageClient(this)
        nodeClient    = Wearable.getNodeClient(this)

        sensorManager = getSystemService(SENSOR_SERVICE) as SensorManager

        // Register accelerometer + gyroscope at fastest rate
        sensorManager.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_FASTEST)
        } ?: Log.e(TAG, "No accelerometer found!")

        sensorManager.getDefaultSensor(Sensor.TYPE_GYROSCOPE)?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_FASTEST)
        } ?: Log.e(TAG, "No gyroscope found!")

        // Find paired phone node
        nodeClient.connectedNodes.addOnSuccessListener { nodes ->
            phoneNodeId = nodes.firstOrNull()?.id
            Log.d(TAG, "Connected to phone node: $phoneNodeId")
        }
    }

    override fun onSensorChanged(event: SensorEvent) {
        val now = System.currentTimeMillis()

        val payload: String? = when (event.sensor.type) {
            Sensor.TYPE_ACCELEROMETER -> {
                if (now - lastAccelSend < SEND_INTERVAL_MS) return
                lastAccelSend = now
                // Values in m/s²
                "ACC,${event.values[0]},${event.values[1]},${event.values[2]}"
            }
            Sensor.TYPE_GYROSCOPE -> {
                if (now - lastGyroSend < SEND_INTERVAL_MS) return
                lastGyroSend = now
                // Values in rad/s
                "GYR,${event.values[0]},${event.values[1]},${event.values[2]}"
            }
            else -> null
        }

        payload?.let { sendToPhone(it) }
    }

    private fun sendToPhone(payload: String) {
        val nodeId = phoneNodeId ?: return
        messageClient.sendMessage(nodeId, MSG_PATH, payload.toByteArray())
            .addOnFailureListener { e ->
                Log.e(TAG, "Failed to send message: ${e.message}")
                // Re-fetch node on failure
                nodeClient.connectedNodes.addOnSuccessListener { nodes ->
                    phoneNodeId = nodes.firstOrNull()?.id
                }
            }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) {}

    override fun onDestroy() {
        sensorManager.unregisterListener(this)
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        return START_STICKY
    }
}
