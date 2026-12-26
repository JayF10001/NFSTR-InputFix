#pragma once
#include <cstdint>

// PC 1.1, x86. All RVAs are relative to the loaded main module.
namespace Game::Rva {
namespace Controller {
inline constexpr uintptr_t tick = 0x00AE0F80;
inline constexpr uintptr_t gamepad = 0x0232A290;
inline constexpr uintptr_t manager = 0x0248C3F0;
inline constexpr uintptr_t managerTable = 0x0214A8B4;
inline constexpr uintptr_t xTable = 0x0214F640;
inline constexpr uintptr_t directTable = 0x0214F5E8;
inline constexpr uintptr_t xPoll = 0x00B52980;
inline constexpr uintptr_t directPoll = 0x00B465D0;
} // namespace Controller

namespace Bindings {
inline constexpr uintptr_t saveAddress = 0x00B953B0;
inline constexpr uintptr_t lookupAddress = 0x00528F60;
inline constexpr uintptr_t mappingManager = 0x024922C8;
inline constexpr uintptr_t vehicleName = 0x020832F4;
inline constexpr uintptr_t regularSaveReturn = 0x00B972D7;
} // namespace Bindings

namespace Menu {
inline constexpr uintptr_t buildTree = 0x0056E390;
inline constexpr uintptr_t buildItemCall = 0x0056E402;
inline constexpr uintptr_t dispatch = 0x00ad3380;
inline constexpr uintptr_t entryTable = 0x021AE60C;
inline constexpr uintptr_t entryType = 0x01F3DE00;
inline constexpr uintptr_t submenuTable = 0x021ae614;
inline constexpr uintptr_t treeTable = 0x021ae61c;
inline constexpr uintptr_t toggleTable = 0x021aedcc;
inline constexpr uintptr_t mapTable = 0x021658a0;
inline constexpr uintptr_t groupTable = 0x0216572c;
inline constexpr uintptr_t keyTable = 0x021657b4;
inline constexpr uintptr_t padTable = 0x0216579c;
inline constexpr uintptr_t profile = 0x0248b528;
} // namespace Menu
} // namespace Game::Rva
