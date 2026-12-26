#pragma once

#include <array>
#include <cstdint>

namespace train_core {

class BatteryMonitor {
public:
    static constexpr float R1_OHMS = 100000.0f;
    static constexpr float R2_OHMS = 15000.0f;
    static constexpr float DIVIDER_RATIO = (R1_OHMS + R2_OHMS) / R2_OHMS; // 115.0 / 15.0 = 7.6666667
    static constexpr float EMA_ALPHA = 0.20f;
    static constexpr float MIN_VALID_PACK_V = 3.0f;
    static constexpr float LOW_BATT_DETECT_MIN_V = 10.0f;
    static constexpr float LOW_BATT_ON_V = 16.20f;
    static constexpr float LOW_BATT_OFF_V = 16.60f;

    explicit BatteryMonitor(float calFactor = 1.0f);

    void setCalibrationFactor(float calFactor);
    float calibrationFactor() const { return calFactor_; }

    void reset();

    static uint16_t trimmedMean16(const uint16_t samples[16]);
    static uint16_t trimmedMean16(const std::array<uint16_t, 16>& samples);

    static float voltageFromAdcMilliVolts(uint32_t adcMv, float calFactor = 1.0f);
    static uint8_t voltageToPercentage(float voltage);

    void updateFromAdcMilliVolts(uint32_t adcMv);
    void updateFromSamples16(const uint16_t samples[16]);
    void updateFromSamples16(const std::array<uint16_t, 16>& samples);
    void updateFromVoltage(float rawVoltage);

    float voltage() const { return filteredVoltage_; }
    uint8_t percentage() const { return percentage_; }
    bool isLowBattery() const { return lowBattery_; }
    bool isPackConnected() const { return filteredVoltage_ >= LOW_BATT_DETECT_MIN_V; }

private:
    float calFactor_;
    float filteredVoltage_ = 0.0f;
    uint8_t percentage_ = 0;
    bool initialized_ = false;
    bool lowBattery_ = false;
};

} // namespace train_core
