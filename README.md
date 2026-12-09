# Smart Authentication System

ESP32-S3 firmware for a keypad-based access demo. It checks a four-character
PIN, indicates the result with an RGB LED, displays prompts on an LCD1602, and
shows accelerometer, gyroscope, and temperature readings from an MPU-6050 after
successful authentication.

## Hardware

| Component | Signal | ESP32-S3 GPIO / Address | Notes |
| --- | --- | --- | --- |
| Shared I2C bus | SDA | GPIO 38 | MPU-6050 and LCD1602 backpack |
| Shared I2C bus | SCL | GPIO 37 | MPU-6050 and LCD1602 backpack |
| MPU-6050 | I2C address | `0x68` | Connect to 3.3 V and common ground |
| LCD1602 + PCF8574 | I2C address | `0x27` | Use logic-level shifting if the backpack pulls the bus up to 5 V |
| RGB LED (common anode) | Red | GPIO 4 | Firmware drives the selected color low |
| RGB LED (common anode) | Green | GPIO 5 | Use a current-limiting resistor |
| RGB LED (common anode) | Blue | GPIO 6 | Use a current-limiting resistor |
| 4x4 keypad | Rows 1-4 | GPIOs 15, 16, 17, 18 | Configured with pull-ups |
| 4x4 keypad | Columns 1-4 | GPIOs 10, 11, 12, 13 | Scanned as outputs |

Join grounds between the ESP32-S3 and peripherals. Check the LCD backpack's
I2C pull-up voltage before connecting it directly to the ESP32-S3; use a
bidirectional level shifter when required by the modules and wiring.

## Firmware

- `main/main.c` coordinates PIN entry, LED feedback, LCD prompts, and sensor
  display.
- `main/io_hal.c` and `main/io_hal.h` initialize and scan the keypad.
- `main/I2C_devices.c` and `main/I2C_devices.h` initialize the shared I2C bus,
  LCD1602, and MPU-6050.
- `main/CMakeLists.txt` registers the application sources with ESP-IDF.

The demo PIN is currently `1234` in `main/main.c`. Change it before using the
firmware for anything beyond a demonstration.

## Build, flash, and monitor

Install ESP-IDF (the project has been built with ESP-IDF v5.2.2) and open a
terminal with the ESP-IDF environment activated. From the project root:

```powershell
idf.py set-target esp32s3
idf.py build
idf.py -p <PORT> flash monitor
```

Replace `<PORT>` with the serial port for the development board. In VS Code,
the Espressif ESP-IDF extension can perform the same build, flash, and monitor
steps.

Generated build files and local `sdkconfig` settings are intentionally not
tracked. `sdkconfig.defaults` selects the ESP32-S3 target for a fresh build.
