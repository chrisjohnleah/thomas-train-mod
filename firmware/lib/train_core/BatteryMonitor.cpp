#include "BatteryMonitor.h"

#include <algorithm>
#include <cmath>

namespace train_core {

namespace {
struct CurvePoint {
    float voltage;
    float pct;
};

constexpr CurvePoint k5sCurve[] = {
    {20.80f, 100.0f},
    {20.20f, 90.0f},
    {19.60f, 75.0f},
    {19.00f, 60.0f},
    {18.40f, 45.0f},
    {17.80f, 30.0f},
    {17.00f, 15.0f},
    {16.20f, 5.0f},
    {15.50f, 0.0f},
};
} // namespace

BatteryMonitor::BatteryMonitor(float calFactor)
    : calFactor_((std::isfinite(calFactor) && calFactor > 0.0f) ? calFactor : 1.0f) {}

void BatteryMonitor::setCalibrationFactor(float calFactor) {
    if (std::isfinite(calFactor) && calFactor > 0.0f) {
        calFactor_ = calFactor;
    }
}

void BatteryMonitor::reset() {
    filteredVoltage_ = 0.0f;
    percentage_ = 0;
    initialized_ = false;
    lowBattery_ = false;
}

uint16_t BatteryMonitor::trimmedMean16(const uint16_t samples[16]) {
    std::array<uint16_t, 16> sorted{};
    for (int i = 0; i < 16; ++i) {
        sorted[i] = samples[i];
    }
    return trimmedMean16(sorted);
}

uint16_t BatteryMonitor::trimmedMean16(const std::array<uint16_t, 16>& samples) {
    std::array<uint16_t, 16> sorted = samples;
    std::sort(sorted.begin(), sorted.end());
    uint32_t sum = 0;
    // Discard bottom 4 and top 4 outliers; average middle 8 samples.
    for (size_t i = 4; i < 12; ++i) {
        sum += sorted[i];
    }
    return static_cast<uint16_t>((sum + 4u) / 8u);
}

float BatteryMonitor::voltageFromAdcMilliVolts(uint32_t adcMv, float calFactor) {
    const float factor = (std::isfinite(calFactor) && calFactor > 0.0f) ? calFactor : 1.0f;
    return (static_cast<float>(adcMv) / 1000.0f) * DIVIDER_RATIO * factor;
}

uint8_t BatteryMonitor::voltageToPercentage(float voltage) {
    if (!std::isfinite(voltage) || voltage <= 15.50f) {
        return 0;
    }
    if (voltage >= 20.80f) {
        return 100;
    }

    constexpr size_t kCount = sizeof(k5sCurve) / sizeof(k5sCurve[0]);
    for (size_t i = 0; i + 1 < kCount; ++i) {
        const auto& hi = k5sCurve[i];
        const auto& lo = k5sCurve[i + 1];
        if (voltage >= lo.voltage) {
            const float span = hi.voltage - lo.voltage;
            const float frac = (voltage - lo.voltage) / span;
            const float pct = lo.pct + frac * (hi.pct - lo.pct);
            return static_cast<uint8_t>(std::lround(std::max(0.0f, std::min(100.0f, pct))));
        }
    }
    return 0;
}

void BatteryMonitor::updateFromAdcMilliVolts(uint32_t adcMv) {
    updateFromVoltage(voltageFromAdcMilliVolts(adcMv, calFactor_));
}

void BatteryMonitor::updateFromSamples16(const uint16_t samples[16]) {
    updateFromAdcMilliVolts(trimmedMean16(samples));
}

void BatteryMonitor::updateFromSamples16(const std::array<uint16_t, 16>& samples) {
    updateFromAdcMilliVolts(trimmedMean16(samples));
}

void BatteryMonitor::updateFromVoltage(float rawVoltage) {
    if (!std::isfinite(rawVoltage) || rawVoltage < MIN_VALID_PACK_V) {
        filteredVoltage_ = 0.0f;
        percentage_ = 0;
        initialized_ = false;
        lowBattery_ = false;
        return;
    }

    if (!initialized_) {
        filteredVoltage_ = rawVoltage;
        initialized_ = true;
    } else {
        filteredVoltage_ = EMA_ALPHA * rawVoltage + (1.0f - EMA_ALPHA) * filteredVoltage_;
    }

    percentage_ = voltageToPercentage(filteredVoltage_);

    if (filteredVoltage_ < LOW_BATT_DETECT_MIN_V) {
        lowBattery_ = false;
    } else if (!lowBattery_ && filteredVoltage_ <= LOW_BATT_ON_V) {
        lowBattery_ = true;
    } else if (lowBattery_ && filteredVoltage_ >= LOW_BATT_OFF_V) {
        lowBattery_ = false;
    }
}

} // namespace train_core
