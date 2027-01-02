#pragma once
#include <cstdint>

// PC 1.1, x86. All RVAs are relative to the loaded main module.
namespace Game::Rva {
inline constexpr uintptr_t keyboardPoll = 0x00b475d0;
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
inline constexpr uintptr_t requestBundle = 0x00ace120;
inline constexpr uintptr_t dispatchNode = 0x00ad42d0;
inline constexpr uintptr_t dispatchOutput = 0x00acb270;
inline constexpr uintptr_t popReturn = 0x00ad09de;
inline constexpr uintptr_t readMap = 0x00b9a0e0;
inline constexpr uintptr_t reloadReturn = 0x00b9b5e8;
inline constexpr uintptr_t entryTable = 0x021AE60C;
inline constexpr uintptr_t entryType = 0x01F3DE00;
inline constexpr uintptr_t treeTable = 0x021ae61c;
inline constexpr uintptr_t graphTable = 0x0221fdbc;
inline constexpr uintptr_t screenTable = 0x0221fdcc;
inline constexpr uintptr_t instanceTable = 0x0221fb5c;
inline constexpr uintptr_t stateTable = 0x0221fb1c;
inline constexpr uintptr_t actionTable = 0x0221fde4;
inline constexpr uintptr_t edgeTable = 0x0221fabc;
inline constexpr uintptr_t inputPortTable = 0x0221fab4;
inline constexpr uintptr_t portTable = 0x0221faac;
inline constexpr uintptr_t mapTable = 0x021658a0;
inline constexpr uintptr_t profile = 0x0248b528;
} // namespace Menu
} // namespace Game::Rva
