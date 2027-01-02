#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Game { struct Image; }

namespace Input::Menu {
// PC 1.1 label entry. The original builder reads this synchronously and
// exports the label and data values, not the address of the entry.
struct Entry {
    uintptr_t table;
    uint32_t header[2];
    const char* label;
    const char* data;
    const char* description;
    uint32_t lockAndEnable[8];
    uintptr_t visibilitySource;
    uint32_t visibilityKey;
    uint8_t invert;
    uint8_t padding[3];
};
static_assert(sizeof(Entry) == 0x44 && offsetof(Entry, label) == 0x0c &&
              offsetof(Entry, visibilitySource) == 0x38 && offsetof(Entry, invert) == 0x40);

inline constexpr char controlsLabel[] = "ID_SETTINGS_GAMEPLAY_CONTROLS";
inline constexpr uint32_t frontEndKey = 0x7eeae95c;

bool named(const char* actual, const char* expected) noexcept;

inline bool isControls(const Entry& item, uintptr_t expectedTable) noexcept {
    return item.table == expectedTable && item.visibilitySource && item.visibilityKey == frontEndKey &&
        !item.invert && named(item.label, controlsLabel);
}

struct Tree {
    uintptr_t table;
    uint32_t header[2];
    const char* name;
    uint32_t dynamicItems[2];
    const Entry** items;
    int32_t selected;
    uint32_t dynamicSelected[2];
};
static_assert(sizeof(Tree) == 0x28);

// The native builder consumes both temporary copies synchronously.
template<class T, size_t Capacity>
struct List {
    uint32_t count;
    T items[Capacity];
};
using Entries = List<const Entry*, 32>;
static_assert(offsetof(Entries, items) == 4);

inline bool keepDrivingMap(const void* expected, const void* current) noexcept {
    return expected && current == expected;
}

bool Install(const Game::Image& image) noexcept;
} // namespace Input::Menu
