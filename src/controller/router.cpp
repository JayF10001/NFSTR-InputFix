#include "router.h"
#include "selection.h"
#include "common/logger.h"
#include "common/memory.h"
#include "game/addresses.h"
#include <MinHook.h>
#include <cstring>

namespace Input::Controller {
namespace {
using namespace Game::Addresses::Controller;
using Update = void(__thiscall*)(void*, float, DWORD);
using Bytes = unsigned char*;
Update original = nullptr;
static_assert(sizeof(void*) == 4 && sizeof(DIJOYSTATE2) == 0x110);

template<class T>
T& field(void* object, unsigned offset) noexcept {
    return *reinterpret_cast<T*>(static_cast<Bytes>(object) + offset);
}

bool matches() noexcept {
    constexpr BYTE prologue[]{0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8, 0x83, 0xec, 0x0c,
        0x53, 0x56, 0x8b, 0xf1, 0x83, 0x7e, 0x7c, 0x00};
    BYTE actual[sizeof(prologue)]{};
    uintptr_t xUpdate{}, diUpdate{};
    return Game::IsExecutable(tick) && Game::Read(tick, actual, sizeof(actual)) &&
        std::memcmp(prologue, actual, sizeof(actual)) == 0 &&
        Game::Read(xTable + 4, &xUpdate, sizeof(xUpdate)) && xUpdate == xPoll &&
        Game::Read(directTable + 4, &diUpdate, sizeof(diUpdate)) && diUpdate == directPoll;
}

struct Devices {
    Bytes x = nullptr;
    std::array<Bytes, maxDirect> direct{};
    unsigned count = 0;

    bool collect() noexcept {
        auto* mgr = reinterpret_cast<Bytes>(manager);
        if (field<uintptr_t>(mgr, 0) != managerTable) return false;
        auto* begin = field<Bytes*>(mgr, 4);
        auto* end = field<Bytes*>(mgr, 8);
        if (!begin || end < begin || end - begin > 64) return false;
        for (auto* it = begin; it != end; ++it) {
            if (!*it) continue;
            const auto type = field<uintptr_t>(*it, 0);
            if (type == xTable) x = *it;
            if (type == directTable && count < maxDirect) direct[count++] = *it;
        }
        return x != nullptr;
    }

    unsigned index(Bytes current) const noexcept {
        if (current == x) {
            const auto slot = field<DWORD>(x, 0x254);
            return slot < XUSER_MAX_COUNT ? slot : none;
        }
        for (unsigned i = 0; i < count; ++i)
            if (current == direct[i]) return XUSER_MAX_COUNT + i;
        return none;
    }
};

struct Router {
    PadHistory pads[XUSER_MAX_COUNT]{};
    ULONGLONG retry[XUSER_MAX_COUNT]{};
    JoystickHistory sticks[maxDirect]{};
    bool logged = false;

    Activity readPad(unsigned slot, ULONGLONG now) noexcept {
        if (now < retry[slot]) return {};
        XINPUT_STATE state{};
        // Sample through our own import. Calling the EXE's IAT here would
        // consume button edges in other ASIs before the native poll.
        if (XInputGetState(slot, &state) == ERROR_SUCCESS) return pads[slot].sample(state.Gamepad);
        pads[slot] = {};
        retry[slot] = now + 500;
        return {};
    }

    Activity readStick(Bytes object, unsigned i) noexcept {
        auto* device = field<IDirectInputDevice8A*>(object, 4);
        if (!device) return {};
        DIJOYSTATE2 state{};
        HRESULT hr = device->Poll();
        if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
            if (SUCCEEDED(device->Acquire())) hr = device->Poll();
        }
        if (FAILED(hr) || FAILED(device->GetDeviceState(sizeof(state), &state))) {
            sticks[i] = {};
            return {};
        }
        return sticks[i].sample(object, state);
    }

    void route(void* pad, float dt, DWORD flags) noexcept {
        DWORD owner{};
        GetWindowThreadProcessId(GetForegroundWindow(), &owner);
        if (owner != GetCurrentProcessId()) return;
        Devices devices;
        if (!devices.collect()) return;
        auto& selected = field<Bytes>(pad, selectedOffset);
        const unsigned old = devices.index(selected);
        if (old == none) return;
        if (!logged) {
            Logger::Write("Gamepad detected. DirectInput=%u, initial=%s%u.", devices.count,
                old < XUSER_MAX_COUNT ? "X" : "DI", old < XUSER_MAX_COUNT ? old : old - XUSER_MAX_COUNT);
            logged = true;
        }

        Frame frame{};
        const auto now = GetTickCount64();
        for (unsigned i = 0; i < XUSER_MAX_COUNT; ++i) frame[i] = readPad(i, now);
        for (unsigned i = 0; i < devices.count; ++i)
            frame[XUSER_MAX_COUNT + i] = readStick(devices.direct[i], i);
        const unsigned next = choose(frame, old);
        if (next == none || next == old) return;

        auto* x = devices.x;
        if (old < XUSER_MAX_COUNT) {
            XINPUT_VIBRATION off{};
            XInputSetState(old, &off);
            field<float>(x, 0x280) = field<float>(x, 0x284) = 0;
        }
        if (next < XUSER_MAX_COUNT) {
            // A zero connection handle makes the first native poll fetch
            // capabilities and cache slot+1. Prime it so the triggering button
            // reaches the game's regular poll on this very frame.
            field<DWORD>(x, 0x254) = next;
            field<DWORD>(x, 0x258) = 0;
            field<XINPUT_STATE>(x, 0x25c) = {};
            field<float>(x, 0x288) = 0;
            field<Update*>(x, 0)[1](x, dt, flags);
            selected = x;
        } else {
            selected = devices.direct[next - XUSER_MAX_COUNT];
        }
        Logger::Write("Gamepad %s%u -> %s%u (%s).",
            old < XUSER_MAX_COUNT ? "X" : "DI", old < XUSER_MAX_COUNT ? old : old - XUSER_MAX_COUNT,
            next < XUSER_MAX_COUNT ? "X" : "DI", next < XUSER_MAX_COUNT ? next : next - XUSER_MAX_COUNT,
            frame[old].connected ? "activity" : "fallback");
    }
};

Router router;
void __fastcall update(void* pad, void*, float dt, DWORD flags) noexcept {
    if (reinterpret_cast<uintptr_t>(pad) == gamepad) router.route(pad, dt, flags);
    original(pad, dt, flags);
}
} // namespace

bool Install() noexcept {
    auto* target = reinterpret_cast<void*>(tick);
    return matches() &&
        MH_CreateHook(target, reinterpret_cast<void*>(&update), reinterpret_cast<void**>(&original)) == MH_OK &&
        MH_EnableHook(target) == MH_OK;
}
} // namespace Input::Controller
