#include "menu/choices.h"
#include <cstdio>
#include <initializer_list>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main() {
    using namespace Input::Menu;
    Entry item{};
    item.table = 123;
    item.visibilitySource = 456;
    item.visibilityKey = 0x7eeae95c;
    item.label = "ID_SETTINGS_GAMEPLAY_CONTROLS";
    CHECK(isControls(item, 123));
    CHECK(!isControls(item, 124));
    item.invert = 1;
    CHECK(!isControls(item, 123));
    item.invert = 0;
    item.visibilitySource = 0;
    CHECK(!isControls(item, 123));
    item.visibilitySource = 456;
    item.visibilityKey ^= 1;
    CHECK(!isControls(item, 123));
    item.visibilityKey ^= 1;
    item.label = nullptr;
    CHECK(!isControls(item, 123));
    for (const char* other : {"ID_OPTIONS_DISPLAY", "ID_OPTIONS_ACCOUNT_MANAGEMENT",
                              "ID_AUTOLOGHUD_HEADER", "ID_SETTINGS_GAMEPLAY_DIFFICULTY",
                              "ID_SETTINGS_GAMEPLAY_CONTROLS_EXTRA"}) {
        item.label = other;
        CHECK(!isControls(item, 123));
    }
    unsigned row{}, option{};
    CHECK(parseOption("IFX.23008", row, option) && row == 23 && option == 8);
    for (const char* invalid : {"", "IFX", "IFX.0", "IFX.24000", "IFX.00128", "IFX.00000x",
                                "IFX.01-01", "ID_MENU_SETTINGS"}) CHECK(!parseOption(invalid, row, option));
    CHECK(!parseOption(nullptr, row, option));
    uint32_t k = 37, other = 37;
    CHECK(matchesSlot({&k, 37}, {&k, 37}));
    CHECK(!matchesSlot({&k, 37}, {&k, 38}));
    CHECK(!matchesSlot({&k, 37}, {&other, 37}));
    CHECK(!matchesSlot({}, {}));

    const auto validChoices = [](const auto& list, unsigned current, unsigned expected) {
        bool seen[256]{};
        unsigned count = 0;
        bool valid = true;
        choices(list, current, [&](Choice c) {
            if (!c.label || !*c.label || c.code > 255 || seen[c.code] || (!count && c.code != current)) valid = false;
            else seen[c.code] = true;
            ++count;
        });
        return valid && count == expected;
    };
    for (auto c : keys) CHECK(validChoices(keys, c.code, std::size(keys)));
    CHECK(validChoices(keys, 0, std::size(keys) + 1));
    CHECK(validChoices(keys, 255, std::size(keys) + 1));
    CHECK(validChoices(buttons, 15, std::size(buttons)));
    CHECK(validChoices(axes, 0, std::size(axes)));
    std::puts("PASS: Controls gate, option rotation, event bounds and stale bindings.");
}
