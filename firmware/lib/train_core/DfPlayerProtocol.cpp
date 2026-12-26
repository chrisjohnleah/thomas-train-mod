#include "DfPlayerProtocol.h"

#include <algorithm>

namespace train_core {

DfPlayerProtocol::DfPlayerProtocol(uint8_t initialVolume, uint8_t initialSensoryMax)
    : sensoryMaxVolume_(std::min(initialSensoryMax, ABSOLUTE_MAX_VOL)),
      volume_(std::min(initialVolume, sensoryMaxVolume_)) {}

uint16_t DfPlayerProtocol::computeChecksum(uint8_t version,
                                           uint8_t length,
                                           uint8_t cmd,
                                           uint8_t feedback,
                                           uint8_t paramMsb,
                                           uint8_t paramLsb) {
    const uint16_t sum = static_cast<uint16_t>(version) + static_cast<uint16_t>(length) +
                         static_cast<uint16_t>(cmd) + static_cast<uint16_t>(feedback) +
                         static_cast<uint16_t>(paramMsb) + static_cast<uint16_t>(paramLsb);
    return static_cast<uint16_t>(0u - sum);
}

DfPlayerProtocol::Frame DfPlayerProtocol::buildFrame(uint8_t cmd, uint16_t param, uint8_t feedback) {
    const uint8_t paramMsb = static_cast<uint8_t>((param >> 8) & 0xFFu);
    const uint8_t paramLsb = static_cast<uint8_t>(param & 0xFFu);
    const uint16_t checksum =
        computeChecksum(FRAME_VERSION, FRAME_LENGTH, cmd, feedback, paramMsb, paramLsb);

    return Frame{{
        FRAME_START,
        FRAME_VERSION,
        FRAME_LENGTH,
        cmd,
        feedback,
        paramMsb,
        paramLsb,
        static_cast<uint8_t>((checksum >> 8) & 0xFFu),
        static_cast<uint8_t>(checksum & 0xFFu),
        FRAME_END,
    }};
}

bool DfPlayerProtocol::verifyChecksum(const uint8_t frame[FRAME_SIZE]) {
    if (frame == nullptr) {
        return false;
    }
    if (frame[0] != FRAME_START || frame[1] != FRAME_VERSION || frame[2] != FRAME_LENGTH ||
        frame[9] != FRAME_END) {
        return false;
    }
    const uint16_t expected =
        computeChecksum(frame[1], frame[2], frame[3], frame[4], frame[5], frame[6]);
    const uint16_t actual =
        (static_cast<uint16_t>(frame[7]) << 8) | static_cast<uint16_t>(frame[8]);
    return expected == actual;
}

bool DfPlayerProtocol::verifyChecksum(const Frame& frame) {
    return verifyChecksum(frame.data());
}

DfPlayerProtocol::Frame DfPlayerProtocol::syncVolumeFrame() const {
    return buildFrame(CMD_SET_VOLUME, volume_);
}

DfPlayerProtocol::Frame DfPlayerProtocol::setVolume(uint8_t requestedVolume) {
    volume_ = std::min(requestedVolume, sensoryMaxVolume_);
    volumeSynced_ = true;
    return buildFrame(CMD_SET_VOLUME, volume_);
}

bool DfPlayerProtocol::setSensoryMaxVolume(uint8_t newCap, Frame& outVolumeFrame) {
    sensoryMaxVolume_ = std::min(newCap, ABSOLUTE_MAX_VOL);
    if (volume_ > sensoryMaxVolume_) {
        volume_ = sensoryMaxVolume_;
        volumeSynced_ = true;
        outVolumeFrame = buildFrame(CMD_SET_VOLUME, volume_);
        return true;
    }
    return false;
}

DfPlayerProtocol::PlayFrames DfPlayerProtocol::playTrack(uint16_t track) const {
    const uint16_t safeTrack = std::max<uint16_t>(1u, std::min<uint16_t>(track, 9999u));
    return PlayFrames{
        buildFrame(CMD_SET_VOLUME, volume_),
        buildFrame(CMD_PLAY_MP3, safeTrack),
    };
}

DfPlayerProtocol::Frame DfPlayerProtocol::stop() const {
    return buildFrame(CMD_STOP, 0);
}

bool DfPlayerProtocol::feedRxByte(uint8_t byte) {
    if (rxLen_ == 0 && byte != FRAME_START) {
        return false;
    }

    rxBuf_[rxLen_++] = byte;
    if (rxLen_ < FRAME_SIZE) {
        return false;
    }

    if (verifyChecksum(rxBuf_)) {
        lastRxCmd_ = rxBuf_[3];
        if (lastRxCmd_ == CMD_READY) {
            audioReady_ = true;
        }
        rxLen_ = 0;
        return true;
    }

    // Resynchronize to next 0x7E start byte inside buffer if present.
    size_t nextStart = FRAME_SIZE;
    for (size_t i = 1; i < FRAME_SIZE; ++i) {
        if (rxBuf_[i] == FRAME_START) {
            nextStart = i;
            break;
        }
    }
    if (nextStart < FRAME_SIZE) {
        const size_t remaining = FRAME_SIZE - nextStart;
        for (size_t i = 0; i < remaining; ++i) {
            rxBuf_[i] = rxBuf_[nextStart + i];
        }
        rxLen_ = remaining;
    } else {
        rxLen_ = 0;
    }
    return false;
}

} // namespace train_core
