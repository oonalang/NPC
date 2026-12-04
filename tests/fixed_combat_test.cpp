#include <cassert>
#include <cstdio>
#include "license_gate_stub.h"
#include "../src/main/jni/Security/Access.h"
struct Vector3 {float x,y,z;};
struct {struct {bool Hit=false,RedWallhack=false;} ExtraMenu;} Config;
#include "../src/main/jni/System/Hooks/FixedCombat.h"
int calls=0;
void* expected=reinterpret_cast<void*>(0x1234);
bool OriginalHit(void* instance,int type,void* target,void* collider,Vector3 start,Vector3 dir,void* impact) {
    ++calls; assert(instance==expected||instance==nullptr);assert(type==7&&target==expected&&collider==expected&&impact==expected);
    assert(start.x==1&&start.y==2&&start.z==3&&dir.x==4&&dir.y==5&&dir.z==6);return false;
}
bool OriginalRed(void*) {++calls;return false;}
float OriginalDistance(void*) {++calls;return 12.f;}
using Hit=license::Guard<SingleLineCheckPhysics,&orig_SingleLineCheckPhysics>;
using Red=license::Guard<get_IsInEM3Eye,&orig_IsInEM3Eye>;
using Distance=license::Guard<GetAccDistance,&orig_GetAccDistance>;
bool Check(void* instance) {return Hit::Invoke(instance,7,expected,expected,{1,2,3},{4,5,6},expected);}
int main() {
    orig_SingleLineCheckPhysics=OriginalHit;orig_IsInEM3Eye=OriginalRed;orig_GetAccDistance=OriginalDistance;
    license_test::allowed=true;
    assert(!Check(expected)&&calls==1);
    Config.ExtraMenu.Hit=true;assert(Check(expected)&&calls==1);
    assert(!Check(nullptr)&&calls==2);
    Config.ExtraMenu.RedWallhack=true;
    assert(Red::Invoke(expected)&&Distance::Invoke(expected)==50.f&&calls==2);
    license_test::allowed=false;
    assert(!Check(expected)&&!Red::Invoke(expected)&&Distance::Invoke(expected)==12.f&&calls==5);
    license_test::allowed=true;Config.ExtraMenu.Hit=Config.ExtraMenu.RedWallhack=false;
    assert(!Check(expected)&&!Red::Invoke(expected)&&Distance::Invoke(expected)==12.f&&calls==8);
    orig_SingleLineCheckPhysics=nullptr;assert(!Check(expected));
    std::puts("Fixed combat: reference toggle behavior, unchanged disabled/null arguments, and license revocation forwarding passed");
}
