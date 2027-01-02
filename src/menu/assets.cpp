#include "assets.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <iterator>

namespace Input::Menu {
namespace {
using namespace Game::Rva::Menu;

template<class T>
bool read(const T* p, T& value) noexcept {
    return p && Game::Read(reinterpret_cast<uintptr_t>(p), &value, sizeof(T));
}

constexpr char configName[] = "_c4/UI/Flow/Graph/Options/ControllerConfig";
constexpr char pageName[] = "_c4/UI/Flow/Screen/Options/ControlsAssignment";
constexpr char deviceName[] = "_c4/UI/Flow/Screen/Options/Controls_Device_Selector";

// Only follow known pointer fields. Scalar action hashes, GUIDs, refcounts
// and padding must not be rebased even if their bits resemble addresses.
// Offsets below are word indices in the PC 1.1 reflected object layouts.
struct Record {
    uintptr_t table;
    unsigned count, bytes;
    unsigned fields[16];
};
constexpr Record flow[] = {
    {actionTable,8,60,{3,4,7,9,10,12,13}},
    {0x221fb90,1,104,{3,4,6,7,8,9,12,13,14,15,16,17,18,23,24}}, // Dialog
    {0x221fb64,1,28,{3,4,6}}, // Instance input
    {instanceTable,1,40,{3,4,6,7,8}},
    {0x221fb6c,1,32,{3,4,6}}, // Instance output
    {0x221fb98,2,36,{3,4,6,7,8}}, // Jump
    {stateTable,2,48,{3,4,6,7,8,9}},
    {graphTable,1,56,{3,4,6,8,9,10,11,12}},
    {0x221fab4,2,36,{3,4}}, // Input event port
    {edgeTable,15,40,{3,4,5,6,8}},
    {portTable,32,32,{3,4}}
};
constexpr Record screen[] = {
    {0x21ae3f8,1,28,{}}, // Help bar
    {0x21ae7b8,3,20,{3}}, // Assignments
    {0x21ae5a4,1,36,{3,4}}, // Left title
    {portTable,2,32,{3,4}},
    {screenTable,1,76,{3,4,6,8,9,10,11,12}},
    {0x21aedac,1,92,{8,14,16}}, // Tab
    {0x21ae4c4,3,44,{3,4}}, // Text fields
    {0x21ae638,1,40,{3}}, // Device selector
    {0x221fddc,4,84,{3,4,6,8,12,13,15,16,17,18,19}} // Widgets
};
constexpr Record device[] = {
    {0x21aedcc,1,88,{3,4,5,9,13,17,18,20}},
    {treeTable,1,40,{3,6}}
};
struct Layout {
    const Record* records;
    unsigned types, root, strings, lastField;
    const char *lastString, *name;
    uintptr_t table;
};
constexpr Layout layouts[] = {
    {flow,std::size(flow),0x464,0x1008,0xdac,"OnInputDeviceChanged",configName,graphTable},
    {screen,std::size(screen),0x13c,0x494,0x458,"Widget/Widget_main_menu.fla",pageName,screenTable},
    {device,std::size(device),0x78,0xac,0x84,deviceName,deviceName,treeTable}
};

// A few global widgets, event and component assets are shared with the HUD.
// Keep just these verified references. The three local roots are copied.
struct Shared { uintptr_t table; const char* name; };
constexpr Shared shared[] = {
    {0x21aa4f8,"_c4/UI/UIComponents/NFSUIAutologComp"},
    {screenTable,"_c4/UI/Flow/Screen/DialogScreen"},
    {graphTable,"_c4/UI/Flow/Graph/Frontend/Minilog_DefaultShow"},
    {0x221fda4,"_c4/UI/Flow/Event/GeneralEvents"},
    {0x21aa648,"_c4/UI/UIComponents/NFSUISettingsComp"},
    {0x221fdd4,"_c4/UI/Assets/WidgetLeftTitle"},
    {0x221fdd4,"_c4/UI/Assets/WidgetTextfield"},
    {0x221fdd4,"_c4/UI/Assets/Widget_List"},
    {0x221fdd4,"_c4/UI/Assets/Widget_main_menu"},
    {0x21aa3d4,"_c4/UI/UIComponents/NFSUIGeneralComp"}
};
} // namespace

bool named(const char* actual, const char* expected) noexcept {
    char value[96];
    const size_t len = std::strlen(expected) + 1;
    return actual && len <= sizeof(value) &&
           Game::Read(reinterpret_cast<uintptr_t>(actual), value, len) &&
           std::memcmp(value, expected, len) == 0;
}

unsigned count(const void* items, unsigned max) noexcept {
    unsigned n{};
    const auto address = reinterpret_cast<uintptr_t>(items);
    return address >= 4 && Game::Read(address - 4, &n, 4) && n <= max ? n : 0;
}

Node* findNode(const Graph* graph, const char* name, uintptr_t table) noexcept {
    Graph g{};
    if (!read(graph, g)) return nullptr;
    const unsigned n = count(g.nodes, 256);
    for (unsigned i = 0; i < n; ++i) {
        Node* p{};
        Node node{};
        if (read(g.nodes + i, p) && read(p, node) && node.graph == graph &&
            node.object.table == table && named(node.object.name, name)) return p;
    }
    return nullptr;
}

bool ControlsAssets::copyBlock(unsigned i, Object* root) noexcept {
    const auto& layout = layouts[i];
    auto& b = blocks[i];
    Object header{};
    uintptr_t partitionRoot{}, last{};
    if (!read(root, header) || header.table != base + layout.table ||
        !named(header.name, layout.name) || !header.partition ||
        !Game::Read(header.partition + 0x4c, &partitionRoot, 4) ||
        partitionRoot != reinterpret_cast<uintptr_t>(root) ||
        !Game::Read(header.partition + 0x50, &b.source, 4) || !b.source ||
        b.source + layout.root != partitionRoot || b.source > UINTPTR_MAX - sizeof(b.data) ||
        !Game::Read(b.source + layout.lastField, &last, 4) || last < b.source + layout.strings ||
        last - b.source > sizeof(b.data) - std::strlen(layout.lastString) - 1 ||
        !named(reinterpret_cast<const char*>(last), layout.lastString)) return false;
    b.partition = header.partition;
    b.length = last - b.source + std::strlen(layout.lastString) + 1;
    return Game::Read(b.source, b.data, b.length);
}

bool ControlsAssets::reference(uint32_t& value, unsigned block) noexcept {
    if (!value) return true;
    for (unsigned j = 0; j < std::size(blocks); ++j) {
        const auto& b = blocks[j];
        const auto offset = value - b.source;
        if (offset >= b.length) continue;
        if (block != j && offset != layouts[j].root) return false;
        value = reinterpret_cast<uintptr_t>(b.data) + offset;
        return true;
    }
    auto* p = reinterpret_cast<Object*>(value);
    for (unsigned j = 0; j < used; ++j)
        if (dependencies[j].object == p) return true;
    Object obj{};
    if (used == std::size(dependencies) || !read(p, obj)) return false;
    for (const auto& dep : shared) {
        if (obj.table == base + dep.table && named(obj.name, dep.name)) {
            dependencies[used++] = {p, obj.table, obj.partition, dep.name};
            return true;
        }
    }
    return false;
}

bool ControlsAssets::linkBlock(unsigned index) noexcept {
    auto& b = blocks[index];
    const auto& layout = layouts[index];
    unsigned pos = 0;
    for (unsigned t = 0; t < layout.types; ++t) {
        const auto& spec = layout.records[t];
        for (unsigned i = 0; i < spec.count; ++i) {
            pos += 4; // GUID
            auto* record = b.data + pos;
            if (record[0] != base + spec.table || record[1] != b.partition) return false;
            for (unsigned field : spec.fields) {
                if (!field) break;
                if (!reference(record[field], index)) return false;
            }
            pos += spec.bytes / 4;
        }
    }
    return linkArrays(b.data, pos, layout.strings / 4,
                      [this, index](uint32_t& value) { return reference(value, index); });
}

bool ControlsAssets::current() const noexcept {
    for (unsigned i = 0; i < used; ++i) {
        const auto& dep = dependencies[i];
        Object now{};
        if (!read(dep.object, now) || now.table != dep.table || now.partition != dep.partition ||
            !named(now.name, dep.name)) return false;
    }
    return true;
}

bool ControlsAssets::capture(uintptr_t image, Graph* frontEnd) noexcept {
    ready = false;
    base = image;
    used = 0;
    Instance options{}, config{};
    State page{};
    if (!read(reinterpret_cast<Instance*>(findNode(frontEnd, "MainMenuOptions", base + instanceTable)), options) ||
        !read(reinterpret_cast<Instance*>(findNode(options.child, "Controller Config", base + instanceTable)), config) ||
        !read(reinterpret_cast<State*>(findNode(config.child, "Controls Assignment", base + stateTable)), page) ||
        !copyBlock(0, reinterpret_cast<Object*>(config.child)) || !copyBlock(1, page.screen)) return false;
    // UITreeMenuDataBinding::Menu in the ControlsAssignment partition.
    auto* selector = reinterpret_cast<Object*>(blocks[1].data[0x2c4/4]);
    if (!copyBlock(2, selector)) return false;
    for (unsigned i = 0; i < std::size(blocks); ++i)
        if (!linkBlock(i)) return false;

    // Clone the front-end instance and its two ports. The pause graph and
    // PauseHelpBar are never edited, including across interrupted transitions.
    Object *in{}, *out{};
    if (count(config.inputs, 1) != 1 || count(config.outputs, 1) != 1 ||
        !read(config.inputs, in) || !read(config.outputs, out) ||
        !Game::Read(reinterpret_cast<uintptr_t>(in), inputPort, sizeof(inputPort)) ||
        !Game::Read(reinterpret_cast<uintptr_t>(out), outputPort, sizeof(outputPort)) ||
        inputPort[0] != base + portTable || outputPort[0] != base + portTable ||
        !named(reinterpret_cast<const char*>(inputPort[3]), "in") ||
        !named(reinterpret_cast<const char*>(outputPort[3]), "out")) return false;
    controls = reinterpret_cast<Graph*>(blocks[0].data + layouts[0].root/4);
    instance = config;
    instance.node.object.name = "Controller Config";
    instance.child = controls;
    instance.inputs = inputs.items;
    instance.outputs = outputs.items;
    instance.bundleWithParent = 0;
    inputPort[3] = reinterpret_cast<uintptr_t>("in");
    outputPort[3] = reinterpret_cast<uintptr_t>("out");
    inputPort[4] = outputPort[4] = reinterpret_cast<uintptr_t>("");
    inputs = {1, {input()}};
    outputs = {1, {reinterpret_cast<Object*>(outputPort)}};
    ready = configure();
    return ready;
}

bool ControlsAssets::configure() noexcept {
    // A valid reference may point into a shared HUD asset. Only the local
    // flow records and their own counted arrays may be edited below.
    const auto start = reinterpret_cast<uintptr_t>(blocks[0].data);
    auto localRecord = [start](const void* p, unsigned size) {
        const auto offset = reinterpret_cast<uintptr_t>(p) - start;
        return offset % 4 == 0 && offset <= layouts[0].strings - size;
    };
    if (!localRecord(controls->nodes, 16 * sizeof(Node*)) || count(controls->nodes, 16) != 16 ||
        !localRecord(controls->edges, 15 * sizeof(Edge*)) || count(controls->edges, 15) != 15) return false;
    for (unsigned i = 0; i < 16; ++i) {
        const auto* node = controls->nodes[i];
        if (!localRecord(node, sizeof(Node)) || node->graph != controls) return false;
    }
    auto* hide = reinterpret_cast<Action*>(findNode(controls, "Hide Mini Log", base + actionTable));
    auto* save = reinterpret_cast<Action*>(findNode(controls, "Save Input Mapping", base + actionTable));
    auto* exit = findNode(controls, "out", base + 0x221fb6c);
    if (!localRecord(hide, sizeof(Action)) || !localRecord(save, sizeof(Action)) || !exit ||
        hide->id != 0x291dcc76 || save->id != 0x9a96f24e) return false;
    unsigned extra{};
    if (hide->extra && (!Game::Read(reinterpret_cast<uintptr_t>(hide->extra) - 4, &extra, 4) || extra))
        return false;
    outputName = exit->object.name;

    // Hide the pause title instead of the front-end Autolog mini log.
    hide->id = 0x83a81602;
    hide->arguments = hide->extra;
    hide->component = hide->command = 0;

    // The paused game's input dispatcher ignores screens below level 2.
    unsigned raised = 0;
    for (unsigned i = 0; i < 16; ++i) {
        auto* n = controls->nodes[i];
        if (n->object.table == base + stateTable || n->object.table == base + 0x221fb90) {
            auto* state = reinterpret_cast<State*>(n);
            if (!localRecord(state, sizeof(State)) || state->level != 1) return false;
            state->level = 2;
            ++raised;
        }
    }
    Edge *enter{}, *afterSave{}, *leave{};
    for (unsigned i = 0; i < 15; ++i) {
        auto* edge = controls->edges[i];
        if (!localRecord(edge, sizeof(Edge)) || edge->table != base + edgeTable ||
            !localRecord(edge->from, sizeof(Node)) || edge->from->graph != controls ||
            !localRecord(edge->to, sizeof(Node)) || edge->to->graph != controls) return false;
        const auto& from = *edge->from;
        if (named(from.object.name, "in")) enter = edge;
        if (edge->from == &save->node) afterSave = edge;
        if (named(from.object.name, "ShowMinilog")) leave = edge;
        if (named(from.object.name, "Controls Assignment") || named(from.object.name, "Wait for button...") ||
            named(from.object.name, "noop")) edge->level = 2;
    }
    if (raised != 3 || !enter || !afterSave || !leave ||
        afterSave->to != leave->from || leave->to != exit) return false;
    enter->remove = remove.items;
    // The standard pause menu saves on leaving Settings. Reentering the
    // pause root directly would otherwise skip that action.
    autosave = *save;
    autosave.node.object.name = "Save Settings";
    autosave.id = 0xd2f395eb;
    autosave.input = afterSave->in;
    autosave.output = leave->out;
    afterSave->to = leave->from = &autosave.node;
    return true;
}

bool ControlsAssets::prepare(Graph* graph, Pause& pause) noexcept {
    pause = {};
    if (!ready || !current()) return false;
    Graph g{};
    State page{};
    Action title{}, save{};
    auto* show = reinterpret_cast<Action*>(findNode(graph, "ShowTitle", base + actionTable));
    auto* state = findNode(graph, "PauseScreen", base + stateTable);
    if (!read(graph, g) || g.object.table != base + graphTable || !g.object.partition ||
        !named(g.object.name, "_c4/UI/Flow/Graph/PauseRootGraph") ||
        !read(reinterpret_cast<State*>(state), page) || !page.screen ||
        !read(show, title) || !title.input || title.id != 0x83a81602 ||
        !read(reinterpret_cast<Action*>(findNode(graph, "Autosave", base + actionTable)), save) ||
        save.id != autosave.id) return false;

    const auto n = count(g.edges, 256);
    Object* selected = nullptr;
    for (unsigned i = 0; i < n; ++i) {
        Edge* p{};
        Edge e{};
        Object port{};
        if (read(g.edges + i, p) && read(p, e) && e.table == base + edgeTable &&
            e.from == state && read(e.out, port) && named(port.name, "OptionSelected [Widget_main_menu_01]")) {
            selected = e.out;
            break;
        }
    }
    if (!selected) return false;
    const auto owner = g.object.partition;
    for (unsigned i = 0; i < std::size(blocks); ++i) {
        unsigned pos = 0;
        for (unsigned j = 0; j < layouts[i].types; ++j) {
            const Record& spec = layouts[i].records[j];
            for (unsigned k = 0; k < spec.count; ++k) {
                blocks[i].data[pos + 5] = owner;
                pos += 4 + spec.bytes / 4;
            }
        }
    }
    instance.node.graph = graph;
    instance.node.object.partition = inputPort[1] = outputPort[1] = owner;
    autosave.node.object.partition = owner;
    remove = {1, {page.screen}};
    pause = {graph, selected, show, title.input};
    return true;
}
} // namespace Input::Menu
