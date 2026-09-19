# Android / Wear OS Companion Apps

Companion apps for the [Glass Cockpit](../) project's Galaxy
Watch 4 mode — relays watch motion sensor data to the ESP32 over WiFi/UDP.

```
android/
├── watch_app/wear_os/    ← Wear OS app (runs on the watch)
│   ├── MainActivity.kt
│   └── WatchSensorService.kt
└── phone_app/             ← Android phone relay app
    ├── PhoneMainActivity.kt
    └── PhoneListenerService.kt
```

See [`../README.md`](../README.md#galaxy-watch-4-setup-wifi-version-only)
for the full setup steps and UDP packet format.
