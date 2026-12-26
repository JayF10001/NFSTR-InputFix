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

inline bool isControls(const Entry& item, uintptr_t expectedTable) noexcept {
    return item.table == expectedTable && item.visibilitySource && item.visibilityKey == frontEndKey &&
        !item.invert && item.label && std::strcmp(item.label, controlsLabel) == 0;
}

// The game's flash widget uses a 16-byte GFxValue, not the engine's UIValue.
struct Value {
    uint32_t owner, type;
    union { double number; const char* text; const char** managed; };
};
struct Event {
    uint32_t header[4];
    Value* args;
    uint32_t count, method;
};
static_assert(sizeof(Value) == 16 && offsetof(Event, method) == 0x18);

struct Tree {
    uintptr_t table;
    uint32_t header[2];
    const char* name;
    uint32_t dynamicItems[2];
    const Entry** items;
    int32_t selected;
    uint32_t dynamicSelected[2];
};
struct Submenu { Entry entry; Tree* menu; };
struct Option { const char* label; const char* id; };
struct Toggle { Entry entry; Option* options; uint32_t bindings[4]; };
static_assert(sizeof(Tree) == 0x28 && sizeof(Submenu) == 0x48 && sizeof(Toggle) == 0x58);

template<class T, size_t N>
struct List {
    uint32_t count;
    T items[N]; // Engine reads count immediately before the first element.
};
using Options = List<Option, 128>;
using Entries = List<const Entry*, 32>;
static_assert(offsetof(Options, items) == 4 && offsetof(Entries, items) == 4);

enum class Device { keyboard, button, axis };
struct Choice { uint32_t code; const char* label; };
struct Action { unsigned id; const char* label; Device device; };
struct Binding {
    uint32_t* field;
    uint32_t code;
};

inline constexpr unsigned pageSize = 6;
inline constexpr unsigned maxRows = 4 * pageSize;

// A stale event must never update a new car, profile or action slot.
inline bool matchesSlot(const Binding& before, const Binding& now) noexcept {
    return before.field && before.field == now.field && before.code == now.code;
}

inline bool parseOption(const char* id, unsigned& row, unsigned& option) noexcept {
    if (!id || std::strncmp(id, "IFX.", 4) != 0) return false;
    unsigned value = 0;
    for (unsigned i = 4; i < 9; ++i) {
        if (id[i] < '0' || id[i] > '9') return false;
        value = value * 10 + (id[i] - '0');
    }
    row = value / 1000;
    option = value % 1000;
    return !id[9] && row < maxRows && option < 128;
}

bool Install(const Game::Image& image) noexcept;
} // namespace Input::Menu
