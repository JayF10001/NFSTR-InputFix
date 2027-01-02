#pragma once
#include "controls.h"

namespace Input::Menu {
// The EBX pointer arrays begin on a 16-byte boundary. The alignment gap
// may contain old heap data when the front end is loaded a second time.
template<class Relocate>
bool linkArrays(uint32_t* data, size_t recordWords, size_t end, Relocate relocate) noexcept {
    if (recordWords > end || recordWords > SIZE_MAX - 3) return false;
    size_t pos = (recordWords + 3) & ~size_t{3};
    while (pos < end) {
        const auto length = data[pos++];
        if (length > end - pos) return false;
        for (unsigned i = 0; i < length; ++i)
            if (!relocate(data[pos++])) return false;
    }
    return pos == end;
}

// PC 1.1 UI data. Arrays point at their first element, preceded by a 32-bit count.
struct Object {
    uintptr_t table, partition;
    uint32_t flags;
    const char* name;
};
struct Graph;
struct Node {
    Object object;
    Graph* graph;
    uint32_t flags;
};
struct Instance {
    Node node;
    Graph* child;
    Object** inputs;
    Object** outputs;
    uint32_t bundleWithParent;
};
struct State {
    Node node;
    Object* screen;
    Object* input;
    Object** inputs;
    Object** outputs;
    uint32_t level;
    uint32_t flags;
};
struct Action {
    Node node;
    uint32_t id;
    const char** arguments;
    Object* screen;
    Object* input;
    uintptr_t component, command;
    Object* output;
    const char** extra;
    uint32_t flags;
};
struct Edge {
    uintptr_t table, partition;
    uint32_t flags;
    Node *from, *to;
    Object *out, *in;
    uint32_t pop;
    Object** remove;
    uint32_t level;
};
struct Graph {
    Object object;
    Node** nodes;
    Node* global;
    Edge** edges;
};
static_assert(sizeof(Object) == 16 && sizeof(Node) == 24 && sizeof(Instance) == 40 &&
              sizeof(State) == 48 && sizeof(Action) == 60 && sizeof(Edge) == 40 &&
              offsetof(Graph, edges) == 24);

unsigned count(const void* items, unsigned max) noexcept;
Node* findNode(const Graph* graph, const char* name, uintptr_t table) noexcept;

struct Pause {
    Graph* graph;
    Object* selected;
    Action* title;
    Object* titleInput;
};

class ControlsAssets {
public:
    bool capture(uintptr_t image, Graph* frontEnd) noexcept;
    bool prepare(Graph* graph, Pause& pause) noexcept;
    Instance* entry() noexcept { return &instance; }
    Object* input() noexcept { return reinterpret_cast<Object*>(inputPort); }
    const char* exitName() const noexcept { return outputName; }
    bool available() const noexcept { return ready; }

private:
    // Each block is local to this load of FERootGraph. Never keep the original
    // front-end allocation alive, or read it once the race has started.
    struct Block {
        uintptr_t source, partition;
        size_t length;
        alignas(16) uint32_t data[2048];
    };
    struct Dependency {
        Object* object;
        uintptr_t table, partition;
        const char* name;
    };
    Block blocks[3]{};
    Dependency dependencies[16]{};
    unsigned used{};
    uintptr_t base{};
    bool ready{};
    Graph* controls{};
    const char* outputName{};
    Instance instance{};
    alignas(8) uintptr_t inputPort[8]{}, outputPort[8]{};
    List<Object*, 1> inputs{}, outputs{}, remove{};
    Action autosave{};
    bool copyBlock(unsigned i, Object* root) noexcept;
    bool linkBlock(unsigned i) noexcept;
    bool reference(uint32_t& value, unsigned block) noexcept;
    bool current() const noexcept;
    bool configure() noexcept;
};
} // namespace Input::Menu
