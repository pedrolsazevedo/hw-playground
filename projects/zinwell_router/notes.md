# Zinwell ZWA-G120 Router Hacking — Project Context

## Hardware Confirmed (from PCB photos)

| Component | Part | Notes |
|-----------|------|-------|
| CPU | Realtek RTL8186 @ ~180MHz MIPS | Large QFP, confirmed from PCB |
| RAM | 2× Winbond W981216BH75I | 2× 16Mbit = 4MB total |
| Flash | MX29LV320ABTC-90 (Macronix) | 4MB parallel NOR, TSOP48 |
| Board | Part No. 150041610350 Rev.03 | Zinwell ZWA-G120 / Zplus G120 |
| Firmware string | ital8186v6_1 | Confirms RTL8186 chipset |
| Ethernet MAC | 00:05:9E:80:BE:F7 | Zinwell OUI |
| WLAN MAC | 00:05:9E:80:BE:F8 | |

## UART Header — CONFIRMED PINOUT

6-pin header, populated with pins, located on PCB left edge.

| Pin | Voltage | Function |
|-----|---------|----------|
| 1 | 5.2V | VCC 5V — DO NOT CONNECT |
| 2 | 0V | **GND** ← connect here |
| 3 | 0V | **RX** (router input) ← connect ESP32 TX |
| 4 | 3.25V | **TX** (router output) ← connect ESP32 RX |
| 5 | 3.20V | 3.3V rail — DO NOT CONNECT |
| 6 | 0V | NC |

**Logic level: 3.3V — safe for ESP32 direct connection.**

## ESP32 UART Bridge Sketch

```cpp
// Flash this to ESP32 before connecting to router
void setup() {
  Serial.begin(38400);   // USB to PC
  Serial2.begin(38400, SERIAL_8N1, 16, 17); // GPIO16=RX2, GPIO17=TX2
}

void loop() {
  if (Serial2.available()) Serial.write(Serial2.read());
  if (Serial.available())  Serial2.write(Serial.read());
}
```

**Wiring:**
```
Router Pin 2 (GND) → ESP32 GND
Router Pin 4 (TX)  → ESP32 GPIO16 (RX2)
Router Pin 3 (RX)  → ESP32 GPIO17 (TX2)
```

**Baud rates to try in order:** 38400 → 19200 → 9600 → 115200

## Firmware Extraction Plan

### Step 1 — UART bootloader interrupt

Power cycle router with serial monitor open. Watch for:
```
RealTek LOADER v1.xx
Press any key to stop autoboot...
```
Hit any key to drop into bootloader shell.

### Step 2 — Bootloader commands to try

```
help          # list available commands
printenv      # show environment variables
flinfo        # flash info — confirms partition layout
md 0xBFC00000 # memory dump from flash base address
```

RTL8186 flash is typically mapped at:
```
0xBFC00000  bootloader
0xBFC20000  kernel
0xBFC60000  rootfs (squashfs or cramfs)
0xBFFE0000  config/nvram
```

### Step 3 — Dump flash over serial

If bootloader supports it:
```
dump 0xBFC00000 0x400000   # dump full 4MB
```

Capture raw output from serial monitor, strip non-hex lines, convert to binary:
```bash
# On your PC after capture
python3 << 'PYEOF'
import re, binascii
with open('capture.txt') as f:
    raw = f.read()
# Extract hex words from dump output
hexwords = re.findall(r'[0-9a-fA-F]{8}', raw)
with open('firmware.bin', 'wb') as out:
    for w in hexwords:
        out.write(binascii.unhexlify(w))
print(f"Written {len(hexwords)*4} bytes")
PYEOF
```

### Step 4 — Analyze with binwalk

```bash
# Install
sudo apt install binwalk squashfs-tools

# Identify partitions
binwalk firmware.bin

# Extract everything
binwalk -e firmware.bin
cd _firmware.bin.extracted/

# If squashfs found
unsquashfs squashfs-root.img
ls squashfs-root/

# Hunt for interesting things
strings firmware.bin | grep -i password
strings firmware.bin | grep -i telnet
strings firmware.bin | grep -i backdoor
find squashfs-root/ -name "*.conf" | xargs grep -l pass
```

### Alternative — Physical flash read (if UART dump fails)

The MX29LV320ABTC-90 is a parallel NOR flash (TSOP48).
Requires a TL866II Plus or T48 programmer (~R$150-250).
Desolder chip, read full binary, resolder.

## Power Supply Mod

Replacing barrel jack with pogo pins + USB charger.

**Filter circuit (input → output):**
```
USB 5V → C1(100µF) → D1(1N5819) → L1(ferrite 600Ω@100MHz) → C2(100µF) + C3(100nF) → pogo pins → board
```

**Pogo pin tips:**
- Use 2× parallel pins per rail (5V and GND) to halve resistance
- P75-B1 series, 1A rated
- Board draws ~400-500mA
- Keep wiring short, ≥22 AWG

## Long-term Goal — Doom on RTL8186

### The challenge
- WAD file (even shareware) = 4.2MB > available flash space
- RAM = 4MB total, OS takes ~2MB, leaves ~2MB for engine+WAD
- No display output on board

### Proposed architecture
```
ESP32                          RTL8186 Router
├── SD card (WAD file)    ←→   Requests WAD lumps over UART
├── UART bridge           ←→   Sends rendered frames over UART  
└── SPI display           ←    Receives delta-encoded framebuffer
```

### Rendering strategy
- Resolution: 160×100 (quarter Doom native, each pixel 2×2)
- Color depth: 8-bit palette (Doom's native format, 1 byte/pixel)
- Encoding: delta frames (only changed pixels) as (x, y, color) tuples
- Target baud: 921600 (achievable on RTL8186, ~92KB/s throughput)
- Expected framerate: 3-5fps

### WAD strategy
- Option A: FreeDOOM FREEDM.WAD stripped to ~1.5MB, stored in flash
- Option B: ESP32 SD card serves WAD lumps on demand over UART
- Option B is preferred — router requests lumps, ESP32 responds

### doomgeneric port target
- https://github.com/nicowillis/esp32-doom (reference for MIPS adaptation)
- https://github.com/ozkl/doomgeneric (minimal Doom abstraction layer)
- Need MIPS toolchain: gcc-mips-linux-gnu or buildroot for RTL8186

## Next Steps (in order)

1. **Connect ESP32 UART bridge** → verify serial output at 38400 baud
2. **Interrupt bootloader** → explore available commands
3. **Dump firmware** → save full 4MB binary
4. **Run binwalk** → extract and explore filesystem
5. **Enable telnet** → patch init scripts for persistent shell access
6. **Get display model** → plan ESP32 display driver
7. **Set up MIPS cross-compiler** → start doomgeneric port
8. **Implement WAD server** on ESP32 (SD card → UART on request)
9. **Implement frame receiver** on ESP32 (UART → SPI display)
10. **Run Doom** → profit

## Useful References

- RTL8186 datasheet: search "RTL8186 datasheet filetype:pdf"
- OpenWrt RTL8186 community: https://forum.openwrt.org (search RTL8186)
- doomgeneric: https://github.com/ozkl/doomgeneric
- MIPS toolchain: `sudo apt install gcc-mips-linux-gnu`
- Binwalk docs: https://github.com/ReFirmLabs/binwalk
- FreeDOOM: https://github.com/freedoom/freedoom/releases

## How to Use This Context with Claude CLI

```bash
# Start Claude Code in your project directory
mkdir zinwell-doom && cd zinwell-doom
claude

# Then paste this prompt to get started:
```

**Paste this into Claude Code:**
```
I am reverse engineering a Zinwell ZWA-G120 router with an RTL8186 
MIPS CPU, 4MB RAM, 4MB parallel NOR flash (MX29LV320ABTC-90).
UART is confirmed on a 6-pin header: Pin2=GND, Pin3=RX, Pin4=TX 
at 3.3V logic. I have an ESP32 acting as USB-serial bridge.

Read the full project context from this file and help me with 
the next step:

[paste contents of this file, or save it as context.md and run:]
cat context.md | claude
```

Or load it directly:
```bash
claude --context zinwell_router_context.md
# then just describe what step you're on
```
