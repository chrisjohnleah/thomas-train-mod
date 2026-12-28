# 🚂 Peg Perego 6V Thomas the Tank Engine — ESP32 & DeWalt 18V Mod

A parent-built, open-source build log for modernising a **6V Peg Perego Thomas the Tank Engine** ride-on train (circular track edition) into a **smooth, stronger, SEN-friendly IoT ride-on** powered by a **DeWalt 18V XR battery** and an **ESP32**.

Built in the open so other parents and tinkerers can learn from it, copy the parts list, and reuse the firmware.

---

## Why we’re modding it

Stock 6V Peg Perego Thomas trains are fun, but they have a few frustrations:
- **Sluggish under load:** The 6V 4.5Ah SLA battery sags quickly and struggles when carrying extra weight (15 kg child, or occasionally an older 40 kg sibling).
- **Annoying 3-second startup delay:** The stock control board forces a ~3-second whistle/music clip before closing the motor relay — frustrating when a child just wants it to go.
- **Hard-to-hold handlebar button:** Holding a stiff handlebar button continuously isn’t great for young or SEN hands.
- **Tinny speaker & fixed volume:** No way to gently turn down volume or speed for sensory comfort.

---

## What this upgrade adds

- **DeWalt 18V XR Power + Protection:** Quick-swap cordless tool batteries with a 20A inline fuse and a dedicated 30A hardware low-voltage cutoff (set to 15.5V so packs never drain dead).
- **ESP32 Custom Brain + 43A Motor Driver (`BTS7960`):** Completely bypasses the stock 3-second delay and gives smooth software **soft-start** and **soft-stop** ramps (saves the plastic gearbox teeth!) plus forward/reverse.
- **SEN-Friendly Controls:**
  - **Big Green 60mm GO Dome + Big Red 60mm STOP Dome (default):** Tap Green for instant smooth takeoff & hands-free cruise (no 3-second delay, no holding); tap Red for a gentle soft-stop.
  - **Stock handlebar buttons kept & upgraded:** Left Music button (`MEPU0033`) triggers Thomas music (`/mp3/0001.mp3`) through the upgraded speaker with phone volume control; Right GO button (`MEPU0036`) wires in parallel with the Green GO dome for instant go.
  - **Optional ride-on foot pedal:** Wired alongside the domes so you can switch between `Green/Red Domes`, `Tap Toggle`, and `Foot Pedal` modes live from your phone.
- **Upgraded Audio (`DFPlayer Mini` + 3W 4Ω enclosed speakers):** Warmer, clearer sound with custom MP3s on microSD and software volume control (0–30) behind a hard sensory volume cap.
- **Phone Wi-Fi Web App (no app install):**
  - Live **speed/power slider** + circular-track speed cap & rider presets (`calm` 15 kg default, `track`, and `sibling` 40 kg torque mode)
  - Live **volume slider** + hard sensory max cap
  - One-tap **gentle stop / go** and instant **E-Stop** from the sofa
  - **Soundboard** for custom clips & songs
  - Live **DeWalt battery voltage & %**

---

## Project structure

- [`BOM.md`](BOM.md) — Complete parts list (15 solderless Amazon UK items, ~£125 total, with optional items noted)
- [`docs/wiring-plan.md`](docs/wiring-plan.md) — Complete 30-pin ESP-WROOM-32 + screw-terminal wiring table, GPIO rationale, divider math, and USB-C flashing safety rules
- [`docs/manuals/peg-perego-iged1086-manual.pdf`](docs/manuals/peg-perego-iged1086-manual.pdf) — Official Peg Perego `IGED1086` manual (includes factory wiring schematic on Page 4 & exploded parts diagram on Page 5)
- [`firmware/`](firmware/) — Ready-to-flash PlatformIO ESP32 firmware (`esp32dev`), mobile-first Wi-Fi web UI, and host unit tests (`train_core`)
- [`simulator/index.html`](simulator/index.html) — Interactive browser simulator (circular track animation, clickable Green GO / Red STOP domes, handlebar music button, foot pedal, Web Audio synth, and live phone Web UI)
- [`photos/`](photos/) — Teardown photos of our 2006 Peg Perego `IGED1086` (tender bay, 550-class motor & black/white spades, front speaker grille, handlebar & cab roof)

---

## Quickstart (flash & connect)

> **USB-C safety rule:** Before plugging USB-C into the ESP32, **disconnect the `VIN` wire** (or pop open the `5V Buck OUT+` Wago lever). Turning off the DeWalt dock switch alone still leaves the unpowered buck output and DFPlayer tied to USB `VBUS`. See [`docs/wiring-plan.md`](docs/wiring-plan.md) for the full check.

1. **Test & flash with PlatformIO** (see [`firmware/README.md`](firmware/README.md) for full details):
   ```sh
   pio test -d firmware -e native
   pio run -d firmware -e esp32dev -t upload
   ```
2. **Load MP3s onto a FAT32 microSD card (up to 32GB):** Put your clips in `/mp3/` named `/mp3/0001.mp3` (Thomas music for the left handlebar button), `/mp3/0002.mp3` (whistle), `/mp3/0003.mp3` (chuff), etc.
3. **Connect from a phone:** Join the `Thomas-Train-Control` Wi-Fi network (default password `thomas18v`, overridable in `firmware/include/secrets.h`) and open `http://192.168.4.1` or `http://thomas.local`.

---

## Build log & Project Roadmap

### Done & Ready to Flash
- **Architecture & 15-part BOM delivered:** All 15 Amazon UK items have arrived — DeWalt 18V XR dock, 20A blade fuse, 30A 15.5V LVC, 5V 5A buck converter, 30-pin ESP-WROOM-32 USB-C + screw-terminal breakout, BTS7960, DFPlayer Mini, CQRobot 3W 4Ω speakers, 60mm dome buttons, foot pedal, Wagos, Dupont jumpers, and resistor kit (`BOM.md`).
- **Teardown & fit check complete (`photos/`):** Confirmed 2006 Peg Perego **`IGED1086`** with **both battery and 550-class brushed motor inside the red rear tender** (loads of space, zero high-current motor power crossing the hitch), reversible **black/white** push-on motor spades, front under-handlebar speaker grille, and flat black cab roof for the 60mm dome buttons.
- **ESP32 firmware + Wi-Fi web UI + unit tests + browser simulator built (`firmware/`, `simulator/`):** Smooth motor soft-start/soft-stop & reversal dwell, circular-track speed cap & rider presets, `Green/Red Domes` (default) / `Tap Toggle` / `Foot Pedal` modes with neutral-start interlock, DFPlayer protocol with hard sensory volume cap, 5S DeWalt battery monitor, NVS persistence, 24/24 unit tests, and interactive browser simulator all ready.
- **Complete 30-pin wiring table ready (`docs/wiring-plan.md`):** Pin-by-pin GPIO map matching `firmware/include/pins.h`, confirmed `IGED1086` tender-mounted layout, official manual PDF (`docs/manuals/peg-perego-iged1086-manual.pdf`), `100kΩ + 15kΩ` divider math, `1kΩ` DFPlayer RX resistor & speaker rules, and pre-power multimeter checks.

### Bench Prep & Flashing (Parcels Here — Next Up)
- **Multimeter pre-power check:** Verify `3V3`, `GND`, and `VIN` continuity and silkscreen labels between the 30-pin ESP32 and screw-terminal breakout board.
- **USB-C bench flash & dry run (no train needed yet!):** Flash `firmware/` over USB-C (with `VIN` disconnected), connect from a phone to `Thomas-Train-Control`, and bench-test the Green/Red domes, microSD MP3s, and speaker volume cap on the desk.
- **Tender install & hitch loom (when Thomas is off-duty):** Mount DeWalt dock, LVC, buck, BTS7960, ESP32, and DFPlayer inside the red tender; run low-voltage dome/pedal/speaker wires forward to Thomas and do a wheels-off-the-ground direction check.

### Track Test & Tuning
- **Cornering speed cap tuning:** Dial in circular-track speed caps and soft-start/soft-stop ramps under both 15 kg (5yo) and 40 kg (13yo) loads.
- **Motor temperature check:** Confirm the stock 6V motor stays comfortable during normal sessions (especially on the 40 kg `sibling` preset).
- **ADC multimeter calibration:** Check the DeWalt pack with a multimeter and set `BATT_ADC_CAL_FACTOR` in `firmware/include/secrets.h` if the Web UI voltage needs trimming.

---

## Safety notes

- **Always fuse the battery lead** right off the DeWalt dock (start with 20A).
- **Always use a low-voltage cutoff (15.5V)** with DeWalt 18V XR packs — DeWalt puts LVC inside the tool, not the battery.
- **Cap speed for the circular track** (~45–65% duty cycle, hard-capped at 75% in firmware) so Thomas doesn't derail on bends, and use soft-start (~0.8–1.2s) to protect the plastic gearbox.
- **Never plug USB-C in while `VIN` is wired to the 5V buck output** — disconnect `VIN` or pop the `5V Buck OUT+` Wago first.
