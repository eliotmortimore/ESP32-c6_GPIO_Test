# ESP32-C6 DevKitC-1 Development Guide (LLM Context)

This document outlines the critical "Lessons Learned" for developing on the **ESP32-C6 DevKitC-1** using **PlatformIO** and the **Arduino Framework**. It is intended as a context injection for LLMs to avoid common pitfalls regarding platform support, dependencies, and hardware quirks.

## 1. PlatformIO Configuration (Critical)

The standard `platform = espressif32` often lags behind for the C6 (RISC-V) architecture in the Arduino framework. You **MUST** use the `pioarduino` fork to ensure support for Arduino Core 3.x+.

### Recommended `platformio.ini` Template
```ini
[env:esp32-c6-devkitc-1]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/stable/platform-espressif32.zip
board = esp32-c6-devkitc-1
framework = arduino
monitor_speed = 115200

# ----------------------------------------------------------------
# USB / Serial Configuration
# ----------------------------------------------------------------
# Option A: Use Hardware UART (CP210x/CH34x bridge) - RECOMMENDED for stability
# This corresponds to ports like /dev/cu.usbserial-XXXX
build_flags =
    -D ARDUINO_USB_CDC_ON_BOOT=0
    -D ARDUINO_USB_MODE=1

# Option B: Use Native USB (CDC)
# This corresponds to ports like /dev/cu.usbmodem-XXXX
# build_flags =
#    -D ARDUINO_USB_CDC_ON_BOOT=1
#    -D ARDUINO_USB_MODE=1
# ----------------------------------------------------------------

# Libraries
lib_deps =
    adafruit/Adafruit NeoPixel @ ^1.12.0
```

## 2. Environment & Dependencies

When initializing a project for the first time, the `pioarduino` platform might fail due to missing Python packages in the PlatformIO virtual environment.

**Common Errors:**
*   `ModuleNotFoundError: No module named 'littlefs'`
*   `ModuleNotFoundError: No module named 'fatfs'`
*   `ModuleNotFoundError: No module named 'yaml'`

**The Fix:**
You must install these packages into the PlatformIO internal python environment.
```bash
# Locate the PIO python (usually ~/.platformio/penv/bin/python or inside /opt/homebrew...)
# Run these commands:
python -m pip install littlefs-python
python -m pip install fatfs-ng  # NOTE: Install 'fatfs-ng', NOT 'fatfs'
python -m pip install pyyaml
```

## 3. Upload & Monitor Workflow (Port Locking)

The ESP32-C6 (especially on macOS) is prone to **Resource Busy (Errno 16/35)** errors if the Serial Monitor is open during upload.

**The Golden Rule:**
> **ALWAYS close the Serial Monitor/Terminal completely before attempting an upload.**

**Recovery Sequence (If Stuck):**
1.  Close all terminals/monitors.
2.  Unplug the ESP32.
3.  Wait 3 seconds.
4.  Plug it back in.
5.  Run upload command immediately.

## 4. Hardware & GPIO Reference

### Internal Components
*   **RGB LED (NeoPixel):** **GPIO 8**
    *   *Note:* Uses `WS2812` protocol. Requires `Adafruit NeoPixel` library.
    *   *Warning:* GPIO 8 is also a strapping pin (High = SPI Boot). Avoid pulling it LOW during boot.
*   **Internal Temp Sensor:** Available via `temperatureRead()`.

### Safe GPIO Usage
The C6 has limited pins compared to the original ESP32.
*   **Safe Output/Input:** GPIO **0, 1, 4, 5**.
*   **ADC (Analog In):** GPIO **0** (ADC1_CH0).
*   **PWM:** Supported on all GPIOs via `analogWrite` (Arduino 3.x+).
*   **Button Input:** GPIO **5** (Pull-up is safe).

**Pinout Summary:**
*   `GPIO 0`: Safe I/O, Analog Input.
*   `GPIO 1`: Safe I/O.
*   `GPIO 4`: Safe I/O, PWM.
*   `GPIO 5`: Safe I/O, Button (Input Pullup).
*   `GPIO 8`: Internal RGB LED (Strapping Pin).
*   `GPIO 9`: Boot Button (Strapping Pin).
*   `GPIO 12/13`: USB D-/D+ (Avoid if using Native USB).
*   `GPIO 20/21`: UART RX/TX (Avoid if using Hardware Serial).

### Missing Features (vs ESP32-S3)
*   **No Capacitive Touch:** The ESP32-C6 does **not** have hardware touch sensors (`touchRead` will not work).

## 5. Coding Best Practices (Arduino 3.x)

**Serial Output:**
Ensure `monitor_speed` in `platformio.ini` matches `Serial.begin(115200)`.
If you see no output:
1.  Check `ARDUINO_USB_CDC_ON_BOOT` setting.
2.  Try forcing the monitor baud rate: `pio device monitor -b 115200`.

**Blink Example (Internal LED):**
```cpp
#include <Adafruit_NeoPixel.h>
#define RGB_BUILTIN 8
Adafruit_NeoPixel pixel(1, RGB_BUILTIN, NEO_GRB + NEO_KHZ800);

void setup() {
    pixel.begin();
    pixel.setBrightness(50);
}

void loop() {
    pixel.setPixelColor(0, pixel.Color(255, 0, 0)); // Red
    pixel.show();
    delay(1000);
}
```
