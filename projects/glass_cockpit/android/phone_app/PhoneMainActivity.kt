// ============================================================
// Glass Cockpit — Android Phone Companion App UI
// ============================================================

package com.glasscockpit.phone

import android.content.Intent
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

class PhoneMainActivity : ComponentActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        setContent {
            var isRelaying by remember { mutableStateOf(false) }

            MaterialTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    Column(
                        modifier = Modifier
                            .fillMaxSize()
                            .padding(24.dp),
                        horizontalAlignment = Alignment.CenterHorizontally,
                        verticalArrangement = Arrangement.Center
                    ) {
                        Text(
                            text = "Glass Cockpit",
                            fontSize = 28.sp,
                            style = MaterialTheme.typography.headlineMedium
                        )

                        Spacer(modifier = Modifier.height(8.dp))

                        Text(
                            text = "Phone Relay",
                            fontSize = 16.sp,
                            color = Color.Gray
                        )

                        Spacer(modifier = Modifier.height(32.dp))

                        Card(modifier = Modifier.fillMaxWidth()) {
                            Column(modifier = Modifier.padding(16.dp)) {
                                Text("ESP32 Target", style = MaterialTheme.typography.labelMedium)
                                Text("IP: ${PhoneListenerService.ESP32_IP}")
                                Text("Port: ${PhoneListenerService.ESP32_PORT}")
                                Spacer(modifier = Modifier.height(8.dp))
                                Text("WiFi Network", style = MaterialTheme.typography.labelMedium)
                                Text("Connect phone to: GlassCockpit")
                                Text("Password: cockpit123")
                            }
                        }

                        Spacer(modifier = Modifier.height(24.dp))

                        Text(
                            text = if (isRelaying) "● Relaying sensor data" else "○ Not relaying",
                            color = if (isRelaying) Color(0xFF2E7D32) else Color(0xFFC62828),
                            fontSize = 14.sp
                        )

                        Spacer(modifier = Modifier.height(16.dp))

                        Button(
                            onClick = {
                                val intent = Intent(
                                    this@PhoneMainActivity,
                                    PhoneListenerService::class.java
                                )
                                if (isRelaying) stopService(intent)
                                else startService(intent)
                                isRelaying = !isRelaying
                            },
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(56.dp)
                        ) {
                            Text(
                                text = if (isRelaying) "Stop Relay" else "Start Relay",
                                fontSize = 16.sp
                            )
                        }

                        Spacer(modifier = Modifier.height(16.dp))

                        Text(
                            text = "The watch app must also be running.\nMake sure phone is connected to GlassCockpit WiFi.",
                            fontSize = 12.sp,
                            color = Color.Gray,
                            modifier = Modifier.padding(horizontal = 8.dp)
                        )
                    }
                }
            }
        }
    }
}
