#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <cstdio>
#include <string_view>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); return 1; } } while (0)

namespace {
// Reserve zero-filled space in the host PE. Only the pages containing test
// signatures are touched. No game files or game code execution are needed.
BYTE storage[0x024A0000];

bool protect(void* p, DWORD access) {
    DWORD old{};
    return VirtualProtect(p, 1, access, &old) != FALSE;
}

bool jumpsTo(const BYTE* site, HMODULE plugin) {
    if (*site != 0xe9) return false;
    uint32_t delta{};
    std::memcpy(&delta, site + 1, sizeof(delta));
    const auto target = reinterpret_cast<uintptr_t>(site + 5) + delta;
    MEMORY_BASIC_INFORMATION info{};
    return VirtualQuery(reinterpret_cast<void*>(target), &info, sizeof(info)) && info.AllocationBase == plugin;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    using namespace Game::Rva::Controller;
    using namespace Game::Rva::Bindings;
    using namespace Game::Rva::Menu;
    CHECK(argc == 3);
    const std::wstring_view scenario(argv[2]);
    const auto image = Game::MainImage();
    CHECK(image.base && image.base != 0x400000 && image.size != 0x0277A000);
    CHECK(image.contains(image.size - 1, 1) && !image.contains(image.size - 1, 2));
    CHECK(!image.contains(1, SIZE_MAX) && !image.contains(UINTPTR_MAX, 2));
    const auto at = [&](uintptr_t rva) { return reinterpret_cast<BYTE*>(image.base + rva); };
    const auto first = reinterpret_cast<uintptr_t>(storage);
    CHECK(image.base + lookupAddress >= first && image.base + mappingManager + 0x38 <= first + sizeof(storage));
    const Game::Image truncated{image.base, mappingManager + 0x37};
    CHECK(truncated.readable(manager, 12) && !truncated.readable(mappingManager, 0x38));

    constexpr BYTE update[]{0x55,0x8b,0xec,0x83,0xe4,0xf8,0x83,0xec,0x0c,
        0x53,0x56,0x8b,0xf1,0x83,0x7e,0x7c,0x00};
    constexpr BYTE save[]{0x81,0xec,0x0c,0x01,0,0,0x56,0x57,0x8d,0x4c,0x24,0x08};
    constexpr BYTE find[]{0x51,0x53,0x8b,0x5c,0x24,0x10,0x55,0x56,0x8b,0x71,0x0c,0x83,0xe6,0xfe};
    constexpr BYTE call[]{0xe8,0xd9,0xe0,0xff,0xff,0x8b,0xce,0xe8,0x52,0x9d,0xff,0xff};
    std::memcpy(at(tick), update, sizeof(update));
    std::memcpy(at(saveAddress), save, sizeof(save));
    std::memcpy(at(lookupAddress), find, sizeof(find));
    std::memcpy(at(regularSaveReturn - 5), call, sizeof(call));
    std::memcpy(at(vehicleName), "Vehicle Inputs", sizeof("Vehicle Inputs"));
    const auto x = image.base + xPoll;
    const auto di = image.base + directPoll;
    std::memcpy(at(xTable + 4), &x, sizeof(x));
    std::memcpy(at(directTable + 4), &di, sizeof(di));
    constexpr BYTE builder[]{0x83,0xec,0x60,0x53,0x55,0x8b,0x6c,0x24,0x6c,0x33,0xdb,0x56,0x57};
    constexpr BYTE event[]{0x81,0xec,0x9c,0,0,0,0x53,0x56,0x8b,0xb4,0x24,0xa8,0,0,0,0x8b,0x46,0x18};
    constexpr BYTE menuCall[]{0xe8,0xe9,0xaa,0xff,0xff,0x83,0xc4,0x08,0x39,0x5c,0x24,0x38};
    constexpr uintptr_t tables[][2] = {
        {entryTable, entryType}, {treeTable, 0x1f3dea0}, {submenuTable, 0x1f3de40},
        {toggleTable, 0x1f3df70}, {mapTable, 0x1e7f150}, {groupTable, 0x1e7f020},
        {keyTable, 0x1e7f920}, {padTable, 0x1e7f830}
    };
    for (auto& table : tables) {
        const auto type = image.base + table[1];
        std::memcpy(at(table[0]), &type, sizeof(type));
        CHECK(protect(at(table[1]), PAGE_EXECUTE_READ));
    }
    std::memcpy(at(buildTree), builder, sizeof(builder));
    std::memcpy(at(dispatch), event, sizeof(event));
    std::memcpy(at(buildItemCall), menuCall, sizeof(menuCall));
    if (scenario == L"photo") *at(0x568f4b) = 0xe9;
    if (scenario == L"menu" || scenario == L"neither") at(buildTree)[8] ^= 1;
    if (scenario == L"event") at(dispatch)[11] ^= 1;
    if (scenario == L"slot") at(keyTable)[0] ^= 1;
    if (scenario == L"menu_call") at(buildItemCall)[1] ^= 1;

    const bool controller = scenario != L"tick" && scenario != L"vtable" && scenario != L"neither";
    const bool bindings = scenario != L"call" && scenario != L"key" && scenario != L"lookup" &&
        scenario != L"inaccessible" && scenario != L"neither";
    const bool menu = bindings && scenario != L"menu" && scenario != L"menu_call" &&
        scenario != L"event" && scenario != L"slot";
    if (scenario == L"tick" || scenario == L"neither") at(tick)[15] ^= 1;
    if (scenario == L"vtable") at(directTable + 4)[0] ^= 1;
    if (scenario == L"call" || scenario == L"neither") at(regularSaveReturn)[1] ^= 1;
    if (scenario == L"key") at(vehicleName)[14] = 'X';
    if (scenario == L"inaccessible") CHECK(protect(at(mappingManager), PAGE_NOACCESS));
    for (auto site : {tick, xPoll, directPoll, saveAddress, regularSaveReturn, lookupAddress,
                      buildTree, buildItemCall, dispatch}) {
        if (site != lookupAddress || scenario != L"lookup") CHECK(protect(at(site), PAGE_EXECUTE_READ));
    }

    auto plugin = LoadLibraryW(argv[1]);
    CHECK(plugin);
    auto initialize = reinterpret_cast<void(__cdecl*)()>(GetProcAddress(plugin, "InitializeASI"));
    auto state = reinterpret_cast<LONG(__cdecl*)()>(GetProcAddress(plugin, "GetNFSTRInputState"));
    CHECK(initialize && state);
    initialize();
    const auto deadline = GetTickCount64() + 5000;
    while (state() == 1 && GetTickCount64() < deadline) Sleep(10);
    CHECK(state() == (controller && bindings && menu ? 2 : 3));
    CHECK(controller ? jumpsTo(at(tick), plugin) : !std::memcmp(at(tick), update, 5));
    CHECK(bindings ? jumpsTo(at(saveAddress), plugin) : !std::memcmp(at(saveAddress), save, sizeof(save)));
    CHECK(menu ? jumpsTo(at(buildTree), plugin) : !std::memcmp(at(buildTree), builder, 5));
    CHECK(menu ? jumpsTo(at(dispatch), plugin) : !std::memcmp(at(dispatch), event, 5));
    if (scenario == L"photo") CHECK(*at(0x568f4b) == 0xe9);
    std::printf("PASS: base=%p controller=%d bindings=%d menu=%d\n", at(0), controller, bindings, menu);
}
