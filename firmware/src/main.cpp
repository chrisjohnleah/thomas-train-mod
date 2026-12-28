#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include <array>
#include <cstdio>

#include "BatteryMonitor.h"
#include "ControlParser.h"
#include "DfPlayerProtocol.h"
#include "MotorRamp.h"
#include "TrainController.h"
#include "WebUiHtml.h"
#include "config.h"
#include "pins.h"

using namespace train_core;

namespace {

#if defined(ESP_ARDUINO_VERSION) && defined(ESP_ARDUINO_VERSION_VAL) && \
    (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
#define THOMAS_LEDC_V3 1
#else
#define THOMAS_LEDC_V3 0
#endif

#if !THOMAS_LEDC_V3
constexpr uint8_t kLedcChanRpwm = 0;
constexpr uint8_t kLedcChanLpwm = 1;
#endif

WebServer gServer(80);
Preferences gPrefs;

TrainController gController;
BatteryMonitor gBattery(BATT_ADC_CAL_FACTOR);
DfPlayerProtocol gDfPlayer(DEFAULT_VOLUME, DEFAULT_SENSORY_MAX_VOL);

uint32_t gBootMs = 0;
uint32_t gLastControlTickMs = 0;
uint32_t gLastBatterySampleMs = 0;
bool gBootVolumeSynced = false;

bool gNvsDirty = false;
uint32_t gNvsDirtySinceMs = 0;

void writePwmChannels(uint16_t rDuty, uint16_t lDuty) {
#if THOMAS_LEDC_V3
    ledcWrite(PIN_MOTOR_RPWM, rDuty);
    ledcWrite(PIN_MOTOR_LPWM, lDuty);
#else
    ledcWrite(kLedcChanRpwm, rDuty);
    ledcWrite(kLedcChanLpwm, lDuty);
#endif
}

void initMotorHardwareSafe() {
    // Line 1 safety: keep BTS7960 half-bridges disabled (coast) and PWM at 0.
    pinMode(PIN_MOTOR_REN, OUTPUT);
    pinMode(PIN_MOTOR_LEN, OUTPUT);
    digitalWrite(PIN_MOTOR_REN, LOW);
    digitalWrite(PIN_MOTOR_LEN, LOW);

#if THOMAS_LEDC_V3
    ledcAttach(PIN_MOTOR_RPWM, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
    ledcAttach(PIN_MOTOR_LPWM, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
#else
    ledcSetup(kLedcChanRpwm, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
    ledcSetup(kLedcChanLpwm, PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
    ledcAttachPin(PIN_MOTOR_RPWM, kLedcChanRpwm);
    ledcAttachPin(PIN_MOTOR_LPWM, kLedcChanLpwm);
#endif
    writePwmChannels(0, 0);
}

void applyMotorOutputs(uint16_t permille, Direction dir, bool motorEnable) {
    if (!motorEnable || permille == 0) {
        writePwmChannels(0, 0);
        digitalWrite(PIN_MOTOR_REN, LOW);
        digitalWrite(PIN_MOTOR_LEN, LOW);
        return;
    }

    const uint32_t duty =
        (static_cast<uint32_t>(permille) * PWM_MAX_DUTY + 500u) / 1000u;
    const uint16_t clampedDuty =
        static_cast<uint16_t>(duty > PWM_MAX_DUTY ? PWM_MAX_DUTY : duty);

    const bool driveForward =
        INVERT_MOTOR_POLARITY ? (dir == Direction::Reverse) : (dir == Direction::Forward);

    if (driveForward) {
        writePwmChannels(clampedDuty, 0);
    } else {
        writePwmChannels(0, clampedDuty);
    }
    digitalWrite(PIN_MOTOR_REN, HIGH);
    digitalWrite(PIN_MOTOR_LEN, HIGH);
}

InputPins readPhysicalInputs() {
    InputPins pins{};
    pins.domePressed = (digitalRead(PIN_BTN_DOME) == LOW);
    pins.stopPressed = (digitalRead(PIN_BTN_STOP) == LOW);
    pins.pedalPressed = (digitalRead(PIN_BTN_PEDAL) == LOW);
    pins.reverseSwitchOn = (digitalRead(PIN_SW_REVERSE) == LOW);
    pins.sfx1Pressed = (digitalRead(PIN_BTN_SFX1) == LOW);
    pins.sfx2Pressed = (digitalRead(PIN_BTN_SFX2) == LOW);
    pins.sfx3Pressed = (digitalRead(PIN_BTN_SFX3) == LOW);
    return pins;
}

void sendDfFrame(const DfPlayerProtocol::Frame& frame) {
    Serial2.write(frame.data(), frame.size());
}

void sendAudioOut(const AudioFramesOut& out) {
    for (uint8_t i = 0; i < out.count; ++i) {
        sendDfFrame(out.frames[i]);
    }
}

void pollDfPlayerRx() {
    while (Serial2.available() > 0) {
        const int b = Serial2.read();
        if (b >= 0) {
            const bool prevReady = gDfPlayer.isAudioReady();
            gDfPlayer.feedRxByte(static_cast<uint8_t>(b));
            if (!prevReady && gDfPlayer.isAudioReady()) {
                // Ensure DFPlayer adopts saved/capped volume as soon as SD reports online.
                sendDfFrame(gDfPlayer.syncVolumeFrame());
                gDfPlayer.markVolumeSynced();
                gBootVolumeSynced = true;
            }
        }
    }
}

void sampleBattery16() {
    std::array<uint16_t, 16> samples{};
    for (size_t i = 0; i < samples.size(); ++i) {
        samples[i] = static_cast<uint16_t>(analogReadMilliVolts(PIN_BATT_ADC));
    }
    gBattery.updateFromSamples16(samples);
}

bool ledStateToLevel(DomeLedState state, uint32_t nowMs) {
    switch (state) {
        case DomeLedState::SolidOn:
            return true;
        case DomeLedState::FastAlertBlink:
            return ((nowMs / 180u) % 2u) == 0u;
        case DomeLedState::SlowPulse:
            return (nowMs % 1400u) < 700u;
        case DomeLedState::Off:
        default:
            return false;
    }
}

void updateLeds(DomeLedState domeState, DomeLedState stopState, uint32_t nowMs) {
    digitalWrite(PIN_LED_DOME, ledStateToLevel(domeState, nowMs) ? HIGH : LOW);
    digitalWrite(PIN_LED_STOP, ledStateToLevel(stopState, nowMs) ? HIGH : LOW);
    digitalWrite(PIN_LED_STATUS, (nowMs % 1000u) < 120u ? HIGH : LOW);
}

DriveMode decodeNvsMode(uint8_t savedMode) {
    if (savedMode == 1) {
        return DriveMode::FootPedal;
    }
    if (savedMode == 2) {
        return DriveMode::TapToCruise;
    }
    return DriveMode::GoStopDomes;
}

uint8_t encodeNvsMode(DriveMode mode) {
    switch (mode) {
        case DriveMode::FootPedal: return 1;
        case DriveMode::TapToCruise: return 2;
        case DriveMode::GoStopDomes:
        default:
            return 0;
    }
}

void loadSettingsFromNvs() {
    if (!gPrefs.begin(NVS_NAMESPACE, true)) {
        return;
    }
    const uint8_t savedMode = gPrefs.getUChar("mode", 0);
    const uint8_t savedTarget = gPrefs.getUChar("target", DEFAULT_TARGET_SPEED_PCT);
    const uint8_t savedCap = gPrefs.getUChar("cap", DEFAULT_SPEED_CAP_PCT);
    const uint16_t savedStart = gPrefs.getUShort("startMs", DEFAULT_SOFT_START_MS);
    const uint16_t savedStop = gPrefs.getUShort("stopMs", DEFAULT_SOFT_STOP_MS);
    const uint16_t savedDwell = gPrefs.getUShort("dwellMs", DEFAULT_REVERSAL_DWELL_MS);
    const uint8_t savedMaxVol = gPrefs.getUChar("maxVol", DEFAULT_SENSORY_MAX_VOL);
    const uint8_t savedVol = gPrefs.getUChar("vol", DEFAULT_VOLUME);
    gPrefs.end();

    gController.setMode(decodeNvsMode(savedMode));
    gController.setSpeedCapPct(savedCap);
    gController.setTargetSpeedPct(savedTarget);
    gController.setSoftStartMs(savedStart);
    gController.setSoftStopMs(savedStop);
    gController.setReversalDwellMs(savedDwell);

    DfPlayerProtocol::Frame unusedFrame{};
    gDfPlayer.setSensoryMaxVolume(savedMaxVol, unusedFrame);
    gDfPlayer.setVolume(savedVol);
}

void saveSettingsToNvsNow() {
    if (!gPrefs.begin(NVS_NAMESPACE, false)) {
        return;
    }
    gPrefs.putUChar("mode", encodeNvsMode(gController.mode()));
    gPrefs.putUChar("target", gController.targetSpeedPct());
    gPrefs.putUChar("cap", gController.speedCapPct());
    gPrefs.putUShort("startMs", gController.softStartMs());
    gPrefs.putUShort("stopMs", gController.softStopMs());
    gPrefs.putUShort("dwellMs", gController.reversalDwellMs());
    gPrefs.putUChar("maxVol", gDfPlayer.sensoryMaxVolume());
    gPrefs.putUChar("vol", gDfPlayer.volume());
    gPrefs.end();
    gNvsDirty = false;
}

void markSettingsDirty(uint32_t nowMs) {
    gNvsDirty = true;
    gNvsDirtySinceMs = nowMs;
}

String buildStatusJson(uint32_t nowMs) {
    char buf[512];
    std::snprintf(
        buf,
        sizeof(buf),
        "{\"driving\":%s,\"mode\":\"%s\",\"direction\":\"%s\","
        "\"physicalReverseLocked\":%s,\"currentDutyPct\":%u,"
        "\"targetSpeedPct\":%u,\"speedCapPct\":%u,"
        "\"softStartMs\":%u,\"softStopMs\":%u,\"reversalDwellMs\":%u,"
        "\"volume\":%u,\"sensoryMaxVolume\":%u,"
        "\"batteryVoltage\":%.2f,\"batteryPct\":%u,\"lowBattery\":%s,"
        "\"eStop\":%s,\"pedalInterlocked\":%s,\"audioReady\":%s,"
        "\"domePressed\":%s,\"stopPressed\":%s,\"pedalPressed\":%s,\"uptimeMs\":%lu}",
        gController.isDriving() ? "true" : "false",
        driveModeToString(gController.mode()),
        directionToString(gController.direction()),
        gController.isPhysicalReverseLocked() ? "true" : "false",
        static_cast<unsigned>(gController.currentDutyPct()),
        static_cast<unsigned>(gController.targetSpeedPct()),
        static_cast<unsigned>(gController.speedCapPct()),
        static_cast<unsigned>(gController.softStartMs()),
        static_cast<unsigned>(gController.softStopMs()),
        static_cast<unsigned>(gController.reversalDwellMs()),
        static_cast<unsigned>(gDfPlayer.volume()),
        static_cast<unsigned>(gDfPlayer.sensoryMaxVolume()),
        static_cast<double>(gBattery.voltage()),
        static_cast<unsigned>(gBattery.percentage()),
        gBattery.isLowBattery() ? "true" : "false",
        gController.isEmergencyStopped() ? "true" : "false",
        gController.isPedalInterlocked() ? "true" : "false",
        gDfPlayer.isAudioReady() ? "true" : "false",
        gController.isDomePressed() ? "true" : "false",
        gController.isStopPressed() ? "true" : "false",
        gController.isPedalPressed() ? "true" : "false",
        static_cast<unsigned long>(nowMs));
    return String(buf);
}

void handleRoot() {
    gServer.send_P(200, "text/html", WEB_UI_HTML);
}

void handleGetStatus() {
    gServer.send(200, "application/json", buildStatusJson(millis()));
}

void handlePostControl() {
    const std::string body = gServer.arg("plain").c_str();
    const ControlParseResult parsed = ControlParser::parse(body);
    if (!parsed.ok) {
        String errMsg = "{\"ok\":false,\"error\":\"";
        for (char c : parsed.error) {
            if (c == '"' || c == '\\') {
                errMsg += '\\';
            }
            errMsg += c;
        }
        errMsg += "\"}";
        gServer.send(400, "application/json", errMsg);
        return;
    }

    const AudioFramesOut audioOut = gController.applyControl(parsed.command, &gDfPlayer);
    sendAudioOut(audioOut);

    // Apply immediate 0ms E-Stop hardware disable if estop was requested.
    if (gController.isEmergencyStopped()) {
        applyMotorOutputs(0, gController.currentMotorDirection(), false);
    }

    const uint32_t nowMs = millis();
    if (parsed.command.action.has_value() && *parsed.command.action == ControlAction::Save) {
        saveSettingsToNvsNow();
    } else if (parsed.command.preset.has_value() || parsed.command.mode.has_value() ||
               parsed.command.targetSpeedPct.has_value() ||
               parsed.command.speedCapPct.has_value() ||
               parsed.command.softStartMs.has_value() ||
               parsed.command.softStopMs.has_value() ||
               parsed.command.reversalDwellMs.has_value() ||
               parsed.command.volume.has_value() ||
               parsed.command.sensoryMaxVolume.has_value()) {
        markSettingsDirty(nowMs);
    }

    gServer.send(200, "application/json", buildStatusJson(nowMs));
}

} // namespace

void setup() {
    // 1. Immediate motor hardware safety before any other peripheral init.
    initMotorHardwareSafe();

    // 2. Configure GPIO inputs/outputs and ADC1 attenuation.
    pinMode(PIN_BTN_DOME, INPUT_PULLUP);
    pinMode(PIN_BTN_STOP, INPUT_PULLUP);
    pinMode(PIN_BTN_PEDAL, INPUT_PULLUP);
    pinMode(PIN_SW_REVERSE, INPUT_PULLUP);
    pinMode(PIN_BTN_SFX1, INPUT_PULLUP);
    pinMode(PIN_BTN_SFX2, INPUT_PULLUP);
    pinMode(PIN_BTN_SFX3, INPUT_PULLUP);

    pinMode(PIN_BATT_ADC, INPUT);
    analogSetPinAttenuation(PIN_BATT_ADC, ADC_11db);

    pinMode(PIN_LED_DOME, OUTPUT);
    digitalWrite(PIN_LED_DOME, LOW);
    pinMode(PIN_LED_STOP, OUTPUT);
    digitalWrite(PIN_LED_STOP, LOW);
    pinMode(PIN_LED_STATUS, OUTPUT);
    digitalWrite(PIN_LED_STATUS, LOW);

    // 3. Load persisted rider settings (always boots stopped) and sample boot pins.
    loadSettingsFromNvs();
    gController.initInputs(readPhysicalInputs());
    sampleBattery16();

    // 4. Serial console & DFPlayer UART2.
    Serial.begin(115200);
    Serial2.begin(9600, SERIAL_8N1, PIN_DFPLAYER_RX, PIN_DFPLAYER_TX);

    // 5. Wi-Fi Access Point & mDNS.
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
    MDNS.begin(MDNS_HOST);

    gServer.on("/", HTTP_GET, handleRoot);
    gServer.on("/api/status", HTTP_GET, handleGetStatus);
    gServer.on("/api/control", HTTP_POST, handlePostControl);
    gServer.onNotFound([]() {
        gServer.send(404, "application/json", "{\"ok\":false,\"error\":\"Not found\"}");
    });
    gServer.begin();

    const uint32_t nowMs = millis();
    gBootMs = nowMs;
    gLastControlTickMs = nowMs;
    gLastBatterySampleMs = nowMs;
}

void loop() {
    gServer.handleClient();
    pollDfPlayerRx();

    const uint32_t nowMs = millis();

    // Non-blocking 1500ms cold-boot DFPlayer volume sync (never relies solely on ACKs).
    if (!gBootVolumeSynced && (nowMs - gBootMs) >= DFPLAYER_BOOT_SYNC_MS) {
        sendDfFrame(gDfPlayer.syncVolumeFrame());
        gDfPlayer.markVolumeSynced();
        gBootVolumeSynced = true;
    }

    if ((nowMs - gLastBatterySampleMs) >= BATT_SAMPLE_INTERVAL_MS) {
        gLastBatterySampleMs = nowMs;
        sampleBattery16();
    }

    if ((nowMs - gLastControlTickMs) >= CONTROL_TICK_MS) {
        const uint32_t dt = nowMs - gLastControlTickMs;
        gLastControlTickMs = nowMs;

        const TickResult tickRes =
            gController.tick(dt, readPhysicalInputs(), gBattery.isLowBattery());

        applyMotorOutputs(tickRes.pwmPermille, tickRes.direction, tickRes.motorEnable);
        updateLeds(tickRes.domeLed, tickRes.stopLed, nowMs);

        if (tickRes.triggeredSfxTrack > 0) {
            const auto frames = gDfPlayer.playTrack(tickRes.triggeredSfxTrack);
            sendDfFrame(frames.volumeFrame);
            sendDfFrame(frames.playFrame);
        }
    }

    if (gNvsDirty && (nowMs - gNvsDirtySinceMs) >= NVS_SAVE_DEBOUNCE_MS) {
        saveSettingsToNvsNow();
    }
}
