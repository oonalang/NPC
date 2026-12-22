#include "../src/main/jni/System/Hooks/GunsmithCamos.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cstring>
#include <map>
#include <memory>
#include <vector>
using namespace gunsmith_camos;
namespace {
constexpr Address base=0x100000;
std::map<Address,void*> hooks;
std::array<unsigned char,0x120> controller{};
std::array<unsigned char,0x40> row{},data{},param{};
std::vector<std::unique_ptr<unsigned char[]>> allocated;
int equipCalls=0,unequipCalls=0,refreshes=0,nativeState=1;
bool failEquip=true,failClone=false;
Address seenRow=0;
template<class T> void Put(Address object,std::size_t at,T value){std::memcpy(reinterpret_cast<void*>(object+at),&value,sizeof(value));}
template<class T> T Get(Address object,std::size_t at){T value;std::memcpy(&value,reinterpret_cast<void*>(object+at),sizeof(value));return value;}
template<class T> Address At(T& object){return reinterpret_cast<Address>(object.data());}
int NativeState(Address,Address,unsigned,unsigned,unsigned,int,Method){return nativeState;}
void NativeOperation(Address,Address value,Method){seenRow=value;}
void NativeEquip(Address,Method){++equipCalls;}
void NativeUnequip(Address,Method){++unequipCalls;}
unsigned NativeEquipped(Address,Address,Method){return 333;}
Address Clone(Address source,Method) {
    if(failClone)return 0;
    auto buffer=std::make_unique<unsigned char[]>(0x40);
    std::memcpy(buffer.get(),reinterpret_cast<void*>(source),0x40);
    const auto result=reinterpret_cast<Address>(buffer.get());allocated.push_back(std::move(buffer));return result;
}
void Barrier(Address){}
void WeaponIds(Address,unsigned* baseId,unsigned* weapon,Method){*baseId=100;*weapon=101;}
bool Active(Address,Method){return true;}
void Refresh(Address,Method){++refreshes;}
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(std::uintptr_t,const std::uintptr_t*,std::size_t,const char*& failure) noexcept {failure=nullptr;return true;}
}
extern "C" int DobbyHook(void* target,void* replacement,void** original) {
    const auto rva=reinterpret_cast<Address>(target)-base;
    if(rva==0x7FBACF0 && failEquip)return -1;
    if(rva==0x7FB6A98)*original=reinterpret_cast<void*>(NativeState);
    else if(rva==0x7FBFF94)*original=reinterpret_cast<void*>(NativeOperation);
    else if(rva==0x7FBACF0)*original=reinterpret_cast<void*>(NativeEquip);
    else if(rva==0x7FBB454)*original=reinterpret_cast<void*>(NativeUnequip);
    else if(rva==0x7FB62B0)*original=reinterpret_cast<void*>(NativeEquipped);
    else assert(false);
    hooks[rva]=replacement;return 0;
}
int main() {
    Functions functions{Clone,Barrier,WeaponIds,Active,Refresh};
    Enable(true);assert(!Install(base,&functions) && !Ready());
    using StateCall=int(*)(Address,Address,unsigned,unsigned,unsigned,int,Method);
    using OperationCall=void(*)(Address,Address,Method);
    using Button=void(*)(Address,Method);
    using EquippedCall=unsigned(*)(Address,Address,Method);
    const auto state=reinterpret_cast<StateCall>(hooks[0x7FB6A98]);
    Put(At(data),0x18,99u);Put(At(data),0x20,Address{1});Put(At(data),0x14,false);
    assert(state(At(controller),At(data),333,101,100,0,nullptr)==1);
    failEquip=false;assert(Install(base,&functions) && Ready());
    const auto operation=reinterpret_cast<OperationCall>(hooks[0x7FBFF94]);
    const auto equip=reinterpret_cast<Button>(hooks[0x7FBACF0]);
    const auto unequip=reinterpret_cast<Button>(hooks[0x7FBB454]);
    const auto equipped=reinterpret_cast<EquippedCall>(hooks[0x7FB62B0]);
    Put(At(row),0x24,2u);Put(At(row),0x28,At(data));
    Put(At(controller),0x90,At(param));Put(At(controller),0xF8,At(row));
    const auto sourceData=data,sourceRow=row;
    assert(state(At(controller),At(data),333,101,100,0,nullptr)==2);
    nativeState=0x21;assert(state(At(controller),At(data),333,101,100,0,nullptr)==0x22);
    operation(At(controller),At(row),nullptr);
    assert(seenRow!=At(row) && Get<bool>(Get<Address>(seenRow,0x28),0x14));
    assert(data==sourceData && row==sourceRow);
    failClone=true;operation(At(controller),At(row),nullptr);assert(seenRow==At(row));failClone=false;
    nativeState=1;equip(At(controller),nullptr);
    assert(equipCalls==0 && Choices().size()==1 && Choices()[0].camo==99 && Choices()[0].active);
    assert(equipped(At(controller),At(param),nullptr)==99);
    assert(state(At(controller),At(data),333,101,100,0,nullptr)==4);
    assert(data==sourceData && row==sourceRow);
    Put(At(row),0x24,0x22u);equip(At(controller),nullptr);assert(equipCalls==0 && Choices().size()==1);
    Put(At(row),0x24,2u);unequip(At(controller),nullptr);assert(Choices().empty() && unequipCalls==0);
    assert(!Restore({{100,101,99,true},{100,101,98,true}}));
    assert(!Restore({{100,101,100,false}}));
    assert(Choices().empty());assert(Restore({{100,101,99,true}}));
    Enable(false);
    assert(state(At(controller),At(data),333,101,100,0,nullptr)==nativeState);
    equip(At(controller),nullptr);assert(equipCalls==0);
    assert(equipped(At(controller),At(param),nullptr)==333);
    Put(At(data),0x14,true);Put(At(row),0x24,4u);
    unequip(At(controller),nullptr);assert(unequipCalls==0);
    Put(At(row),0x24,2u);equip(At(controller),nullptr);assert(equipCalls==1);
    Enable(true);license_test::allowed=false;
    equip(At(controller),nullptr);assert(equipCalls==2);
    assert(equipped(At(controller),At(param),nullptr)==333);
    assert(refreshes>=3);
}
