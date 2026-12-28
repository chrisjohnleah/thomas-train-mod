#pragma once

#include "ControlParser.h"
#include "DfPlayerProtocol.h"
#include "MotorRamp.h"

#include <array>
#include <cstdint>

namespace train_core {

enum class DomeLedState : uint8_t {
    Off = 0,
    SlowPulse = 1,
    SolidOn = 2,
    FastAlertBlink = 3,
};

struct InputPins {
    bool domePressed = false;
    bool stopPressed = false;
    bool pedalPressed = false;
    bool reverseSwitchOn = false;
    bool sfx1Pressed = false;
    bool sfx2Pressed = false;
    bool sfx3Pressed = false;
};

struct DebouncedInput {
    bool stableState = false;
    bool lastSample = false;
    uint32_t elapsedMs = 0;
    bool justPressed = false;

    void init(bool initialActive);
    void update(bool rawActive, uint32_t dtMs, uint32_t debounceMs);
};

struct TickResult {
    uint16_t pwmPermille = 0;
    Direction direction = Direction::Forward;
    bool motorEnable = false;
    DomeLedState domeLed = DomeLedState::SlowPulse;
    DomeLedState stopLed = DomeLedState::Off;
    uint16_t triggeredSfxTrack = 0; // 0 = none, 1..3 = physical SFX button
};

struct AudioFramesOut {
    static constexpr size_t kCapacity = 8;
    std::array<DfPlayerProtocol::Frame, kCapacity> frames{};
    uint8_t count = 0;

    void push(const DfPlayerProtocol::Frame& f) {
        if (count < frames.size()) {
            frames[count++] = f;
        }
    }
};

class TrainController {
public:
    static constexpr uint8_t kHardMaxSpeedPct = 75;
    static constexpr uint8_t kMinSpeedCapPct = 20;
    static constexpr uint8_t kMinTargetSpeedPct = 15;
    static constexpr uint8_t kDefaultSpeedCapPct = 55;
    static constexpr uint8_t kDefaultTargetSpeedPct = 45;
    static constexpr uint32_t kDebounceMs = 40;
    static constexpr uint32_t kSfxCooldownMs = 500;

    TrainController();

    void initInputs(const InputPins& bootPins);

    void setMode(DriveMode newMode);
    void setDirection(Direction dir);
    void setSpeedCapPct(int32_t pct);
    void setTargetSpeedPct(int32_t pct);
    void setSoftStartMs(int32_t ms);
    void setSoftStopMs(int32_t ms);
    void setReversalDwellMs(int32_t ms);
    void applyPreset(RiderPreset preset);

    void setCruiseGo(bool go);
    void toggleGo();
    void emergencyStop();
    void clearEmergencyStop();

    TickResult tick(uint32_t dtMs, const InputPins& rawPins, bool lowBattery = false);

    AudioFramesOut applyControl(const ControlCommand& cmd, DfPlayerProtocol* dfPlayer = nullptr);

    DriveMode mode() const { return mode_; }
    Direction direction() const { return direction_; }
    Direction currentMotorDirection() const { return ramp_.currentDirection(); }
    uint16_t currentPermille() const { return ramp_.currentPermille(); }
    uint8_t currentDutyPct() const { return static_cast<uint8_t>((ramp_.currentPermille() + 5u) / 10u); }
    uint8_t targetSpeedPct() const { return targetSpeedPct_; }
    uint8_t speedCapPct() const { return speedCapPct_; }
    uint8_t effectiveSpeedPct() const;
    uint16_t softStartMs() const { return ramp_.softStartMs(); }
    uint16_t softStopMs() const { return ramp_.softStopMs(); }
    uint16_t reversalDwellMs() const { return ramp_.reversalDwellMs(); }

    bool isDriving() const { return ramp_.currentPermille() > 0; }
    bool isCruiseActive() const { return cruiseActive_; }
    bool isWebGoActive() const { return webGoActive_; }
    bool isEmergencyStopped() const { return ramp_.isEmergencyStopped(); }
    bool isPedalInterlocked() const { return pedalInterlocked_; }
    bool isPhysicalReverseLocked() const { return physicalReverseLocked_; }
    bool isDomePressed() const { return domeDebouncer_.stableState; }
    bool isStopPressed() const { return stopDebouncer_.stableState; }
    bool isPedalPressed() const { return pedalDebouncer_.stableState; }

    MotorRamp& ramp() { return ramp_; }
    const MotorRamp& ramp() const { return ramp_; }

private:
    MotorRamp ramp_;
    DriveMode mode_ = DriveMode::GoStopDomes;
    Direction direction_ = Direction::Forward;

    uint8_t speedCapPct_ = kDefaultSpeedCapPct;
    uint8_t targetSpeedPct_ = kDefaultTargetSpeedPct;

    bool cruiseActive_ = false;
    bool webGoActive_ = false;
    bool pedalInterlocked_ = false;
    bool physicalReverseLocked_ = false;
    bool prevPhysicalReverseLocked_ = false;

    uint32_t sfxCooldownRemainingMs_ = 0;

    DebouncedInput domeDebouncer_{};
    DebouncedInput stopDebouncer_{};
    DebouncedInput pedalDebouncer_{};
    DebouncedInput reverseDebouncer_{};
    DebouncedInput sfx1Debouncer_{};
    DebouncedInput sfx2Debouncer_{};
    DebouncedInput sfx3Debouncer_{};
};

} // namespace train_core
