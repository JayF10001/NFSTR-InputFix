#include "assets.h"
#include "challenge.h"
#include "bindings/binding_guard.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <intrin.h>
#include <iterator>

namespace Input::Menu {
namespace {
using namespace Game::Rva::Menu;
using Builder = void(__cdecl*)(const Tree*, void*);
using Request = uintptr_t(__thiscall*)(void*, void*, void*, Graph*, void*);
using Dispatch = uintptr_t(__thiscall*)(void*, Graph*, Node*, Object*, Object*, void*, uintptr_t);
using Output = uintptr_t(__thiscall*)(void*, Graph*, const char*, void*, uintptr_t);
using Load = void**(__thiscall*)(void*, void**, const char*);

Builder original{};
Request request{};
Dispatch dispatch{};
Output output{};
Load load{};
uintptr_t base{};
ControlsAssets assets;
Pause pause{};
thread_local bool inPause = false;

struct Session {
    void* flow;
    const void* map;
};
// Reads from other threads must never inherit the UI's temporary edit mode.
thread_local Session editing{};

bool validMap(const void* map) noexcept {
    uintptr_t table{}, player{};
    return map && Game::Read(reinterpret_cast<uintptr_t>(map), &table, 4) && table == base + mapTable &&
           Game::Read(base + profile, &player, 4) && player;
}

uintptr_t __fastcall onBundle(void* self, void*, void* a, void* b, Graph* graph, void* flow) noexcept {
    if (graph && graph->object.table == base + graphTable) {
        filterChallenge(base, graph);
        if (named(graph->object.name, "_c4/UI/Flow/Graph/Frontend/FERootGraph")) {
            editing = {};
            pause = {};
            assets.capture(base, graph);
        } else if (named(graph->object.name, "_c4/UI/Flow/Graph/PauseRootGraph")) {
            editing = {};
            pause = {};
        }
    }
    return request(self, a, b, graph, flow);
}

void __cdecl build(const Tree* source, void* destination) noexcept {
    if (!source || source->table != base + treeTable || !pause.graph)
        return original(source, destination);
    if (named(source->name, "_c4/UI/Flow/Screen/Menu_Pause")) {
        const bool previous = inPause;
        inPause = true;
        original(source, destination);
        inPause = previous;
        return;
    }
    if (inPause && named(source->name, "_c4/UI/Flow/Screen/Menu_Gameplay") &&
        validMap(Bindings::vehicleMap())) {
        Entries list{};
        list.count = count(source->items, std::size(list.items));
        for (unsigned i = 0; i < list.count; ++i) {
            const auto* item = source->items[i];
            if (!item || !isControls(*item, base + entryTable)) continue;
            auto visible = *item;
            visible.visibilitySource = 0;
            std::memcpy(list.items, source->items, list.count * sizeof(item));
            list.items[i] = &visible;
            auto tree = *source;
            tree.items = list.items;
            return original(&tree, destination);
        }
    }
    original(source, destination);
}

uintptr_t __fastcall onNode(void* self, void*, Graph* graph, Node* target, Object* from,
                            Object* to, void* params, uintptr_t flags) noexcept {
    if (target && target->object.table == base + stateTable && assets.available() &&
        named(target->object.name, "PauseScreen")) {
        editing = {};
        assets.prepare(graph, pause);
    }
    if (graph && graph == pause.graph && from && from == pause.selected && params && !editing.flow) {
        const char* item{};
        if (Game::Read(reinterpret_cast<uintptr_t>(params) + 0x28, &item, sizeof(item)) &&
            named(item, controlsLabel)) {
            const auto* map = Bindings::vehicleMap();
            if (validMap(map) && assets.prepare(graph, pause)) {
                editing = {self, map};
                return dispatch(self, graph, &assets.entry()->node, from, assets.input(), nullptr, flags);
            }
        }
    }
    return dispatch(self, graph, target, from, to, params, flags);
}

// The engine has already popped our instance and released its bundle here.
// Match the exact output string owned by the copy, never a generic "out".
uintptr_t __fastcall onOutput(void* self, void*, Graph* graph, const char* name, void* params, uintptr_t flags) noexcept {
    if (editing.flow == self && graph == pause.graph && name == assets.exitName() &&
        reinterpret_cast<uintptr_t>(_ReturnAddress()) == base + popReturn && pause.title) {
        editing = {};
        return dispatch(self, graph, &pause.title->node, nullptr, pause.titleInput, nullptr, 0);
    }
    return output(self, graph, name, params, flags);
}

// Returning an empty temporary follows the game's own no-reload path. It
// reacquires the registered map for editing without invalidating references
// held by the car. Normal front-end loads and profile reads are untouched.
void** __fastcall onRead(void* self, void*, void** result, const char* name) noexcept {
    using namespace Game::Rva::Bindings;
    if (result && editing.flow &&
        reinterpret_cast<uintptr_t>(self) == base + mappingManager &&
        reinterpret_cast<uintptr_t>(name) == base + vehicleName &&
        reinterpret_cast<uintptr_t>(_ReturnAddress()) == base + reloadReturn &&
        keepDrivingMap(editing.map, Bindings::vehicleMap())) {
        *result = nullptr;
        return result;
    }
    return load(self, result, name);
}

bool tableMatches(const Game::Image& image, uintptr_t rva, uintptr_t type) noexcept {
    uintptr_t actual{};
    return image.readable(rva, sizeof(actual)) && image.executable(type, 1) &&
           Game::Read(image.base + rva, &actual, sizeof(actual)) && actual == image.base + type;
}
} // namespace

bool Install(const Game::Image& image) noexcept {
    constexpr BYTE tree[]{0x83,0xec,0x60,0x53,0x55,0x8b,0x6c,0x24,0x6c,0x33,0xdb,0x56,0x57};
    constexpr BYTE call[]{0xe8,0xe9,0xaa,0xff,0xff,0x83,0xc4,0x08,0x39,0x5c,0x24,0x38};
    constexpr BYTE bundle[]{0x83,0xec,0x48,0x53,0x8b,0x5c,0x24,0x58,0x55,0x8b,0xe9};
    constexpr BYTE node[]{0x83,0xec,0x1c,0x53,0x8b,0x5c,0x24,0x24,0x55,0x56,0x57,0x8b,0x7c,0x24,0x34};
    constexpr BYTE out[]{0x53,0x8b,0x5c,0x24,8,0x55,0x56,0x57,0x53,0x8b,0xe9};
    constexpr BYTE pop[]{0xe8,0x92,0xa8,0xff,0xff,0x5d,0x5f,0x5e,0x5b,0x83,0xc4,8,0xc2,0x0c,0};
    constexpr BYTE map[]{0x81,0xec,0x18,1,0,0,0x56,0x57,0x8b,0xf1,0x8d,0x84,0x24,0x28,1,0};
    constexpr BYTE reload[]{0xe8,0xf8,0xea,0xff,0xff,0x8b,0x5c,0x24,0x44,0x85,0xdb,0x74,0x35};
    if (!image.matchesCode(buildTree, tree) || !image.matchesCode(buildItemCall, call) ||
        !image.matchesCode(requestBundle, bundle) || !image.matchesCode(dispatchNode, node) ||
        !image.matchesCode(dispatchOutput, out) || !image.matchesCode(popReturn - 5, pop) ||
        !image.matchesCode(readMap, map) || !image.matchesCode(reloadReturn - 5, reload) ||
        !image.readable(profile, sizeof(void*)) || !tableMatches(image, entryTable, entryType) ||
        !tableMatches(image, treeTable, 0x1f3dea0) || !tableMatches(image, mapTable, 0x1e7f150) ||
        !tableMatches(image, graphTable, 0x1f5ac50) || !tableMatches(image, instanceTable, 0x1f5b520) ||
        !tableMatches(image, actionTable, 0x1f5b4b0) || !tableMatches(image, stateTable, 0x1f5ae90) ||
        !tableMatches(image, screenTable, 0x1f5ad70) || !tableMatches(image, edgeTable, 0x1f5abc0) ||
        !tableMatches(image, portTable, 0x1f5aad0)) return false;

    base = image.base;
    struct Hook { uintptr_t offset; void* replacement; void** trampoline; };
    const Hook hooks[]{
        {readMap, reinterpret_cast<void*>(onRead), reinterpret_cast<void**>(&load)},
        {dispatchOutput, reinterpret_cast<void*>(onOutput), reinterpret_cast<void**>(&output)},
        {dispatchNode, reinterpret_cast<void*>(onNode), reinterpret_cast<void**>(&dispatch)},
        {requestBundle, reinterpret_cast<void*>(onBundle), reinterpret_cast<void**>(&request)},
        {buildTree, reinterpret_cast<void*>(build), reinterpret_cast<void**>(&original)}
    };
    unsigned created = 0;
    unsigned queued = 0;
    for (const auto& hook : hooks) {
        void* address = reinterpret_cast<void*>(base + hook.offset);
        if (MH_CreateHook(address, hook.replacement, hook.trampoline) != MH_OK) break;
        ++created;
        if (MH_QueueEnableHook(address) != MH_OK) break;
        ++queued;
    }
    if (queued == std::size(hooks) && MH_ApplyQueued() == MH_OK) return true;
    while (created) MH_RemoveHook(reinterpret_cast<void*>(base + hooks[--created].offset));
    return false;
}
} // namespace Input::Menu
