#pragma once

#include <cstdint>

namespace train_core {

enum class Direction : uint8_t {
    Forward = 0,
    Reverse = 1,
};

class MotorRamp {
public:
    static constexpr uint16_t MAX_PERMILLE = 1000;
    static constexpr uint16_t MIN_SOFT_START_MS = 250;
    static constexpr uint16_t MAX_SOFT_START_MS = 4000;
    static constexpr uint16_t MIN_SOFT_STOP_MS = 150;
    static constexpr uint16_t MAX_SOFT_STOP_MS = 3000;
    static constexpr uint16_t MIN_REVERSAL_DWELL_MS = 0;
    static constexpr uint16_t MAX_REVERSAL_DWELL_MS = 500;

    explicit MotorRamp(uint16_t softStartMs = 1000,
                       uint16_t softStopMs = 600,
                       uint16_t reversalDwellMs = 150);

    void setSoftStartMs(uint16_t ms);
    void setSoftStopMs(uint16_t ms);
    void setReversalDwellMs(uint16_t ms);

    uint16_t softStartMs() const { return softStartMs_; }
    uint16_t softStopMs() const { return softStopMs_; }
    uint16_t reversalDwellMs() const { return reversalDwellMs_; }

    void emergencyStop();
    void clearEmergencyStop();
    bool isEmergencyStopped() const { return eStop_; }

    uint16_t update(uint32_t dtMs, uint16_t targetPermille, Direction requestedDir);

    uint16_t currentPermille() const { return currentPermille_; }
    Direction currentDirection() const { return currentDir_; }
    bool isDwelling() const { return dwelling_; }

private:
    uint16_t softStartMs_;
    uint16_t softStopMs_;
    uint16_t reversalDwellMs_;

    uint16_t currentPermille_ = 0;
    Direction currentDir_ = Direction::Forward;
    uint32_t zeroHoldMs_ = MAX_REVERSAL_DWELL_MS;
    bool dwelling_ = false;
    bool eStop_ = false;
};

} // namespace train_core
