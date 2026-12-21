#include "../src/main/jni/Lite/ProfileVisual.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
static bool ValidUtf8(const char* text) {
    const auto* bytes=reinterpret_cast<const unsigned char*>(text);
    const std::size_t size=std::strlen(text);
    std::size_t index=0;
    while (index<size) {
        if (bytes[index]<0x80) { ++index; continue; }
        const auto sequence=profile_visual::Utf8Sequence(bytes+index,size-index);
        if (!sequence) return false;
        index+=sequence;
    }
    return true;
}
int main() {
    struct {
        bool rankEnabled, brRankEnabled;
        int rankMode;
        char rankPoints[12], brRankPoints[12];
    } ranks{};
    profile_visual::LoadRanks(ranks,true,1,17000,false,false,0);
    assert(!ranks.rankEnabled && ranks.brRankEnabled && !strcmp(ranks.brRankPoints,"17000"));
    profile_visual::LoadRanks(ranks,true,0,5087,false,false,0);
    assert(ranks.rankEnabled && !ranks.brRankEnabled && !strcmp(ranks.rankPoints,"5087"));
    profile_visual::LoadRanks(ranks,true,1,9000,true,true,15000);
    assert(ranks.rankEnabled && ranks.brRankEnabled);
    assert(!strcmp(ranks.rankPoints,"9000") && !strcmp(ranks.brRankPoints,"15000"));
    assert(profile_visual::OverlayMode(true,true,ranks.rankMode)==1);
    assert(profile_visual::OverlayMode(true,false,1)==0);
    assert(profile_visual::OverlayMode(false,true,0)==1);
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
    assert(EmblemFor(6,23000)==LegendaryEmblem::TenThousand);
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
    CopyName(name,"\xE7\x8E\xA9\xE5\xAE\xB6 \xC3\xA9");
    assert(std::strcmp(name,"\xE7\x8E\xA9\xE5\xAE\xB6 \xC3\xA9")==0);
    assert(ValidUtf8(name));
    const auto encoded=EncodeName(name);
    char restored[40]{};
    assert(DecodeName(encoded,restored));
    assert(std::strcmp(restored,name)==0);
    assert(DecodeName("-",restored) && restored[0]==0);
    assert(!DecodeName("AZ",restored));
    assert(!DecodeName("ABC",restored));
    assert(!DecodeName("4100",restored));
    CopyName(name,std::string(200,'x'));
    assert(std::strlen(name)==39);
    CopyName(name,std::string(38,'a')+"\xC3\xA9");
    assert(std::strlen(name)==38);
    assert(ValidUtf8(name));
    CopyName(name,"a\xC3z");
    assert(std::strcmp(name,"az")==0 && ValidUtf8(name));
    CopyName(name,"line\nbreak");
    assert(std::strcmp(name,"linebreak")==0);
}
