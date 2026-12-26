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

// The pause menu edits the registered map while driving. The front end's
// separate edit reference can be null or point at an unrelated template.
const void* vehicleMap() noexcept;
void serializeVehicleMap(const void* map) noexcept;
bool Install(const Game::Image& image) noexcept;
} // namespace Input::Bindings
