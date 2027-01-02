#include "held.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>

namespace Input::Keyboard {
namespace {
using Poll = void(__thiscall*)(unsigned char*, float, unsigned);
Poll original{};
void __fastcall poll(unsigned char* device, void*, float dt, unsigned skip) noexcept {
    original(device, dt, skip);
    carry(device, skip);
}
}

bool Install(const Game::Image& image) noexcept {
    constexpr unsigned char expected[]{
        0x80,0x7c,0x24,0x08,0x00,0x75,0x26,0x81,0xc1,0x64,0x01,0x00,0x00,0xba,0x00,0x01,
        0x00,0x00,0x8a,0x01,0x88,0x81,0x00,0xff,0xff,0xff,0xa8,0x04,0x74,0x05,0xc6,0x01,
        0x00,0xeb,0x04,0x24,0x01,0x88,0x01,0x41,0x83,0xea,0x01,0x75,0xe5,0xc2,0x08,0x00
    };
    static_assert(sizeof(expected) == 48);
    constexpr auto rva = Game::Rva::keyboardPoll;
    if (!image.matchesCode(rva, expected)) return false;
    auto* target = reinterpret_cast<void*>(image.base + rva);
    if (MH_CreateHook(target, reinterpret_cast<void*>(poll),
                      reinterpret_cast<void**>(&original)) != MH_OK) return false;
    if (MH_EnableHook(target) == MH_OK) return true;
    MH_RemoveHook(target);
    return false;
}
} // namespace Input::Keyboard
