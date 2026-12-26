#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace train_core {

class DfPlayerProtocol {
public:
    static constexpr uint8_t FRAME_SIZE = 10;
    static constexpr uint8_t FRAME_START = 0x7E;
    static constexpr uint8_t FRAME_VERSION = 0xFF;
    static constexpr uint8_t FRAME_LENGTH = 0x06;
    static constexpr uint8_t FRAME_END = 0xEF;

    static constexpr uint8_t CMD_SET_VOLUME = 0x06;
    static constexpr uint8_t CMD_PLAY_MP3 = 0x12;
    static constexpr uint8_t CMD_STOP = 0x16;
    static constexpr uint8_t CMD_READY = 0x3F;

    static constexpr uint8_t ABSOLUTE_MAX_VOL = 30;
    static constexpr uint8_t DEFAULT_VOL = 14;
    static constexpr uint8_t DEFAULT_SENSORY_MAX = 18;

    using Frame = std::array<uint8_t, FRAME_SIZE>;

    struct PlayFrames {
        Frame volumeFrame;
        Frame playFrame;
    };

    explicit DfPlayerProtocol(uint8_t initialVolume = DEFAULT_VOL,
                              uint8_t initialSensoryMax = DEFAULT_SENSORY_MAX);

    static uint16_t computeChecksum(uint8_t version,
                                    uint8_t length,
                                    uint8_t cmd,
                                    uint8_t feedback,
                                    uint8_t paramMsb,
                                    uint8_t paramLsb);

    static Frame buildFrame(uint8_t cmd, uint16_t param, uint8_t feedback = 0x00);
    static bool verifyChecksum(const uint8_t frame[FRAME_SIZE]);
    static bool verifyChecksum(const Frame& frame);

    uint8_t volume() const { return volume_; }
    uint8_t sensoryMaxVolume() const { return sensoryMaxVolume_; }
    bool isAudioReady() const { return audioReady_; }
    bool isVolumeSynced() const { return volumeSynced_; }
    uint8_t lastRxCommand() const { return lastRxCmd_; }

    void markVolumeSynced() { volumeSynced_ = true; }

    Frame syncVolumeFrame() const;
    Frame setVolume(uint8_t requestedVolume);
    bool setSensoryMaxVolume(uint8_t newCap, Frame& outVolumeFrame);
    PlayFrames playTrack(uint16_t track) const;
    Frame stop() const;

    // Non-blocking UART RX byte parser; returns true when a valid 10-byte frame completes.
    bool feedRxByte(uint8_t byte);

private:
    uint8_t sensoryMaxVolume_;
    uint8_t volume_;
    bool audioReady_ = false;
    bool volumeSynced_ = false;
    uint8_t lastRxCmd_ = 0;

    std::array<uint8_t, FRAME_SIZE> rxBuf_{};
    size_t rxLen_ = 0;
};

} // namespace train_core
