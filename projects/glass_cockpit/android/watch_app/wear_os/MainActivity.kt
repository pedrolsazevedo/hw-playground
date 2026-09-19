// ============================================================
// Glass Cockpit — Galaxy Watch 4 Main Activity
// ============================================================

package com.glasscockpit.watch

import android.content.Intent
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.wear.compose.material.*

class MainActivity : ComponentActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        setContent {
            var isStreaming by remember { mutableStateOf(false) }

            Box(
                modifier = Modifier
                    .fillMaxSize()
                    .background(Color.Black),
                contentAlignment = Alignment.Center
            ) {
                Column(
                    horizontalAlignment = Alignment.CenterHorizontally,
                    verticalArrangement = Arrangement.spacedBy(12.dp)
                ) {
                    Text(
                        text = "Glass Cockpit",
                        color = Color.White,
                        fontSize = 14.sp
                    )

                    Text(
                        text = if (isStreaming) "● STREAMING" else "○ STOPPED",
                        color = if (isStreaming) Color.Green else Color.Red,
                        fontSize = 12.sp
                    )

                    Button(
                        onClick = {
                            if (isStreaming) {
                                stopService(Intent(this@MainActivity, WatchSensorService::class.java))
                            } else {
                                startService(Intent(this@MainActivity, WatchSensorService::class.java))
                            }
                            isStreaming = !isStreaming
                        },
                        colors = ButtonDefaults.buttonColors(
                            backgroundColor = if (isStreaming) Color(0xFF8B0000) else Color(0xFF006400)
                        )
                    ) {
                        Text(
                            text = if (isStreaming) "Stop" else "Start",
                            color = Color.White
                        )
                    }
                }
            }
        }
    }
}
