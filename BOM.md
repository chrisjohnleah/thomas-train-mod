# Bill of Materials (BOM)

All items below are solderless-friendly (screw terminals, Wago lever connectors, and Dupont jumpers) and sourced from Amazon UK. Uses existing **DeWalt 18V XR batteries & charger**.

## Power & Safety

| # | Part | Example ASIN | Approx. £ | Notes |
|---|---|---|---:|---|
| 1 | DeWalt 18–20V Battery Adapter Dock (14AWG + fuse holder + switch) | `B0CBBMVBNH` | £11.99 | Uses existing DeWalt 18V XR packs (2Ah–5Ah) |
| 2 | 20A Standard Blade Fuses (20-pack + puller) | `B08QCSKLDS` | £3.99 | Safer starting fuse than the 30A included |
| 3 | 30A Battery Low-Voltage Cutoff Module (12–36V) | `B08DRCHLQQ` | £11.79 | Hardware cutoff set to **15.5V** (1.5V hysteresis) |
| 4 | 2× 12V/24V → 5V 5A Fixed DC-DC Buck Converters | `B0FF8XK679` | £5.79 | Clean 5V rail for ESP32 + DFPlayer (+1 spare) |
| 5 | 20A Round Rocker Switches (5-pack) *(optional)* | `B0C69KSQCY` | £4.99 | Optional extra dash switch |

## Brains, Motor Driver & Audio

| # | Part | Example ASIN | Approx. £ | Notes |
|---|---|---|---:|---|
| 6 | ESP-WROOM-32 (30-pin, USB-C) + Screw-Terminal Breakout Board | `B0H2HZLKYX` | £10.99 | Matched 30-pin kit — no soldering |
| 7 | BTS7960 (`IBT-2`) 43A H-Bridge DC Motor Driver | `B0CZDQRB5C` | £7.99 | Forward, reverse, smooth PWM soft-start |
| 8 | DFPlayer Mini MP3 Module | `B07DJ4W16J` | £3.99 | Plays MP3s from microSD, software volume 0–30 |
| 9 | CQRobot Enclosed Dynamic 3W 4Ω Speakers (pair) | `B0CNGZ9D9Q` | £7.99 | Much warmer/clearer than stock toy speaker |
| 10 | 32GB microSD Card (FAT32) *(optional if you have one)* | `B07FCCTX45` | £12.95 | DFPlayer supports up to 32GB FAT32 |

## SEN-Friendly Controls

| # | Part | Example ASIN | Approx. £ | Notes |
|---|---|---|---:|---|
| 11 | 60mm Big Dome LED Arcade Push Buttons (5 colours) | `B0BHYQL8DV` | £11.99 | Large soft-press target for tap-to-cruise / sounds |
| 12 | Ride-On Replacement Foot Pedal Reset Switch | `B07PBXFLMF` | £6.99 | Optional foot-pedal mode, toggleable in web app |

## Connectors & Misc

| # | Part | Example ASIN | Approx. £ | Notes |
|---|---|---|---:|---|
| 13 | Genuine Wago 221 Lever Connectors (20-pack: 2/3/5-way + inline) | `B0GTRGNT3S` | £11.50 | Clean solderless joins for thick power/motor wires |
| 14 | 40× Dupont Male-to-Female 20cm Jumper Wires | `B013EW65H2` | £4.29 | Signal wiring between ESP32, BTS7960 & DFPlayer |
| 15 | 25-Value 1/4W 1% Metal Film Resistor Kit | `B0BTP88DZN` | £7.99 | 1× 1kΩ (DFPlayer RX), 1× 100kΩ + 1× 15kΩ (battery divider) |

**Total:** ~£125 (or ~£95–£105 if you already have a spare microSD card, Wagos, or resistors).

### Optional future upgrade (only if stock 6V motor runs hot under 40 kg)
- 12V high-torque, lower-RPM brushed motor (RS-550 or RS-390 matching the stock can diameter & pinion tooth count, ~£12)
- Plastic-safe PTFE/silicone gearbox grease (e.g. Super Lube)
- Strip of cut bicycle inner tube on the rear drive wheel if it slips on the plastic track
