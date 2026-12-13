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
} // namespace Game::Rva
