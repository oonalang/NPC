#include "../src/main/jni/System/Hooks/RedWallhack.h"
#include <cassert>
#include <limits>
int main() {
    using namespace red_wallhack;
    std::uint32_t branch=0;
    assert(BranchWord(0x10000000,0x10000004,branch)&&branch==0x14000001u);
    assert(BranchWord(0x10000004,0x10000000,branch)&&branch==0x17ffffffu);
    assert(BranchWord(0x10000000,0x08000000,branch)&&branch==0x16000000u);
    assert(!BranchWord(0x10000000,0x18000000,branch));
    assert(!BranchWord(0x10000000,0x10000002,branch));
    assert(!BranchWord(0x10000000,0x08000000-4,branch));
    Publish(true,std::numeric_limits<float>::quiet_NaN());
    assert(Read().enabled&&Read().range==50.f);
    Publish(true,1000.f);assert(Read().range==200.f);
    Publish(false,-1.f);assert(!Read().enabled&&Read().range==5.f);
}
