#include "menu/assets.h"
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
    item.label = reinterpret_cast<const char*>(1);
    CHECK(!isControls(item, 123));
    for (const char* other : {"ID_OPTIONS_DISPLAY", "ID_OPTIONS_ACCOUNT_MANAGEMENT",
                              "ID_AUTOLOGHUD_HEADER", "ID_SETTINGS_GAMEPLAY_DIFFICULTY",
                              "ID_SETTINGS_GAMEPLAY_CONTROLS_EXTRA"}) {
        item.label = other;
        CHECK(!isControls(item, 123));
    }
    int current{}, replacement{};
    CHECK(keepDrivingMap(&current, &current));
    CHECK(!keepDrivingMap(&current, &replacement));
    CHECK(!keepDrivingMap(&current, nullptr));
    CHECK(!keepDrivingMap(nullptr, nullptr));

    Graph graph{};
    Node node{{123, 0, 0, "PauseScreen"}, &graph};
    List<Node*, 1> nodes{1, {&node}};
    graph.nodes = nodes.items;
    CHECK(findNode(&graph, "PauseScreen", 123) == &node);
    CHECK(!findNode(&graph, "PauseScreen", 124));
    CHECK(!findNode(&graph, "Pause", 123));
    node.graph = nullptr;
    CHECK(!findNode(&graph, "PauseScreen", 123));
    node.graph = &graph;
    nodes.count = 257;
    CHECK(!findNode(&graph, "PauseScreen", 123));
    CHECK(!named(reinterpret_cast<const char*>(1), "invalid"));

    // ControllerConfig ends at 0xe4c. On a second front-end load the word
    // before the empty array at 0xe50 is not necessarily zero.
    uint32_t words[]{0, 0, 0, 0x34d13054, 0, 2, 100, 200};
    auto rebase = [](uint32_t& value) { value += 10; return true; };
    CHECK(linkArrays(words, 3, 8, rebase));
    CHECK(words[3] == 0x34d13054 && words[4] == 0 && words[5] == 2);
    CHECK(words[6] == 110 && words[7] == 210);
    CHECK(!linkArrays(words, 4, 7, rebase));
    CHECK(!linkArrays(words, 3, 3, rebase));
    CHECK(!linkArrays(words, 4, 8, [](uint32_t&) { return false; }));
    CHECK(linkArrays(words, 4, 8, rebase));
    CHECK(words[6] == 120 && words[7] == 220);

    ControlsAssets resources;
    Pause pause{&graph};
    CHECK(!resources.capture(0x400000, &graph) && !resources.available());
    CHECK(!resources.prepare(&graph, pause) && !pause.graph);
    std::puts("PASS: Controls gate, graph ownership, malformed assets and driving map lifetime.");
}
