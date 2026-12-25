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
- **ESP32 Custom Brain + 43A Motor Driver (`BTS7960`):** Completely bypasses the stock 3-second delay and gives smooth software **soft-start** (saves the plastic gearbox teeth!) plus forward/reverse.
- **SEN-Friendly Controls:**
  - **Big 60mm soft-press illuminated dome button:** Tap once to gently cruise, tap again to gently stop — no holding required.
  - **Optional ride-on foot pedal:** Wired alongside the dome button so we can switch between tap-to-cruise and foot-pedal modes live.
- **Upgraded Audio (`DFPlayer Mini` + 3W 4Ω enclosed speakers):** Warmer, clearer sound with custom MP3s on microSD and software volume control (0–30).
- **Phone Wi-Fi Web App (no app install):**
  - Live **speed/power slider** (adjust dynamically mid-ride: calm cruise vs sibling torque mode)
  - Live **volume slider** + hard sensory max cap
  - One-tap **gentle stop / go** from the sofa
  - **Soundboard** for custom clips & songs
  - Live **DeWalt battery voltage & %**

---

## Project structure

- [`BOM.md`](BOM.md) — Complete parts list (15 solderless Amazon UK items, ~£125 total, with optional items noted)
- [`docs/wiring-plan.md`](docs/wiring-plan.md) — Power, safety, and signal architecture
- `firmware/` — ESP32 Arduino/PlatformIO sketch & phone web UI *(coming next once parts arrive)*
- `photos/` — Teardown, battery bay, motor/gearbox, and build photos *(coming next)*

---

## Build log

- **Phase 1 — Design & Parts Ordered:** Chose the DeWalt 18V XR + 30A LVC + ESP32 30-pin screw-breakout + BTS7960 + DFPlayer Mini + 3W enclosed speakers + 60mm dome button + foot pedal architecture.
- **Phase 2 — Teardown & Fit Check (Next):** Open Thomas, photo the battery bay and `SAGI9963JKTB` motor/gearbox, verify motor wire colours and battery fit.
- **Phase 3 — Bench Wiring & ESP32 Firmware:** Flash the Wi-Fi web UI, soft-start ramp, tap-to-cruise logic, and DFPlayer audio.
- **Phase 4 — Track Test:** Dial in circular-track cornering speed, test under 15 kg and 40 kg loads, check motor temperature.

---

## Safety notes

- **Always fuse the battery lead** right off the DeWalt dock (start with 20A).
- **Always use a low-voltage cutoff (15.5V)** with DeWalt 18V XR packs — DeWalt puts LVC inside the tool, not the battery.
- **Cap speed for the circular track** (~50–65% duty cycle) so Thomas doesn't derail on bends, and use soft-start (~0.8–1.2s) to protect the plastic gearbox.
