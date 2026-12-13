#include "ProfileStreak.h"
#include "../../Security/Access.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <array>
#include <mutex>

namespace profile_streak {
namespace {
using Refresh = void(*)(Address, Method);
using Getter = Address(*)(Address, Method);
constexpr Address showRva = 0xB864750, createRva = 0xB86632C, refreshRva = 0xB5A53A0;
constexpr Address brShowRva = 0xB875CAC, brCreateRva = 0xB876A1C;
constexpr Address iconRva = 0xB5A5470, infoRva = 0xB5A5534, fxRva = 0xB5A577C;
constexpr Address entrypoints[]{showRva, createRva, refreshRva, 0xB865B38, 0xB6ECE20, 0xB5A5310,
    brShowRva, brCreateRva, iconRva, infoRva, fxRva,
    0xBCD1AB0, 0x52DAEC4, 0x53503D8, 0x535043C, 0x5350410, 0xCF35930};
Refresh originalShow = nullptr, originalRefresh = nullptr;
Getter originalCreate = nullptr;
Refresh originalBrShow = nullptr;
Getter originalBrCreate = nullptr;
Refresh originalIcon = nullptr, originalInfo = nullptr, originalFx = nullptr;
Functions functions;
std::mutex installMutex;
std::atomic<bool> ready{false};
Address verifiedBase = 0;
std::array<bool, 8> installed{};

int ShownCount() {
    const auto value = request.load(std::memory_order_acquire);
    return ready.load(std::memory_order_acquire) && (value & 1u) &&
        license::Allows(license::Capability::Features) ? static_cast<int>(value >> 1) : 0;
}
struct ShowContext;
thread_local ShowContext* current = nullptr;
struct ShowContext {
    Address parent, child = 0;
    ShowContext* previous = current;
    explicit ShowContext(Address owner) : parent(owner) { current = this; }
    ~ShowContext() { current = previous; }
};
Address Create(Address instance, Method method) {
    const auto child = originalCreate ? originalCreate(instance, method) : 0;
    if (current && current->parent == instance) current->child = child;
    return child;
}
Address CreateBr(Address instance, Method method) {
    const auto child = originalBrCreate ? originalBrCreate(instance, method) : 0;
    if (current && current->parent == instance) current->child = child;
    return child;
}
struct CountScope {
    Address instance;
    const int count = ShownCount();
    int native = 0;
    bool changed;
    explicit CountScope(Address object) : instance(object),
        changed(count && managed_read::Read(object, 0xA0, native) &&
            managed_read::Copy(reinterpret_cast<Address>(&count), reinterpret_cast<void*>(object + 0xA0), sizeof(count))) {}
    ~CountScope() {
        int latest = 0;
        if (changed && managed_read::Read(instance, 0xA0, latest) && latest == count)
            managed_read::Copy(reinterpret_cast<Address>(&native), reinterpret_cast<void*>(instance + 0xA0), sizeof(native));
    }
};
void Render(Address instance, Method method, Refresh original) {
    CountScope count(instance);
    if (original) original(instance, method);
}
void RefreshView(Address instance, Method method) { Render(instance, method, originalRefresh); }
void RefreshIcon(Address instance, Method method) { Render(instance, method, originalIcon); }
void RefreshInfo(Address instance, Method method) { Render(instance, method, originalInfo); }
void RefreshFx(Address instance, Method method) { Render(instance, method, originalFx); }
void PlaceBeforePlayAgain(Address parent, Address child, bool br) {
    if (!functions.node || !functions.transform || !functions.firstSibling ||
        !functions.siblingIndex || !functions.setSiblingIndex || !functions.reposition) return;
    Address view = 0, button = 0, table = 0;
    if (!managed_read::Read(parent, br ? 0xD0 : 0xC0, view) ||
        !managed_read::Read(view, br ? 0x470 : 0x1A0, button) || !button ||
        !managed_read::Read(view, br ? 0x540 : 0x1A8, table) || !table) return;
    const auto node = functions.node(child, nullptr);
    const auto childTransform = node ? functions.transform(node, nullptr) : 0;
    const auto buttonTransform = functions.transform(button, nullptr);
    if (!childTransform || !buttonTransform) return;
    // Match the native settlement ordering: move to the front before reading
    // the button index, then insert immediately before that button and reflow.
    functions.firstSibling(childTransform, nullptr);
    const int index = functions.siblingIndex(buttonTransform, nullptr);
    if (index > 0) functions.setSiblingIndex(childTransform, index - 1, nullptr);
    functions.reposition(table, nullptr);
}
void ShowResults(Address instance, Method method, bool br, Refresh original) {
    ShowContext context(instance);
    if (original) original(instance, method);
    if (!ShownCount() || context.child || !functions.room || !functions.module || !functions.setData) return;
    const auto room = br ? 0 : functions.room(instance, nullptr);
    if (!br && !room) return;
    const int module = br ? 6 : functions.module(room, nullptr);
    if (module != 0 && module != 2 && module != 3 && module != 4 && module != 6) return;
    // The native factory attaches the real child view to this results window.
    // No account streak, bonus score, XP, or matchmaking record is edited.
    const auto child = br ? CreateBr(instance, nullptr) : Create(instance, nullptr);
    if (child) {
        functions.setData(child, 0, module, false, 0, nullptr);
        PlaceBeforePlayAgain(instance, child, br);
    }
}
void Show(Address instance, Method method) { ShowResults(instance, method, false, originalShow); }
void ShowBr(Address instance, Method method) { ShowResults(instance, method, true, originalBrShow); }
}
bool Ready() noexcept { return ready.load(std::memory_order_acquire); }
bool Install(Address base, const Functions* bindings) noexcept {
    std::lock_guard<std::mutex> lock(installMutex);
    if (Ready()) return base == verifiedBase;
    if (!base || !Requested() || (verifiedBase && verifiedBase != base)) return false;
    if (!verifiedBase) {
        const char* failure = nullptr;
        if (!PhantomTrigger::NativeProfileDetail::ValidateGameModule(base, entrypoints,
                sizeof(entrypoints) / sizeof(entrypoints[0]), failure)) return false;
        functions = bindings ? *bindings : Functions{
            reinterpret_cast<Getter>(base + 0xB865B38),
            reinterpret_cast<int(*)(Address, Method)>(base + 0xB6ECE20),
            reinterpret_cast<void(*)(Address, int, int, bool, int, Method)>(base + 0xB5A5310),
            reinterpret_cast<Getter>(base + 0xBCD1AB0), reinterpret_cast<Getter>(base + 0x52DAEC4),
            reinterpret_cast<Refresh>(base + 0x53503D8),
            reinterpret_cast<int(*)(Address, Method)>(base + 0x535043C),
            reinterpret_cast<void(*)(Address, int, Method)>(base + 0x5350410),
            reinterpret_cast<Refresh>(base + 0xCF35930)};
        if (!functions.room || !functions.module || !functions.setData) return false;
        verifiedBase = base;
    }
    struct Hook { Address rva; void* replacement; void** original; };
    const Hook hooks[]{
        {showRva, reinterpret_cast<void*>(&Show), reinterpret_cast<void**>(&originalShow)},
        {createRva, reinterpret_cast<void*>(&Create), reinterpret_cast<void**>(&originalCreate)},
        {refreshRva, reinterpret_cast<void*>(&RefreshView), reinterpret_cast<void**>(&originalRefresh)},
        {brShowRva, reinterpret_cast<void*>(&ShowBr), reinterpret_cast<void**>(&originalBrShow)},
        {brCreateRva, reinterpret_cast<void*>(&CreateBr), reinterpret_cast<void**>(&originalBrCreate)},
        {iconRva, reinterpret_cast<void*>(&RefreshIcon), reinterpret_cast<void**>(&originalIcon)},
        {infoRva, reinterpret_cast<void*>(&RefreshInfo), reinterpret_cast<void**>(&originalInfo)},
        {fxRva, reinterpret_cast<void*>(&RefreshFx), reinterpret_cast<void**>(&originalFx)}};
    bool complete = true;
    for (std::size_t index = 0; index < installed.size(); ++index) {
        if (!installed[index]) installed[index] = DobbyHook(reinterpret_cast<void*>(base + hooks[index].rva),
            hooks[index].replacement, hooks[index].original) == 0 && *hooks[index].original;
        complete = complete && installed[index];
    }
    ready.store(complete, std::memory_order_release);
    return complete;
}
}
