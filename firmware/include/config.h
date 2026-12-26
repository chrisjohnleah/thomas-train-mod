#pragma once

// Optional local overrides (ignored by git). Included BEFORE #ifndef defaults.
#if defined(__has_include)
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#endif

// Wi-Fi Access Point & mDNS
#ifndef WIFI_AP_SSID
#define WIFI_AP_SSID "Thomas-Train-Control"
#endif

#ifndef WIFI_AP_PASS
#define WIFI_AP_PASS "thomas18v"
#endif

#ifndef MDNS_HOST
#define MDNS_HOST "thomas"
#endif

// Motor PWM & Control Loop
#ifndef PWM_FREQ_HZ
#define PWM_FREQ_HZ 20000
#endif

#ifndef PWM_RESOLUTION_BITS
#define PWM_RESOLUTION_BITS 10
#endif

#ifndef PWM_MAX_DUTY
#define PWM_MAX_DUTY 1023
#endif

#ifndef CONTROL_TICK_MS
#define CONTROL_TICK_MS 20
#endif

#ifndef INVERT_MOTOR_POLARITY
#define INVERT_MOTOR_POLARITY false
#endif

// Speed Limits & Gearbox Ramp Defaults
#ifndef HARD_MAX_SPEED_PCT
#define HARD_MAX_SPEED_PCT 75
#endif

#ifndef MIN_SPEED_CAP_PCT
#define MIN_SPEED_CAP_PCT 20
#endif

#ifndef MIN_TARGET_SPEED_PCT
#define MIN_TARGET_SPEED_PCT 15
#endif

#ifndef DEFAULT_SPEED_CAP_PCT
#define DEFAULT_SPEED_CAP_PCT 55
#endif

#ifndef DEFAULT_TARGET_SPEED_PCT
#define DEFAULT_TARGET_SPEED_PCT 45
#endif

#ifndef DEFAULT_SOFT_START_MS
#define DEFAULT_SOFT_START_MS 1000
#endif

#ifndef DEFAULT_SOFT_STOP_MS
#define DEFAULT_SOFT_STOP_MS 600
#endif

#ifndef DEFAULT_REVERSAL_DWELL_MS
#define DEFAULT_REVERSAL_DWELL_MS 150
#endif

// Audio & Sensory Volume Cap
#ifndef DEFAULT_VOLUME
#define DEFAULT_VOLUME 14
#endif

#ifndef DEFAULT_SENSORY_MAX_VOL
#define DEFAULT_SENSORY_MAX_VOL 18
#endif

#ifndef DFPLAYER_ABSOLUTE_MAX_VOL
#define DFPLAYER_ABSOLUTE_MAX_VOL 30
#endif

#ifndef DFPLAYER_BOOT_SYNC_MS
#define DFPLAYER_BOOT_SYNC_MS 1500
#endif

// Input Debounce & Cooldowns
#ifndef DEBOUNCE_MS
#define DEBOUNCE_MS 40
#endif

#ifndef SFX_COOLDOWN_MS
#define SFX_COOLDOWN_MS 500
#endif

// Battery ADC Calibration (trim against a multimeter across DeWalt pack terminals)
#ifndef BATT_ADC_CAL_FACTOR
#define BATT_ADC_CAL_FACTOR 1.0f
#endif

#ifndef BATT_SAMPLE_INTERVAL_MS
#define BATT_SAMPLE_INTERVAL_MS 250
#endif

// NVS Persistence
#ifndef NVS_NAMESPACE
#define NVS_NAMESPACE "thomas"
#endif

#ifndef NVS_SAVE_DEBOUNCE_MS
#define NVS_SAVE_DEBOUNCE_MS 2000
#endif
