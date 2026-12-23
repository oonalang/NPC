#include "../src/main/jni/System/Hooks/ProfileInvite.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>

using namespace profile_invite;
constexpr Address base=0x100000;
constexpr std::uint64_t own=123456789;
constexpr Address configureRva=0x6119ADC,quickRva=0x6127094,filterRva=0x61387A0,limitRva=0x613A370;
using Configure=void(*)(Address,Address,Address,Address,bool,Method);
using Filter=void(*)(Address,Address,Address,bool,Address,Method);
using Limit=void(*)(Address,Address,Address,Address,Method);
namespace {
template<std::size_t N> using Bytes=std::array<unsigned char,N>;
template<std::size_t N> Address At(Bytes<N>& value) {return reinterpret_cast<Address>(value.data());}
template<class T> void Put(Address object,std::size_t offset,T value) {std::memcpy(reinterpret_cast<void*>(object+offset),&value,sizeof(value));}
template<class T> T Get(Address object,std::size_t offset) {T value{};std::memcpy(&value,reinterpret_cast<const void*>(object+offset),sizeof(value));return value;}
Bytes<0x300> classic{},filtered{},message{},sender{},store{};
Bytes<0x30> minLabel{},maxLabel{},minIcon{},maxIcon{},container{},table{};
std::array<Bytes<0x80>,32> ranks{};
std::array<Bytes<0x58>,32> limits{};
std::array<Bytes<0x90>,32> names{},icons{};
Bytes<0x90> copiedMinIcon{},badIcon{};
Bytes<0x300> nativeClassic{},nativeFiltered{};
std::unordered_map<Address,void*> hooks;
bool verified=false,requested=false,mp=true,failLimit=true,visible=true,drawMp=true;
bool missingAssist=false,missingConfig=false,wrongIcons=false,changeRevision=false;
int hookCalls=0,configureCalls=0,quickCalls=0,filterCalls=0,limitCalls=0;
int labelWrites=0,spriteWrites=0,reflows=0,pointQueries=0;
int points=10000,seasonNo=4;
std::uint64_t revision=1;
Method metadata=nullptr;
Address picture=0xAA11,panel=0xBB22,scroll=0xCC33;

void String(Address object,const std::u16string& text) {
    Put(object,0x10,static_cast<int>(text.size()));
    std::memcpy(reinterpret_cast<void*>(object+0x14),text.data(),text.size()*2);
}
Address NameOf(int level) {assert(level>=1&&level<=31);return At(names[level]);}
Address IconOf(int level) {assert(level>=1&&level<=31);return At(icons[level]);}
int Tier(int score) {
    return score<=1000?0:score<=2000?1:score<=3000?2:score<=4500?3:score<=6000?4:score<=8000?5:6;
}
bool Select(std::uint64_t player,profile_rank::InviteSelection& result) noexcept {
    result={};if(!mp||player!=own||!license_test::allowed) return false;
    result={revision,At(store),points};return true;
}
unsigned Season(Address value,Method method) {assert(value==At(store)&&method==nullptr);return seasonNo;}
Address ByPoints(Address unused,int score,int season,Method method) {
    assert(!unused&&season==seasonNo&&!method);++pointQueries;
    return missingConfig?0:At(ranks[1+5*Tier(score)]);
}
Address ByLevel(Address unused,int level,int season,Method method) {
    assert(!unused&&season==seasonNo&&!method);
    return level>=1&&level<=31?At(ranks[level]):0;
}
Address Assist(Address unused,Method method) {assert(!unused&&!method);return missingAssist?0:0xDEAD;}
Address Limits(Address assist,int level,Method method) {
    assert(assist==0xDEAD&&level>=1&&level<=31&&!method);return At(limits[level]);
}
Address RankName(Address config,Method method) {
    assert(!method);if(changeRevision) {++revision;changeRevision=false;}
    return NameOf(Get<int>(config,0x28));
}
Address SpriteName(Address component,Method method) {assert(!method);return Get<Address>(component,0x18);}
bool Active(Address value,Method method) {assert(value==At(container)&&!method);return visible;}
void Label(Address unused,Address label,Address text,Method method) {
    assert(!unused&&!method&&(label==At(minLabel)||label==At(maxLabel)));
    ++labelWrites;Put(label,0x18,text);
}
void Sprite(Address unused,Address icon,Address text,Method method) {
    assert(!unused&&!method&&(icon==At(minIcon)||icon==At(maxIcon)));
    ++spriteWrites;Put(icon,0x18,text);
}
void Reflow(Address value,Method method) {assert(value==At(table)&&!method);++reflows;}
void NativeAppearance() {
    Put(At(minLabel),0x18,NameOf(6));Put(At(maxLabel),0x18,NameOf(25));
    Put(At(minIcon),0x18,wrongIcons?At(badIcon):At(copiedMinIcon));
    Put(At(maxIcon),0x18,IconOf(25));
}
void OriginalConfigure(Address cell,Address msg,Address pic,Address cut,bool force,Method method) {
    assert(cell==At(classic)&&msg==At(message)&&pic==picture&&cut==panel&&force&&method==metadata);
    ++configureCalls;NativeAppearance();
    Put(cell,0x168,Get<std::uint64_t>(At(sender),0x278));nativeClassic=classic;
}
void OriginalQuick(Address cell,Address msg,Address pic,Address cut,bool fold,Method method) {
    assert(cell==At(classic)&&msg==At(message)&&pic==picture&&cut==panel&&!fold&&method==metadata);
    ++quickCalls;NativeAppearance();nativeClassic=classic;
}
void OriginalLimit(Address cell,Address label,Address icon,Address config,Method method) {
    assert(cell==At(filtered)&&!method&&config);
    assert((label==At(minLabel)&&icon==At(minIcon))||(label==At(maxLabel)&&icon==At(maxIcon)));
    ++limitCalls;
}
void OriginalFilter(Address cell,Address msg,Address cut,bool broadcast,Address view,Method method) {
    assert(cell==At(filtered)&&msg==At(message)&&cut==panel&&broadcast&&view==scroll&&method==metadata);
    ++filterCalls;NativeAppearance();Put(cell,0x120,msg);nativeFiltered=filtered;
    if(drawMp) {
        const auto call=reinterpret_cast<Limit>(hooks.at(limitRva));
        call(cell,At(minLabel),At(minIcon),At(ranks[6]),nullptr);
        call(cell,At(maxLabel),At(maxIcon),At(ranks[25]),nullptr);
    }
}
void ResetWrites() {labelWrites=spriteWrites=reflows=0;}
void Classic() {
    ResetWrites();reinterpret_cast<Configure>(hooks.at(configureRva))(At(classic),At(message),picture,panel,true,metadata);
    assert(classic==nativeClassic);
}
void CheckBounds(int lower,int upper) {
    assert(Get<Address>(At(minLabel),0x18)==NameOf(lower)&&Get<Address>(At(maxLabel),0x18)==NameOf(upper));
    assert(Get<Address>(At(minIcon),0x18)==IconOf(lower)&&Get<Address>(At(maxIcon),0x18)==IconOf(upper));
    assert(labelWrites==2&&spriteWrites==2);
}
}
namespace profile_rank {
bool Requested() noexcept {return requested;}
bool ReadInviteSelection(std::uint64_t player,InviteSelection& selection) noexcept {return Select(player,selection);}
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(Address module,const Address* rvas,std::size_t count,const char*&) noexcept {
    assert(module==base&&count==14&&rvas[0]==configureRva&&rvas[3]==limitRva);return verified;
}
}
extern "C" int DobbyHook(void* target,void* replacement,void** original) {
    ++hookCalls;const auto rva=reinterpret_cast<Address>(target)-base;
    if(rva==configureRva) *original=reinterpret_cast<void*>(OriginalConfigure);
    else if(rva==quickRva) *original=reinterpret_cast<void*>(OriginalQuick);
    else if(rva==filterRva) *original=reinterpret_cast<void*>(OriginalFilter);
    else if(rva==limitRva) {*original=reinterpret_cast<void*>(OriginalLimit);if(failLimit) return -1;}
    else assert(false&&"Only local UI callbacks may be hooked");
    hooks[rva]=replacement;return 0;
}
int main() {
    const Functions functions{Select,Season,ByPoints,ByLevel,Assist,Limits,RankName,SpriteName,Active,Label,Sprite,Reflow};
    metadata=&functions;
    for(int i=1;i<=31;++i) {
        Put(At(ranks[i]),0x28,i);Put(At(ranks[i]),0x48,IconOf(i));
        String(NameOf(i),u"Native rank "+std::u16string(1,static_cast<char16_t>(u'A'+i)));
        String(IconOf(i),u"Native icon "+std::u16string(1,static_cast<char16_t>(u'A'+i)));
        const int tier=(i-1)/5;
        Put(At(limits[i]),0x4C,tier?1+(tier-1)*5:1);
        Put(At(limits[i]),0x50,tier>=5?31:5*(tier+2));
    }
    copiedMinIcon=icons[6];String(At(badIcon),u"Different native mode icon");
    for(const auto object:{At(minLabel),At(maxLabel),At(minIcon),At(maxIcon),At(container),At(table)}) Put(object,0x10,Address{1});
    Put(At(classic),0x108,At(container));Put(At(classic),0x110,At(minLabel));Put(At(classic),0x120,At(maxLabel));
    Put(At(classic),0x118,At(minIcon));Put(At(classic),0x128,At(maxIcon));Put(At(classic),0x130,At(table));
    Put(At(classic),0x168,own);
    Put(At(filtered),0xD0,At(minLabel));Put(At(filtered),0xD8,At(maxLabel));
    Put(At(filtered),0xC0,At(minIcon));Put(At(filtered),0xC8,At(maxIcon));
    Put(At(message),0x128,At(sender));Put(At(message),0x80,6u);Put(At(message),0x7C,25u);
    Put(At(sender),0x278,own);Put(At(sender),0x94,5087);Put(At(store),0x38,22);Put(At(store),0x3C,5087);
    const auto originalMessage=message,originalSender=sender,originalStore=store;
    assert(!Install(base,&functions)&&hookCalls==0);
    requested=true;assert(!Install(base,&functions)&&hookCalls==0);
    verified=true;assert(!Install(base,&functions)&&hookCalls==4&&!Ready());
    Classic();assert(labelWrites==0&&spriteWrites==0);
    failLimit=false;assert(Install(base,&functions)&&hookCalls==5&&Ready());
    assert(!Install(base+4096,&functions));
    for(int score:{0,1000,1001,2000,2001,3000,3001,4500,4501,6000,6001,8000,8001,10000,19000,9999999}) {
        points=score;++revision;Classic();const int tier=Tier(score);
        CheckBounds(tier?1+(tier-1)*5:1,tier>=5?31:5*(tier+2));assert(reflows==1);
        assert(message==originalMessage&&sender==originalSender&&store==originalStore);
    }
    points=19000;ResetWrites();reinterpret_cast<Configure>(hooks.at(quickRva))(At(classic),At(message),picture,panel,false,metadata);
    CheckBounds(26,31);assert(quickCalls==1);
    ResetWrites();reinterpret_cast<Filter>(hooks.at(filterRva))(At(filtered),At(message),panel,true,scroll,metadata);
    CheckBounds(26,31);assert(filterCalls==1&&limitCalls==2&&reflows==0&&filtered==nativeFiltered);
    drawMp=false;ResetWrites();reinterpret_cast<Filter>(hooks.at(filterRva))(At(filtered),At(message),panel,true,scroll,metadata);
    assert(labelWrites==0&&spriteWrites==0);drawMp=true;
    for(int reason=0;reason<9;++reason) {
        if(reason==0) mp=false;
        if(reason==1) license_test::allowed=false;
        if(reason==2) visible=false;
        if(reason==3) missingAssist=true;
        if(reason==4) missingConfig=true;
        if(reason==5) wrongIcons=true;
        if(reason==6) Put(At(sender),0x278,own+1);
        if(reason==7) Put(At(message),0x1A,true);
        if(reason==8) changeRevision=true;
        Classic();assert(labelWrites==0&&spriteWrites==0&&reflows==0);
        mp=true;license_test::allowed=true;visible=true;missingAssist=missingConfig=wrongIcons=false;
        Put(At(sender),0x278,own);Put(At(message),0x1A,false);
    }
    Put(At(message),0x80,0u);Classic();assert(labelWrites==0);Put(At(message),0x80,6u);
    Put(At(limits[31]),0x4C,32);Classic();assert(labelWrites==0);Put(At(limits[31]),0x4C,26);
    Put(At(maxLabel),0x10,Address{0});Classic();assert(labelWrites==0);Put(At(maxLabel),0x10,Address{1});
    assert(message==originalMessage&&sender==originalSender&&store==originalStore);
    assert(configureCalls>=27&&pointQueries>0);
    std::puts("Invite visuals: native season ranges across all seven tiers and boundaries, classic/quick/filter renderers, own player only, untouched message/sender/store bytes, disabled/access states, version/retry, missing data and changed requests passed");
}
