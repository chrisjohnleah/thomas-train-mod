# Wiring & Architecture Plan

## High-level power & signal flow

```text
DeWalt 18V XR Pack
   │
[DeWalt Adapter Dock (built-in switch + 20A blade fuse)]
   │
[30A Hardware Low-Voltage Cutoff (set 15.5V / 1.5V hysteresis)]
   │
   ├──► [BTS7960 43A Motor Driver B+/B–] ──► [Stock Motor (direct, stock board bypassed)]
   │
   ├──► [Voltage Divider: 100kΩ + 15kΩ] ──► [ESP32 ADC pin (live battery %)]
   │
   └──► [5V 5A Buck Converter]
           ├──► [ESP32 5V / VIN + GND]
           └──► [DFPlayer Mini VCC + GND] ──► [CQRobot 3W 4Ω Enclosed Speaker]

Inputs to ESP32 (active-LOW with internal pull-up):
  • 60mm Big Dome Button  ──► GPIO (tap = gentle cruise ON/OFF)
  • Foot Pedal Switch     ──► GPIO (optional pedal-to-go mode)
  • Optional sound domes  ──► GPIOs (custom MP3 triggers)
```

## Key design rules

1. **Common Ground:** The 18V power rail, 5V buck output, ESP32, BTS7960 logic, and DFPlayer Mini share a common `GND`.
2. **Stock Board Bypass:** Disconnect the two motor wires from the original Peg Perego board and connect them directly to `BTS7960 M+ / M–`. This eliminates the 3-second startup delay completely.
3. **Direction Check:** If Thomas runs backwards during wheels-off-the-ground testing, simply swap `M+` and `M–` (or flip the direction flag in firmware).
4. **DFPlayer Serial Noise:** Place a **1kΩ resistor** in series on the ESP32 TX → DFPlayer RX line to prevent speaker buzz.

## Pre-wiring checks (to document with photos in `photos/`)

- [ ] Photo inside battery bay (confirm DeWalt 2Ah / 4Ah / 5Ah clearance)
- [ ] Photo of motor/gearbox (`SAGI9963JKTB`) & motor can diameter (~28mm = 380/390, ~36mm = 550)
- [ ] Photo of existing speaker mount & handlebar wiring path
- [ ] Verify spare 18AWG hookup wire for routing from battery bay to dome button & foot pedal
