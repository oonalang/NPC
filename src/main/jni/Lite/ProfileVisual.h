#pragma once
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <string>

namespace profile_visual {
inline constexpr int MaxPoints = 9999999;
inline constexpr int MaxNameBytes = 39;
inline int ClampTier(int value) noexcept {
    return value < 0 ? 0 : value > 6 ? 6 : value;
}
inline int ClampMode(int value) noexcept {
    return value == 1 ? 1 : 0;
}
inline int ClampLevel(float value) noexcept {
    if (!std::isfinite(value)) return 1;
    if (value < 1.f) return 1;
    if (value > 500.f) return 500;
    return static_cast<int>(value + 0.5f);
}
inline int ClampPoints(int value) noexcept {
    return value < 0 ? 0 : value > MaxPoints ? MaxPoints : value;
}
inline int ParsePoints(const char* value) noexcept {
    if (!value || !*value) return 0;
    int result = 0;
    for (std::size_t index = 0; value[index]; ++index) {
        const unsigned char ch = static_cast<unsigned char>(value[index]);
        if (index >= 10 || ch < '0' || ch > '9') return 0;
        const int digit = ch - '0';
        if (result > (MaxPoints - digit) / 10) return MaxPoints;
        result = result * 10 + digit;
    }
    return result;
}
inline void SetPoints(char (&buffer)[12], int value) noexcept {
    std::snprintf(buffer,sizeof(buffer),"%d",ClampPoints(value));
}
inline void FormatPoints(char (&buffer)[24], int value) noexcept {
    char digits[12]{};
    int count = 0;
    int number = ClampPoints(value);
    do {
        digits[count++] = static_cast<char>('0' + number % 10);
        number /= 10;
    } while (number);
    int out = 0;
    int emitted = 0;
    const int first = count % 3 ? count % 3 : 3;
    for (int index = count - 1; index >= 0 && out < 22; --index) {
        if (emitted == first || (emitted > first && (emitted - first) % 3 == 0))
            buffer[out++] = ',';
        buffer[out++] = digits[index];
        ++emitted;
    }
    buffer[out] = 0;
}
inline std::size_t Utf8Sequence(const unsigned char* text, std::size_t left) noexcept {
    if (!text || !left) return 0;
    const unsigned char lead = text[0];
    std::size_t length = 0;
    unsigned code = 0;
    if (lead >= 0xC2 && lead <= 0xDF) { length = 2; code = lead & 0x1Fu; }
    else if (lead >= 0xE0 && lead <= 0xEF) { length = 3; code = lead & 0x0Fu; }
    else if (lead >= 0xF0 && lead <= 0xF4) { length = 4; code = lead & 0x07u; }
    else return 0;
    if (length > left) return 0;
    for (std::size_t index = 1; index < length; ++index) {
        if ((text[index] & 0xC0u) != 0x80u) return 0;
        code = (code << 6) | (text[index] & 0x3Fu);
    }
    if (length == 3 && code < 0x800u) return 0;
    if (length == 4 && code < 0x10000u) return 0;
    if (code >= 0xD800u && code <= 0xDFFFu) return 0;
    if (code > 0x10FFFFu) return 0;
    return length;
}
inline void CopyName(char (&buffer)[40], const std::string& source) noexcept {
    std::size_t length = 0;
    std::size_t index = 0;
    while (index < source.size()) {
        const unsigned char ch = static_cast<unsigned char>(source[index]);
        if (ch < 32 || ch == 127) { ++index; continue; }
        if (ch < 0x80) {
            if (length + 1 >= sizeof(buffer)) break;
            buffer[length++] = static_cast<char>(ch);
            ++index;
            continue;
        }
        const auto sequence = Utf8Sequence(
            reinterpret_cast<const unsigned char*>(source.data()) + index, source.size() - index);
        if (!sequence) { ++index; continue; }
        if (length + sequence >= sizeof(buffer)) break;
        for (std::size_t part = 0; part < sequence; ++part)
            buffer[length++] = source[index + part];
        index += sequence;
    }
    buffer[length] = 0;
}
inline std::string EncodeName(const char* value) {
    constexpr char alphabet[] = "0123456789ABCDEF";
    if (!value || !*value) return "-";
    std::string encoded;
    encoded.reserve(78);
    for (std::size_t i = 0; i < MaxNameBytes && value[i]; ++i) {
        const unsigned char byte = static_cast<unsigned char>(value[i]);
        encoded.push_back(alphabet[byte >> 4]);
        encoded.push_back(alphabet[byte & 15]);
    }
    return encoded.empty() ? "-" : encoded;
}
inline int HexDigit(char value) noexcept {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}
inline bool DecodeName(const std::string& value, char (&buffer)[40]) noexcept {
    if (value == "-") {
        buffer[0] = 0;
        return true;
    }
    if (value.size() % 2 || value.size() > 78 || value.empty()) return false;
    char decoded[40]{};
    const std::size_t length=value.size()/2;
    for(std::size_t i=0;i<length;++i) {
        const int high=HexDigit(value[i*2]),low=HexDigit(value[i*2+1]);
        if(high<0 || low<0 || (high==0 && low==0)) return false;
        decoded[i]=static_cast<char>(high*16+low);
    }
    CopyName(buffer, std::string(decoded, length));
    return true;
}
enum class LegendaryEmblem : unsigned char { None, Standard, TenThousand };
inline LegendaryEmblem EmblemFor(int tier,int points) noexcept {
    if (ClampTier(tier) != 6) return LegendaryEmblem::None;
    return ClampPoints(points) >= 10000 ?
        LegendaryEmblem::TenThousand : LegendaryEmblem::Standard;
}
inline const char* TierName(int tier) noexcept {
    constexpr const char* names[]{"Rookie","Veteran","Elite","Pro","Master","Grandmaster","Legendary"};
    return names[ClampTier(tier)];
}
inline const char* ModeName(int mode) noexcept {
    return ClampMode(mode) == 1 ? "BR" : "MP";
}
struct PreviewMetrics {
    float width = 0.f;
    float height = 0.f;
    float scale = 1.f;
};
inline PreviewMetrics PreviewFor(float width) noexcept {
    PreviewMetrics metrics{};
    metrics.width = width < 180.f ? 180.f : width;
    metrics.scale = metrics.width / 420.f;
    if (metrics.scale < .85f) metrics.scale = .85f;
    if (metrics.scale > 1.15f) metrics.scale = 1.15f;
    metrics.height = 236.f * metrics.scale;
    return metrics;
}
}
