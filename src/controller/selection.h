#pragma once

#include <windows.h>
#include <xinput.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <array>
#include <cstdint>

namespace Input::Controller {
// A controller earns focus on an edge. Neither packet counters, held controls,
// releases nor analog noise should cause two devices to trade focus every tick.
struct Activity {
    bool connected = false;
    bool pressed = false;
};

class PadHistory {
    WORD buttons = 0;
    unsigned axes = 0;

    bool axis(unsigned bit, int value, int high, int low) noexcept {
        if (value <= low) axes &= ~bit;
        if (value < high || (axes & bit)) return false;
        axes |= bit;
        return true;
    }

    bool stick(unsigned bit, SHORT x, SHORT y) noexcept {
        const int64_t square = int64_t(x) * x + int64_t(y) * y;
        if (square <= 8500 * 8500) axes &= ~bit;
        if (square < 13000 * 13000 || (axes & bit)) return false;
        axes |= bit;
        return true;
    }

public:
    Activity sample(const XINPUT_GAMEPAD& pad) noexcept {
        bool edge = (pad.wButtons & ~buttons) != 0;
        buttons = pad.wButtons;
        edge |= axis(1, pad.bLeftTrigger, 50, 25);
        edge |= axis(2, pad.bRightTrigger, 50, 25);
        edge |= stick(4, pad.sThumbLX, pad.sThumbLY);
        edge |= stick(8, pad.sThumbRX, pad.sThumbRY);
        return {true, edge};
    }
};

class JoystickHistory {
    const void* device = nullptr;
    DIJOYSTATE2 previous{};
    std::array<LONG, 8> rest{};
    unsigned displaced = 0;

public:
    Activity sample(const void* identity, const DIJOYSTATE2& state) noexcept {
        // Some DirectInput pedals and virtual axes rest at the end of their range.
        const std::array<LONG, 8> values{state.lX, state.lY, state.lZ, state.lRx,
            state.lRy, state.lRz, state.rglSlider[0], state.rglSlider[1]};
        if (identity != device) {
            device = identity;
            rest = values;
            displaced = 0;
            previous = {};
            for (auto& hat : previous.rgdwPOV) hat = 0xffffffff;
        }
        bool edge = false;
        for (unsigned i = 0; i < sizeof(state.rgbButtons); ++i)
            edge |= (state.rgbButtons[i] & ~previous.rgbButtons[i] & 0x80) != 0;
        for (unsigned i = 0; i < 4; ++i)
            edge |= LOWORD(state.rgdwPOV[i]) != 0xffff && state.rgdwPOV[i] != previous.rgdwPOV[i];
        for (unsigned i = 0; i < values.size(); ++i) {
            const int64_t delta = int64_t(values[i]) - rest[i];
            const auto distance = delta < 0 ? -delta : delta;
            const unsigned bit = 1u << i;
            // 0xF46500 configures these DirectInput axes as [-1000, 1000].
            if (distance <= 180) displaced &= ~bit;
            if (distance >= 360 && !(displaced & bit)) {
                displaced |= bit;
                edge = true;
            }
        }
        previous = state;
        return {true, edge};
    }
};

constexpr unsigned maxDirect = 16;
constexpr unsigned none = XUSER_MAX_COUNT + maxDirect;
using Frame = std::array<Activity, none>;

// Prefer the current device for ties. Otherwise retain it until a fresh
// action arrives or the device disappears. Idle startup preserves the game's pick.
inline unsigned choose(const Frame& frame, unsigned current) noexcept {
    if (current < none && frame[current].connected && frame[current].pressed) return current;
    unsigned first = none;
    for (unsigned i = 0; i < none; ++i) {
        if (!frame[i].connected) continue;
        if (frame[i].pressed) return i;
        if (first == none) first = i;
    }
    return current < none && frame[current].connected ? current : first;
}
} // namespace Input::Controller
