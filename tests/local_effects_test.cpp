#include "../src/main/jni/System/Hooks/LocalEffects.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <unordered_map>
using namespace local_effects;
constexpr Address base=0x100000,flashRva=0x5564744,colorRva=0xA80B964,tickRva=0x6EC2814;
constexpr Address playRva=0x6EC2630,destroyRva=0x6EC36D4,oxygenRva=0x9AF7808;
namespace {
bool verified=false,failTick=true,nativeScaleUpdate=false,nativeDrainUpdate=false;
int hooksCalled=0,flashCalls=0,scaleWrites=0,oxygenCalls=0,fills=0,destroys=0;
std::unordered_map<Address,void*> hooks;
std::array<unsigned char,0x20> pawn{},peer{},effect{},otherEffect{},transform{},otherTransform{};
std::array<unsigned char,0x240> projectile{};
std::array<unsigned char,0xE0> swimming{};
Vec3 visibleScale{2,3,4},replacementScale{5,6,7};
float whiteShown=0,alphaShown=0,intensityShown=0,colorShown=0,currentOxygen=3,maxOxygen=100,deltaSeen=0;
Method metadataSeen=nullptr;
template<class T> void Put(Address object,std::size_t offset,T value) {std::memcpy(reinterpret_cast<void*>(object+offset),&value,sizeof(value));}
template<class T> T Get(Address object,std::size_t offset) {T value{};std::memcpy(&value,reinterpret_cast<void*>(object+offset),sizeof(value));return value;}
template<std::size_t N> Address At(std::array<unsigned char,N>& value) {return reinterpret_cast<Address>(value.data());}
Address Local(Address,Method) {return At(pawn);}
Address Transform(Address value,Method) {assert(value==At(effect)||value==At(otherEffect));return value==At(effect)?At(transform):At(otherTransform);}
Vec3 Scale(Address value,Method) {assert(value==At(transform)||value==At(otherTransform));return value==At(transform)?visibleScale:replacementScale;}
void SetScale(Address value,Vec3 scale,Method) {++scaleWrites;if(value==At(transform)) visibleScale=scale;else {assert(value==At(otherTransform));replacementScale=scale;}}
float Maximum(Address value,Method) {assert(value==At(pawn));return maxOxygen;}
void Fill(Address value,float maximum,Method) {assert(value==At(pawn));++fills;currentOxygen=maximum;}
void Flash(Address,int,float white,float alpha,float intensity,Method method) {++flashCalls;whiteShown=white;alphaShown=alpha;intensityShown=intensity;metadataSeen=method;}
void Color(Address,float value,Method method) {colorShown=value;metadataSeen=method;}
void Tick(Address,float delta,Method method) {deltaSeen=delta;metadataSeen=method;if(nativeScaleUpdate) visibleScale={7,8,9};}
void Play(Address,Method method) {metadataSeen=method;}
void Destroy(Address,Method method) {++destroys;metadataSeen=method;}
void Oxygen(Address value,float delta,Method method) {
    ++oxygenCalls;deltaSeen=delta;metadataSeen=method;
    currentOxygen-=Get<float>(value,0x60)*delta;
    if(nativeDrainUpdate) Put(value,0x60,4.f);
}
bool Zero(Vec3 value) {return value.x==0&&value.y==0&&value.z==0;}
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(Address address,const Address* rvas,std::size_t count,const char*&) noexcept {
    assert(address==base&&count==12&&rvas[0]==flashRva&&rvas[5]==oxygenRva);return verified;
}
}
extern "C" int DobbyHook(void* address,void* replacement,void** original) {
    ++hooksCalled;const auto rva=reinterpret_cast<Address>(address)-base;
    switch(rva) {
        case flashRva:*original=reinterpret_cast<void*>(Flash);break;
        case colorRva:*original=reinterpret_cast<void*>(Color);break;
        case tickRva:*original=reinterpret_cast<void*>(Tick);if(failTick) return -1;break;
        case playRva:*original=reinterpret_cast<void*>(Play);break;
        case destroyRva:*original=reinterpret_cast<void*>(Destroy);break;
        case oxygenRva:*original=reinterpret_cast<void*>(Oxygen);break;
        default:assert(false);
    }
    hooks[rva]=replacement;return 0;
}
int main() {
    const Functions functions{Local,Transform,Scale,SetScale,Maximum,Fill};
    assert(!Install(base,&functions)&&hooksCalled==0);
    Publish(true,true,true);
    assert(!Install(base,&functions)&&hooksCalled==0);
    verified=true;
    assert(!Install(base,&functions)&&hooksCalled==6&&!Ready());
    const auto flash=reinterpret_cast<void(*)(Address,int,float,float,float,Method)>(hooks.at(flashRva));
    const Method metadata=&functions;
    flash(At(pawn),42,2,3,4,metadata);assert(whiteShown==2&&metadataSeen==metadata);
    failTick=false;
    assert(Install(base,&functions)&&Ready()&&hooksCalled==7);
    assert(!Install(base+4096,&functions));
    flash(At(pawn),42,2,3,4,metadata);
    assert(whiteShown==0&&alphaShown==0&&intensityShown==0&&metadataSeen==metadata);
    flash(At(peer),42,2,3,4,metadata);assert(whiteShown==2&&alphaShown==3&&intensityShown==4);
    license_test::allowed=false;
    flash(At(pawn),42,2,3,4,metadata);assert(whiteShown==2);
    license_test::allowed=true;
    const auto tick=reinterpret_cast<void(*)(Address,float,Method)>(hooks.at(tickRva));
    const auto color=reinterpret_cast<void(*)(Address,float,Method)>(hooks.at(colorRva));
    Put(At(effect),0x10,Address{1});Put(At(otherEffect),0x10,Address{2});
    Put(At(projectile),0xA8,At(effect));
    reinterpret_cast<void(*)(Address,Method)>(hooks.at(playRva))(At(projectile),metadata);
    assert(Zero(visibleScale));
    const auto hiddenWrites=scaleWrites;
    tick(At(projectile),.25f,metadata);assert(scaleWrites==hiddenWrites&&deltaSeen==.25f&&metadataSeen==metadata);
    nativeScaleUpdate=true;
    tick(At(projectile),.25f,metadata);assert(Zero(visibleScale));
    nativeScaleUpdate=false;
    Publish(false,false,false);
    tick(At(projectile),.25f,metadata);
    assert(visibleScale.x==7&&visibleScale.y==8&&visibleScale.z==9);
    Publish(false,true,false);
    color(At(effect),.7f,metadata);assert(colorShown==0);
    tick(At(projectile),.25f,metadata);assert(Zero(visibleScale));
    license_test::allowed=false;
    tick(At(projectile),.25f,metadata);assert(visibleScale.x==7);
    color(At(effect),.7f,metadata);assert(colorShown==.7f);
    license_test::allowed=true;
    tick(At(projectile),.25f,metadata);assert(Zero(visibleScale));
    Put(At(projectile),0xA8,At(otherEffect));
    tick(At(projectile),.25f,metadata);assert(Zero(replacementScale));
    Publish(false,false,false);
    tick(At(projectile),.25f,metadata);assert(replacementScale.x==5&&Zero(visibleScale));
    Publish(false,true,false);
    Put(At(projectile),0xA8,Address{1});tick(At(projectile),.25f,metadata);
    Put(At(projectile),0xA8,At(otherEffect));tick(At(projectile),.25f,metadata);
    reinterpret_cast<void(*)(Address,Method)>(hooks.at(destroyRva))(At(projectile),metadata);
    assert(destroys==1);
    Publish(false,false,false);
    tick(At(projectile),.25f,metadata);assert(Zero(replacementScale));
    const auto oxygen=reinterpret_cast<void(*)(Address,float,Method)>(hooks.at(oxygenRva));
    Put(At(swimming),0xA0,At(pawn));Put(At(swimming),0xD0,true);Put(At(swimming),0xCA,true);Put(At(swimming),0x60,2.f);
    Publish(false,false,true);
    oxygen(At(swimming),.5f,metadata);
    assert(currentOxygen==100&&fills==1&&Get<float>(At(swimming),0x60)==2&&metadataSeen==metadata);
    Put(At(swimming),0xCA,false);oxygen(At(swimming),.5f,metadata);assert(currentOxygen==99&&fills==1);
    Put(At(swimming),0xCA,true);Put(At(swimming),0xA0,At(peer));
    oxygen(At(swimming),.5f,metadata);assert(currentOxygen==98&&fills==1);
    Put(At(swimming),0xA0,At(pawn));nativeDrainUpdate=true;
    oxygen(At(swimming),.5f,metadata);assert(currentOxygen==100&&Get<float>(At(swimming),0x60)==4);
    nativeDrainUpdate=false;license_test::allowed=false;
    oxygen(At(swimming),.5f,metadata);assert(currentOxygen==98);
    license_test::allowed=true;
    Put(At(swimming),0x60,std::numeric_limits<float>::quiet_NaN());
    const auto previousFills=fills;oxygen(At(swimming),.5f,metadata);assert(fills==previousFills);
    std::puts("Local effects: local-player flash override, smoke live edits/restoration/identity/cleanup, access and hook retry, local underwater oxygen and preserved native writes passed");
}
