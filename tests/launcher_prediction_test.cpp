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

// Check the aim point against the modelled flight: the projectile reaches the
// aim point at the flight time and has covered DistanceAtTime(flight) metres.
static double CheckMotion(const Vector3& origin, const Vector3& target,
                          const Vector3& targetVelocity,
                          const launcher_prediction::ProjectileMotion& motion) {
    Vector3 point{};
    assert(launcher_prediction::InterceptPoint(origin,target,targetVelocity,motion,point));
    const double flight = (point.x - target.x) / targetVelocity.x;
    assert(flight > 0.0);
    const double expectedY = target.y + targetVelocity.y * flight +
                             0.5 * motion.gravity * flight * flight;
    const double expectedZ = target.z + targetVelocity.z * flight;
    const double x = point.x - origin.x;
    const double y = point.y - origin.y;
    const double z = point.z - origin.z;
    const double distance = std::sqrt(x*x+y*y+z*z);
    const double traveled = launcher_prediction::DistanceAtTime(motion, flight);
    assert(std::fabs(point.y - expectedY) < 0.01);
    assert(std::fabs(point.z - expectedZ) < 0.01);
    assert(std::fabs(distance - traveled) < 0.02);
    return flight;
}

int main() {
    CheckIntercept({0,0,0},{0,0,100},{0,0,0},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{8,0,0},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{0,0,6},100,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{0,0,-8},100,9.81f);
    CheckIntercept({0,0,0},{0,10,30},{-6,2,0},65,9.81f);
    CheckIntercept({0,0,0},{0,0,100},{8,0,0},100,0);
    Vector3 output{};

    // Dump 1.6.59 offsets: Pawn.m_Velocity is 0x334 and the fire component
    // fields are m_AccelSpeed 0x228, m_MaxSpeed 0x22C, m_GravityScale 0x230.
    assert(launcher_prediction::kPawnVelocityOffset == 0x334);
    assert(launcher_prediction::kAccelSpeedOffset == 0x228);
    assert(launcher_prediction::kMaxSpeedOffset == 0x22C);
    assert(launcher_prediction::kGravityScaleOffset == 0x230);

    // Constant speed, default gravity: same result as the legacy overload.
    const auto plain = launcher_prediction::MakeMotion(100,0,100,1);
    assert(std::fabs(plain.gravity - 9.81f) < 0.0001f);
    Vector3 legacy{}, motionPoint{};
    assert(launcher_prediction::InterceptPoint({0,0,0},{0,10,100},{8,0,0},100,9.81f,legacy));
    assert(launcher_prediction::InterceptPoint({0,0,0},{0,10,100},{8,0,0},plain,motionPoint));
    assert(std::fabs(legacy.x - motionPoint.x) < 0.001f);
    assert(std::fabs(legacy.y - motionPoint.y) < 0.001f);
    assert(std::fabs(legacy.z - motionPoint.z) < 0.001f);

    // Acceleration up to MaxSpeed shortens the flight, so the lead is smaller.
    const auto accelerated = launcher_prediction::MakeMotion(30,30,60,1);
    const auto steady = launcher_prediction::MakeMotion(30,0,30,1);
    const double acceleratedFlight = CheckMotion({0,0,0},{0,10,60},{8,0,0},accelerated);
    const double steadyFlight = CheckMotion({0,0,0},{0,10,60},{8,0,0},steady);
    assert(acceleratedFlight < steadyFlight);
    assert(std::fabs(launcher_prediction::DistanceAtTime(accelerated,10.0) -
                     (30.0*1.0 + 0.5*30.0*1.0 + 60.0*9.0)) < 1e-9);
    // 30 m/s with 9.81 gravity cannot reach a target 100 m away: the solver
    // reports failure so the caller can fall back to direct aim.
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,10,100},{8,0,0},steady,output));

    // A launch speed above MaxSpeed is clamped to MaxSpeed like the game does.
    const auto clamped = launcher_prediction::MakeMotion(100,0,40,1);
    assert(clamped.speed == 40.0f && clamped.maxSpeed == 40.0f);
    CheckMotion({0,0,0},{0,10,100},{8,0,0},clamped);

    // Gravity scale scales the drop compensation.
    const auto lowGravity = launcher_prediction::MakeMotion(80,0,80,0.5);
    const auto normalGravity = launcher_prediction::MakeMotion(80,0,80,1.0);
    assert(std::fabs(lowGravity.gravity - 4.905f) < 0.001f);
    Vector3 lowPoint{}, normalPoint{};
    assert(launcher_prediction::InterceptPoint({0,0,0},{0,20,100},{8,0,0},lowGravity,lowPoint));
    assert(launcher_prediction::InterceptPoint({0,0,0},{0,20,100},{8,0,0},normalGravity,normalPoint));
    assert(lowPoint.y < normalPoint.y);
    CheckMotion({0,0,0},{0,20,100},{8,0,0},lowGravity);
    const auto zeroGravity = launcher_prediction::MakeMotion(80,0,80,0);
    assert(zeroGravity.gravity == 0.0f);
    CheckMotion({0,0,0},{0,20,100},{8,0,0},zeroGravity);

    // Bad component values fall back to the defaults.
    const auto nanScale = launcher_prediction::MakeMotion(80,0,80,std::numeric_limits<float>::quiet_NaN());
    assert(std::fabs(nanScale.gravity - 9.81f) < 0.0001f);
    const auto hugeScale = launcher_prediction::MakeMotion(80,0,80,100.0f);
    assert(std::fabs(hugeScale.gravity - 9.81f) < 0.0001f);
    const auto negativeAccel = launcher_prediction::MakeMotion(80,-5,0,1);
    assert(negativeAccel.accel == 0.0f && negativeAccel.maxSpeed == 80.0f);
    const auto infiniteMax = launcher_prediction::MakeMotion(80,0,std::numeric_limits<float>::infinity(),1);
    assert(infiniteMax.maxSpeed == 80.0f);

    assert(launcher_prediction::MakeMotion(std::numeric_limits<float>::quiet_NaN(),0,0,1).speed == 0.0f);
    assert(launcher_prediction::MakeMotion(2.0f,0,0,1).speed == 0.0f);

    // Target velocity sanity limits: 25 m/s for pawns, 80 m/s for vehicles.
    assert(launcher_prediction::UsableTargetVelocity({20,0,0}, false));
    assert(launcher_prediction::UsableTargetVelocity({0,0,-24.9f}, false));
    assert(!launcher_prediction::UsableTargetVelocity({26,0,0}, false));
    assert(launcher_prediction::UsableTargetVelocity({60,0,0}, true));
    assert(launcher_prediction::UsableTargetVelocity({0,0,79.0f}, true));
    assert(!launcher_prediction::UsableTargetVelocity({81,0,0}, true));
    assert(!launcher_prediction::UsableTargetVelocity({0,std::numeric_limits<float>::quiet_NaN(),0}, true));
    assert(!launcher_prediction::UsableTargetVelocity({0,std::numeric_limits<float>::infinity(),0}, false));

    // Invalid motions and inputs are rejected.
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{8,0,0},
        launcher_prediction::MakeMotion(2.0f,0,0,1),output));
    launcher_prediction::ProjectileMotion broken;
    broken.speed = 50; broken.maxSpeed = 40; broken.gravity = 9.81f;
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{8,0,0},broken,output));
    broken.maxSpeed = 50; broken.gravity = -1;
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{8,0,0},broken,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{8,0,0},
        launcher_prediction::MakeMotion(50,0,50,1),output) == false);

    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},2.1f,9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},
        std::numeric_limits<float>::quiet_NaN(),9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,0},100,-1,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,100},{0,0,120},100,9.81f,output));
    assert(!launcher_prediction::InterceptPoint({0,0,0},{0,0,0},{0,0,0},100,9.81f,output));
}
