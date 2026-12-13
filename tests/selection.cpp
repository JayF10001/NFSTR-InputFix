#include "controller/selection.h"
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main() {
    using namespace Input::Controller;
    Frame frame{};
    CHECK(choose(frame, 0) == none);
    frame[3] = {true, false};
    CHECK(choose(frame, 0) == 3);
    frame[0] = {true, false};
    CHECK(choose(frame, 3) == 3);
    frame[0].pressed = true;
    CHECK(choose(frame, 3) == 0);
    frame[3].pressed = true;
    CHECK(choose(frame, 3) == 3);
    frame[3] = {};
    CHECK(choose(frame, 3) == 0);

    PadHistory pad;
    XINPUT_GAMEPAD x{};
    x.sThumbLX = 8200;
    x.bRightTrigger = 20;
    CHECK(!pad.sample(x).pressed);
    x.wButtons = XINPUT_GAMEPAD_A;
    CHECK(pad.sample(x).pressed);
    CHECK(!pad.sample(x).pressed);
    x.wButtons |= XINPUT_GAMEPAD_X;
    CHECK(pad.sample(x).pressed);
    x.wButtons = 0;
    CHECK(!pad.sample(x).pressed);
    x.sThumbLX = -32768;
    x.sThumbLY = -32768;
    CHECK(pad.sample(x).pressed);
    x.sThumbLX = 11500;
    x.sThumbLY = 0;
    CHECK(!pad.sample(x).pressed);
    x.sThumbLX = 15000;
    CHECK(!pad.sample(x).pressed);
    x.sThumbLX = 0;
    x.bRightTrigger = 100;
    CHECK(pad.sample(x).pressed);
    x.bRightTrigger = 38;
    CHECK(!pad.sample(x).pressed);
    x.bRightTrigger = 64;
    CHECK(!pad.sample(x).pressed);
    x.bRightTrigger = 0;
    CHECK(!pad.sample(x).pressed);
    x.bRightTrigger = 64;
    CHECK(pad.sample(x).pressed);

    JoystickHistory stick;
    DIJOYSTATE2 di{};
    for (auto& hat : di.rgdwPOV) hat = 0xffffffff;
    di.lZ = -1000;
    frame = {};
    frame[4] = stick.sample(&di, di);
    CHECK(!frame[4].pressed);
    frame[1] = pad.sample(x);
    CHECK(choose(frame, 4) == 4);
    x.wButtons = XINPUT_GAMEPAD_START;
    frame[1] = pad.sample(x);
    CHECK(choose(frame, 4) == 1);
    frame[1] = pad.sample(x);
    di.lZ += 100;
    frame[4] = stick.sample(&di, di);
    CHECK(choose(frame, 1) == 1);
    di.rgbButtons[6] = 0x80;
    frame[4] = stick.sample(&di, di);
    CHECK(choose(frame, 1) == 4);
    CHECK(!stick.sample(&di, di).pressed);
    di.rgbButtons[6] = 0;
    CHECK(!stick.sample(&di, di).pressed);
    di.lZ = 0;
    CHECK(stick.sample(&di, di).pressed);
    di.lX = 648;
    CHECK(stick.sample(&di, di).pressed);
    di.lX = 0;
    CHECK(!stick.sample(&di, di).pressed);
    di.rgdwPOV[0] = 9000;
    CHECK(stick.sample(&di, di).pressed);
    di.rgdwPOV[0] = 0xffff;
    CHECK(!stick.sample(&di, di).pressed);
    puts("PASS: idle, fallback, hotplug, ties, buttons, sticks, triggers, DI axes and POV");
}
