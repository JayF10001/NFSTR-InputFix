#include <windows.h>
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) { fwprintf(stderr, L"usage: asi_smoke_host <plugin.asi>\n"); return 1; }
    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) { fprintf(stderr, "LoadLibrary failed: %lu\n", GetLastError()); return 2; }
    auto initialize = reinterpret_cast<void(__cdecl*)()>(GetProcAddress(module, "InitializeASI"));
    auto state = reinterpret_cast<LONG(__cdecl*)()>(GetProcAddress(module, "GetNFSTRInputState"));
    if (!initialize || !state) { fprintf(stderr, "Missing undecorated exports\n"); return 3; }
    if (state() != 0) { fprintf(stderr, "Plugin unexpectedly initialized from DllMain\n"); return 4; }
    initialize();
    initialize(); // UAL/import re-entry must not create a second session.
    const ULONGLONG deadline = GetTickCount64() + 5000;
    while (state() == 1 && GetTickCount64() < deadline) Sleep(10);
    if (state() != 2) { fprintf(stderr, "Initialization failed or timed out: %ld\n", state()); return 5; }
    puts("PASS: x86 LoadLibrary, InitializeASI exports, re-entry, and unsupported-host guard.");
    // Plugin is explicitly pinned for the process lifetime.
    return 0;
}
