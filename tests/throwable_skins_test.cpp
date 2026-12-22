#include "../src/main/jni/Skin/ThrowableConfig.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <unordered_map>
using namespace throwable_skins;
constexpr Address module=0x100000,ctorRva=0x814B108,loadRva=0x814B4A0;
namespace {
bool verified=false,failLoad=true;
int hookCalls=0,constructors=0,loads=0,names=0;
Method lastMethod=nullptr;
unsigned char** lastCursor=nullptr;
std::unordered_map<Address,void*> hooks;
std::array<unsigned char,0x70> vanilla{},frag{},smoke{},late{},nativeName{};
struct Row {std::uint32_t id,base,appearance;};
std::unordered_map<Address,Row> rows;
template<class T> void Put(Address object,std::size_t offset,T value) {std::memcpy(reinterpret_cast<void*>(object+offset),&value,sizeof(value));}
template<class T> T Get(Address object,std::size_t offset) {T value{};std::memcpy(&value,reinterpret_cast<void*>(object+offset),sizeof(value));return value;}
template<std::size_t N> Address At(std::array<unsigned char,N>& value) {return reinterpret_cast<Address>(value.data());}
void Constructor(Address object,Method method) {++constructors;lastMethod=method;Put(object,0,Address{0xAABB});}
int Load(Address object,unsigned char** cursor,Method method) {
    ++loads;lastCursor=cursor;lastMethod=method;
    const auto& row=rows.at(object);
    Put(object,0x2C,row.id);Put(object,0x1C,row.base);Put(object,0x28,row.appearance);Put(object,0x24,77.f);
    Put(object,0x10,static_cast<unsigned char>(3));return 37;
}
Address Name(Address object,Method) {assert(Get<Address>(object,0)==0xAABB);++names;return At(nativeName);}
void ConstructAndLoad(Address object,Method metadata,unsigned char** cursor) {
    reinterpret_cast<void(*)(Address,Method)>(hooks.at(ctorRva))(object,metadata);
    assert(reinterpret_cast<int(*)(Address,unsigned char**,Method)>(hooks.at(loadRva))(object,cursor,metadata)==37);
    assert(lastMethod==metadata&&lastCursor==cursor);
}
void NextRefresh() {std::this_thread::sleep_for(std::chrono::milliseconds(510));Refresh();}
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateGameModule(Address base,const Address* rvas,std::size_t count,const char*&) noexcept {
    assert(base==module&&count==3&&rvas[0]==ctorRva&&rvas[2]==0x814B478);return verified;
}
}
extern "C" int DobbyHook(void* address,void* replacement,void** original) {
    ++hookCalls;const auto rva=reinterpret_cast<Address>(address)-module;
    if(rva==ctorRva) *original=reinterpret_cast<void*>(Constructor);
    else if(rva==loadRva) {*original=reinterpret_cast<void*>(Load);if(failLoad) return -1;}
    else assert(false&&"No inventory, unlock or equip hook belongs in this visual feature");
    hooks[rva]=replacement;return 0;
}
int main() {
    const Functions functions{Name};
    assert(!Install(module,&functions)&&hookCalls==0);
    assert(std::strstr(StatusText(),"not supported"));
    verified=true;
    assert(!Install(module,&functions)&&hookCalls==2);
    assert(std::strstr(StatusText(),"hook failed"));
    failLoad=false;
    assert(Install(module,&functions)&&hookCalls==3);
    assert(!*StatusText());
    assert(!Install(module+4096,&functions));
    rows[At(vanilla)]={6010001,111,0};rows[At(frag)]={6010002,111,4711};rows[At(smoke)]={6020001,222,5722};
    const Method metadata=&functions;unsigned char* cursor=nullptr;
    ConstructAndLoad(At(vanilla),metadata,&cursor);ConstructAndLoad(At(frag),metadata,&cursor);ConstructAndLoad(At(smoke),metadata,&cursor);
    const auto originalVanilla=vanilla,originalFrag=frag,originalSmoke=smoke;
    const std::u16string title=u"Frag — New skin";
    Put(At(nativeName),0x10,static_cast<int>(title.size()));
    std::memcpy(nativeName.data()+0x14,title.data(),title.size()*sizeof(char16_t));
    Refresh();assert(Catalog()->size()==3);
    assert(Select(111,6010002));SetEnabled(true);Refresh();
    assert(Get<unsigned>(At(vanilla),0x28)==4711&&Get<unsigned>(At(vanilla),0x2C)==6010001);
    auto expected=originalVanilla;Put(At(expected),0x28,4711u);
    assert(vanilla==expected&&frag==originalFrag&&smoke==originalSmoke);
    assert(Catalog()->at(0).appearance==0&&Label(Catalog()->at(0))==u8"Frag — New skin");
    assert(Selection(111)==6010002&&Selections().size()==1);
    assert(Select(111,6010001));Refresh();
    assert(Get<unsigned>(At(frag),0x28)==0&&smoke==originalSmoke);
    SetEnabled(false);Refresh();assert(vanilla==originalVanilla&&frag==originalFrag);
    Select(111,6010002);SetEnabled(true);Refresh();assert(Get<unsigned>(At(vanilla),0x28)==4711);
    license_test::allowed=false;Refresh();assert(vanilla==originalVanilla&&frag==originalFrag);
    license_test::allowed=true;Refresh();
    Put(At(vanilla),0x28,8888u);SetEnabled(false);Refresh();assert(Get<unsigned>(At(vanilla),0x28)==8888);
    rows[At(late)]={6010301,111,4799};ConstructAndLoad(At(late),metadata,&cursor);
    NextRefresh();assert(Catalog()->size()==4);
    Select(111,6010301);SetEnabled(true);Refresh();
    assert(Get<unsigned>(At(vanilla),0x28)==4799&&Get<unsigned>(At(frag),0x28)==4799);
    assert(Catalog()->at(1).appearance==4711);
    rows[At(vanilla)].appearance=4799;
    ConstructAndLoad(At(vanilla),metadata,&cursor);
    SetEnabled(false);Refresh();
    assert(Get<unsigned>(At(vanilla),0x28)==4799&&frag==originalFrag);
    SetEnabled(true);Refresh();
    Put(At(vanilla),0x2C,77001u);Put(At(vanilla),0x1C,333u);Put(At(vanilla),0x28,9999u);
    Select(111,6020001);Refresh();
    assert(Get<unsigned>(At(vanilla),0x28)==9999&&frag==originalFrag&&smoke==originalSmoke);
    Choice staleFrag;
    for(const auto& choice:*Catalog()) if(choice.object==At(frag)) staleFrag=choice;
    const auto beforeWrongClass=names;
    Put(At(frag),0,Address{0xCCDD});
    assert(Label(staleFrag).empty()&&names==beforeWrongClass);
    Clear();Refresh();assert(Get<Address>(At(frag),0)==0xCCDD);
    std::uint32_t value=0;
    assert(ParseId("4294967295",value)&&value==UINT32_MAX);
    assert(!ParseId("4294967296",value)&&!ParseId("-1",value)&&!ParseId("0",value));
    for(unsigned i=1;i<=64;++i) assert(Select(i,i+100));
    assert(!Select(65,165)&&Select(1,555)&&Selections().size()==64);
    Clear();SetEnabled(false);Refresh();

    std::vector<std::array<unsigned char,0x70>> discarded(4200);
    for(auto& object:discarded) reinterpret_cast<void(*)(Address,Method)>(hooks.at(ctorRva))(At(object),metadata);
    for(auto& object:discarded) Put(At(object),0,Address{0});
    std::array<unsigned char,0x70> afterLimit{};
    rows[At(afterLimit)]={6010009,111,99};
    ConstructAndLoad(At(afterLimit),metadata,&cursor);NextRefresh();
    bool listed=false;
    for(const auto& choice:*Catalog()) listed|=choice.id==6010009;
    assert(listed);

    auto config=nlohmann::json::parse(R"({"ThrowableSkins":{"Enabled":"yes","Selections":[5,{"Base":"x","Config":1},{"Base":-1,"Config":1},{"Base":1.5,"Config":1}]}})");
    auto parsed=ReadJson(config);
    assert(!parsed.enabled&&parsed.selections.empty());
    auto& entries=config["ThrowableSkins"]["Selections"];
    for(unsigned i=0;i<70;++i) entries.push_back(nullptr);
    for(unsigned i=1;i<=70;++i) entries.push_back({{"Base",i},{"Config",i+100}});
    config["ThrowableSkins"]["Enabled"]=true;
    parsed=ReadJson(config);
    assert(parsed.enabled&&parsed.selections.size()==64&&parsed.selections.front().second==101);
    assert(ReadJson(nlohmann::json::array()).selections.empty());
    assert(Selections().empty()&&!Enabled());
    Apply(parsed);assert(Selections().size()==64&&Enabled()&&Selection(64)==164);
    Apply({});assert(Selections().empty()&&!Enabled());
    std::puts("Throwable skins: current-dump capture, separate catalog/appearance IDs, zero defaults, late skins, per-family choices, byte-exact restoration, native updates/reused objects and access loss passed");
}
