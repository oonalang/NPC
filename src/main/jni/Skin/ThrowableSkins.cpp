#include "ThrowableSkins.h"
#include "../Security/Access.h"
#include "../Runtime/ManagedRead.h"
#include "../Trigger/NativeProfile.h"
#include "../IL2CppSDKGenerator/Dobby/dobby.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

namespace throwable_skins {
namespace {
using Constructor=void(*)(Address,Method);
using Deserialize=int(*)(Address,unsigned char**,Method);
constexpr Address constructorRva=0x814B108,deserializeRva=0x814B4A0,nameRva=0x814B478;
constexpr Address entrypoints[]{constructorRva,deserializeRva,nameRva};
Constructor originalConstructor=nullptr;
Deserialize originalDeserialize=nullptr;
Functions functions;
Address verifiedBase=0;
std::atomic<bool> ready{false},enabled{false};
std::atomic<const char*> installStatus{"Waiting for the game to load."};
std::array<bool,2> installed{};
std::mutex installMutex,captureMutex,settingsMutex;
std::recursive_mutex modelMutex;
struct Live {Address object,klass;};
std::vector<Live> captured;
std::unordered_map<std::uint32_t,std::uint32_t> selected;
std::atomic<std::uint64_t> revision{0};
struct Observation {Choice identity;std::uint32_t native,applied;};
std::unordered_map<Address,Observation> observations;
struct Snapshot {
    std::vector<Choice> choices;
    std::unordered_map<std::uint32_t,std::size_t> byId;
};
std::shared_ptr<const Snapshot> snapshot=std::make_shared<Snapshot>();
std::chrono::steady_clock::time_point nextRefresh;
constexpr std::size_t captureLimit=4096;
void Prune();
bool Read(Live live,Choice& choice) {
    Address klass=0;int appearance=0;std::uint32_t id=0,base=0;unsigned char rarity=0;
    if(!managed_read::Read(live.object,0,klass) || !klass || klass!=live.klass ||
        !managed_read::Read(live.object,0x2C,id) || !id ||
        !managed_read::Read(live.object,0x1C,base) || !base ||
        !managed_read::Read(live.object,0x28,appearance) || appearance<0 ||
        !managed_read::Read(live.object,0x10,rarity)) return false;
    choice={id,base,static_cast<std::uint32_t>(appearance),rarity,live.object,klass};return true;
}
void Capture(Address object) {
    Address klass=0;
    if(!managed_read::Read(object,0,klass) || !klass) return;
    std::lock_guard<std::mutex> lock(captureMutex);
    for(auto& live:captured) if(live.object==object) {live.klass=klass;return;}
    if(captured.size()>=captureLimit) Prune();
    if(captured.size()<captureLimit) captured.push_back({object,klass});
}
void Construct(Address object,Method method) {
    std::lock_guard<std::recursive_mutex> lock(modelMutex);
    if(originalConstructor) originalConstructor(object,method);
    observations.erase(object);
    Capture(object);
}
int Load(Address object,unsigned char** cursor,Method method) {
    std::lock_guard<std::recursive_mutex> lock(modelMutex);
    const int result=originalDeserialize?originalDeserialize(object,cursor,method):0;
    observations.erase(object);
    Capture(object);return result;
}
bool Same(const Choice& a,const Choice& b) {
    return a.id==b.id && a.base==b.base && a.object==b.object && a.klass==b.klass;
}
std::string NativeText(Address value) {
    int length=0;
    if(!managed_read::Read(value,0x10,length) || length<=0 || length>512) return {};
    std::array<char16_t,129> units{};
    const auto count=std::min(length,128);
    if(value>UINTPTR_MAX-0x14 || !managed_read::Copy(value+0x14,units.data(),count*sizeof(char16_t))) return {};
    std::string text;
    for(int i=0;i<count;++i) {
        std::uint32_t code=units[i];
        if(code>=0xD800 && code<=0xDBFF) {
            if(i+1>=count || units[i+1]<0xDC00 || units[i+1]>0xDFFF) continue;
            code=0x10000+((code-0xD800)<<10)+(units[++i]-0xDC00);
        } else if(code>=0xDC00 && code<=0xDFFF) continue;
        if(code<32 || code==127) {text+=' ';continue;}
        if(code<0x80) text+=static_cast<char>(code);
        else if(code<0x800) {text+=static_cast<char>(0xC0|(code>>6));text+=static_cast<char>(0x80|(code&63));}
        else if(code<0x10000) {text+=static_cast<char>(0xE0|(code>>12));text+=static_cast<char>(0x80|((code>>6)&63));text+=static_cast<char>(0x80|(code&63));}
        else {text+=static_cast<char>(0xF0|(code>>18));text+=static_cast<char>(0x80|((code>>12)&63));text+=static_cast<char>(0x80|((code>>6)&63));text+=static_cast<char>(0x80|(code&63));}
    }
    return text;
}
// Drops freed or reused objects; when full, also drops ones that never loaded a config.
void Prune() {
    const bool full=captured.size()>=captureLimit;
    captured.erase(std::remove_if(captured.begin(),captured.end(),[full](const Live& live) {
        Address klass=0;Choice choice;
        if(managed_read::Read(live.object,0,klass) && klass==live.klass && (!full || Read(live,choice))) return false;
        observations.erase(live.object);return true;
    }),captured.end());
}
bool WriteAppearance(Address object,std::uint32_t value) {
    return managed_read::Copy(reinterpret_cast<Address>(&value),reinterpret_cast<void*>(object+0x28),sizeof(value));
}
}
bool Enabled() noexcept {return enabled.load(std::memory_order_acquire);}
void SetEnabled(bool value) noexcept {
    if(enabled.exchange(value,std::memory_order_acq_rel)!=value) revision.fetch_add(1,std::memory_order_release);
}
bool Select(std::uint32_t base,std::uint32_t config) {
    if(!base) return false;
    std::lock_guard<std::mutex> lock(settingsMutex);
    if(!config) {if(selected.erase(base)) revision.fetch_add(1,std::memory_order_release);return true;}
    if(selected.size()>=64 && selected.find(base)==selected.end()) return false;
    if(selected[base]!=config) {selected[base]=config;revision.fetch_add(1,std::memory_order_release);}
    return true;
}
std::uint32_t Selection(std::uint32_t base) {
    std::lock_guard<std::mutex> lock(settingsMutex);
    const auto found=selected.find(base);return found==selected.end()?0:found->second;
}
std::vector<std::pair<std::uint32_t,std::uint32_t>> Selections() {
    std::lock_guard<std::mutex> lock(settingsMutex);
    return {selected.begin(),selected.end()};
}
void Clear() {
    std::lock_guard<std::mutex> lock(settingsMutex);
    if(!selected.empty()) {selected.clear();revision.fetch_add(1,std::memory_order_release);}
}
static bool RefreshPass() {
    if(!ready.load(std::memory_order_acquire)) return true;
    std::lock_guard<std::recursive_mutex> refreshLock(modelMutex);
    const auto now=std::chrono::steady_clock::now();
    static std::uint64_t seen=UINT64_MAX;
    static bool wasAllowed=false;
    const auto key=revision.load(std::memory_order_acquire);
    const bool allowed=Enabled() && license::Allows(license::Capability::Features);
    if(now<nextRefresh && seen==key && wasAllowed==allowed) return true;
    seen=key;wasAllowed=allowed;
    nextRefresh=now+std::chrono::milliseconds(500);
    std::vector<Live> live;
    {std::lock_guard<std::mutex> lock(captureMutex);Prune();live=captured;}
    std::unordered_map<std::uint32_t,std::uint32_t> targets;
    {std::lock_guard<std::mutex> lock(settingsMutex);targets=selected;}
    auto next=std::make_shared<Snapshot>();
    std::vector<Choice> sources;
    for(const auto& ref:live) {
        Choice choice;
        if(!Read(ref,choice)) {observations.erase(ref.object);continue;}
        const auto observation=observations.find(ref.object);
        if(observation!=observations.end()) {
            if(Same(observation->second.identity,choice) && choice.appearance==observation->second.applied)
                choice.appearance=observation->second.native;
            else observations.erase(observation);
        }
        sources.push_back(choice);
        const auto found=next->byId.find(choice.id);
        if(found==next->byId.end()) {
            next->byId[choice.id]=next->choices.size();next->choices.push_back(choice);
        } else next->choices[found->second]=choice;
    }
    for(const auto& source:sources) {
        auto desired=source.appearance;
        const auto selection=targets.find(source.base);
        if(allowed && selection!=targets.end()) {
            const auto target=next->byId.find(selection->second);
            if(target!=next->byId.end() && next->choices[target->second].base==source.base)
                desired=next->choices[target->second].appearance;
        }
        Choice current;
        const auto observation=observations.find(source.object);
        const auto expected=observation==observations.end()?source.appearance:observation->second.applied;
        if(!Read({source.object,source.klass},current) || !Same(source,current) || current.appearance!=expected) {
            observations.erase(source.object);continue;
        }
        if(revision.load(std::memory_order_acquire)!=key) return false;
        if(desired!=current.appearance && !WriteAppearance(source.object,desired)) continue;
        if(desired==source.appearance) observations.erase(source.object);
        else observations[source.object]={source,source.appearance,desired};
    }
    std::shared_ptr<const Snapshot> published=next;
    std::atomic_store_explicit(&snapshot,std::move(published),std::memory_order_release);
    return revision.load(std::memory_order_acquire)==key;
}
// Settings changed mid-pass: redo it now instead of leaving a stale choice until the next poll.
void Refresh() {
    for(int attempt=0;attempt<4 && !RefreshPass();++attempt) {}
}
std::shared_ptr<const std::vector<Choice>> Catalog() {
    const auto current=std::atomic_load_explicit(&snapshot,std::memory_order_acquire);
    return std::shared_ptr<const std::vector<Choice>>(current,&current->choices);
}
std::string Label(const Choice& choice) {
    Choice live;
    if(ready.load(std::memory_order_acquire) && functions.name && Read({choice.object,choice.klass},live) &&
        Same(live,choice))
        return NativeText(functions.name(choice.object,nullptr));
    return {};
}
const char* StatusText() noexcept {return installStatus.load(std::memory_order_acquire);}
bool Install(Address base,const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installMutex);
    if(ready.load(std::memory_order_acquire)) return base==verifiedBase;
    if(!base || (verifiedBase && verifiedBase!=base)) return false;
    if(!verifiedBase) {
        const char* failure=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base,entrypoints,std::size(entrypoints),failure)) {
            installStatus.store("This game build is not supported.",std::memory_order_release);return false;
        }
        functions=bindings?*bindings:Functions{reinterpret_cast<Address(*)(Address,Method)>(base+nameRva)};
        if(!functions.name) return false;
        verifiedBase=base;
    }
    struct Hook {Address rva;void* replacement;void** original;};
    const Hook hooks[]{
        {constructorRva,reinterpret_cast<void*>(&Construct),reinterpret_cast<void**>(&originalConstructor)},
        {deserializeRva,reinterpret_cast<void*>(&Load),reinterpret_cast<void**>(&originalDeserialize)}};
    bool complete=true;
    for(std::size_t i=0;i<installed.size();++i) {
        if(!installed[i]) installed[i]=DobbyHook(reinterpret_cast<void*>(base+hooks[i].rva),hooks[i].replacement,
            hooks[i].original)==0 && *hooks[i].original;
        complete=complete&&installed[i];
    }
    installStatus.store(complete?"":"Throwable skin hook failed.",std::memory_order_release);
    ready.store(complete,std::memory_order_release);return complete;
}
}
