#pragma once
#include "controls.h"
#include <iterator>

namespace Input::Menu {
// Vehicle concept IDs, in display order. Keep each page clear of the fixed
// help panel in the pause screen. The label IDs use the game's translation.
inline constexpr Action keyboard[] = {
    {0, "ID_C4_INPUT_ACCELERATE", Device::keyboard},
    {47, "ID_C4_INPUT_BRAKE", Device::keyboard},
    {77, "ID_C4_INPUT_STEERLEFT", Device::keyboard},
    {78, "ID_C4_INPUT_STEERRIGHT", Device::keyboard},
    {48, "ID_C4_INPUT_HANDBRAKE", Device::keyboard},
    {67, "ID_C4_INPUT_NITROUS", Device::keyboard},
    {50, "ID_C4_INPUT_SHIFTUP", Device::keyboard},
    {51, "ID_C4_INPUT_SHIFTDOWN", Device::keyboard},
    {15, "ID_C4_INPUT_CHANGECAMERA", Device::keyboard},
    {64, "ID_C4_INPUT_LOOKBACK", Device::keyboard},
    {27, "ID_C4_INPUT_LOADLASTCHECKPOINT", Device::keyboard}
};
inline constexpr Action gamepad[] = {
    {0, "ID_C4_INPUT_ACCELERATE", Device::button},
    {47, "ID_C4_INPUT_BRAKE", Device::button},
    {6, "Steer", Device::axis},
    {48, "ID_C4_INPUT_HANDBRAKE", Device::button},
    {67, "ID_C4_INPUT_NITROUS", Device::button},
    {27, "ID_C4_INPUT_LOADLASTCHECKPOINT", Device::button},
    {50, "ID_C4_INPUT_SHIFTUP", Device::button},
    {51, "ID_C4_INPUT_SHIFTDOWN", Device::button},
    {15, "ID_C4_INPUT_CHANGECAMERA", Device::button},
    {64, "ID_C4_INPUT_LOOKBACK", Device::button},
    {63, "ID_C4_INPUT_LOOK_LEFT_RIGHT", Device::axis},
    {62, "ID_C4_INPUT_LOOK_UP_DOWN", Device::axis}
};
static_assert(std::size(keyboard) <= pageSize * 2 && std::size(gamepad) <= pageSize * 2);

// Engine scan codes, not Windows virtual keys. Group the driving keys so
// changing between the original layout, WASD and arrows takes a few steps.
inline constexpr Choice keys[] = {
    {30,"A"},{17,"W"},{200,"Up"},{44,"Z"},{31,"S"},{208,"Down"},
    {203,"Left"},{32,"D"},{205,"Right"},{57,"Space"},{42,"L Shift"},
    {29,"L Ctrl"},{56,"L Alt"},{15,"Tab"},{14,"Bksp"},{18,"E"},{16,"Q"},
    {19,"R"},{33,"F"},{45,"X"},{46,"C"},{47,"V"},{48,"B"},{34,"G"},
    {35,"H"},{23,"I"},{36,"J"},{37,"K"},{38,"L"},{50,"M"},{49,"N"},
    {24,"O"},{25,"P"},{20,"T"},{22,"U"},{21,"Y"},
    {2,"1"},{3,"2"},{4,"3"},{5,"4"},{6,"5"},{7,"6"},{8,"7"},{9,"8"},{10,"9"},{11,"0"},
    {12,"-"},{13,"="},{26,"["},{27,"]"},{43,"\\"},{39,";"},{40,"'"},{41,"`"},
    {51,","},{52,"."},{53,"/"},{54,"R Shift"},{157,"R Ctrl"},{184,"R Alt"},
    {199,"Home"},{207,"End"},{201,"PgUp"},{209,"PgDn"},{210,"Ins"},{211,"Del"},
    {82,"Num 0"},{79,"Num 1"},{80,"Num 2"},{81,"Num 3"},{75,"Num 4"},{76,"Num 5"},
    {77,"Num 6"},{71,"Num 7"},{72,"Num 8"},{73,"Num 9"},{83,"Num ."},
    {78,"Num +"},{74,"Num -"},{55,"Num *"},{181,"Num /"},{156,"Num Ent"},
    {59,"F1"},{60,"F2"},{61,"F3"},{62,"F4"},{63,"F5"},{64,"F6"},
    {65,"F7"},{66,"F8"},{67,"F9"},{68,"F10"},{87,"F11"},{88,"F12"}
};
inline constexpr Choice buttons[] = {
    {15,"RT"},{14,"LT"},{17,"RB"},{16,"LB"},{5,"A"},{7,"B"},{6,"X"},{4,"Y"},
    {10,"LS"},{11,"RS"},{13,"Back"},{0,"Up"},{1,"Down"},{2,"Left"},{3,"Right"}
};
inline constexpr Choice axes[] = {{0,"LS X"},{6,"RS X"},{1,"LS Y"},{7,"RS Y"}};

template<size_t N, class Add>
void choices(const Choice (&list)[N], uint32_t current, Add add) noexcept {
    static_assert(N < std::size(Options{}.items));
    size_t start = 0;
    while (start < N && list[start].code != current) ++start;
    // Retain unusual or unassigned bindings as the first choice so the
    // displayed value can always be restored without leaving the menu.
    if (start == N) add(Choice{current, current == 0 && &list[0] == &keys[0] ? "-" : "Other"});
    for (size_t i = 0; i < N; ++i) add(list[(start + i) % N]);
}
} // namespace Input::Menu
