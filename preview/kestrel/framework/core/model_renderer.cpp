#include "core/model_renderer.h"

namespace model_renderer {
bool initialize() { return false; }
void shutdown() {}
ImTextureID render(ImVec2, const look&) { return 0; }
ImVec2 project(const float[3]) { return {}; }
ImVec2 ground_center() { return {}; }
void bounds(ImVec2& min, ImVec2& max) { min = max = {}; }
int joint_count() { return 0; }
const joint& joint_at(int) { static const joint empty{}; return empty; }
int find_joint(const char*) { return -1; }
}
