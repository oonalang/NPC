#pragma once
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <string>

namespace profile_visual {
inline constexpr int MaxPoints = 9999999;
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
inline void CopyName(char (&buffer)[40], const std::string& source) noexcept {
    std::size_t length = 0;
    for (const unsigned char ch : source) {
        if (ch < 32 || ch == 127) continue;
        if (length + 1 >= sizeof(buffer)) break;
        buffer[length++] = static_cast<char>(ch);
    }
    buffer[length] = 0;
}
inline std::string EncodeName(const char* value) {
    constexpr char alphabet[] = "0123456789ABCDEF";
    if (!value || !*value) return "-";
    std::string encoded;
    encoded.reserve(78);
    for (std::size_t i = 0; i < 39 && value[i]; ++i) {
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
    std::size_t out=0;
    for(std::size_t i=0;i<length;++i) {
        const unsigned char byte=static_cast<unsigned char>(decoded[i]);
        if(byte>=32 && byte!=127) buffer[out++]=decoded[i];
    }
    buffer[out]=0;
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
}
