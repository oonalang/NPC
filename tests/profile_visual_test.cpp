#include "../src/main/jni/Lite/ProfileVisual.h"
#include <cassert>
#include <cstring>
#include <limits>
int main() {
    using namespace profile_visual;
    assert(ClampTier(-9)==0 && ClampTier(6)==6 && ClampTier(50)==6);
    assert(ClampMode(-1)==0 && ClampMode(1)==1 && ClampMode(8)==0);
    assert(ClampLevel(-2.f)==1 && ClampLevel(0.f)==1);
    assert(ClampLevel(350.4f)==350 && ClampLevel(350.5f)==351);
    assert(ClampLevel(1000.f)==500);
    assert(ClampLevel(std::numeric_limits<float>::quiet_NaN())==1);
    assert(std::strcmp(TierName(6),"Legendary")==0);
    assert(std::strcmp(TierName(-1),"Rookie")==0);
    assert(std::strcmp(ModeName(0),"MP")==0 && std::strcmp(ModeName(1),"BR")==0);
    assert(EmblemFor(6,7999)==LegendaryEmblem::Standard);
    assert(EmblemFor(6,9999)==LegendaryEmblem::Standard);
    assert(EmblemFor(6,10000)==LegendaryEmblem::TenThousand);
    assert(EmblemFor(6,10001)==LegendaryEmblem::TenThousand);
    assert(EmblemFor(6,MaxPoints)==LegendaryEmblem::TenThousand);
    assert(EmblemFor(5,10000)==LegendaryEmblem::None);
    assert(EmblemFor(0,MaxPoints)==LegendaryEmblem::None);
    assert(ClampPoints(-1)==0 && ClampPoints(10000000)==MaxPoints);
    assert(ParsePoints(nullptr)==0 && ParsePoints("")==0);
    assert(ParsePoints("0")==0 && ParsePoints("123456")==123456);
    assert(ParsePoints("9999999")==MaxPoints && ParsePoints("999999999")==MaxPoints);
    assert(ParsePoints("12a")==0 && ParsePoints("-1")==0);
    char points[12]{};
    SetPoints(points,10000000);
    assert(std::strcmp(points,"9999999")==0);
    char name[40]{};
    CopyName(name,"TOP 1 PLAYER");
    assert(std::strcmp(name,"TOP 1 PLAYER")==0);
    const auto encoded=EncodeName(name);
    char restored[40]{};
    assert(DecodeName(encoded,restored));
    assert(std::strcmp(restored,name)==0);
    assert(DecodeName("-",restored) && restored[0]==0);
    assert(!DecodeName("AZ",restored));
    assert(!DecodeName("ABC",restored));
    CopyName(name,std::string(200,'x'));
    assert(std::strlen(name)==39);
}
