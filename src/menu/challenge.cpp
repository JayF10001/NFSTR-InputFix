#include "challenge.h"
#include "game/addresses.h"
#include <cstring>

namespace Input::Menu {
namespace {
using namespace Game::Rva::Menu;
bool sameName(const char* actual, const char* expected) noexcept {
    return actual && !_stricmp(actual, expected);
}
constexpr unsigned activate = 6, cancel = 9, back = 11, none = 26;
constexpr char challenge[] = "_c4/UI/Flow/Graph/ChallengeSeries/AutologChallenges_MenuGraph";
constexpr char front[] = "_c4/UI/Flow/Graph/Frontend/FERootGraph";
constexpr char root[] = "_c4/UI/Flow/Graph/Frontend/MainMenuRoot";
Graph* child(uintptr_t base, Graph* graph, const char* name) {
    const unsigned n = count(graph->nodes, 512);
    for (unsigned i = 0; i < n; ++i) {
        auto* node = graph->nodes[i];
        if (!node || node->object.table != base + instanceTable || node->graph != graph) continue;
        auto* nested = reinterpret_cast<Instance*>(node)->child;
        if (nested && nested->object.table == base + graphTable && sameName(nested->object.name, name))
            return nested;
    }
    return nullptr;
}

} // namespace

bool filterChallenge(uintptr_t base, Graph* graph) noexcept {
    if (!graph || graph->object.table != base + graphTable) return false;
    if (sameName(graph->object.name, front)) graph = child(base, graph, root);
    if (graph && sameName(graph->object.name, root)) graph = child(base, graph, challenge);
    if (!graph || !sameName(graph->object.name, challenge)) return false;
    InputPort *list = nullptr, *pack = nullptr;
    unsigned backs = 0;
    const unsigned n = count(graph->edges, 512);
    for (unsigned i = 0; i < n; ++i) {
        const Edge* e = graph->edges[i];
        if (!e || e->table != base + edgeTable || !e->from || e->from->graph != graph ||
            e->from->object.table != base + stateTable || !e->out || e->out->table != base + inputPortTable)
            continue;
        const bool isList = sameName(e->from->object.name, "Autolog_ChallengeSelect");
        const bool isPack = sameName(e->from->object.name, "AutologChallenge_PackSelect");
        auto* p = reinterpret_cast<InputPort*>(e->out);
        if (p->action == back && sameName(p->instance, "Back"))
            backs |= isList ? 1u : isPack ? 2u : 0u;
        if (!e->to || e->to->graph != graph || !sameName(e->to->object.name, "IsOnline?")) continue;
        if (isList && sameName(p->instance, "Activate") && (p->action == activate || p->action == none)) {
            if (list) return false;
            list = p;
        }
        if (isPack && sameName(p->instance, "Cancel") && (p->action == cancel || p->action == none)) {
            if (pack) return false;
            pack = p;
        }
    }
    if (backs != 3 || !list || !pack) return false;
    // UIInputAction_None is the game's unbound value. Keep both original Back
    // ports, and reapply to fresh partitions after unloading the front end.
    list->action = none;
    pack->action = none;
    return true;
}

} // namespace Input::Menu
