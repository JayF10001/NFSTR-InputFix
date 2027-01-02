#pragma once
#include "assets.h"

namespace Input::Menu {
struct InputPort {
    Object object;
    const char* instance;
    unsigned query, flow, flags, action;
};
static_assert(sizeof(InputPort) == 36);
bool filterChallenge(uintptr_t base, Graph* graph) noexcept;
} // namespace Input::Menu
