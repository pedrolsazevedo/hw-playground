// ============================================================
// Glass Cockpit — Android Phone Relay Service
// ============================================================
// This service runs on the paired Android phone.
// It receives IMU data from the Galaxy Watch 4 via
// Wearable Data Layer and forwards it to the ESP32 via UDP.
//
// Add to AndroidManifest.xml:
//   <service android:name=".PhoneListenerService"
//     android:exported="true">
//     <intent-filter>
//       <action android:name="com.google.android.gms.wearable.MESSAGE_RECEIVED"/>
//       <data android:scheme="wear" android:host="*" android:pathPrefix="/imu_data"/>
//     </intent-filter>
//   </service>
//
// Add to build.gradle (app):
//   implementation "com.google.android.gms:play-services-wearable:18.1.0"
// ============================================================

package com.glasscockpit.phone

import android.util.Log
import com.google.android.gms.wearable.MessageEvent
import com.google.android.gms.wearable.WearableListenerService
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress

class PhoneListenerService : WearableListenerService() {

    companion object {
        const val TAG = "GlassCockpit-Phone"

        // ESP32 Access Point IP (default when ESP32 is in AP mode)
        const val ESP32_IP   = "192.168.4.1"
        const val ESP32_PORT = 4210

        const val MSG_PATH = "/imu_data"
    }

    private val udpSocket by lazy { DatagramSocket() }

    override fun onMessageReceived(messageEvent: MessageEvent) {
        if (messageEvent.path != MSG_PATH) return

        val payload = String(messageEvent.data)
        Log.v(TAG, "Received from watch: $payload")

        // Forward to ESP32 via UDP on background thread
        Thread {
            try {
                val buf = payload.toByteArray()
                val address = InetAddress.getByName(ESP32_IP)
                val packet = DatagramPacket(buf, buf.size, address, ESP32_PORT)
                udpSocket.send(packet)
            } catch (e: Exception) {
                Log.e(TAG, "UDP send failed: ${e.message}")
            }
        }.start()
    }

    override fun onDestroy() {
        if (!udpSocket.isClosed) udpSocket.close()
        super.onDestroy()
    }
}
