#include "BatteryMonitor.h"
#include "ControlParser.h"
#include "DfPlayerProtocol.h"
#include "MotorRamp.h"
#include "TrainController.h"
#include "config.h"
#include "pins.h"
#include "../../src/WebUiHtml.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace {

int gTestsRun = 0;
int gTestsFailed = 0;

struct TestFailure {
    const char* testName;
    int line;
    std::string message;
};

std::vector<TestFailure> gFailures;
const char* gCurrentTestName = "";

void recordFailure(int line, const std::string& msg) {
    gFailures.push_back(TestFailure{gCurrentTestName, line, msg});
}

#define EXPECT_TRUE(cond)                                                                      \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            recordFailure(__LINE__, std::string("EXPECT_TRUE failed: ") + #cond);              \
        }                                                                                      \
    } while (false)

#define EXPECT_FALSE(cond) EXPECT_TRUE(!(cond))

#define EXPECT_EQ(a, b)                                                                        \
    do {                                                                                       \
        const auto lhs_ = (a);                                                                 \
        const auto rhs_ = (b);                                                                 \
        if (!(lhs_ == rhs_)) {                                                                 \
            recordFailure(__LINE__, std::string("EXPECT_EQ failed: ") + #a + " != " + #b);     \
        }                                                                                      \
    } while (false)

#define EXPECT_NEAR(a, b, eps)                                                                 \
    do {                                                                                       \
        const double lhs_ = static_cast<double>(a);                                            \
        const double rhs_ = static_cast<double>(b);                                            \
        if (std::fabs(lhs_ - rhs_) > static_cast<double>(eps)) {                               \
            recordFailure(__LINE__, std::string("EXPECT_NEAR failed: ") + #a + " vs " + #b);   \
        }                                                                                      \
    } while (false)

template <typename Fn>
void runTest(const char* name, Fn fn) {
    gCurrentTestName = name;
    ++gTestsRun;
    const size_t before = gFailures.size();
    fn();
    if (gFailures.size() == before) {
        std::printf("[PASS] %s\n", name);
    } else {
        ++gTestsFailed;
        std::printf("[FAIL] %s\n", name);
    }
}

using namespace train_core;

// -----------------------------------------------------------------------------
// Compile-time GPIO & Config Safety Assertions
// -----------------------------------------------------------------------------
constexpr bool isSpiFlashPin(uint8_t gpio) {
    return gpio >= 6 && gpio <= 11;
}

constexpr bool isUart0Pin(uint8_t gpio) {
    return gpio == 1 || gpio == 3;
}

constexpr bool isForbiddenStrappingPin(uint8_t gpio) {
    return gpio == 0 || gpio == 5 || gpio == 12 || gpio == 15;
}

constexpr bool isInputOnlyPin(uint8_t gpio) {
    return gpio == 34 || gpio == 35 || gpio == 36 || gpio == 39;
}

constexpr bool isAdc1Pin(uint8_t gpio) {
    return gpio >= 32 && gpio <= 39;
}

constexpr uint8_t kAllAssignedPins[] = {
    PIN_BATT_ADC,
    PIN_BTN_DOME,
    PIN_BTN_STOP,
    PIN_MOTOR_LEN,
    PIN_MOTOR_RPWM,
    PIN_MOTOR_LPWM,
    PIN_MOTOR_REN,
    PIN_LED_DOME,
    PIN_LED_STOP,
    PIN_BTN_SFX2,
    PIN_BTN_SFX1,
    PIN_SW_REVERSE,
    PIN_BTN_PEDAL,
    PIN_DFPLAYER_TX,
    PIN_DFPLAYER_RX,
    PIN_BTN_SFX3,
    PIN_LED_STATUS,
};

constexpr uint8_t kPullupInputPins[] = {
    PIN_BTN_DOME,
    PIN_BTN_STOP,
    PIN_BTN_SFX1,
    PIN_BTN_SFX2,
    PIN_BTN_SFX3,
    PIN_SW_REVERSE,
    PIN_BTN_PEDAL,
};

constexpr uint8_t kOutputPins[] = {
    PIN_MOTOR_LEN,
    PIN_MOTOR_RPWM,
    PIN_MOTOR_LPWM,
    PIN_MOTOR_REN,
    PIN_LED_DOME,
    PIN_LED_STOP,
    PIN_DFPLAYER_TX,
    PIN_LED_STATUS,
};

constexpr bool checkAllPinsSafe() {
    for (uint8_t pin : kAllAssignedPins) {
        if (isSpiFlashPin(pin) || isUart0Pin(pin) || isForbiddenStrappingPin(pin)) {
            return false;
        }
    }
    for (uint8_t pin : kPullupInputPins) {
        if (isInputOnlyPin(pin) || pin == 2) {
            return false;
        }
    }
    for (uint8_t pin : kOutputPins) {
        if (isInputOnlyPin(pin)) {
            return false;
        }
    }
    return isAdc1Pin(PIN_BATT_ADC);
}

static_assert(checkAllPinsSafe(), "pins.h violates ESP32 GPIO safety rules");
static_assert(PIN_BATT_ADC == 34, "PIN_BATT_ADC must be GPIO 34 (ADC1_CH6)");
static_assert(HARD_MAX_SPEED_PCT == 75, "HARD_MAX_SPEED_PCT must be 75");
static_assert(DEFAULT_SENSORY_MAX_VOL == 18, "DEFAULT_SENSORY_MAX_VOL must be 18");
static_assert(DEFAULT_VOLUME == 14, "DEFAULT_VOLUME must be 14");
static_assert(DEFAULT_REVERSAL_DWELL_MS == 150, "DEFAULT_REVERSAL_DWELL_MS must be 150");
static_assert(PWM_FREQ_HZ == 20000, "PWM_FREQ_HZ must be 20000");

// -----------------------------------------------------------------------------
// 1. MotorRamp Tests
// -----------------------------------------------------------------------------
void testMotorRampClampingAndDefaults() {
    MotorRamp def;
    EXPECT_EQ(def.softStartMs(), 1000u);
    EXPECT_EQ(def.softStopMs(), 600u);
    EXPECT_EQ(def.reversalDwellMs(), 150u);
    EXPECT_EQ(def.currentPermille(), 0u);
    EXPECT_TRUE(def.currentDirection() == Direction::Forward);

    MotorRamp clamped(100, 50, 900);
    EXPECT_EQ(clamped.softStartMs(), MotorRamp::MIN_SOFT_START_MS);
    EXPECT_EQ(clamped.softStopMs(), MotorRamp::MIN_SOFT_STOP_MS);
    EXPECT_EQ(clamped.reversalDwellMs(), MotorRamp::MAX_REVERSAL_DWELL_MS);

    clamped.setSoftStartMs(9999);
    clamped.setSoftStopMs(9999);
    clamped.setReversalDwellMs(0);
    EXPECT_EQ(clamped.softStartMs(), MotorRamp::MAX_SOFT_START_MS);
    EXPECT_EQ(clamped.softStopMs(), MotorRamp::MAX_SOFT_STOP_MS);
    EXPECT_EQ(clamped.reversalDwellMs(), 0u);
}

void testMotorRampSoftStartAndSoftStop() {
    MotorRamp ramp(1000, 600, 150);

    // dtMs == 0 is a no-op
    EXPECT_EQ(ramp.update(0, 500, Direction::Forward), 0u);

    // Soft-start: 1000ms full scale => 20 permille per 20ms tick.
    uint16_t prev = 0;
    for (int i = 1; i <= 25; ++i) {
        const uint16_t val = ramp.update(20, 500, Direction::Forward);
        EXPECT_TRUE(val > prev);
        EXPECT_TRUE(val - prev <= 20u);
        prev = val;
    }
    EXPECT_EQ(ramp.currentPermille(), 500u);

    // Overshoot check: stays clamped at target 500
    EXPECT_EQ(ramp.update(20, 500, Direction::Forward), 500u);

    // Soft-stop: 600ms full scale => 33 permille per 20ms tick.
    prev = 500;
    for (int i = 0; i < 15; ++i) {
        const uint16_t val = ramp.update(20, 0, Direction::Forward);
        EXPECT_TRUE(val < prev);
        EXPECT_TRUE(prev - val <= 33u);
        prev = val;
    }
    EXPECT_TRUE(prev > 0u); // 500 - 15*33 = 5
    EXPECT_EQ(ramp.update(20, 0, Direction::Forward), 0u);
}

void testMotorRampSafeDirectionReversalWithDwell() {
    MotorRamp ramp(1000, 600, 150);

    // Ramp up to 500 Forward
    for (int i = 0; i < 25; ++i) {
        ramp.update(20, 500, Direction::Forward);
    }
    EXPECT_EQ(ramp.currentPermille(), 500u);
    EXPECT_TRUE(ramp.currentDirection() == Direction::Forward);

    // Request Reverse while moving: must ramp down to 0 while remaining Forward
    for (int i = 0; i < 15; ++i) {
        const uint16_t val = ramp.update(20, 500, Direction::Reverse);
        EXPECT_TRUE(val > 0u);
        EXPECT_TRUE(ramp.currentDirection() == Direction::Forward);
        EXPECT_FALSE(ramp.isDwelling());
    }
    // 16th tick reaches 0 and enters dwell, still Forward
    EXPECT_EQ(ramp.update(20, 500, Direction::Reverse), 0u);
    EXPECT_TRUE(ramp.currentDirection() == Direction::Forward);
    EXPECT_TRUE(ramp.isDwelling());

    // Hold at 0 for 140 ms (7 ticks * 20 ms) -> still dwelling in Forward
    for (int i = 0; i < 7; ++i) {
        EXPECT_EQ(ramp.update(20, 500, Direction::Reverse), 0u);
        EXPECT_TRUE(ramp.currentDirection() == Direction::Forward);
        EXPECT_TRUE(ramp.isDwelling());
    }

    // At 160 ms total at zero (>= 150 ms dwell), flips to Reverse and ramps up
    const uint16_t firstRev = ramp.update(20, 500, Direction::Reverse);
    EXPECT_TRUE(ramp.currentDirection() == Direction::Reverse);
    EXPECT_FALSE(ramp.isDwelling());
    EXPECT_TRUE(firstRev > 0u && firstRev <= 20u);

    // With reversalDwellMs = 0, hitting 0 allows immediate flip on the next tick
    MotorRamp zeroDwell(1000, 600, 0);
    zeroDwell.update(20, 30, Direction::Forward);
    EXPECT_EQ(zeroDwell.update(20, 30, Direction::Reverse), 0u);
    const uint16_t nextVal = zeroDwell.update(20, 30, Direction::Reverse);
    EXPECT_TRUE(zeroDwell.currentDirection() == Direction::Reverse);
    EXPECT_EQ(nextVal, 20u);
}

void testMotorRampEmergencyStop() {
    MotorRamp ramp(1000, 600, 150);
    for (int i = 0; i < 20; ++i) {
        ramp.update(20, 400, Direction::Forward);
    }
    EXPECT_EQ(ramp.currentPermille(), 400u);

    ramp.emergencyStop();
    EXPECT_TRUE(ramp.isEmergencyStopped());
    EXPECT_EQ(ramp.currentPermille(), 0u);

    // Stays 0 while latched
    EXPECT_EQ(ramp.update(20, 500, Direction::Forward), 0u);
    EXPECT_EQ(ramp.update(100, 500, Direction::Reverse), 0u);

    ramp.clearEmergencyStop();
    EXPECT_FALSE(ramp.isEmergencyStopped());
    EXPECT_EQ(ramp.update(20, 500, Direction::Forward), 20u);
}

// -----------------------------------------------------------------------------
// 2. TrainController Tests
// -----------------------------------------------------------------------------
void testControllerBootDebounceSuppressesFalseEdge() {
    TrainController ctrl;
    InputPins bootPressed{};
    bootPressed.domePressed = true;
    ctrl.initInputs(bootPressed);

    EXPECT_TRUE(ctrl.isDomePressed());
    // Holding dome at boot must NOT trigger TapToCruise drive
    for (int i = 0; i < 10; ++i) {
        const auto res = ctrl.tick(20, bootPressed);
        EXPECT_EQ(res.pwmPermille, 0u);
        EXPECT_FALSE(res.motorEnable);
        EXPECT_FALSE(ctrl.isCruiseActive());
    }

    // Release dome (needs first sample + 40ms stable = 3 ticks of 20ms)
    InputPins released{};
    ctrl.tick(20, released);
    ctrl.tick(20, released);
    EXPECT_TRUE(ctrl.isDomePressed());
    ctrl.tick(20, released);
    EXPECT_FALSE(ctrl.isDomePressed());
    EXPECT_FALSE(ctrl.isCruiseActive());

    // Now a fresh debounced press toggles cruise ON
    ctrl.tick(20, bootPressed);
    ctrl.tick(20, bootPressed);
    EXPECT_FALSE(ctrl.isCruiseActive());
    const auto goTick = ctrl.tick(20, bootPressed);
    EXPECT_TRUE(ctrl.isCruiseActive());
    EXPECT_TRUE(goTick.pwmPermille > 0u);
    EXPECT_TRUE(goTick.motorEnable);
}

void testControllerPedalNeutralStartInterlock() {
    // Case A: Boot directly in FootPedal mode with pedal pressed
    {
        TrainController ctrl;
        ctrl.setMode(DriveMode::FootPedal);
        InputPins bootPedal{};
        bootPedal.pedalPressed = true;
        ctrl.initInputs(bootPedal);

        EXPECT_TRUE(ctrl.isPedalInterlocked());
        for (int i = 0; i < 10; ++i) {
            const auto res = ctrl.tick(20, bootPedal);
            EXPECT_EQ(res.pwmPermille, 0u);
            EXPECT_TRUE(res.domeLed == DomeLedState::FastAlertBlink);
        }

        // Incomplete release (<40ms after first released sample) keeps interlock
        InputPins released{};
        ctrl.tick(20, released);
        ctrl.tick(20, released);
        EXPECT_TRUE(ctrl.isPedalInterlocked());

        // Completing 40ms release clears interlock
        const auto clearedTick = ctrl.tick(20, released);
        EXPECT_FALSE(ctrl.isPedalInterlocked());
        EXPECT_TRUE(clearedTick.domeLed == DomeLedState::Off);

        // Pressing pedal again now drives after debounce
        ctrl.tick(20, bootPedal);
        ctrl.tick(20, bootPedal);
        const auto driveTick = ctrl.tick(20, bootPedal);
        EXPECT_TRUE(driveTick.pwmPermille > 0u);
        EXPECT_TRUE(driveTick.domeLed == DomeLedState::SolidOn);
    }

    // Case B: Switching TapToCruise -> FootPedal while pedal is held down engages interlock
    {
        TrainController ctrl;
        InputPins pins{};
        ctrl.initInputs(pins);

        pins.pedalPressed = true;
        ctrl.tick(20, pins);
        ctrl.tick(20, pins);
        ctrl.tick(20, pins);
        EXPECT_TRUE(ctrl.isPedalPressed());

        ctrl.setMode(DriveMode::FootPedal);
        EXPECT_TRUE(ctrl.isPedalInterlocked());
        const auto res = ctrl.tick(20, pins);
        EXPECT_EQ(res.pwmPermille, 0u);
    }

    // Case C: clearEmergencyStop in FootPedal while pedal is held down engages interlock
    {
        TrainController ctrl;
        ctrl.setMode(DriveMode::FootPedal);
        InputPins pins{};
        ctrl.initInputs(pins);

        pins.pedalPressed = true;
        ctrl.tick(20, pins);
        ctrl.tick(20, pins);
        ctrl.tick(20, pins);
        EXPECT_TRUE(ctrl.tick(20, pins).pwmPermille > 0u);

        ctrl.emergencyStop();
        EXPECT_EQ(ctrl.tick(20, pins).pwmPermille, 0u);

        ctrl.clearEmergencyStop();
        EXPECT_TRUE(ctrl.isPedalInterlocked());
        EXPECT_EQ(ctrl.tick(20, pins).pwmPermille, 0u);
    }
}

void testControllerGoStopDomesMode() {
    TrainController ctrl;
    EXPECT_TRUE(ctrl.mode() == DriveMode::GoStopDomes);

    InputPins pins{};
    ctrl.initInputs(pins);

    // Idle in GoStopDomes: Green LED pulses, Red Stop LED off
    const auto idleTick = ctrl.tick(20, pins);
    EXPECT_TRUE(idleTick.domeLed == DomeLedState::SlowPulse);
    EXPECT_TRUE(idleTick.stopLed == DomeLedState::Off);
    EXPECT_EQ(idleTick.pwmPermille, 0u);

    // Press Green GO dome -> cruises smoothly; both Green & Red LEDs solid ON
    pins.domePressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    const auto goTick = ctrl.tick(20, pins);
    EXPECT_TRUE(ctrl.isCruiseActive());
    EXPECT_TRUE(goTick.pwmPermille > 0u);
    EXPECT_TRUE(goTick.domeLed == DomeLedState::SolidOn);
    EXPECT_TRUE(goTick.stopLed == DomeLedState::SolidOn);

    // Release and press Green GO again while driving -> stays cruising (idempotent GO!)
    pins.domePressed = false;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    pins.domePressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_TRUE(ctrl.isCruiseActive());
    EXPECT_TRUE(ctrl.currentPermille() > 0u);

    // Press Red STOP dome -> gently stops cruise
    pins.domePressed = false;
    pins.stopPressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isCruiseActive());
    EXPECT_TRUE(ctrl.isStopPressed());

    // Simultaneous Green GO + Red STOP edge -> STOP wins
    pins.stopPressed = false;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    pins.domePressed = true;
    pins.stopPressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isCruiseActive());

    // Red STOP also stops cruise in TapToCruise mode
    ctrl.setMode(DriveMode::TapToCruise);
    ctrl.setCruiseGo(true);
    EXPECT_TRUE(ctrl.isCruiseActive());
    pins.domePressed = false;
    pins.stopPressed = false;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    pins.stopPressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isCruiseActive());
}

void testControllerTapToCruiseAndFootPedalModes() {
    TrainController ctrl;
    ctrl.setMode(DriveMode::TapToCruise);
    InputPins pins{};
    ctrl.initInputs(pins);

    // TapToCruise idle LED is SlowPulse
    EXPECT_TRUE(ctrl.tick(20, pins).domeLed == DomeLedState::SlowPulse);

    // Bounce < 40ms does not toggle
    pins.domePressed = true;
    ctrl.tick(20, pins);
    pins.domePressed = false;
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isCruiseActive());

    // Debounced press toggles cruise ON; holding for 1s does NOT repeat-toggle
    pins.domePressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_TRUE(ctrl.isCruiseActive());
    for (int i = 0; i < 50; ++i) {
        const auto res = ctrl.tick(20, pins);
        EXPECT_TRUE(ctrl.isCruiseActive());
        EXPECT_TRUE(res.pwmPermille > 0u);
        EXPECT_TRUE(res.domeLed == DomeLedState::SolidOn);
    }
    EXPECT_EQ(ctrl.currentPermille(), 450u); // default target 45%

    // Release and press again toggles OFF and soft-stops
    pins.domePressed = false;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    pins.domePressed = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isCruiseActive());
    EXPECT_TRUE(ctrl.currentPermille() < 450u);

    // Web UI Go/Stop/ToggleGo in TapToCruise
    ctrl.setCruiseGo(true);
    EXPECT_TRUE(ctrl.isCruiseActive());
    ctrl.toggleGo();
    EXPECT_FALSE(ctrl.isCruiseActive());
    ctrl.toggleGo();
    EXPECT_TRUE(ctrl.isCruiseActive());

    // Mode switch while driving MUST clear cruiseActive/webGoActive and ramp to 0
    for (int i = 0; i < 10; ++i) {
        ctrl.tick(20, InputPins{});
    }
    EXPECT_TRUE(ctrl.currentPermille() > 0u);
    ctrl.setMode(DriveMode::FootPedal);
    EXPECT_FALSE(ctrl.isCruiseActive());
    EXPECT_FALSE(ctrl.isWebGoActive());

    for (int i = 0; i < 30; ++i) {
        ctrl.tick(20, InputPins{});
    }
    EXPECT_EQ(ctrl.currentPermille(), 0u);

    // FootPedal mode: drive while pedal held, release targets 0
    InputPins pedalDown{};
    pedalDown.pedalPressed = true;
    ctrl.tick(20, pedalDown);
    ctrl.tick(20, pedalDown);
    ctrl.tick(20, pedalDown);
    for (int i = 0; i < 25; ++i) {
        ctrl.tick(20, pedalDown);
    }
    EXPECT_EQ(ctrl.currentPermille(), 450u);

    ctrl.tick(20, InputPins{});
    ctrl.tick(20, InputPins{});
    const auto releaseTick = ctrl.tick(20, InputPins{});
    EXPECT_TRUE(releaseTick.pwmPermille < 450u);

    // FootPedal Web UI Sofa Go + Dome button safe stop without latching cruise
    ctrl.setCruiseGo(true);
    EXPECT_TRUE(ctrl.isWebGoActive());
    EXPECT_FALSE(ctrl.isCruiseActive());
    ctrl.tick(20, InputPins{});
    EXPECT_TRUE(ctrl.currentPermille() > 0u);

    InputPins domeStop{};
    domeStop.domePressed = true;
    ctrl.tick(20, domeStop);
    ctrl.tick(20, domeStop);
    ctrl.tick(20, domeStop);
    EXPECT_FALSE(ctrl.isWebGoActive());
    EXPECT_FALSE(ctrl.isCruiseActive());
}

void testControllerPhysicalReverseSwitchAndReversalSafety() {
    TrainController ctrl;
    InputPins pins{};
    ctrl.initInputs(pins);

    ctrl.setCruiseGo(true);
    for (int i = 0; i < 30; ++i) {
        ctrl.tick(20, pins);
    }
    EXPECT_EQ(ctrl.currentPermille(), 450u);
    EXPECT_TRUE(ctrl.currentMotorDirection() == Direction::Forward);

    // Engage physical reverse switch (40ms debounce)
    pins.reverseSwitchOn = true;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_TRUE(ctrl.isPhysicalReverseLocked());
    EXPECT_TRUE(ctrl.direction() == Direction::Reverse);

    // Web direction request cannot override physical reverse lock
    ctrl.setDirection(Direction::Forward);
    EXPECT_TRUE(ctrl.direction() == Direction::Reverse);

    // Motor ramps down to 0, dwells 150ms, then flips to Reverse and ramps up
    bool sawZeroForward = false;
    bool flippedToReverse = false;
    uint32_t zeroTicks = 0;
    for (int i = 0; i < 60; ++i) {
        const auto res = ctrl.tick(20, pins);
        if (res.pwmPermille == 0 && res.direction == Direction::Forward) {
            sawZeroForward = true;
            ++zeroTicks;
        }
        if (res.direction == Direction::Reverse) {
            flippedToReverse = true;
        }
    }
    EXPECT_TRUE(sawZeroForward);
    EXPECT_TRUE(zeroTicks >= 7u); // >= 140-160ms dwell
    EXPECT_TRUE(flippedToReverse);
    EXPECT_TRUE(ctrl.currentMotorDirection() == Direction::Reverse);
    EXPECT_TRUE(ctrl.currentPermille() > 0u);

    // Release physical reverse switch -> returns cleanly to Forward through 0 + dwell
    pins.reverseSwitchOn = false;
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    ctrl.tick(20, pins);
    EXPECT_FALSE(ctrl.isPhysicalReverseLocked());
    EXPECT_TRUE(ctrl.direction() == Direction::Forward);

    for (int i = 0; i < 60; ++i) {
        ctrl.tick(20, pins);
    }
    EXPECT_TRUE(ctrl.currentMotorDirection() == Direction::Forward);
    EXPECT_TRUE(ctrl.currentPermille() > 0u);
}

void testControllerSpeedCapAndRiderPresets() {
    TrainController ctrl;
    ctrl.setSpeedCapPct(99);
    EXPECT_EQ(ctrl.speedCapPct(), 75u);
    ctrl.setSpeedCapPct(5);
    EXPECT_EQ(ctrl.speedCapPct(), 20u);

    ctrl.setTargetSpeedPct(100);
    EXPECT_EQ(ctrl.targetSpeedPct(), 75u);
    ctrl.setTargetSpeedPct(1);
    EXPECT_EQ(ctrl.targetSpeedPct(), 15u);

    ctrl.setSpeedCapPct(40);
    ctrl.setTargetSpeedPct(65);
    EXPECT_EQ(ctrl.effectiveSpeedPct(), 40u);

    ctrl.applyPreset(RiderPreset::Calm);
    EXPECT_EQ(ctrl.speedCapPct(), 45u);
    EXPECT_EQ(ctrl.targetSpeedPct(), 40u);
    EXPECT_EQ(ctrl.softStartMs(), 1100u);
    EXPECT_EQ(ctrl.softStopMs(), 700u);
    EXPECT_EQ(ctrl.effectiveSpeedPct(), 40u);

    ctrl.applyPreset(RiderPreset::Track);
    EXPECT_EQ(ctrl.speedCapPct(), 55u);
    EXPECT_EQ(ctrl.targetSpeedPct(), 50u);
    EXPECT_EQ(ctrl.softStartMs(), 1000u);
    EXPECT_EQ(ctrl.softStopMs(), 600u);
    EXPECT_EQ(ctrl.effectiveSpeedPct(), 50u);

    ctrl.applyPreset(RiderPreset::Sibling);
    EXPECT_EQ(ctrl.speedCapPct(), 70u);
    EXPECT_EQ(ctrl.targetSpeedPct(), 65u);
    EXPECT_EQ(ctrl.softStartMs(), 1300u);
    EXPECT_EQ(ctrl.softStopMs(), 700u);
    EXPECT_EQ(ctrl.effectiveSpeedPct(), 65u);
}

void testControllerSfxButtonsEdgeAndCooldown() {
    TrainController ctrl;
    ctrl.initInputs(InputPins{});

    InputPins sfx1{};
    sfx1.sfx1Pressed = true;

    // First sample + 20ms not debounced yet
    EXPECT_EQ(ctrl.tick(20, sfx1).triggeredSfxTrack, 0u);
    EXPECT_EQ(ctrl.tick(20, sfx1).triggeredSfxTrack, 0u);
    // 40ms stable triggers track 1 once
    EXPECT_EQ(ctrl.tick(20, sfx1).triggeredSfxTrack, 1u);

    // Holding does not retrigger
    for (int i = 0; i < 40; ++i) {
        EXPECT_EQ(ctrl.tick(20, sfx1).triggeredSfxTrack, 0u);
    }

    // Cooldown (800ms > 500ms) already expired while holding; release and press SFX2
    InputPins sfx2{};
    sfx2.sfx2Pressed = true;
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, sfx2);
    ctrl.tick(20, sfx2);
    EXPECT_EQ(ctrl.tick(20, sfx2).triggeredSfxTrack, 2u);

    // Release (3 ticks) + press sfx3 (3 ticks) = 120ms (< 500ms cooldown) -> blocked
    InputPins sfx3{};
    sfx3.sfx3Pressed = true;
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, InputPins{});
    ctrl.tick(20, sfx3);
    ctrl.tick(20, sfx3);
    EXPECT_EQ(ctrl.tick(20, sfx3).triggeredSfxTrack, 0u);

    // Wait remaining cooldown (> 500ms), release & re-press sfx3 -> triggers 3
    for (int i = 0; i < 25; ++i) {
        ctrl.tick(20, InputPins{});
    }
    ctrl.tick(20, sfx3);
    ctrl.tick(20, sfx3);
    EXPECT_EQ(ctrl.tick(20, sfx3).triggeredSfxTrack, 3u);
}

void testControllerDomeLedAndEstop() {
    TrainController ctrl;
    ctrl.initInputs(InputPins{});

    // Stopped + lowBattery => FastAlertBlink
    EXPECT_TRUE(ctrl.tick(20, InputPins{}, true).domeLed == DomeLedState::FastAlertBlink);

    // Driving + lowBattery => SolidOn
    ctrl.setCruiseGo(true);
    const auto drivingRes = ctrl.tick(20, InputPins{}, true);
    EXPECT_TRUE(drivingRes.pwmPermille > 0u);
    EXPECT_TRUE(drivingRes.domeLed == DomeLedState::SolidOn);

    // E-Stop latches until explicit clearEmergencyStop
    ctrl.emergencyStop();
    EXPECT_TRUE(ctrl.isEmergencyStopped());
    ctrl.setCruiseGo(true);
    ctrl.toggleGo();
    InputPins dome{};
    dome.domePressed = true;
    ctrl.tick(20, dome);
    const auto estopRes = ctrl.tick(20, dome);
    EXPECT_EQ(estopRes.pwmPermille, 0u);
    EXPECT_FALSE(estopRes.motorEnable);
    EXPECT_TRUE(estopRes.domeLed == DomeLedState::FastAlertBlink);

    ctrl.clearEmergencyStop();
    EXPECT_FALSE(ctrl.isEmergencyStopped());
    EXPECT_TRUE(ctrl.tick(20, InputPins{}).domeLed == DomeLedState::SlowPulse);
}

// -----------------------------------------------------------------------------
// 3. ControlParser Tests
// -----------------------------------------------------------------------------
void testControlParserValidPayloads() {
    {
        const auto res = ControlParser::parse("{}");
        EXPECT_TRUE(res.ok);
        EXPECT_FALSE(res.command.action.has_value());
    }
    {
        const auto res = ControlParser::parse(
            R"({
                "action": "toggle_go",
                "preset": "sibling",
                "mode": "foot_pedal",
                "direction": "reverse",
                "targetSpeedPct": 65,
                "speedCapPct": 70,
                "softStartMs": 1200,
                "softStopMs": 700,
                "reversalDwellMs": 200,
                "volume": 16,
                "sensoryMaxVolume": 20,
                "track": 3,
                "extraObj": {"nested": [1, true, null, "x"]}
            })");
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.command.action == ControlAction::ToggleGo);
        EXPECT_TRUE(res.command.preset == RiderPreset::Sibling);
        EXPECT_TRUE(res.command.mode == DriveMode::FootPedal);
        EXPECT_TRUE(res.command.direction == Direction::Reverse);
        EXPECT_TRUE(res.command.targetSpeedPct == 65);
        EXPECT_TRUE(res.command.speedCapPct == 70);
        EXPECT_TRUE(res.command.softStartMs == 1200);
        EXPECT_TRUE(res.command.softStopMs == 700);
        EXPECT_TRUE(res.command.reversalDwellMs == 200);
        EXPECT_TRUE(res.command.volume == 16);
        EXPECT_TRUE(res.command.sensoryMaxVolume == 20);
        EXPECT_TRUE(res.command.track == uint16_t{3});
    }

    // All drive mode variants
    {
        const auto m1 = ControlParser::parse(R"({"mode":"go_stop_domes"})");
        EXPECT_TRUE(m1.ok);
        EXPECT_TRUE(m1.command.mode == DriveMode::GoStopDomes);
        const auto m2 = ControlParser::parse(R"({"mode":"tap_to_cruise"})");
        EXPECT_TRUE(m2.ok);
        EXPECT_TRUE(m2.command.mode == DriveMode::TapToCruise);
        const auto m3 = ControlParser::parse(R"({"mode":"foot_pedal"})");
        EXPECT_TRUE(m3.ok);
        EXPECT_TRUE(m3.command.mode == DriveMode::FootPedal);
    }

    // All action enum variants
    const char* actions[] = {"go", "stop", "toggle_go", "estop", "clear_estop", "stop_audio", "save"};
    for (const char* act : actions) {
        const auto res = ControlParser::parse(std::string("{\"action\":\"") + act + "\"}");
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.command.action.has_value());
    }
}

void testControlParserRejectsMalformedPayloadsCleanly() {
    const char* badPayloads[] = {
        "",
        "   ",
        "[]",
        "{\"action\":\"go\"",
        "{\"action\":\"go\"} trailing",
        "{\"action\":123}",
        "{\"action\":\"unknown\"}",
        "{\"preset\":\"ludicrous\"}",
        "{\"mode\":\"joystick\"}",
        "{\"direction\":\"sideways\"}",
        "{\"targetSpeedPct\":\"50\"}",
        "{\"targetSpeedPct\":45.5}",
        "{\"targetSpeedPct\":01}",
        "{\"speedCapPct\":1e2}",
        "{\"volume\":true}",
        "{\"track\":0}",
        "{\"track\":10000}",
        "{\"track\":-5}",
        "{\"targetSpeedPct\":50, \"action\":\"invalid\"}",
        "{\"extra\":[1,2,]}",
        "{\"bad\":\"\x01\"}",
    };

    TrainController ctrl;
    DfPlayerProtocol df(14, 18);
    for (const char* payload : badPayloads) {
        const auto res = ControlParser::parse(payload);
        EXPECT_FALSE(res.ok);
        EXPECT_FALSE(res.error.empty());
    }

    // Confirm controller/dfPlayer remain at defaults when invalid JSON is rejected
    EXPECT_EQ(ctrl.targetSpeedPct(), 45u);
    EXPECT_EQ(df.volume(), 14u);
    EXPECT_EQ(df.sensoryMaxVolume(), 18u);
}

void testRegressionStopAudioWithVolumeAndTrackDoesNotDropFrame() {
    TrainController ctrl;
    DfPlayerProtocol df(14, 18);

    const auto parsed = ControlParser::parse(
        R"({"action":"stop_audio","sensoryMaxVolume":10,"volume":8,"track":3})");
    EXPECT_TRUE(parsed.ok);

    const auto audioOut = ctrl.applyControl(parsed.command, &df);
    EXPECT_EQ(audioOut.count, 5u);
    EXPECT_EQ(df.sensoryMaxVolume(), 10u);
    EXPECT_EQ(df.volume(), 8u);

    for (uint8_t i = 0; i < audioOut.count; ++i) {
        EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(audioOut.frames[i]));
    }
    EXPECT_EQ(audioOut.frames[0][3], DfPlayerProtocol::CMD_STOP);
    EXPECT_EQ(audioOut.frames[4][3], DfPlayerProtocol::CMD_PLAY_MP3);
    EXPECT_EQ(audioOut.frames[4][6], 3u);
}

void testRegressionLargeDtDoesNotWrapUint32() {
    MotorRamp ramp(1000, 600, 150);
    EXPECT_EQ(ramp.update(4294968u, 1000, Direction::Forward), 1000u);

    DebouncedInput debounced;
    debounced.init(false);
    debounced.update(true, 20u, 40u);
    EXPECT_FALSE(debounced.stableState);
    debounced.update(true, 20u, 40u);
    EXPECT_FALSE(debounced.stableState);
    debounced.update(true, std::numeric_limits<uint32_t>::max(), 40u);
    EXPECT_TRUE(debounced.stableState);
    EXPECT_TRUE(debounced.justPressed);
}

void testRegressionBatteryCalibrationRejectsNonFinite() {
    BatteryMonitor batt(1.0f);
    batt.setCalibrationFactor(std::numeric_limits<float>::infinity());
    EXPECT_NEAR(batt.calibrationFactor(), 1.0f, 1e-6);

    batt.setCalibrationFactor(std::numeric_limits<float>::quiet_NaN());
    EXPECT_NEAR(batt.calibrationFactor(), 1.0f, 1e-6);

    batt.setCalibrationFactor(-0.5f);
    EXPECT_NEAR(batt.calibrationFactor(), 1.0f, 1e-6);
}

void testControllerApplyControlWithDfPlayer() {
    TrainController ctrl;
    DfPlayerProtocol df(14, 18);

    const auto parsed = ControlParser::parse(
        R"({"preset":"calm","sensoryMaxVolume":10,"volume":25,"track":2})");
    EXPECT_TRUE(parsed.ok);

    const auto audioOut = ctrl.applyControl(parsed.command, &df);
    EXPECT_EQ(ctrl.speedCapPct(), 45u);
    EXPECT_EQ(ctrl.targetSpeedPct(), 40u);
    EXPECT_EQ(df.sensoryMaxVolume(), 10u);
    EXPECT_EQ(df.volume(), 10u);

    // Expect: cap drop setVolume(10), setVolume(25->10), playTrack(2) -> setVolume(10) + play(2)
    EXPECT_EQ(audioOut.count, 4u);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(audioOut.frames[0]));
    EXPECT_EQ(audioOut.frames[0][3], DfPlayerProtocol::CMD_SET_VOLUME);
    EXPECT_EQ(audioOut.frames[0][6], 10u);
    EXPECT_EQ(audioOut.frames[2][3], DfPlayerProtocol::CMD_SET_VOLUME);
    EXPECT_EQ(audioOut.frames[2][6], 10u);
    EXPECT_EQ(audioOut.frames[3][3], DfPlayerProtocol::CMD_PLAY_MP3);
    EXPECT_EQ(audioOut.frames[3][6], 2u);
}

// -----------------------------------------------------------------------------
// 4. DfPlayerProtocol Tests
// -----------------------------------------------------------------------------
void testDfPlayerPacketFormatAndChecksums() {
    // Set volume 14: sum = 0xFF + 0x06 + 0x06 + 0x00 + 0x00 + 0x0E = 0x0119; 0 - 0x0119 = 0xFEE7
    const auto vol14 = DfPlayerProtocol::buildFrame(DfPlayerProtocol::CMD_SET_VOLUME, 14);
    const DfPlayerProtocol::Frame expectedVol14{{
        0x7E, 0xFF, 0x06, 0x06, 0x00, 0x00, 0x0E, 0xFE, 0xE7, 0xEF
    }};
    EXPECT_TRUE(vol14 == expectedVol14);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(vol14));

    // Play track 1: sum = 0xFF + 0x06 + 0x12 + 0x00 + 0x00 + 0x01 = 0x0118; 0 - 0x0118 = 0xFEE8
    const auto play1 = DfPlayerProtocol::buildFrame(DfPlayerProtocol::CMD_PLAY_MP3, 1);
    const DfPlayerProtocol::Frame expectedPlay1{{
        0x7E, 0xFF, 0x06, 0x12, 0x00, 0x00, 0x01, 0xFE, 0xE8, 0xEF
    }};
    EXPECT_TRUE(play1 == expectedPlay1);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(play1));

    // Stop: sum = 0xFF + 0x06 + 0x16 = 0x011B; 0 - 0x011B = 0xFEE5
    DfPlayerProtocol df;
    const auto stopFrame = df.stop();
    const DfPlayerProtocol::Frame expectedStop{{
        0x7E, 0xFF, 0x06, 0x16, 0x00, 0x00, 0x00, 0xFE, 0xE5, 0xEF
    }};
    EXPECT_TRUE(stopFrame == expectedStop);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(stopFrame));
}

void testDfPlayerSensoryVolumeCapAndPrePlaySync() {
    DfPlayerProtocol df;
    EXPECT_EQ(df.sensoryMaxVolume(), 18u);
    EXPECT_EQ(df.volume(), 14u);

    // Request 30 -> clamped to 18
    const auto fClamp = df.setVolume(30);
    EXPECT_EQ(df.volume(), 18u);
    EXPECT_EQ(fClamp[3], DfPlayerProtocol::CMD_SET_VOLUME);
    EXPECT_EQ(fClamp[6], 18u);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(fClamp));

    // Set volume to 14, then lower sensory cap to 10 -> immediately drops to 10 & emits frame
    df.setVolume(14);
    EXPECT_EQ(df.volume(), 14u);
    DfPlayerProtocol::Frame dropFrame{};
    EXPECT_TRUE(df.setSensoryMaxVolume(10, dropFrame));
    EXPECT_EQ(df.sensoryMaxVolume(), 10u);
    EXPECT_EQ(df.volume(), 10u);
    EXPECT_EQ(dropFrame[3], DfPlayerProtocol::CMD_SET_VOLUME);
    EXPECT_EQ(dropFrame[6], 10u);

    // Raising cap does NOT jump volume upward
    DfPlayerProtocol::Frame unused{};
    EXPECT_FALSE(df.setSensoryMaxVolume(20, unused));
    EXPECT_EQ(df.sensoryMaxVolume(), 20u);
    EXPECT_EQ(df.volume(), 10u);

    // playTrack emits setVolume(effectiveVolume) immediately before 0x12
    const auto pf = df.playTrack(4);
    EXPECT_EQ(pf.volumeFrame[3], DfPlayerProtocol::CMD_SET_VOLUME);
    EXPECT_EQ(pf.volumeFrame[6], 10u);
    EXPECT_EQ(pf.playFrame[3], DfPlayerProtocol::CMD_PLAY_MP3);
    EXPECT_EQ(pf.playFrame[6], 4u);
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(pf.volumeFrame));
    EXPECT_TRUE(DfPlayerProtocol::verifyChecksum(pf.playFrame));
}

void testDfPlayerRxParserNoiseAndResync() {
    DfPlayerProtocol df;
    EXPECT_FALSE(df.isAudioReady());

    // Random noise before start byte
    EXPECT_FALSE(df.feedRxByte(0x00));
    EXPECT_FALSE(df.feedRxByte(0x55));
    EXPECT_FALSE(df.feedRxByte(0xFF));

    // False 0x7E followed by garbage containing a real 0x7E ready frame
    const auto readyFrame = DfPlayerProtocol::buildFrame(DfPlayerProtocol::CMD_READY, 0x0002);
    EXPECT_FALSE(df.feedRxByte(0x7E));
    EXPECT_FALSE(df.feedRxByte(0x01));
    EXPECT_FALSE(df.feedRxByte(0x02));

    bool completed = false;
    for (uint8_t b : readyFrame) {
        if (df.feedRxByte(b)) {
            completed = true;
        }
    }
    EXPECT_TRUE(completed);
    EXPECT_TRUE(df.isAudioReady());
    EXPECT_EQ(df.lastRxCommand(), DfPlayerProtocol::CMD_READY);
}

// -----------------------------------------------------------------------------
// 5. BatteryMonitor Tests
// -----------------------------------------------------------------------------
void testBatteryMonitorDividerAndTrimmedMean() {
    EXPECT_NEAR(BatteryMonitor::DIVIDER_RATIO, 115.0f / 15.0f, 1e-5);

    // 16 samples: 4 low outliers (100), 8 nominal (2000), 4 high outliers (4000)
    const std::array<uint16_t, 16> samples{{
        4000, 100, 2004, 1996, 100, 2000, 2000, 4000,
        1998, 2002, 100, 2000, 2000, 4000, 100, 4000
    }};
    EXPECT_EQ(BatteryMonitor::trimmedMean16(samples), 2000u);

    // 21.0V * (15/115) = 2.73913V = 2739 mV
    const float v = BatteryMonitor::voltageFromAdcMilliVolts(2739, 1.0f);
    EXPECT_NEAR(v, 20.999f, 0.01);

    const float vCal = BatteryMonitor::voltageFromAdcMilliVolts(2739, 1.02f);
    EXPECT_NEAR(vCal, 21.419f, 0.01);
}

void testBatteryMonitorCurveUsbBenchEmaAndHysteresis() {
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(15.50f), 0u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(16.20f), 5u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(17.00f), 15u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(17.80f), 30u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(18.40f), 45u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(19.00f), 60u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(19.60f), 75u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(20.20f), 90u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(20.80f), 100u);
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(21.20f), 100u);
    // Midpoint interpolation: 18.10V is halfway between 17.80V (30%) and 18.40V (45%) -> 37.5 -> 38%
    EXPECT_EQ(BatteryMonitor::voltageToPercentage(18.10f), 38u);

    BatteryMonitor batt;
    // USB bench mode (<3.0V -> 0.0V / 0%)
    batt.updateFromVoltage(2.50f);
    EXPECT_NEAR(batt.voltage(), 0.0f, 1e-5);
    EXPECT_EQ(batt.percentage(), 0u);
    EXPECT_FALSE(batt.isPackConnected());
    EXPECT_FALSE(batt.isLowBattery());

    // EMA smoothing (alpha = 0.20)
    batt.updateFromVoltage(20.00f);
    EXPECT_NEAR(batt.voltage(), 20.00f, 1e-4);
    batt.updateFromVoltage(18.00f);
    EXPECT_NEAR(batt.voltage(), 19.60f, 1e-4);
    EXPECT_EQ(batt.percentage(), 75u);

    // Low-battery hysteresis: <=16.20V triggers when >=10V; stays latched at 16.40V; clears >=16.60V
    batt.reset();
    batt.updateFromVoltage(16.20f);
    EXPECT_TRUE(batt.isPackConnected());
    EXPECT_TRUE(batt.isLowBattery());

    for (int i = 0; i < 30; ++i) {
        batt.updateFromVoltage(16.40f);
    }
    EXPECT_NEAR(batt.voltage(), 16.40f, 0.01);
    EXPECT_TRUE(batt.isLowBattery());

    for (int i = 0; i < 40; ++i) {
        batt.updateFromVoltage(16.65f);
    }
    EXPECT_TRUE(batt.voltage() >= 16.60f);
    EXPECT_FALSE(batt.isLowBattery());

    // Dropping back to 16.40V does NOT re-trigger until <= 16.20V
    for (int i = 0; i < 30; ++i) {
        batt.updateFromVoltage(16.40f);
    }
    EXPECT_FALSE(batt.isLowBattery());
}

// -----------------------------------------------------------------------------
// 6. GPIO Uniqueness & WebUiHtml Smoke Checks
// -----------------------------------------------------------------------------
void testGpioUniquenessAndWebUiControls() {
    std::set<uint8_t> uniquePins;
    for (uint8_t p : kAllAssignedPins) {
        uniquePins.insert(p);
    }
    EXPECT_EQ(uniquePins.size(), sizeof(kAllAssignedPins));

    const std::string html(WEB_UI_HTML);
    const char* expectedTokens[] = {
        "/api/status",
        "/api/control",
        "rngTarget",
        "rngCap",
        "rngStart",
        "rngVol",
        "rngMaxVol",
        "modeGoStop",
        "modeTap",
        "modePedal",
        "preCalm",
        "preTrack",
        "preSibling",
        "battPct",
        "btnGo",
        "btnEstop",
        "stop_audio",
    };
    for (const char* tok : expectedTokens) {
        EXPECT_TRUE(html.find(tok) != std::string::npos);
    }
}

} // namespace

int main() {
    runTest("MotorRamp clamping and defaults", testMotorRampClampingAndDefaults);
    runTest("MotorRamp soft-start and soft-stop", testMotorRampSoftStartAndSoftStop);
    runTest("MotorRamp safe direction reversal with dwell", testMotorRampSafeDirectionReversalWithDwell);
    runTest("MotorRamp emergency stop", testMotorRampEmergencyStop);

    runTest("TrainController boot debouncer suppresses false edge", testControllerBootDebounceSuppressesFalseEdge);
    runTest("TrainController pedal neutral-start interlock", testControllerPedalNeutralStartInterlock);
    runTest("TrainController green GO and red STOP domes mode", testControllerGoStopDomesMode);
    runTest("TrainController tap-to-cruise and foot-pedal modes", testControllerTapToCruiseAndFootPedalModes);
    runTest("TrainController physical reverse switch and reversal safety", testControllerPhysicalReverseSwitchAndReversalSafety);
    runTest("TrainController speed cap and rider presets", testControllerSpeedCapAndRiderPresets);
    runTest("TrainController SFX dome edge trigger and cooldown", testControllerSfxButtonsEdgeAndCooldown);
    runTest("TrainController dome LED transitions and E-Stop latch", testControllerDomeLedAndEstop);

    runTest("ControlParser valid JSON payloads", testControlParserValidPayloads);
    runTest("ControlParser rejects malformed payloads cleanly", testControlParserRejectsMalformedPayloadsCleanly);
    runTest("TrainController applyControl with DfPlayerProtocol", testControllerApplyControlWithDfPlayer);

    runTest("DfPlayerProtocol packet format and checksums", testDfPlayerPacketFormatAndChecksums);
    runTest("DfPlayerProtocol sensory volume cap and pre-play sync", testDfPlayerSensoryVolumeCapAndPrePlaySync);
    runTest("DfPlayerProtocol RX noise and frame resync", testDfPlayerRxParserNoiseAndResync);

    runTest("BatteryMonitor divider ratio and trimmedMean16", testBatteryMonitorDividerAndTrimmedMean);
    runTest("BatteryMonitor 5S curve, USB bench, EMA and hysteresis", testBatteryMonitorCurveUsbBenchEmaAndHysteresis);

    runTest("GPIO uniqueness and WebUiHtml controls", testGpioUniquenessAndWebUiControls);

    runTest("Regression: stop_audio + cap + volume + track does not drop play frame",
            testRegressionStopAudioWithVolumeAndTrackDoesNotDropFrame);
    runTest("Regression: large dtMs does not wrap uint32_t in MotorRamp or DebouncedInput",
            testRegressionLargeDtDoesNotWrapUint32);
    runTest("Regression: BatteryMonitor rejects non-finite calibration factor",
            testRegressionBatteryCalibrationRejectsNonFinite);

    std::printf("\nSummary: %d/%d tests passed\n", gTestsRun - gTestsFailed, gTestsRun);
    if (!gFailures.empty()) {
        for (const auto& f : gFailures) {
            std::printf("  %s:%d: %s\n", f.testName, f.line, f.message.c_str());
        }
        return 1;
    }
    return 0;
}
