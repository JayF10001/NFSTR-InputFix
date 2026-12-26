#include "binding_guard.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <intrin.h>

namespace Input::Bindings {
namespace {
using namespace Game::Rva::Bindings;
uintptr_t base = 0;

using Save = void(__thiscall*)(void*, const void*, const char*);
using Find = void*(__thiscall*)(void*, void**, const char**);
Save originalSave = nullptr;

const void* findCurrentMap(const char* name) noexcept {
    // The game owns both trees. The read-only lookup leaves missing names alone.
    // +0x20 stores live maps, +0x38 templates.
    auto* tree = reinterpret_cast<BYTE*>(base + mappingManager + 0x20);
    void* node = nullptr;
    reinterpret_cast<Find>(base + lookupAddress)(tree, &node, &name);
    if (!node || node == tree + 4) return nullptr;
    const void* map = nullptr;
    if (!Game::Read(reinterpret_cast<uintptr_t>(node) + 0x10, &map, sizeof(map))) return nullptr;
    return map;
}

void __fastcall save(void* manager, void*, const void* source, const char* key) noexcept {
    // The caller still releases its edit references after this call. The explicit
    // restore-defaults path calls the serializer from a different site.
    if (reinterpret_cast<uintptr_t>(_ReturnAddress()) == base + regularSaveReturn &&
        reinterpret_cast<uintptr_t>(manager) == base + mappingManager &&
        reinterpret_cast<uintptr_t>(key) == base + vehicleName &&
        wrongBindingSource(key, source, findCurrentMap)) {
        return;
    }
    originalSave(manager, source, key);
}
} // namespace

const void* vehicleMap() noexcept {
    return findCurrentMap(reinterpret_cast<const char*>(base + vehicleName));
}

void serializeVehicleMap(const void* map) noexcept {
    if (!map || map != vehicleMap()) return;
    originalSave(reinterpret_cast<void*>(base + mappingManager), map,
                 reinterpret_cast<const char*>(base + vehicleName));
}

bool Install(const Game::Image& image) noexcept {
    constexpr BYTE entry[]{0x81,0xec,0x0c,0x01,0,0,0x56,0x57,0x8d,0x4c,0x24,0x08};
    constexpr BYTE find[]{0x51,0x53,0x8b,0x5c,0x24,0x10,0x55,0x56,0x8b,0x71,0x0c,0x83,0xe6,0xfe};
    constexpr BYTE call[]{0xe8,0xd9,0xe0,0xff,0xff,0x8b,0xce,0xe8,0x52,0x9d,0xff,0xff};
    char key[sizeof("Vehicle Inputs")]{};
    if (!image.matchesCode(saveAddress, entry) || !image.matchesCode(lookupAddress, find) ||
        !image.matchesCode(regularSaveReturn - 5, call) || !image.readable(mappingManager, 0x38) ||
        !image.readable(vehicleName, sizeof(key)) || !Game::Read(image.base + vehicleName, key, sizeof(key)) ||
        std::memcmp(key, "Vehicle Inputs", sizeof(key)) != 0) return false;
    base = image.base;
    auto* target = reinterpret_cast<void*>(base + saveAddress);
    return MH_CreateHook(target, reinterpret_cast<void*>(&save), reinterpret_cast<void**>(&originalSave)) == MH_OK &&
        MH_EnableHook(target) == MH_OK;
}
} // namespace Input::Bindings
