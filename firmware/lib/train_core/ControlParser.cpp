#include "ControlParser.h"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <limits>

namespace train_core {

namespace {

constexpr int kMaxJsonDepth = 16;

class JsonReader {
public:
    explicit JsonReader(const std::string& input) : s_(input) {}

    void skipWs() {
        while (pos_ < s_.size()) {
            const char c = s_[pos_];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool eof() const { return pos_ >= s_.size(); }
    char peek() const { return pos_ < s_.size() ? s_[pos_] : '\0'; }
    char get() { return pos_ < s_.size() ? s_[pos_++] : '\0'; }

    bool consume(char expected) {
        skipWs();
        if (peek() != expected) {
            return false;
        }
        ++pos_;
        return true;
    }

    bool parseString(std::string& out, std::string& err) {
        skipWs();
        if (get() != '"') {
            err = "Expected string opening quote";
            return false;
        }
        out.clear();
        while (!eof()) {
            const unsigned char uc = static_cast<unsigned char>(get());
            if (uc == '"') {
                return true;
            }
            if (uc < 0x20) {
                err = "Unescaped control character in string";
                return false;
            }
            if (uc == '\\') {
                if (eof()) {
                    err = "Unterminated escape sequence";
                    return false;
                }
                const char esc = get();
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        uint32_t cp = 0;
                        for (int i = 0; i < 4; ++i) {
                            if (eof()) {
                                err = "Incomplete \\u escape";
                                return false;
                            }
                            const char h = get();
                            cp <<= 4;
                            if (h >= '0' && h <= '9') {
                                cp |= static_cast<uint32_t>(h - '0');
                            } else if (h >= 'a' && h <= 'f') {
                                cp |= static_cast<uint32_t>(10 + h - 'a');
                            } else if (h >= 'A' && h <= 'F') {
                                cp |= static_cast<uint32_t>(10 + h - 'A');
                            } else {
                                err = "Invalid hex digit in \\u escape";
                                return false;
                            }
                        }
                        if (cp < 0x80) {
                            out.push_back(static_cast<char>(cp));
                        } else {
                            out.push_back('?');
                        }
                        break;
                    }
                    default:
                        err = "Invalid escape sequence";
                        return false;
                }
            } else {
                out.push_back(static_cast<char>(uc));
            }
        }
        err = "Unterminated string";
        return false;
    }

    bool parseInt32(int32_t& out, std::string& err) {
        skipWs();
        const size_t start = pos_;
        if (peek() == '-') {
            ++pos_;
        }
        if (eof()) {
            err = "Expected integer";
            return false;
        }
        if (peek() == '0') {
            ++pos_;
            if (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                err = "Leading zeros not allowed in JSON number";
                return false;
            }
        } else if (std::isdigit(static_cast<unsigned char>(peek()))) {
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        } else {
            err = "Expected integer";
            return false;
        }

        if (!eof() && (peek() == '.' || peek() == 'e' || peek() == 'E')) {
            err = "Expected integer value without fraction or exponent";
            return false;
        }

        const std::string token = s_.substr(start, pos_ - start);
        errno = 0;
        char* endPtr = nullptr;
        const long long val = std::strtoll(token.c_str(), &endPtr, 10);
        if (errno == ERANGE || endPtr == nullptr || *endPtr != '\0' ||
            val < std::numeric_limits<int32_t>::min() ||
            val > std::numeric_limits<int32_t>::max()) {
            err = "Integer out of range";
            return false;
        }
        out = static_cast<int32_t>(val);
        return true;
    }

    bool skipValue(int depth, std::string& err) {
        if (depth > kMaxJsonDepth) {
            err = "JSON nesting too deep";
            return false;
        }
        skipWs();
        if (eof()) {
            err = "Unexpected end of JSON";
            return false;
        }
        const char c = peek();
        if (c == '"') {
            std::string dummy;
            return parseString(dummy, err);
        }
        if (c == '{') {
            ++pos_;
            skipWs();
            if (peek() == '}') {
                ++pos_;
                return true;
            }
            while (true) {
                std::string k;
                if (!parseString(k, err)) {
                    return false;
                }
                if (!consume(':')) {
                    err = "Expected ':' in nested object";
                    return false;
                }
                if (!skipValue(depth + 1, err)) {
                    return false;
                }
                skipWs();
                if (peek() == ',') {
                    ++pos_;
                    continue;
                }
                if (peek() == '}') {
                    ++pos_;
                    return true;
                }
                err = "Expected ',' or '}' in nested object";
                return false;
            }
        }
        if (c == '[') {
            ++pos_;
            skipWs();
            if (peek() == ']') {
                ++pos_;
                return true;
            }
            while (true) {
                if (!skipValue(depth + 1, err)) {
                    return false;
                }
                skipWs();
                if (peek() == ',') {
                    ++pos_;
                    continue;
                }
                if (peek() == ']') {
                    ++pos_;
                    return true;
                }
                err = "Expected ',' or ']' in array";
                return false;
            }
        }
        if (c == 't') {
            return matchLiteral("true", err);
        }
        if (c == 'f') {
            return matchLiteral("false", err);
        }
        if (c == 'n') {
            return matchLiteral("null", err);
        }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            return skipNumber(err);
        }
        err = "Invalid JSON value";
        return false;
    }

private:
    bool matchLiteral(const char* lit, std::string& err) {
        for (size_t i = 0; lit[i] != '\0'; ++i) {
            if (eof() || get() != lit[i]) {
                err = "Invalid JSON literal";
                return false;
            }
        }
        return true;
    }

    bool skipNumber(std::string& err) {
        if (peek() == '-') {
            ++pos_;
        }
        if (eof()) {
            err = "Malformed JSON number";
            return false;
        }
        if (peek() == '0') {
            ++pos_;
            if (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                err = "Leading zeros not allowed in JSON number";
                return false;
            }
        } else if (std::isdigit(static_cast<unsigned char>(peek()))) {
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        } else {
            err = "Malformed JSON number";
            return false;
        }

        if (!eof() && peek() == '.') {
            ++pos_;
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) {
                err = "Malformed fraction in JSON number";
                return false;
            }
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        }
        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            ++pos_;
            if (!eof() && (peek() == '+' || peek() == '-')) {
                ++pos_;
            }
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) {
                err = "Malformed exponent in JSON number";
                return false;
            }
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                ++pos_;
            }
        }
        return true;
    }

    const std::string& s_;
    size_t pos_ = 0;
};

} // namespace

ControlParseResult ControlParser::parse(const std::string& jsonBody) {
    ControlParseResult result;
    JsonReader reader(jsonBody);

    if (!reader.consume('{')) {
        result.error = "Expected JSON object";
        return result;
    }

    reader.skipWs();
    if (reader.peek() == '}') {
        reader.get();
        reader.skipWs();
        if (!reader.eof()) {
            result.error = "Unexpected trailing data after JSON object";
            return result;
        }
        result.ok = true;
        return result;
    }

    while (true) {
        std::string key;
        if (!reader.parseString(key, result.error)) {
            return result;
        }
        if (!reader.consume(':')) {
            result.error = "Expected ':' after key";
            return result;
        }

        if (key == "action") {
            std::string val;
            if (!reader.parseString(val, result.error)) {
                return result;
            }
            if (val == "go") {
                result.command.action = ControlAction::Go;
            } else if (val == "stop") {
                result.command.action = ControlAction::Stop;
            } else if (val == "toggle_go") {
                result.command.action = ControlAction::ToggleGo;
            } else if (val == "estop") {
                result.command.action = ControlAction::Estop;
            } else if (val == "clear_estop") {
                result.command.action = ControlAction::ClearEstop;
            } else if (val == "stop_audio") {
                result.command.action = ControlAction::StopAudio;
            } else if (val == "save") {
                result.command.action = ControlAction::Save;
            } else {
                result.error = "Invalid action value";
                return result;
            }
        } else if (key == "preset") {
            std::string val;
            if (!reader.parseString(val, result.error)) {
                return result;
            }
            if (val == "calm") {
                result.command.preset = RiderPreset::Calm;
            } else if (val == "track") {
                result.command.preset = RiderPreset::Track;
            } else if (val == "sibling") {
                result.command.preset = RiderPreset::Sibling;
            } else {
                result.error = "Invalid preset value";
                return result;
            }
        } else if (key == "mode") {
            std::string val;
            if (!reader.parseString(val, result.error)) {
                return result;
            }
            if (val == "go_stop_domes") {
                result.command.mode = DriveMode::GoStopDomes;
            } else if (val == "tap_to_cruise") {
                result.command.mode = DriveMode::TapToCruise;
            } else if (val == "foot_pedal") {
                result.command.mode = DriveMode::FootPedal;
            } else {
                result.error = "Invalid mode value";
                return result;
            }
        } else if (key == "direction") {
            std::string val;
            if (!reader.parseString(val, result.error)) {
                return result;
            }
            if (val == "forward") {
                result.command.direction = Direction::Forward;
            } else if (val == "reverse") {
                result.command.direction = Direction::Reverse;
            } else {
                result.error = "Invalid direction value";
                return result;
            }
        } else if (key == "targetSpeedPct") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.targetSpeedPct = v;
        } else if (key == "speedCapPct") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.speedCapPct = v;
        } else if (key == "softStartMs") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.softStartMs = v;
        } else if (key == "softStopMs") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.softStopMs = v;
        } else if (key == "reversalDwellMs") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.reversalDwellMs = v;
        } else if (key == "volume") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.volume = v;
        } else if (key == "sensoryMaxVolume") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            result.command.sensoryMaxVolume = v;
        } else if (key == "track") {
            int32_t v = 0;
            if (!reader.parseInt32(v, result.error)) {
                return result;
            }
            if (v < 1 || v > 9999) {
                result.error = "Track must be between 1 and 9999";
                return result;
            }
            result.command.track = static_cast<uint16_t>(v);
        } else {
            if (!reader.skipValue(1, result.error)) {
                return result;
            }
        }

        reader.skipWs();
        if (reader.peek() == ',') {
            reader.get();
            continue;
        }
        if (reader.peek() == '}') {
            reader.get();
            break;
        }
        result.error = "Expected ',' or '}' in JSON object";
        return result;
    }

    reader.skipWs();
    if (!reader.eof()) {
        result.error = "Unexpected trailing data after JSON object";
        return result;
    }

    result.ok = true;
    return result;
}

const char* driveModeToString(DriveMode mode) {
    switch (mode) {
        case DriveMode::FootPedal: return "foot_pedal";
        case DriveMode::TapToCruise: return "tap_to_cruise";
        case DriveMode::GoStopDomes:
        default:
            return "go_stop_domes";
    }
}

const char* directionToString(Direction dir) {
    return dir == Direction::Reverse ? "reverse" : "forward";
}

const char* presetToString(RiderPreset preset) {
    switch (preset) {
        case RiderPreset::Calm: return "calm";
        case RiderPreset::Sibling: return "sibling";
        case RiderPreset::Track:
        default:
            return "track";
    }
}

} // namespace train_core
