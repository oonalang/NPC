#pragma once
#include <string>

namespace spotify_window {
#if defined(__ANDROID__)
bool Open();
void Close();
bool OpenExternal();
std::string Status();
#else
inline bool Open() { return false; }
inline void Close() {}
inline bool OpenExternal() { return false; }
inline std::string Status() { return "Spotify requires an Android APK build."; }
#endif

inline void Observe(bool enabled) {
    static bool wasEnabled = false;
    if (wasEnabled && !enabled) Close();
    wasEnabled = enabled;
}
}
