#include "controller/router.h"
#include "bindings/binding_guard.h"
#include "common/logger.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <cwchar>

namespace {
HMODULE self = nullptr;
volatile LONG status = 0;

bool supported() noexcept {
    using namespace Game::Addresses;
    wchar_t path[MAX_PATH]{};
    const auto size = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!size || size >= MAX_PATH) return false;
    auto* name = std::wcsrchr(path, L'\\');
    if (!name || _wcsicmp(name + 1, executable)) return false;
    if (reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) != image) return false;
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    return Game::Read(image, &dos, sizeof(dos)) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
        dos.e_lfanew > 0 && dos.e_lfanew < 0x100000 &&
        Game::Read(image + dos.e_lfanew, &nt, sizeof(nt)) && nt.Signature == IMAGE_NT_SIGNATURE &&
        nt.FileHeader.Machine == IMAGE_FILE_MACHINE_I386 && nt.FileHeader.TimeDateStamp == timestamp &&
        nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC &&
        nt.OptionalHeader.SizeOfImage == imageSize;
}

DWORD WINAPI start(void*) noexcept {
    if (!supported()) {
        InterlockedExchange(&status, 2);
        return 0;
    }
    try {
        wchar_t path[MAX_PATH]{};
        const auto length = GetModuleFileNameW(self, path, MAX_PATH);
        if (length && length < MAX_PATH) Logger::Open(std::wstring(path) + L".log");
    } catch (...) {
        OutputDebugStringW(L"NFSTR_input: log unavailable.");
    }
    const bool initialized = MH_Initialize() == MH_OK;
    const bool ready = initialized && Input::Controller::Install();
    const bool guarded = initialized && Input::Bindings::Install();
    Logger::Write("NFSTR_input " NFSTR_INPUT_VERSION " gamepad hook %s, binding guard %s.",
                  ready ? "enabled" : "unavailable", guarded ? "enabled" : "unavailable");
    InterlockedExchange(&status, ready && guarded ? 2 : 3);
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
