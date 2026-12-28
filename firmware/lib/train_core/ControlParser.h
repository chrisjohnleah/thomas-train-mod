#pragma once

#include "MotorRamp.h"

#include <cstdint>
#include <optional>
#include <string>

namespace train_core {

enum class DriveMode : uint8_t {
    GoStopDomes = 0,
    TapToCruise = 1,
    FootPedal = 2,
};

enum class RiderPreset : uint8_t {
    Calm = 0,
    Track = 1,
    Sibling = 2,
};

enum class ControlAction : uint8_t {
    Go = 0,
    Stop = 1,
    ToggleGo = 2,
    Estop = 3,
    ClearEstop = 4,
    StopAudio = 5,
    Save = 6,
};

struct ControlCommand {
    std::optional<ControlAction> action;
    std::optional<RiderPreset> preset;
    std::optional<DriveMode> mode;
    std::optional<Direction> direction;
    std::optional<int32_t> targetSpeedPct;
    std::optional<int32_t> speedCapPct;
    std::optional<int32_t> softStartMs;
    std::optional<int32_t> softStopMs;
    std::optional<int32_t> reversalDwellMs;
    std::optional<int32_t> volume;
    std::optional<int32_t> sensoryMaxVolume;
    std::optional<uint16_t> track;
};

struct ControlParseResult {
    bool ok = false;
    ControlCommand command{};
    std::string error;
};

class ControlParser {
public:
    static ControlParseResult parse(const std::string& jsonBody);
};

const char* driveModeToString(DriveMode mode);
const char* directionToString(Direction dir);
const char* presetToString(RiderPreset preset);

} // namespace train_core
