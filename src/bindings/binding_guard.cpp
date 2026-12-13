#include "binding_guard.h"
#include "common/logger.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <intrin.h>

namespace Input::Bindings {
namespace {
using namespace Game::Addresses::Bindings;

using Save = void(__thiscall*)(void*, const void*, const char*);
using Find = void*(__thiscall*)(void*, void**, const char**);
Save originalSave = nullptr;

template<size_t N>
bool matches(uintptr_t address, const BYTE (&expected)[N]) noexcept {
    BYTE bytes[N]{};
    return Game::Read(address, bytes, N) && std::memcmp(bytes, expected, N) == 0;
}

const void* findCurrentMap(const char* name) noexcept {
    // The game owns both trees. Use its read-only find, not operator[] (0x939420)
    // which would insert missing names. +0x20 stores live maps, +0x38 templates.
    auto* tree = reinterpret_cast<BYTE*>(mappingManager + 0x20);
    void* node = nullptr;
    reinterpret_cast<Find>(lookupAddress)(tree, &node, &name);
    if (!node || node == tree + 4) return nullptr;
    const void* map = nullptr;
    if (!Game::Read(reinterpret_cast<uintptr_t>(node) + 0x10, &map, sizeof(map))) return nullptr;
    return map;
}

void __fastcall save(void* manager, void*, const void* source, const char* key) noexcept {
    // 0xF972C0 still releases its edit references after this call. The explicit
    // restore-defaults path calls the serializer from a different site.
    if (reinterpret_cast<uintptr_t>(_ReturnAddress()) == regularSaveReturn &&
        reinterpret_cast<uintptr_t>(manager) == mappingManager &&
        reinterpret_cast<uintptr_t>(key) == vehicleName) {
        if (const auto* other = wrongBindingSource(key, source, findCurrentMap)) {
            Logger::Write("Bindings: skipped %s -> Vehicle Inputs. Existing profile option retained.", other);
            return;
        }
    }
    originalSave(manager, source, key);
}
} // namespace

bool Install() noexcept {
    constexpr BYTE entry[]{0x81,0xec,0x0c,0x01,0,0,0x56,0x57,0x8d,0x4c,0x24,0x08};
    constexpr BYTE find[]{0x51,0x53,0x8b,0x5c,0x24,0x10,0x55,0x56,0x8b,0x71,0x0c,0x83,0xe6,0xfe};
    constexpr BYTE call[]{0xe8,0xd9,0xe0,0xff,0xff,0x8b,0xce,0xe8,0x52,0x9d,0xff,0xff};
    char key[sizeof("Vehicle Inputs")]{};
    auto* target = reinterpret_cast<void*>(saveAddress);
    return Game::IsExecutable(saveAddress) && Game::IsExecutable(lookupAddress) &&
        matches(saveAddress, entry) && matches(lookupAddress, find) && matches(regularSaveReturn - 5, call) &&
        Game::Read(vehicleName, key, sizeof(key)) && !std::memcmp(key, "Vehicle Inputs", sizeof(key)) &&
        MH_CreateHook(target, reinterpret_cast<void*>(&save), reinterpret_cast<void**>(&originalSave)) == MH_OK &&
        MH_EnableHook(target) == MH_OK;
}
} // namespace Input::Bindings
