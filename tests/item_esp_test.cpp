#include "../src/main/jni/System/Hooks/ItemESPProfile.h"
#include "../src/main/jni/System/Hooks/ItemNames.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
using item_esp::Address;
template<class T> void Put(Address object,std::size_t offset,T value) {std::memcpy(reinterpret_cast<void*>(object+offset),&value,sizeof(value));}
template<std::size_t N> Address At(std::array<unsigned char,N>& value) {return reinterpret_cast<Address>(value.data());}
int main() {
    std::array<unsigned char,0x120> manager{},item{},config{},weapon{};
    std::array<unsigned char,0x48> dictionary{};
    std::array<unsigned char,0x20+24*sizeof(Address)> values{};
    Put(At(manager),0x118,At(dictionary));Put(At(dictionary),0x28,At(values));
    Put(At(dictionary),0x38,1);Put(At(dictionary),0x40,17);
    Put(At(values),0x18,Address{24});Put(At(values),0x20+20*sizeof(Address),At(item));
    std::array<Address,item_esp::slotLimit> snapshot{};std::size_t count=0;
    assert(item_esp::ReadItems(At(manager),snapshot,count)&&count==24&&snapshot[20]==At(item)&&snapshot[0]==0);
    item_esp::Record record;
    Put(At(item),0xD8,At(config));Put(At(item),0xE0,At(weapon));
    Put(At(item),0xB0,3); // Param1 must not be mistaken for the category.
    for(const auto& schema:item_esp::schemas) {
        config.fill(0);Put(At(item),0xA0,schema.kind);Put(At(config),schema.id,1234u);
        assert(item_esp::Describe(At(item),record)&&record.schema==&schema&&record.id==1234);
    }
    assert(std::string(item_esp::Kind(3)->fallback)=="Equipment");
    assert(std::string(item_esp::Kind(5)->fallback)=="Medicine");
    assert(std::string(item_esp::Kind(6)->fallback)=="Throwable");
    config.fill(0);Put(At(item),0xA0,1);Put(At(config),0x4C,10109001u);Put(At(weapon),0x40,10109001u);
    assert(item_esp::Describe(At(item),record)&&record.weapon==10109001);
    assert(EWeaponConfigIDToString(static_cast<int>(record.weapon))=="M4A1");
    assert(!EAttachmentCategoryToString(2266930800u).empty());
    Put(At(item),0xA0,20);assert(!item_esp::Describe(At(item),record));
    assert(!item_esp::Describe(1,record));
    Put(At(values),0x18,std::numeric_limits<Address>::max());
    assert(!item_esp::ReadItems(At(manager),snapshot,count)&&count==0);
    Put(At(dictionary),0x28,Address{1});assert(!item_esp::ReadItems(At(manager),snapshot,count));
    assert(item_esp::DistanceLimit(-1)==10&&item_esp::DistanceLimit(5000)==500);
    assert(item_esp::DistanceLimit(std::numeric_limits<float>::quiet_NaN())==200);
    std::array<unsigned char,0x100> name{};
    const std::u16string text=u"Scope é😀\n";
    Put(At(name),0x10,static_cast<int>(text.size()));
    std::memcpy(name.data()+0x14,text.data(),text.size()*sizeof(char16_t));
    assert(item_esp::NativeText(At(name))==u8"Scope é😀 ");
    Put(At(name),0x10,513);assert(item_esp::NativeText(At(name)).empty());
    assert(item_esp::NativeText(1).empty());
    std::puts("Item ESP: sparse dictionary capacity, corrected categories/IDs, native names and UTF-8, bounded input, invalid-pointer and distance handling passed");
}
