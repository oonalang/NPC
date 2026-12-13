#include "../src/main/jni/Hacks/Feature/LauncherPrediction.h"
#include <cassert>
#include <cmath>
#include <limits>

static void CheckIntercept(const Vector3& origin, const Vector3& target,
                           const Vector3& targetVelocity, float speed, float gravity) {
    Vector3 point{};
    assert(launcher_prediction::InterceptPoint(origin,target,targetVelocity,speed,gravity,point));
    const double x = point.x - origin.x;
    const double y = point.y - origin.y;
    const double z = point.z - origin.z;
    const double flight = std::sqrt(x*x+y*y+z*z) / speed;
    const Vector3 predicted = target + targetVelocity * static_cast<float>(flight);
    const double landingY = point.y - gravity * 0.5 * flight * flight;
    const double error = std::sqrt(
        std::pow(point.x-predicted.x,2) +
        std::pow(landingY-predicted.y,2) +
        std::pow(point.z-predicted.z,2));
    assert(error < 0.01);
}
int main() {
    CheckIntercept({0,0,0},{0,0,100},{0,0,0},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{8,0,0},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{0,0,6},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{0,0,-8},100,9.81f);
    CheckIntercept({0,0,0},{0,10,30},{-6,2,0},65,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{8,0,0},100,0);
    Vector3 output{};
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},2.1f,9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},
        std::numeric_limits<float>::quiet_NaN(),9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},100,-1,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,120},100,9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,0},{0,0,0},100,9.81f,output));
}
