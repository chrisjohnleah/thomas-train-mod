# Wiring & Architecture Plan

This wiring plan matches [`firmware/include/pins.h`](../firmware/include/pins.h) and all 15 solderless Amazon UK Prime parts in [`BOM.md`](../BOM.md) (`#1–#15`).

---

## High-level power & signal flow

```text
DeWalt 18V XR Pack
   │
[BOM #1: DeWalt Adapter Dock (built-in switch) + BOM #2: 20A Blade Fuse]
   │
[BOM #3: 30A Hardware Low-Voltage Cutoff (set 15.5V / 1.5V hysteresis)]
   │  (+18V_LVC & GND bus via BOM #13 Wago 221 lever connectors)
   │
   ├──► [BOM #7: BTS7960 43A Motor Driver B+/B–] ──► [Stock Motor M+/M– (stock board bypassed)]
   │
   ├──► [BOM #15: Voltage Divider 100kΩ + 15kΩ] ───► [ESP32 GPIO 34 (D34, ADC1_CH6)]
   │
   └──► [BOM #4: 5V 5A Buck Converter]
           ├──► [ESP32 VIN + GND]  <-- Disconnect VIN wire / Buck OUT+ Wago BEFORE USB-C!
           └──► [BOM #8: DFPlayer Mini VCC + GND] ──► [BOM #9: CQRobot 3W 4Ω Speaker]

Logic & Control Signals (BOM #14 Dupont jumpers, 3.3V logic):
  • ESP32 3V3   ──► BTS7960 VCC (3.3V 74HC244 logic threshold)
  • GPIO 25/26  ──► BTS7960 RPWM / LPWM (20 kHz PWM)
  • GPIO 27/33  ──► BTS7960 R_EN / L_EN (hardware enable; LOW when stopped/E-Stopped)
  • GPIO 17 TX2 ──► [1kΩ resistor] ──► DFPlayer RX (pin 2)
  • GPIO 16 RX2 ◄── DFPlayer TX (pin 3)
  • GPIO 32     ◄── BOM #11: Green 60mm GO Dome (+ stock handlebar GO MEPU0036 in parallel, active-LOW)
  • GPIO 23     ──► BOM #11: Green 60mm GO Dome LED+ (LED– -> GND)
  • GPIO 13     ◄── BOM #11: Red 60mm STOP Dome (NO -> D13, COM -> GND, active-LOW; works in all modes)
  • GPIO 14     ──► BOM #11: Red 60mm STOP Dome LED+ (LED– -> GND)
  • GPIO 18     ◄── BOM #12: Ride-On Foot Pedal Switch (active-LOW to GND)
  • GPIO 19     ◄── BOM #5: Optional Reverse Rocker Switch (active-LOW = Reverse; NC = Forward)
  • GPIO 21     ◄── Stock Left Handlebar Music Button MEPU0033 (2 blue wires -> D21 & GND -> /mp3/0001.mp3)
  • GPIO 22/4   ◄── BOM #11: Optional Sound Domes #2–#3 (Whistle / Chuff, active-LOW to GND; safe if NC)
```

---

## Pre-power silkscreen & multimeter continuity check (mandatory)

Reference kit: **30-pin ESP-WROOM-32 DevKit v1 (USB-C)** + matched **30-pin screw-terminal breakout board** (`BOM.md` #6, `B0H2HZLKYX`).

Some 30-pin ESP32 clones and breakout boards swap `GND` and `VIN` (or shift corner labels) near the bottom corners. **Before applying 5V or 18V power:**

1. Seat the ESP32 module firmly into the screw-terminal breakout board with the USB-C port facing the matching end.
2. Visually check every printed silkscreen label on **both** the ESP32 board and the breakout PCB (`EN` down to `VIN` on the left, `D23` down to `3V3` on the right).
3. Put a multimeter in **continuity / beep mode** and verify 1:1 continuity between the ESP32 pin header and its matching screw terminal for **`3V3`**, both **`GND`** pins, and **`VIN`**, and confirm **no short** between `VIN`/`3V3` and `GND`.
4. Always wire by **verified silkscreen GPIO label**, never by counting holes blind.

---

## Complete 30-Pin ESP-WROOM-32 + Screw-Terminal Pinout

Orientation: looking down at the board from above with the **Wi-Fi PCB antenna at the top** and the **USB-C connector at the bottom**.

### Left Side Header (15 Pins, Antenna → USB-C)

| Pin # | Silkscreen | GPIO / Role | Internal Pull-up | Firmware Constant (`pins.h`) | Connected BOM Part & Wiring Notes |
|---:|---|---|---|---|---|
| 1 | `EN` | Reset (`CHIP_PU`) | External RC | — | **NC** — leave unconnected |
| 2 | `VP` | `GPIO 36` (`ADC1_CH0`, input-only) | **None** | — | **Spare (`ADC1`)** — unconnected |
| 3 | `VN` | `GPIO 39` (`ADC1_CH3`, input-only) | **None** | — | **Spare (`ADC1`)** — unconnected |
| 4 | `D34` | `GPIO 34` (`ADC1_CH6`, input-only) | **None** | `PIN_BATT_ADC` | **100kΩ + 15kΩ Divider Midpoint** (`BOM #15`: 100kΩ to LVC `OUT+`, 15kΩ to `GND`) |
| 5 | `D35` | `GPIO 35` (`ADC1_CH7`, input-only) | **None** | — | **Spare (`ADC1`)** — unconnected |
| 6 | `D32` | `GPIO 32` (`ADC1_CH4`, I/O) | Yes | `PIN_BTN_DOME` | **Green 60mm GO Dome** (`BOM #11`) + optional **Right Handlebar GO (`MEPU0036`)** in parallel (`NO` to `D32`, `COM` to `GND`; active-LOW) |
| 7 | `D33` | `GPIO 33` (`ADC1_CH5`, I/O) | Yes | `PIN_MOTOR_LEN` | **BTS7960 `L_EN`** (`BOM #7`: pin 4, reverse bridge enable, active-HIGH) |
| 8 | `D25` | `GPIO 25` (`DAC1`, I/O) | Yes | `PIN_MOTOR_RPWM` | **BTS7960 `RPWM`** (`BOM #7`: pin 1, forward 20 kHz PWM) |
| 9 | `D26` | `GPIO 26` (`DAC2`, I/O) | Yes | `PIN_MOTOR_LPWM` | **BTS7960 `LPWM`** (`BOM #7`: pin 2, reverse 20 kHz PWM) |
| 10 | `D27` | `GPIO 27` (I/O) | Yes | `PIN_MOTOR_REN` | **BTS7960 `R_EN`** (`BOM #7`: pin 3, forward bridge enable, active-HIGH) |
| 11 | `D14` | `GPIO 14` (I/O, brief PWM at boot) | Yes | `PIN_LED_STOP` | **Red 60mm STOP Dome LED `+`** (`BOM #11`: `LED –` to `GND`; lights solid red while driving) |
| 12 | `D12` | `GPIO 12` (**Strapping `MTDI`**) | Pull-down | — | **DO NOT USE (`NC`)** — pulling `HIGH` at boot latches flash to 1.8V and breaks boot |
| 13 | `D13` | `GPIO 13` (I/O) | Yes | `PIN_BTN_STOP` | **Red 60mm STOP Dome Switch** (`BOM #11`: `NO` to `D13`, `COM` to `GND`; active-LOW gentle stop in all modes) |
| 14 | `GND` | Ground | — | — | **Common `GND`** — tie to 5V Buck `OUT–`, BTS7960 `GND` (pin 8), DFPlayer `GND`, 15kΩ `GND`, switches `GND` |
| 15 | `VIN` | 5V Power Input | — | — | **`+5V` Supply** from **5V 5A Buck `OUT+`** (`BOM #4`) — **disconnect before plugging USB-C!** |

### Right Side Header (15 Pins, Antenna → USB-C)

| Pin # | Silkscreen | GPIO / Role | Internal Pull-up | Firmware Constant (`pins.h`) | Connected BOM Part & Wiring Notes |
|---:|---|---|---|---|---|
| 1 | `D23` | `GPIO 23` (I/O) | Yes | `PIN_LED_DOME` | **Green 60mm GO Dome LED `+`** (`BOM #11`: `LED –` to `GND`; built-in resistor keeps current `<3mA`) |
| 2 | `D22` | `GPIO 22` (I/O) | Yes | `PIN_BTN_SFX2` | **Optional Sound Dome #2** (`BOM #11`: Whistle `/mp3/0002.mp3`, active-LOW to `GND`; safe if `NC`) |
| 3 | `TX0` | `GPIO 1` (`UART0 TX`) | — | — | **Reserved (USB-C)** — USB flashing & serial monitor only (`NC`) |
| 4 | `RX0` | `GPIO 3` (`UART0 RX`) | — | — | **Reserved (USB-C)** — USB flashing & serial monitor only (`NC`) |
| 5 | `D21` | `GPIO 21` (I/O) | Yes | `PIN_BTN_SFX1` | **Left Handlebar Music Button (`MEPU0033`)** — 2 blue wires to `D21` & `GND` (plays Thomas Music `/mp3/0001.mp3`) |
| 6 | `D19` | `GPIO 19` (I/O) | Yes | `PIN_SW_REVERSE` | **Optional Reverse Rocker Switch** (`BOM #5`: active-LOW = Reverse; defaults Forward if `NC`) |
| 7 | `D18` | `GPIO 18` (I/O) | Yes | `PIN_BTN_PEDAL` | **Ride-On Foot Pedal Switch** (`BOM #12`: active-LOW to `GND`) |
| 8 | `D5` | `GPIO 5` (**Strapping**) | Pull-up | — | **Avoid (`NC`)** — boot strapping pin, leave empty |
| 9 | `TX2` | `GPIO 17` (`UART2 TX`) | Yes | `PIN_DFPLAYER_TX` | **→ `1kΩ` resistor (`BOM #15`) → DFPlayer `RX` (pin 2)** (`BOM #8`; 1kΩ kills speaker buzz) |
| 10 | `RX2` | `GPIO 16` (`UART2 RX`) | Yes | `PIN_DFPLAYER_RX` | **← DFPlayer `TX` (pin 3)** direct (`BOM #8`) |
| 11 | `D4` | `GPIO 4` (I/O) | Yes | `PIN_BTN_SFX3` | **Optional Sound Dome #3** (`BOM #11`: Theme/Bell, active-LOW to `GND`; safe if `NC`) |
| 12 | `D2` | `GPIO 2` (**Strapping + Onboard LED**) | Pull-down | `PIN_LED_STATUS` | **Optional Status LED / `NC`** — onboard heartbeat LED (`OUTPUT` only, no external load) |
| 13 | `D15` | `GPIO 15` (**Strapping**) | Pull-up | — | **Avoid (`NC`)** — boot strapping pin, leave empty |
| 14 | `GND` | Ground | — | — | **Common `GND`** — shared ground bus |
| 15 | `3V3` | 3.3V Regulated Output | — | — | **BTS7960 `VCC` (pin 7)** (`BOM #7`; `<5mA`, guarantees 3.3V `74HC244` logic compatibility) |

---

## Why these GPIOs were chosen

1. **No SPI flash pins (`GPIO 6–11`):** On ESP-WROOM-32 modules, `GPIO 6–11` are wired internally to the flash chip (and aren't exposed on this 30-pin header anyway). Never touch them.
2. **No `UART0` (`GPIO 1` / `GPIO 3`):** Kept free exclusively for the USB-C bridge so flashing and serial logs never fight external hardware.
3. **No risky boot strapping pins (`GPIO 0, 5, 12, 15`):**
   - `GPIO 12` (`MTDI`) is **left empty (`NC`)** because any pull-up or residual voltage on it at boot switches the internal flash regulator to 1.8V and prevents booting.
   - `GPIO 5` and `GPIO 15` are avoided (`NC`) so switches or peripherals never interfere with boot strapping levels.
   - `GPIO 2` is reserved solely for the onboard status LED (no external load attached).
4. **Battery divider on `ADC1` (`GPIO 34`) instead of `ADC2`:** The ESP32 Wi-Fi driver locks `ADC2` (`GPIO 0, 2, 4, 12–15, 25–27`), so `analogRead` fails whenever the phone Wi-Fi Access Point is running. `GPIO 34` is on `ADC1` (`ADC1_CH6`), which works cleanly alongside Wi-Fi.
5. **Input-only pins (`GPIO 34, 35, 36, 39`) have no internal pull-up:** Because `GPIO 34` has no internal pull-up or pull-down resistor, it won't skew the `100kΩ + 15kΩ` divider, and firmware never calls `INPUT_PULLUP` on input-only pins.

---

## Module-by-module wiring & safety notes (`BOM #1–#15`)

### 1. DeWalt 18V XR Power, Fuse, LVC & Wago Bus (`BOM #1, #2, #3, #4, #5, #13`)

- **DeWalt Dock (`#1`) → 20A Blade Fuse (`#2`):** Replace the stock 30A fuse in the dock holder with a **20A blade fuse**. Keep the dock's inline switch as the master isolation switch.
- **Low-Voltage Cutoff (`#3`):** Wire the fused dock output into the 30A LVC `IN+` / `IN–`. Configure cutoff to **`15.5V`** with **`1.5V` hysteresis** (re-enables at `17.0V`) so a 5S DeWalt 18V XR pack is never over-discharged.
- **Main 18V Bus via Wago 221 Lever Connectors (`#13`):** Split LVC `OUT+` (`+18V_LVC`) and `OUT–` (`GND`) with 3-way/5-way Wago 221 connectors to feed:
  1. `BTS7960` `B+` / `B–` (`#7`)
  2. `5V 5A Buck Converter` `IN+` / `IN–` (`#4`)
  3. `100kΩ` resistor top leg (`+18V_LVC`) and `15kΩ` resistor bottom leg (`GND`) (`#15`)
- **Common Ground (`GND`):** Tie `LVC OUT–`, `5V Buck OUT–`, `BTS7960 GND`, `DFPlayer GND`, `ESP32 GND`, `15kΩ` low-side leg, and all switch/LED grounds together on the shared `GND` bus.
- **Optional dash rocker (`#5`):** Can be wired as a physical reverse toggle on `GPIO 19` (`PIN_SW_REVERSE` → `GND`), or left out (firmware defaults to Forward when `GPIO 19` is `NC`).

### 2. Battery Voltage Divider (`BOM #15`: `100kΩ + 15kΩ`)

- Wire **`100kΩ` (`R1`)** from `+18V_LVC` to **`GPIO 34` (`D34`)**, and **`15kΩ` (`R2`)** from **`GPIO 34` (`D34`)** to **`GND`**.
- **Divider math:**
  $$V_{\text{ADC}} = V_{\text{batt}} \times \frac{15\,\text{k}\Omega}{100\,\text{k}\Omega + 15\,\text{k}\Omega} = V_{\text{batt}} \times \frac{15}{115} \approx \frac{V_{\text{batt}}}{7.6667}$$
  - At a freshly charged 5S DeWalt pack (`21.0V`): $V_{\text{ADC}} = 21.0 \times \frac{15}{115} = \mathbf{2.739\,\text{V}}$ — safely below the ESP32 `3.3V` pin ceiling.
  - Firmware sets `ADC_11db` attenuation on `GPIO 34` and reads factory-calibrated millivolts via `analogReadMilliVolts()`.
- **Multimeter calibration (`BATT_ADC_CAL_FACTOR`):** Measure the real battery voltage across the dock/LVC terminals with a multimeter, compare against the reading in the Web UI, and if needed set `BATT_ADC_CAL_FACTOR` (e.g. `1.015f`) in `firmware/include/secrets.h` (default `1.0f` in `firmware/include/config.h`).

### 3. BTS7960 Motor Driver & Stock Board Bypass (`BOM #7`)

- **Power `BTS7960 VCC` (pin 7) from ESP32 `3V3` (NOT 5V):** The BTS7960 uses a `74HC244` input buffer whose logic-HIGH threshold is ~$0.7 \times V_{CC}$. Powering `VCC` from ESP32 `3V3` (`<5 mA` draw) sets the threshold around `2.3V`, guaranteeing reliable `3.3V` PWM and enable switching from `GPIO 25/26/27/33`.
- **Logic connections (`BOM #14` Dupont jumpers):**
  - `BTS7960 RPWM` (pin 1) ← `GPIO 25` (`D25`)
  - `BTS7960 LPWM` (pin 2) ← `GPIO 26` (`D26`)
  - `BTS7960 R_EN` (pin 3) ← `GPIO 27` (`D27`)
  - `BTS7960 L_EN` (pin 4) ← `GPIO 33` (`D33`)
  - `BTS7960 VCC` (pin 7) ← `ESP32 3V3`
  - `BTS7960 GND` (pin 8) ← `Common GND`
  - `BTS7960 R_IS` / `L_IS` (pins 5–6) — leave unconnected (`NC`).
- **Stock Peg Perego board bypass (`IGED1086` tender):** On this 2006 `IGED1086` Thomas, both the 6V battery and the 550-class brushed motor live right next to each other inside the **red rear tender** (see `photos/02-tender-interior-overview.jpg` and `photos/04-motor-wires-black-white.jpg`). Unplug the two push-on spade terminals from the motor (**black** right-angle spade and **white** straight spade) and connect **`BTS7960 M+` / `M–`** directly to those two motor tabs (completely reversible, zero high-current motor power crossing the hitch, and eliminates the stock 3-second startup delay).
- **Direction check:** During wheels-off-the-ground testing, if Forward runs Thomas backwards, swap `M+` and `M–` on the BTS7960 screw terminals (or flip `INVERT_MOTOR_POLARITY` in `firmware/include/config.h`).

### 4. DFPlayer Mini & CQRobot 3W 4Ω Speakers (`BOM #8, #9, #10, #15`)

- **Power from `5V 5A Buck OUT+` (NOT ESP32 `3V3` or `VIN`):** Wire `DFPlayer VCC` (pin 1) directly to `5V Buck OUT+` via a Wago 221 connector, and `DFPlayer GND` (pin 7 and/or pin 10) to `Common GND`. Speaker bass/whistle peaks draw several hundred milliamps; feeding DFPlayer from the 5V 5A buck prevents brownouts and Wi-Fi resets on the ESP32.
- **`1kΩ` serial resistor (`BOM #15`):** Put a **`1kΩ` resistor in series** between **`ESP32 GPIO 17 (TX2)`** and **`DFPlayer RX` (pin 2)**. This eliminates digital serial buzz/hiss in the speaker and protects the 3.3V-to-5V UART line. Connect `DFPlayer TX` (pin 3) directly to `ESP32 GPIO 16 (RX2)`.
- **Speaker pair impedance rule (`BOM #9`):** The CQRobot kit ships as a **pair** of `3W 4Ω` enclosed speakers (`SPK_1` pin 6 & `SPK_2` pin 8 on DFPlayer):
  - Wire **one** `4Ω` speaker (`SPK_1` & `SPK_2`), **OR**
  - Wire **both** speakers in **series** (`SPK_1 → Speaker A+`, `Speaker A– → Speaker B+`, `Speaker B– → SPK_2`) for an **`8Ω`** load.
  - **NEVER wire the two `4Ω` speakers in parallel (`2Ω`)** — that overloads and overheats the DFPlayer onboard amplifier.
- **microSD card (`BOM #10`):** Format up to `32GB` as **`FAT32`** and place tracks in `/mp3/0001.mp3`, `/mp3/0002.mp3`, etc.

### 5. Green GO + Red STOP 60mm Domes, Handlebar Buttons & Foot Pedal (`BOM #11, #12`)

- **Green 60mm GO Dome (`GPIO 32` + `GPIO 23`) + Right Handlebar GO (`MEPU0036`):** Wire the Green dome microswitch `NO` to `D32` (`GPIO 32`) and `COM` to `GND`. Optionally wire the stock right handlebar GO button (`MEPU0036`, 2 red wires) in parallel to `D32` and `GND` so either button gives instant smooth GO with zero 3-second delay. Wire Green dome `LED+` to `D23` (`GPIO 23`) and `LED–` to `GND`.
- **Red 60mm STOP Dome (`GPIO 13` + `GPIO 14`):** Wire the Red dome microswitch `NO` to `D13` (`GPIO 13`) and `COM` to `GND`. Wire Red dome `LED+` to `D14` (`GPIO 14`) and `LED–` to `GND`. In the default **Green/Red Domes** mode, Green GO smoothly starts cruising (pressing Green again keeps cruising) and Red STOP smoothly ramps to a halt (and Red STOP always wins if pressed in any mode).
- **Left Handlebar Music Button (`MEPU0033` → `GPIO 21`):** Unplug the 2 blue wires of `MEPU0033` from the old `MEVA0024` board and wire them to `D21` (`GPIO 21`) and `GND`. Pressing her familiar left handlebar music button plays `/mp3/0001.mp3` (Thomas music/theme) through the upgraded 3W speaker behind your phone volume slider & sensory cap.
- **60mm Dome LED 3.3V note (`B0BHYQL8DV`):** These arcade buttons include a built-in resistor sized for 12V. Driving `LED+` directly from `GPIO 23` / `GPIO 14` at `3.3V` is completely safe (`<3 mA` pin current). **Red and yellow domes** are clearly visible indoors at 3.3V; **blue, green, and white domes** (`Vf ~3.0V`) will look noticeably dimmer at 3.3V. Leave as-is if using red/yellow or dim sensory lighting; if you want a bright green/blue/white dome later, either swap the internal resistor inside the lamp holder for ~`100Ω–220Ω` or switch 5V through a small NPN transistor/MOSFET.
- **Foot Pedal (`GPIO 18`) & Optional Sound Domes (`GPIO 22, 4`):** Wire each switch between its GPIO and `GND` (all use internal `INPUT_PULLUP`, active-LOW). Unconnected optional inputs stay cleanly `HIGH` and do nothing.

---

## ⚠️ STRICT USB-C FLASHING SAFETY RULE

**NEVER plug a USB-C cable into the ESP32 while `VIN` is connected to the 5V Buck Converter `OUT+`!**

Turning off the DeWalt dock switch alone is **not** enough: the unpowered 5V buck output, DFPlayer Mini, and speaker remain connected to the `VIN` rail and can back-feed from USB `VBUS` or drag down USB enumeration and damage your computer's USB port or the board's protection diode.

**Before plugging USB-C into a laptop/PC for flashing or Serial Monitor:**
1. Turn **OFF** the DeWalt dock switch (and remove the DeWalt battery pack).
2. **Disconnect the `VIN` screw-terminal wire** on the ESP32 breakout board **OR pop open the `5V Buck OUT+` Wago 221 lever** supplying `VIN`.
3. Flash over USB-C, unplug USB-C, then reconnect `VIN` / close the Wago before powering up from the battery.

---

## Confirmed Physical Layout & Official `IGED1086` Reference (`June 2006`)

Official Peg Perego manual saved in [`docs/manuals/peg-perego-iged1086-manual.pdf`](manuals/peg-perego-iged1086-manual.pdf) (includes the **factory wiring schematic on Page 4** and **exploded parts diagram on Page 5**).

### Official Stock Harness (`MEIE0041`, Page 4) vs Mod Split
- **Single drive motor + gearbox (`SAGI9963JKTBN`, motor `SAGI9992`, 6V 60W):** Lives inside the **red rear tender** (`ASGI0168RN`) right next to the 6V battery (`IAKB0016`), wired with **`w` (white)** and **`bk` (black)** push-on spades. There is **no** motor in the front blue locomotive (`ASGI0170NLS`).
- **Stock front control/sound board (`MEVA0024`):** Lives up front in Thomas, fed by the 4-wire `MEIE0041` harness across the hitch (`r` red/orange + `b` blue via `MEDI0005` thermal breaker going forward; `w` white + `bk` black returning to the tender motor). Connects to:
  - `MEPU0036` (20A Go handlebar button, `r` wires)
  - `MEPU0033` (2A Music handlebar button, `b` wires)
  - `LAMP` (front headlight bulb, `bk` wires)
  - `LOUDSPEAKER` (front under-handlebar speaker, `y` wires)

Teardown photos in [`photos/`](../photos/) confirmed a super clean two-zone mod split:

- **Inside the red rear tender (all high-current power & brains):**
  - DeWalt 18V XR pack + dock (`#1`), 20A fuse (`#2`), 30A LVC (`#3`), 5V 5A buck (`#4`), BTS7960 (`#7`), ESP32 + screw breakout (`#6`), and DFPlayer Mini (`#8`).
  - Motor is a **550-class brushed can** (`~36mm` diameter, stepped flux ring) mounted to the white plastic gearbox right next to the battery bay — `BTS7960 M+ / M–` sits ~10 cm from the motor terminals (**black** right-angle spade & **white** straight spade).
- **Across the hitch into the Thomas locomotive (thin low-voltage wires only):**
  - **60mm Big Dome GO/STOP button (`#11`):** Flat black cab roof right above the handlebar (`photos/06-handlebar-buttons-cab-roof.jpg`) is an ideal, easy-reach mounting surface.
  - **Optional stock handlebar buttons:** The two red handlebar buttons (Train+Arrow and Music notes) can also be repurposed as active-LOW ESP32 triggers if desired.
  - **Ride-on foot pedal (`#12`):** Mounted on the footrest.
  - **Speaker (`#9`):** Round front speaker grille right under the handlebar (single Phillips screw, `photos/05-front-speaker-grille.jpg`) — or mount inside the tender if you prefer fewer wires across the hitch.

---

## Pre-wiring checks & photo checklist (`photos/`)

- [x] **Model & battery bay clearance (`IGED1086`):** Confirmed generous space inside the red rear tender once the 6V SLA brick is removed (`photos/01-model-label-iged1086.jpg`, `photos/02-tender-interior-overview.jpg`, `photos/08-tender-rear-battery-bay.jpg`).
- [x] **Motor & gearbox check:** Confirmed **550-class brushed motor** (`~36mm` can with stepped flux ring) in the white Peg Perego tender gearbox (`photos/03-motor-gearbox-closeup.jpg`).
- [x] **Motor wire colours:** Confirmed push-on spade terminals: **black** (right-angle spade) and **white** (straight spade) (`photos/04-motor-wires-black-white.jpg`).
- [x] **Speaker mount & handlebar layout:** Confirmed front under-handlebar circular speaker grille (1 screw), dual red handlebar buttons, and flat black cab roof (`photos/05-front-speaker-grille.jpg`, `photos/06-handlebar-buttons-cab-roof.jpg`, `photos/07-thomas-and-tender-on-track.jpg`).
- [ ] **Continuity check (`BOM #6`):** Multimeter continuity confirmed for `3V3`, both `GND` pins, and `VIN` between the ESP32 DevKit pins and the screw-terminal breakout board (no shorts) — *once parcels arrive*.
- [ ] **Spare hookup wire:** Confirm spare `18AWG` twin wire is on hand for routing low-voltage signals from the red tender across the hitch to the 60mm dome button, foot pedal, and front speaker.
