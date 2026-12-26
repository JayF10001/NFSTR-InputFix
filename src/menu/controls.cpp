#include "controls.h"
#include "choices.h"
#include "bindings/binding_guard.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <cstdio>

namespace Input::Menu {
namespace {
using namespace Game::Rva::Menu;
using Builder = void(__cdecl*)(const Tree*, void*);
using Dispatcher = uintptr_t(__thiscall*)(void*, const Event*);
Builder original = nullptr;
Dispatcher dispatchOriginal = nullptr;
uintptr_t base = 0;

// Both menus use the same Menu_Gameplay asset. Only the front end loads
// ControllerConfig and ControlsAssignment, so keep its original action intact.
constexpr char pauseName[] = "_c4/UI/Flow/Screen/Menu_Pause";
constexpr char gameplayName[] = "_c4/UI/Flow/Screen/Menu_Gameplay";
thread_local bool inPause = false;

struct Map {
    uintptr_t table;
    uint32_t header[2];
    struct Group** actions;
};
struct Group {
    uintptr_t table;
    uint32_t header[2];
    uint32_t id;
    const char* name;
    struct Slot** slots;
};
struct Slot {
    uintptr_t table;
    uint32_t header[2];
    uint8_t flags[4];
    uint32_t keyOrAxis;
    uint32_t extra;
    uint32_t button;
};
static_assert(offsetof(Map, actions) == 0x0c && offsetof(Group, slots) == 0x14 &&
              offsetof(Slot, keyOrAxis) == 0x10 && offsetof(Slot, button) == 0x18);

uint32_t count(const void* items, unsigned limit) noexcept {
    uint32_t n = 0;
    if (!items || !Game::Read(reinterpret_cast<uintptr_t>(items) - 4, &n, 4) || n > limit) return 0;
    return n;
}

Binding find(const Map* map, Action action) noexcept {
    if (!map || map->table != base + mapTable) return {};
    const auto actions = count(map->actions, 128);
    for (unsigned i = 0; i < actions; ++i) {
        auto* group = map->actions[i];
        if (!group || group->table != base + groupTable || group->id != action.id) continue;
        const auto slots = count(group->slots, 16);
        for (unsigned j = 0; j < slots; ++j) {
            auto* slot = group->slots[j];
            const bool key = action.device == Device::keyboard;
            if (!slot || slot->table != base + (key ? keyTable : padTable) || slot->flags[1]) continue;
            // Never convert a stick axis into a button, or touch a wheel or
            // mouse binding which happens to share the same concept.
            if (action.device == Device::button) {
                if (slot->keyOrAxis != 24 || slot->button > 18) continue;
                return {&slot->button, slot->button};
            }
            if (key ? slot->keyOrAxis > 255 : (slot->button != 18 || slot->keyOrAxis > 24)) continue;
            return {&slot->keyOrAxis, slot->keyOrAxis};
        }
    }
    return {};
}

Entry label(uintptr_t table, const char* name, const char* help) noexcept {
    Entry e{};
    e.table = base + table;
    e.label = name;
    e.description = help;
    e.data = "";
    e.lockAndEnable[3] = e.lockAndEnable[7] = reinterpret_cast<uintptr_t>("");
    return e;
}

struct Page {
    Tree tree;
    Entries entries;
    Submenu link;
    void init(const char* name, const char* text, const char* help) noexcept {
        entries.count = 0;
        tree = {};
        tree.table = base + treeTable;
        tree.name = name;
        tree.items = entries.items;
        link = {label(submenuTable, text, help), &tree};
    }
    void append(const Entry& entry) noexcept { entries.items[entries.count++] = &entry; }
};

struct Row {
    Action action;
    Binding binding;
    Toggle toggle;
    Options options;
    uint32_t codes[128];
    char ids[128][10];

    void init(unsigned index, Action a, Binding b) noexcept {
        action = a;
        binding = b;
        options.count = 0;
        toggle = {label(toggleTable, a.label, "Left / right to change. Back out of Settings to save."), options.items, {}};
        const auto add = [&](Choice choice) {
            const auto i = options.count++;
            std::snprintf(ids[i], sizeof(ids[i]), "IFX.%02u%03u", index, i);
            codes[i] = choice.code;
            options.items[i] = {choice.label, ids[i]};
        };
        switch (a.device) {
        case Device::keyboard: choices(keys, b.code, add); break;
        case Device::button: choices(buttons, b.code, add); break;
        case Device::axis: choices(axes, b.code, add); break;
        }
    }
};

// Flash copies the tree synchronously. Keep the option IDs and a snapshot
// of the edited slots for subsequent CHANGED events on the UI thread.
struct Editor {
    Page controls, keyboardMain, keyboardOther, padMain, padOther;
    Row rows[maxRows];
    unsigned used;
    const Map* map;

    template<size_t N>
    void addDevice(const Action (&actions)[N], Page& first, Page& other) noexcept {
        for (size_t i = 0; i < N; ++i) {
            auto b = find(map, actions[i]);
            if (!b.field) continue;
            auto& row = rows[used];
            row.init(used++, actions[i], b);
            (i < pageSize ? first : other).append(row.toggle.entry);
        }
        if (other.entries.count) first.append(other.link.entry);
        if (first.entries.count) controls.append(first.link.entry);
    }

    const Entry* prepare(const Entry& item) noexcept {
        used = 0;
        map = static_cast<const Map*>(Bindings::vehicleMap());
        if (!map || !*reinterpret_cast<void**>(base + profile)) return nullptr;
        controls.init("InputFix/Controls", item.label, item.description);
        keyboardMain.init("InputFix/Keys", "Keyboard", "Change keyboard bindings.");
        keyboardOther.init("InputFix/Keys2", "More controls", "Gears, camera and checkpoint reset.");
        padMain.init("InputFix/Pad", "Gamepad", "Change buttons and stick axes.");
        padOther.init("InputFix/Pad2", "More controls", "Gears and camera controls.");
        addDevice(keyboard, keyboardMain, keyboardOther);
        addDevice(gamepad, padMain, padOther);
        return controls.entries.count ? &controls.link.entry : nullptr;
    }

    void change(unsigned index, unsigned option) noexcept {
        if (index >= used || !map || map != Bindings::vehicleMap() ||
            !*reinterpret_cast<void**>(base + profile)) return;
        auto& row = rows[index];
        if (option >= row.options.count || row.codes[option] == row.binding.code) return;
        auto current = find(map, row.action);
        if (!matchesSlot(row.binding, current)) return;
        *current.field = row.binding.code = row.codes[option];
        // Update only the in-memory profile. The ordinary Settings exit
        // saves it to disk, the same way it saves transmission and units.
        Bindings::serializeVehicleMap(map);
    }
};
Editor editor{};

void __cdecl build(const Tree* source, void* output) noexcept {
    if (!source || source->table != base + treeTable || !source->name) return original(source, output);
    if (!std::strcmp(source->name, pauseName)) {
        const bool previous = inPause;
        inPause = true;
        editor.used = 0;
        original(source, output);
        inPause = previous;
        return;
    }
    if (inPause && !std::strcmp(source->name, gameplayName)) {
        Entries items{};
        items.count = count(source->items, std::size(items.items));
        for (unsigned i = 0; i < items.count; ++i) {
            const auto* item = source->items[i];
            if (!item || !isControls(*item, base + entryTable)) continue;
            if (const auto* replacement = editor.prepare(*item)) {
                std::memcpy(items.items, source->items, items.count * sizeof(item));
                items.items[i] = replacement;
                Tree copy = *source;
                copy.items = items.items;
                return original(&copy, output);
            }
            break;
        }
    }
    original(source, output);
}

const char* text(const Value& v) noexcept {
    if ((v.type & 0x8f) != 4) return nullptr;
    if (v.type & 0x40) return v.managed ? *v.managed : nullptr;
    return v.text;
}

uintptr_t __fastcall onEvent(void* self, void*, const Event* event) noexcept {
    if (editor.used && event && event->method == 0 && event->args && event->count >= 3) {
        const auto* args = event->args;
        if ((args[0].type & 0x8f) == 3 && args[0].number == 3.0) {
            unsigned index{}, option{};
            const auto* widget = text(args[1]);
            if (widget && !std::strcmp(widget, "Widget_main_menu_01") &&
                parseOption(text(args[2]), index, option)) {
                editor.change(index, option);
                return 0;
            }
        }
    }
    return dispatchOriginal(self, event);
}

// Require the corresponding reflected types, not just a readable address.
bool tableMatches(const Game::Image& image, uintptr_t rva, uintptr_t type) noexcept {
    uintptr_t actual{};
    return image.readable(rva, sizeof(actual)) && image.executable(type, 1) &&
           Game::Read(image.base + rva, &actual, sizeof(actual)) && actual == image.base + type;
}
} // namespace

bool Install(const Game::Image& image) noexcept {
    constexpr BYTE tree[]{0x83,0xec,0x60,0x53,0x55,0x8b,0x6c,0x24,0x6c,0x33,0xdb,0x56,0x57};
    constexpr BYTE call[]{0xe8,0xe9,0xaa,0xff,0xff,0x83,0xc4,0x08,0x39,0x5c,0x24,0x38};
    constexpr BYTE event[]{0x81,0xec,0x9c,0,0,0,0x53,0x56,0x8b,0xb4,0x24,0xa8,0,0,0,0x8b,0x46,0x18};
    if (!image.matchesCode(buildTree, tree) || !image.matchesCode(buildItemCall, call) ||
        !image.matchesCode(dispatch, event) || !image.readable(profile, sizeof(void*)) ||
        !tableMatches(image, entryTable, entryType) || !tableMatches(image, submenuTable, 0x1f3de40) ||
        !tableMatches(image, treeTable, 0x1f3dea0) || !tableMatches(image, toggleTable, 0x1f3df70) ||
        !tableMatches(image, mapTable, 0x1e7f150) || !tableMatches(image, groupTable, 0x1e7f020) ||
        !tableMatches(image, keyTable, 0x1e7f920) || !tableMatches(image, padTable, 0x1e7f830)) return false;
    base = image.base;
    auto* builder = reinterpret_cast<void*>(base + buildTree);
    auto* events = reinterpret_cast<void*>(base + dispatch);
    if (MH_CreateHook(events, reinterpret_cast<void*>(&onEvent), reinterpret_cast<void**>(&dispatchOriginal)) != MH_OK ||
        MH_CreateHook(builder, reinterpret_cast<void*>(&build), reinterpret_cast<void**>(&original)) != MH_OK ||
        MH_EnableHook(events) != MH_OK) return false;
    if (MH_EnableHook(builder) == MH_OK) return true;
    MH_DisableHook(events);
    return false;
}
} // namespace Input::Menu
