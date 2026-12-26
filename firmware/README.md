# ESP32 Firmware (`firmware/`)

PlatformIO C++17 firmware for the **Peg Perego 6V Thomas the Tank Engine** DeWalt 18V XR & ESP32 conversion.

## Features

- **Zero-delay BTS7960 motor control:** `20 kHz` 10-bit LEDC PWM with coast-on-stop (`R_EN`/`L_EN` disabled at `0%` and E-Stop), configurable soft-start (`250–4000 ms`), soft-stop (`150–3000 ms`), `150 ms` zero-dwell before reversing, and `0 ms` emergency stop.
- **SEN-friendly controls:** `60mm` big dome tap-to-cruise button (`GPIO 32`), ride-on foot pedal switch (`GPIO 18`) with neutral-start interlock, optional physical reverse rocker (`GPIO 19`), and up to 3 physical sound domes (`GPIO 21`, `22`, `4`).
- **Circular-track speed cap & presets:** `HARD_MAX_SPEED_PCT = 75%` ceiling, `calm` (5yo / 15 kg), `track`, and `sibling` (13yo / 40 kg) presets.
- **DFPlayer Mini audio + hard sensory cap:** Checksummed `UART2` protocol (`1kΩ` series resistor on `TX2`), cold-boot `1500 ms` volume sync, pre-play volume enforcement, and `0–30` sensory ceiling (default cap `18`, default volume `14`).
- **DeWalt 18V XR battery telemetry:** `100kΩ + 15kΩ` divider on `ADC1_CH6` (`GPIO 34`), 16-sample trimmed mean + EMA smoothing, 5S discharge curve (`15.5V = 0%` to `20.8V = 100%`), and low-battery hysteresis (`<= 16.20V` on / `>= 16.60V` off).
- **Phone Wi-Fi Web App:** Access Point (`Thomas-Train-Control` / `thomas18v`), `http://192.168.4.1` and `http://thomas.local`, plus NVS `Preferences` persistence.

---

## USB-C Flashing Safety Warning

**ALWAYS disconnect the `VIN` screw-terminal wire (or pop the `5V Buck OUT+` Wago lever) before plugging a USB-C cable into the ESP32.**

Turning off the DeWalt dock switch alone leaves the unpowered 5V buck output, DFPlayer Mini, and speaker connected to the ESP32 `VIN` rail, which can back-feed from USB `VBUS` or prevent USB enumeration.

---

## Flashing to ESP32

Using [PlatformIO CLI](https://platformio.org/install/cli):

```sh
# Build ESP32 firmware
pio run -d firmware -e esp32dev

# Flash over USB-C (with VIN disconnected!)
pio run -d firmware -e esp32dev -t upload

# Optional serial monitor (115200 baud)
pio device monitor -d firmware -b 115200
```

### Optional Local Overrides (`secrets.h`)

Create `firmware/include/secrets.h` (already in `.gitignore`) before building if you want custom credentials or calibration values without modifying tracked files:

```cpp
#pragma once
#define WIFI_AP_SSID "Thomas-Train-Control"
#define WIFI_AP_PASS "your-custom-password"
#define BATT_ADC_CAL_FACTOR 1.00f   // Trim against a multimeter across battery terminals
#define INVERT_MOTOR_POLARITY false // Set true if forward runs backwards
```

---

## microSD Card Audio Setup (`DFPlayer Mini`)

1. Format a microSD card (up to 32 GB) as **FAT32**.
2. Create an `mp3` folder at the root of the card: `/mp3/`.
3. Copy your `.mp3` clips using 4-digit zero-padded filenames:
   - `/mp3/0001.mp3` — Whistle (Sound Dome #1 / UI Whistle)
   - `/mp3/0002.mp3` — Chuff / Steam (Sound Dome #2 / UI Chuff)
   - `/mp3/0003.mp3` — Bell (Sound Dome #3 / UI Bell)
   - `/mp3/0004.mp3` — Theme tune (UI Theme)
   - `/mp3/0005.mp3` — Cheer / Station clip (UI Cheer)

---

## Phone Web UI Quickstart

1. Power Thomas on with the DeWalt dock switch.
2. On your phone, connect to Wi-Fi **`Thomas-Train-Control`** (password: **`thomas18v`**).
3. Open **`http://192.168.4.1`** (or **`http://thomas.local`**) in Safari/Chrome.

---

## Host Unit Tests (No Hardware Required)

```sh
# Direct C++17 host compile & test run
clang++ -std=c++17 -Wall -Wextra -Werror -Ifirmware/include -Ifirmware/lib/train_core \
  firmware/lib/train_core/*.cpp firmware/test/test_train_core/test_main.cpp \
  -o /tmp/train_core_tests && /tmp/train_core_tests

# Or via PlatformIO native environment
pio test -d firmware -e native
```
