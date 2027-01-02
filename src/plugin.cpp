#include "controller/router.h"
#include "keyboard/held.h"
#include "bindings/binding_guard.h"
#include "menu/controls.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>

namespace {
HMODULE self = nullptr;
volatile LONG status = 0;

DWORD WINAPI start(void*) noexcept {
    const auto image = Game::MainImage();
    if (!image.contains(Game::Rva::Menu::buildTree, 1) &&
        !image.contains(Game::Rva::Controller::tick, 1) &&
        !image.contains(Game::Rva::Bindings::saveAddress, 1)) {
        InterlockedExchange(&status, 2);
        return 0;
    }
    const bool initialized = MH_Initialize() == MH_OK;
    const bool ready = initialized && Input::Controller::Install(image);
    const bool guarded = initialized && Input::Bindings::Install(image);
    const bool menu = guarded && Input::Menu::Install(image);
    const bool keyboard = initialized && Input::Keyboard::Install(image);
    InterlockedExchange(&status, ready && guarded && menu && keyboard ? 2 : 3);
    return 0;
}
} // namespace

extern "C" void __cdecl InitializeASI() {
    if (InterlockedCompareExchange(&status, 1, 0)) return;
    HMODULE pinned = nullptr;
    if (self && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                  reinterpret_cast<LPCWSTR>(self), &pinned)) {
        if (auto thread = CreateThread(nullptr, 0, start, nullptr, 0, nullptr)) {
            CloseHandle(thread);
            return;
        }
    }
    InterlockedExchange(&status, 3);
}

extern "C" LONG __cdecl GetNFSTRInputState() {
    return InterlockedCompareExchange(&status, 0, 0);
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) self = module;
    return TRUE;
}
