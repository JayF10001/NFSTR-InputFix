#pragma once
#include <cstring>

namespace Game { struct Image; }

namespace Input::Bindings {
// Match live map identities, never action counts. An unregistered map may be
// an edit copy, and a missing lookup must never block the game's normal save.
template<class Lookup>
bool wrongBindingSource(const char* key, const void* source, Lookup lookup) noexcept {
    if (!source || !key || std::strcmp(key, "Vehicle Inputs") != 0) return false;
    const auto* vehicle = lookup(key);
    if (!vehicle || source == vehicle) return false;
    return source == lookup("infantry") || source == lookup("air");
}

// A running race holds references into this particular map.
const void* vehicleMap() noexcept;
bool Install(const Game::Image& image) noexcept;
} // namespace Input::Bindings
