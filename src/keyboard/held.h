#pragma once
#include <intrin.h>
namespace Game { struct Image; }
namespace Input::Keyboard {
bool Install(const Game::Image& image) noexcept;

// Preserve both edges in the sampled frame. A new release or press queued
// since the game polled this slot must take precedence over our carry.
inline void carry(unsigned char* device, unsigned skip) noexcept {
    if ((skip & 255) || device[0x264]) return;
    for (unsigned i = 0; i < 256; ++i) {
        if (device[0x64 + i] == 7)
            _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(device + 0x164 + i), 1, 0);
    }
}
} // namespace Input::Keyboard
