#include "menu/challenge.h"
#include <cstdio>
#define CHECK(x) do {if (!(x)) {std::fprintf(stderr, "Failed %d: %s\n", __LINE__, #x); return 1;}} while(0)
using namespace Input::Menu;
int main() {
    constexpr char challenge[] = "_c4/UI/Flow/Graph/ChallengeSeries/AutologChallenges_MenuGraph";
    constexpr char root[] = "_c4/UI/Flow/Graph/Frontend/MainMenuRoot";
    constexpr unsigned activate = 6, cancel = 9, back = 11, none = 26;
    Graph g{{0x221fdbc,0,0,challenge},nullptr,nullptr,nullptr};
    Node l{{0x221fb1c,0,0,"Autolog_ChallengeSelect"},&g,0};
    Node p{{0x221fb1c,0,0,"AutologChallenge_PackSelect"},&g,0};
    Node target{{0,0,0,"IsOnline?"},&g,0};
    InputPort a{{0x221fab4}, "Activate",0,4,1,activate};
    InputPort c{{0x221fab4}, "Cancel",0,3,1,cancel};
    InputPort b{{0x221fab4}, "Back",0,1,1,back};
    Edge la{0x221fabc,0,0,&l,&target,&a.object}, pc{0x221fabc,0,0,&p,&target,&c.object};
    Edge lb{0x221fabc,0,0,&l,nullptr,&b.object}, pb{0x221fabc,0,0,&p,nullptr,&b.object};
    struct { unsigned size; Edge* entries[5]; } edges{3,{&la,&pc,&lb,&pb,&la}};
    g.edges = edges.entries;
    filterChallenge(0, &g);
    CHECK(a.action==activate && c.action==cancel && b.action==back);
    edges.size = 5;
    filterChallenge(0, &g);
    CHECK(a.action==activate && c.action==cancel);
    edges.size = 4;
    target.object.name = "Photo";
    filterChallenge(0, &g);
    CHECK(a.action==activate && c.action==cancel);
    target.object.name = "IsOnline?";
    g.object.name = "_c4/UI/Flow/Graph/PauseRootGraph";
    filterChallenge(0, &g);
    CHECK(a.action==activate && c.action==cancel);
    g.object.name = challenge;
    Graph outer{{0x221fdbc,0,0,root}};
    Instance item{{{0x221fb5c},&outer,0},&g};
    struct { unsigned size; Node* entries[1]; } nodes{1,{&item.node}};
    outer.nodes = nodes.entries;
    filterChallenge(0, &outer);
    filterChallenge(0, &g);
    CHECK(a.action==none && c.action==none && b.action==back);
    Graph fe{{0x221fdbc,0,0,"_c4/UI/Flow/Graph/Frontend/FERootGraph"}};
    Instance main{{{0x221fb5c},&fe,0},&outer};
    struct { unsigned size; Node* entries[1]; } top{1,{&main.node}};
    fe.nodes = top.entries;
    a.action=activate;
    c.action=cancel;
    CHECK(filterChallenge(0, &fe));
    CHECK(a.action==none && c.action==none && b.action==back);
    puts("PASS: missing Back, duplicate, foreign target, pause, nested graph, re-entry");
}
