#include <array>
#include <cassert>
#include <chrono>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "../src/main/jni/System/Hooks/GunsmithCamos.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
using uint=unsigned;
using string=std::string;
struct String;
template<class T> struct Array;
#include "../src/main/jni/Skin/Fields.h"
std::mutex g_dataMutex;
std::vector<void*> weaponConfInstance,weaponSkinConfigInstance,weaponCamosConfigInstance;
#include "../src/main/jni/Skin/GunsmithCamoAppearance.h"
using namespace gunsmith_camos;
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(std::uintptr_t,const std::uintptr_t*,std::size_t,const char*& failure) noexcept {failure=nullptr;return true;}
}
extern "C" int DobbyHook(void*,void*,void** original) {*original=reinterpret_cast<void*>(0x1234);return 0;}
Address Clone(Address,Method){return 0;}
void Barrier(Address){}
void Ids(Address,unsigned*,unsigned*,Method){}
bool Used(Address,Method){return true;}
void Refresh(Address,Method){}
template<class T> void Put(std::array<unsigned char,256>& object,std::size_t offset,T value){std::memcpy(object.data()+offset,&value,sizeof(value));}
template<class T> T Get(const std::array<unsigned char,256>& object,std::size_t offset){T result;std::memcpy(&result,object.data()+offset,sizeof(result));return result;}
int main(){
    Functions functions{Clone,Barrier,Ids,Used,Refresh};
    Enable(true);assert(Install(0x100000,&functions));
    std::array<unsigned char,256> base{},blueprint{},peer{},source{},skin{},peerSkin{},camo{};
    WeaponConfFields fields{};fields.ID=100;fields.DefWeaponSkinID=5;Put(base,0x20,fields);
    fields.ID=101;fields.DefWeaponSkinID=6;Put(blueprint,0x20,fields);
    fields.ID=200;fields.DefWeaponSkinID=7;Put(peer,0x20,fields);
    fields.ID=99;fields.BaseWeaponId=100;fields.DefWeaponSkinID=0;Put(source,0x20,fields);
    WeaponSkinFields skinFields{};skinFields.ID=501;skinFields.WeaponID=100;skinFields.CamoID=11;skinFields.ColorSubID=3;Put(skin,0x10,skinFields);
    skinFields.ID=502;skinFields.WeaponID=200;skinFields.CamoID=12;skinFields.ColorSubID=4;Put(peerSkin,0x10,skinFields);
    WeaponCamosFields camoFields{};camoFields.CamoItemID=88;camoFields.BelongWeaponID=100;Put(camo,0x10,camoFields);
    weaponConfInstance={base.data(),blueprint.data(),peer.data(),source.data()};
    weaponSkinConfigInstance={skin.data(),peerSkin.data()};weaponCamosConfigInstance={camo.data()};
    const auto nativePeer=peer,nativePeerSkin=peerSkin,nativeCamo=camo,nativeSource=source;
    assert(Restore({{100,101,88,true}}));gunsmith_camo_appearance::Tick();
    assert(Get<WeaponSkinFields>(skin,0x10).CamoID==88 && Get<WeaponSkinFields>(skin,0x10).ColorSubID==0);
    assert(peer==nativePeer && peerSkin==nativePeerSkin && camo==nativeCamo);
    Enable(false);gunsmith_camo_appearance::Tick();assert(Get<WeaponSkinFields>(skin,0x10).CamoID==11 && Get<WeaponSkinFields>(skin,0x10).ColorSubID==3);
    assert(Restore({{100,101,99,false}}));Enable(true);gunsmith_camo_appearance::Tick();
    assert(Get<WeaponConfFields>(base,0x20).DefWeaponSkinID==99 && Get<WeaponConfFields>(blueprint,0x20).DefWeaponSkinID==99);
    assert(peer==nativePeer && source==nativeSource);
    Enable(false);gunsmith_camo_appearance::Tick();
    assert(Get<WeaponConfFields>(base,0x20).DefWeaponSkinID==5 && Get<WeaponConfFields>(blueprint,0x20).DefWeaponSkinID==6);
    Enable(true);assert(Restore({{100,101,88,true}}));gunsmith_camo_appearance::Tick();
    auto externallyUpdated=Get<WeaponSkinFields>(skin,0x10);externallyUpdated.CamoID=55;Put(skin,0x10,externallyUpdated);
    Enable(false);gunsmith_camo_appearance::Tick();assert(Get<WeaponSkinFields>(skin,0x10).CamoID==55);
    assert(peer==nativePeer && peerSkin==nativePeerSkin && camo==nativeCamo);
}
