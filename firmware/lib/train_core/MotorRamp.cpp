#include "MotorRamp.h"

#include <algorithm>

namespace train_core {

namespace {
template <typename T>
T clampVal(T val, T lo, T hi) {
    return std::max(lo, std::min(val, hi));
}
} // namespace

MotorRamp::MotorRamp(uint16_t softStartMs, uint16_t softStopMs, uint16_t reversalDwellMs)
    : softStartMs_(clampVal(softStartMs, MIN_SOFT_START_MS, MAX_SOFT_START_MS)),
      softStopMs_(clampVal(softStopMs, MIN_SOFT_STOP_MS, MAX_SOFT_STOP_MS)),
      reversalDwellMs_(clampVal(reversalDwellMs, MIN_REVERSAL_DWELL_MS, MAX_REVERSAL_DWELL_MS)) {}

void MotorRamp::setSoftStartMs(uint16_t ms) {
    softStartMs_ = clampVal(ms, MIN_SOFT_START_MS, MAX_SOFT_START_MS);
}

void MotorRamp::setSoftStopMs(uint16_t ms) {
    softStopMs_ = clampVal(ms, MIN_SOFT_STOP_MS, MAX_SOFT_STOP_MS);
}

void MotorRamp::setReversalDwellMs(uint16_t ms) {
    reversalDwellMs_ = clampVal(ms, MIN_REVERSAL_DWELL_MS, MAX_REVERSAL_DWELL_MS);
}

void MotorRamp::emergencyStop() {
    currentPermille_ = 0;
    zeroHoldMs_ = MAX_REVERSAL_DWELL_MS;
    dwelling_ = false;
    eStop_ = true;
}

void MotorRamp::clearEmergencyStop() {
    eStop_ = false;
}

uint16_t MotorRamp::update(uint32_t dtMs, uint16_t targetPermille, Direction requestedDir) {
    targetPermille = clampVal<uint16_t>(targetPermille, 0, MAX_PERMILLE);

    if (eStop_) {
        currentPermille_ = 0;
        zeroHoldMs_ = MAX_REVERSAL_DWELL_MS;
        dwelling_ = false;
        return 0;
    }

    if (dtMs == 0) {
        return currentPermille_;
    }

    if (requestedDir != currentDir_) {
        if (currentPermille_ > 0) {
            dwelling_ = false;
            const uint64_t stepDown = std::max<uint64_t>(1ULL, (1000ULL * dtMs) / softStopMs_);
            if (currentPermille_ > stepDown) {
                currentPermille_ = static_cast<uint16_t>(currentPermille_ - stepDown);
                zeroHoldMs_ = 0;
            } else {
                currentPermille_ = 0;
                zeroHoldMs_ = 0;
                dwelling_ = (reversalDwellMs_ > 0);
            }
            return currentPermille_;
        }

        // Currently at 0 permille; enforce zero-dwell before reversing direction.
        if (zeroHoldMs_ < reversalDwellMs_) {
            const uint32_t remainingDwell = reversalDwellMs_ - zeroHoldMs_;
            if (dtMs < remainingDwell) {
                zeroHoldMs_ += dtMs;
                dwelling_ = true;
                return 0;
            }
            zeroHoldMs_ = reversalDwellMs_;
            dtMs -= remainingDwell;
        }
        dwelling_ = false;
        currentDir_ = requestedDir;
        if (dtMs == 0) {
            return 0;
        }
    } else {
        dwelling_ = false;
    }

    if (currentPermille_ < targetPermille) {
        const uint64_t stepUp = std::max<uint64_t>(1ULL, (1000ULL * dtMs) / softStartMs_);
        currentPermille_ = static_cast<uint16_t>(
            std::min<uint64_t>(targetPermille, static_cast<uint64_t>(currentPermille_) + stepUp));
        zeroHoldMs_ = 0;
    } else if (currentPermille_ > targetPermille) {
        const uint64_t stepDown = std::max<uint64_t>(1ULL, (1000ULL * dtMs) / softStopMs_);
        if (static_cast<uint64_t>(currentPermille_) > static_cast<uint64_t>(targetPermille) + stepDown) {
            currentPermille_ = static_cast<uint16_t>(currentPermille_ - stepDown);
            zeroHoldMs_ = 0;
        } else {
            currentPermille_ = targetPermille;
            if (currentPermille_ == 0) {
                zeroHoldMs_ = 0;
            }
        }
    } else {
        if (currentPermille_ == 0) {
            const uint32_t rem = MAX_REVERSAL_DWELL_MS - zeroHoldMs_;
            zeroHoldMs_ += std::min(dtMs, rem);
        } else {
            zeroHoldMs_ = 0;
        }
    }

    return currentPermille_;
}

} // namespace train_core
