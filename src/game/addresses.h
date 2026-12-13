#pragma once
#include <cstdint>

// Need for Speed The Run PC 1.1, Windows x86. Addresses are absolute.
// Check the executable in plugin.cpp and each hook's instructions before use.
namespace Game::Addresses {
inline constexpr wchar_t executable[] = L"Need For Speed The Run.exe";
inline constexpr uintptr_t image = 0x400000;
inline constexpr uint32_t timestamp = 0x4F14CF9C;
inline constexpr uint32_t imageSize = 0x0277A000;

namespace Controller {
inline constexpr uintptr_t tick = 0xEE0F80;
inline constexpr uintptr_t gamepad = 0x272A290;
inline constexpr uintptr_t manager = 0x288C3F0;
inline constexpr uintptr_t managerTable = 0x254A8B4;
inline constexpr uintptr_t xTable = 0x254F640;
inline constexpr uintptr_t directTable = 0x254F5E8;
inline constexpr uintptr_t xPoll = 0xF52980;
inline constexpr uintptr_t directPoll = 0xF465D0;
inline constexpr unsigned selectedOffset = 0x7C;
} // namespace Controller

namespace Bindings {
inline constexpr uintptr_t saveAddress = 0xF953B0;
inline constexpr uintptr_t lookupAddress = 0x928F60;
inline constexpr uintptr_t mappingManager = 0x28922C8;
inline constexpr uintptr_t vehicleName = 0x24832F4;
inline constexpr uintptr_t regularSaveReturn = 0xF972D7;
} // namespace Bindings
} // namespace Game::Addresses
