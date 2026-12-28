#include "TrainController.h"

#include <algorithm>

namespace train_core {

namespace {
template <typename T>
T clampVal(T val, T lo, T hi) {
    return std::max(lo, std::min(val, hi));
}
} // namespace

void DebouncedInput::init(bool initialActive) {
    stableState = initialActive;
    lastSample = initialActive;
    elapsedMs = 0;
    justPressed = false;
}

void DebouncedInput::update(bool rawActive, uint32_t dtMs, uint32_t debounceMs) {
    justPressed = false;
    if (rawActive != lastSample) {
        lastSample = rawActive;
        elapsedMs = 0;
    } else if (rawActive != stableState) {
        if (dtMs >= debounceMs || elapsedMs >= debounceMs - dtMs) {
            elapsedMs = debounceMs;
        } else {
            elapsedMs += dtMs;
        }
        if (elapsedMs >= debounceMs) {
            stableState = rawActive;
            elapsedMs = 0;
            if (stableState) {
                justPressed = true;
            }
        }
    } else {
        elapsedMs = 0;
    }
}

TrainController::TrainController() = default;

void TrainController::initInputs(const InputPins& bootPins) {
    domeDebouncer_.init(bootPins.domePressed);
    stopDebouncer_.init(bootPins.stopPressed);
    pedalDebouncer_.init(bootPins.pedalPressed);
    reverseDebouncer_.init(bootPins.reverseSwitchOn);
    sfx1Debouncer_.init(bootPins.sfx1Pressed);
    sfx2Debouncer_.init(bootPins.sfx2Pressed);
    sfx3Debouncer_.init(bootPins.sfx3Pressed);

    physicalReverseLocked_ = bootPins.reverseSwitchOn;
    prevPhysicalReverseLocked_ = physicalReverseLocked_;
    if (physicalReverseLocked_) {
        direction_ = Direction::Reverse;
    }

    if (mode_ == DriveMode::FootPedal && bootPins.pedalPressed) {
        pedalInterlocked_ = true;
    }
}

void TrainController::setMode(DriveMode newMode) {
    if (newMode == mode_) {
        return;
    }
    mode_ = newMode;
    cruiseActive_ = false;
    webGoActive_ = false;
    if (mode_ == DriveMode::FootPedal) {
        if (pedalDebouncer_.stableState) {
            pedalInterlocked_ = true;
        }
    } else {
        pedalInterlocked_ = false;
    }
}

void TrainController::setDirection(Direction dir) {
    if (physicalReverseLocked_) {
        direction_ = Direction::Reverse;
        return;
    }
    direction_ = dir;
}

void TrainController::setSpeedCapPct(int32_t pct) {
    speedCapPct_ = static_cast<uint8_t>(
        clampVal<int32_t>(pct, kMinSpeedCapPct, kHardMaxSpeedPct));
}

void TrainController::setTargetSpeedPct(int32_t pct) {
    targetSpeedPct_ = static_cast<uint8_t>(
        clampVal<int32_t>(pct, kMinTargetSpeedPct, kHardMaxSpeedPct));
}

void TrainController::setSoftStartMs(int32_t ms) {
    const int32_t clamped =
        clampVal<int32_t>(ms, MotorRamp::MIN_SOFT_START_MS, MotorRamp::MAX_SOFT_START_MS);
    ramp_.setSoftStartMs(static_cast<uint16_t>(clamped));
}

void TrainController::setSoftStopMs(int32_t ms) {
    const int32_t clamped =
        clampVal<int32_t>(ms, MotorRamp::MIN_SOFT_STOP_MS, MotorRamp::MAX_SOFT_STOP_MS);
    ramp_.setSoftStopMs(static_cast<uint16_t>(clamped));
}

void TrainController::setReversalDwellMs(int32_t ms) {
    const int32_t clamped =
        clampVal<int32_t>(ms, MotorRamp::MIN_REVERSAL_DWELL_MS, MotorRamp::MAX_REVERSAL_DWELL_MS);
    ramp_.setReversalDwellMs(static_cast<uint16_t>(clamped));
}

void TrainController::applyPreset(RiderPreset preset) {
    switch (preset) {
        case RiderPreset::Calm:
            setSpeedCapPct(45);
            setTargetSpeedPct(40);
            setSoftStartMs(1100);
            setSoftStopMs(700);
            break;
        case RiderPreset::Sibling:
            setSpeedCapPct(70);
            setTargetSpeedPct(65);
            setSoftStartMs(1300);
            setSoftStopMs(700);
            break;
        case RiderPreset::Track:
        default:
            setSpeedCapPct(55);
            setTargetSpeedPct(50);
            setSoftStartMs(1000);
            setSoftStopMs(600);
            break;
    }
}

void TrainController::setCruiseGo(bool go) {
    if (!go) {
        cruiseActive_ = false;
        webGoActive_ = false;
        return;
    }
    if (ramp_.isEmergencyStopped()) {
        return;
    }
    if (mode_ == DriveMode::GoStopDomes || mode_ == DriveMode::TapToCruise) {
        cruiseActive_ = true;
    } else {
        webGoActive_ = true;
    }
}

void TrainController::toggleGo() {
    if (ramp_.isEmergencyStopped()) {
        return;
    }
    if (mode_ == DriveMode::GoStopDomes || mode_ == DriveMode::TapToCruise) {
        const bool active = cruiseActive_ || webGoActive_;
        cruiseActive_ = !active;
        webGoActive_ = false;
    } else {
        webGoActive_ = !webGoActive_;
        cruiseActive_ = false;
    }
}

void TrainController::emergencyStop() {
    ramp_.emergencyStop();
    cruiseActive_ = false;
    webGoActive_ = false;
}

void TrainController::clearEmergencyStop() {
    ramp_.clearEmergencyStop();
    cruiseActive_ = false;
    webGoActive_ = false;
    if (mode_ == DriveMode::FootPedal && pedalDebouncer_.stableState) {
        pedalInterlocked_ = true;
    }
}

uint8_t TrainController::effectiveSpeedPct() const {
    return std::min(std::min(targetSpeedPct_, speedCapPct_), kHardMaxSpeedPct);
}

TickResult TrainController::tick(uint32_t dtMs, const InputPins& rawPins, bool lowBattery) {
    domeDebouncer_.update(rawPins.domePressed, dtMs, kDebounceMs);
    stopDebouncer_.update(rawPins.stopPressed, dtMs, kDebounceMs);
    pedalDebouncer_.update(rawPins.pedalPressed, dtMs, kDebounceMs);
    reverseDebouncer_.update(rawPins.reverseSwitchOn, dtMs, kDebounceMs);
    sfx1Debouncer_.update(rawPins.sfx1Pressed, dtMs, kDebounceMs);
    sfx2Debouncer_.update(rawPins.sfx2Pressed, dtMs, kDebounceMs);
    sfx3Debouncer_.update(rawPins.sfx3Pressed, dtMs, kDebounceMs);

    physicalReverseLocked_ = reverseDebouncer_.stableState;
    if (physicalReverseLocked_) {
        direction_ = Direction::Reverse;
    } else if (prevPhysicalReverseLocked_) {
        direction_ = Direction::Forward;
    }
    prevPhysicalReverseLocked_ = physicalReverseLocked_;

    if (pedalInterlocked_ && !pedalDebouncer_.stableState) {
        pedalInterlocked_ = false;
    }

    uint16_t pwmPermille = 0;
    if (ramp_.isEmergencyStopped()) {
        cruiseActive_ = false;
        webGoActive_ = false;
        pwmPermille = ramp_.update(dtMs, 0, direction_);
    } else {
        // Dedicated Red STOP button always wins and works in every drive mode.
        if (stopDebouncer_.justPressed) {
            cruiseActive_ = false;
            webGoActive_ = false;
        } else if (domeDebouncer_.justPressed) {
            if (mode_ == DriveMode::GoStopDomes) {
                // Dedicated Green GO dome (or parallel handlebar GO): idempotent GO.
                cruiseActive_ = true;
                webGoActive_ = false;
            } else if (mode_ == DriveMode::TapToCruise) {
                const bool currentlyActive = cruiseActive_ || webGoActive_;
                cruiseActive_ = !currentlyActive;
                webGoActive_ = false;
            } else {
                // In FootPedal mode, dome button acts as an immediate calm stop.
                cruiseActive_ = false;
                webGoActive_ = false;
            }
        }

        bool shouldDrive = false;
        if (mode_ == DriveMode::GoStopDomes || mode_ == DriveMode::TapToCruise) {
            shouldDrive = cruiseActive_ || webGoActive_;
        } else {
            const bool pedalGo = pedalDebouncer_.stableState && !pedalInterlocked_;
            shouldDrive = pedalGo || webGoActive_;
        }

        const uint16_t targetPermille =
            shouldDrive ? static_cast<uint16_t>(effectiveSpeedPct() * 10u) : 0u;
        pwmPermille = ramp_.update(dtMs, targetPermille, direction_);
    }

    const bool motorEnable = !ramp_.isEmergencyStopped() && (pwmPermille > 0);
    const bool alertActive = ramp_.isEmergencyStopped() || pedalInterlocked_ || lowBattery;

    DomeLedState ledState = DomeLedState::Off;
    if (pwmPermille > 0) {
        ledState = DomeLedState::SolidOn;
    } else if (alertActive) {
        ledState = DomeLedState::FastAlertBlink;
    } else if (mode_ == DriveMode::GoStopDomes || mode_ == DriveMode::TapToCruise) {
        ledState = DomeLedState::SlowPulse;
    } else {
        ledState = DomeLedState::Off;
    }

    DomeLedState stopLedState = DomeLedState::Off;
    if (alertActive) {
        stopLedState = DomeLedState::FastAlertBlink;
    } else if (pwmPermille > 0) {
        stopLedState = DomeLedState::SolidOn;
    } else {
        stopLedState = DomeLedState::Off;
    }

    if (dtMs >= sfxCooldownRemainingMs_) {
        sfxCooldownRemainingMs_ = 0;
    } else {
        sfxCooldownRemainingMs_ -= dtMs;
    }

    uint16_t triggeredSfxTrack = 0;
    if (sfxCooldownRemainingMs_ == 0) {
        if (sfx1Debouncer_.justPressed) {
            triggeredSfxTrack = 1;
            sfxCooldownRemainingMs_ = kSfxCooldownMs;
        } else if (sfx2Debouncer_.justPressed) {
            triggeredSfxTrack = 2;
            sfxCooldownRemainingMs_ = kSfxCooldownMs;
        } else if (sfx3Debouncer_.justPressed) {
            triggeredSfxTrack = 3;
            sfxCooldownRemainingMs_ = kSfxCooldownMs;
        }
    }

    return TickResult{
        pwmPermille,
        ramp_.currentDirection(),
        motorEnable,
        ledState,
        stopLedState,
        triggeredSfxTrack,
    };
}

AudioFramesOut TrainController::applyControl(const ControlCommand& cmd, DfPlayerProtocol* dfPlayer) {
    AudioFramesOut out;

    if (cmd.preset.has_value()) {
        applyPreset(*cmd.preset);
    }
    if (cmd.mode.has_value()) {
        setMode(*cmd.mode);
    }
    if (cmd.direction.has_value()) {
        setDirection(*cmd.direction);
    }
    if (cmd.speedCapPct.has_value()) {
        setSpeedCapPct(*cmd.speedCapPct);
    }
    if (cmd.targetSpeedPct.has_value()) {
        setTargetSpeedPct(*cmd.targetSpeedPct);
    }
    if (cmd.softStartMs.has_value()) {
        setSoftStartMs(*cmd.softStartMs);
    }
    if (cmd.softStopMs.has_value()) {
        setSoftStopMs(*cmd.softStopMs);
    }
    if (cmd.reversalDwellMs.has_value()) {
        setReversalDwellMs(*cmd.reversalDwellMs);
    }

    if (cmd.action.has_value()) {
        switch (*cmd.action) {
            case ControlAction::Estop:
                emergencyStop();
                break;
            case ControlAction::ClearEstop:
                clearEmergencyStop();
                break;
            case ControlAction::Go:
                setCruiseGo(true);
                break;
            case ControlAction::Stop:
                setCruiseGo(false);
                break;
            case ControlAction::ToggleGo:
                toggleGo();
                break;
            case ControlAction::StopAudio:
                if (dfPlayer != nullptr) {
                    out.push(dfPlayer->stop());
                }
                break;
            case ControlAction::Save:
                break;
        }
    }

    if (dfPlayer != nullptr) {
        if (cmd.sensoryMaxVolume.has_value()) {
            const uint8_t cap = static_cast<uint8_t>(
                clampVal<int32_t>(*cmd.sensoryMaxVolume, 0, DfPlayerProtocol::ABSOLUTE_MAX_VOL));
            DfPlayerProtocol::Frame volFrame{};
            if (dfPlayer->setSensoryMaxVolume(cap, volFrame)) {
                out.push(volFrame);
            }
        }
        if (cmd.volume.has_value()) {
            const uint8_t req = static_cast<uint8_t>(
                clampVal<int32_t>(*cmd.volume, 0, DfPlayerProtocol::ABSOLUTE_MAX_VOL));
            out.push(dfPlayer->setVolume(req));
        }
        if (cmd.track.has_value()) {
            const auto frames = dfPlayer->playTrack(*cmd.track);
            out.push(frames.volumeFrame);
            out.push(frames.playFrame);
        }
    }

    return out;
}

} // namespace train_core
