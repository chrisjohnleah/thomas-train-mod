#pragma once

#include <cstdint>

namespace ThomasPins {

// Left Side Header (Antenna -> USB-C)
constexpr uint8_t PIN_BATT_ADC    = 34; // GPIO 34 (ADC1_CH6, input-only, no internal pull-up)
constexpr uint8_t PIN_BTN_DOME    = 32; // GPIO 32 (Green 60mm GO Dome + parallel handlebar GO MEPU0036, active-LOW)
constexpr uint8_t PIN_MOTOR_LEN   = 33; // GPIO 33 (BTS7960 L_EN, active-HIGH)
constexpr uint8_t PIN_MOTOR_RPWM  = 25; // GPIO 25 (BTS7960 RPWM, 20 kHz PWM)
constexpr uint8_t PIN_MOTOR_LPWM  = 26; // GPIO 26 (BTS7960 LPWM, 20 kHz PWM)
constexpr uint8_t PIN_MOTOR_REN   = 27; // GPIO 27 (BTS7960 R_EN, active-HIGH)
constexpr uint8_t PIN_LED_STOP    = 14; // GPIO 14 (Red 60mm STOP Dome LED+, built-in resistor)
// GPIO 12 (MTDI strapping) MUST remain unconnected (NC).
constexpr uint8_t PIN_BTN_STOP    = 13; // GPIO 13 (Red 60mm STOP Dome switch, active-LOW to GND)

// Right Side Header (Antenna -> USB-C)
constexpr uint8_t PIN_LED_DOME    = 23; // GPIO 23 (Green 60mm GO Dome LED+, built-in resistor)
constexpr uint8_t PIN_BTN_SFX2    = 22; // GPIO 22 (Optional Sound Dome #2: Whistle, active-LOW to GND)
// GPIO 1 (TX0) and GPIO 3 (RX0) reserved for USB-C flashing/serial monitor.
constexpr uint8_t PIN_BTN_SFX1    = 21; // GPIO 21 (Left Handlebar Music Button MEPU0033 -> /mp3/0001.mp3, active-LOW)
constexpr uint8_t PIN_SW_REVERSE  = 19; // GPIO 19 (Optional Reverse rocker switch, active-LOW = Reverse)
constexpr uint8_t PIN_BTN_PEDAL   = 18; // GPIO 18 (Ride-on Foot Pedal switch, active-LOW to GND)
// GPIO 5 (strapping) avoided (NC).
constexpr uint8_t PIN_DFPLAYER_TX = 17; // GPIO 17 (UART2 TX -> 1kOhm resistor -> DFPlayer RX)
constexpr uint8_t PIN_DFPLAYER_RX = 16; // GPIO 16 (UART2 RX <- DFPlayer TX)
constexpr uint8_t PIN_BTN_SFX3    = 4;  // GPIO 4  (Optional Sound Dome #3, active-LOW to GND)
constexpr uint8_t PIN_LED_STATUS  = 2;  // GPIO 2  (Onboard status LED, output only)
// GPIO 15 (strapping) avoided (NC).

} // namespace ThomasPins

using ThomasPins::PIN_BATT_ADC;
using ThomasPins::PIN_BTN_DOME;
using ThomasPins::PIN_BTN_PEDAL;
using ThomasPins::PIN_BTN_SFX1;
using ThomasPins::PIN_BTN_SFX2;
using ThomasPins::PIN_BTN_SFX3;
using ThomasPins::PIN_BTN_STOP;
using ThomasPins::PIN_DFPLAYER_RX;
using ThomasPins::PIN_DFPLAYER_TX;
using ThomasPins::PIN_LED_DOME;
using ThomasPins::PIN_LED_STATUS;
using ThomasPins::PIN_LED_STOP;
using ThomasPins::PIN_MOTOR_LEN;
using ThomasPins::PIN_MOTOR_LPWM;
using ThomasPins::PIN_MOTOR_REN;
using ThomasPins::PIN_MOTOR_RPWM;
using ThomasPins::PIN_SW_REVERSE;
