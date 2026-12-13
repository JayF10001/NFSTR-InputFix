#pragma once
#include <cstring>

namespace Input::Bindings {
// Match live map identities, never action counts. An unregistered map may be
// an edit copy, and a missing lookup must never block the game's normal save.
template<class Lookup>
const char* wrongBindingSource(const char* key, const void* source, Lookup lookup) noexcept {
    if (!source || !key || std::strcmp(key, "Vehicle Inputs") != 0) return nullptr;
    const auto* vehicle = lookup(key);
    if (!vehicle || source == vehicle) return nullptr;
    if (source == lookup("infantry")) return "infantry";
    if (source == lookup("air")) return "air";
    return nullptr;
}

bool Install() noexcept;
} // namespace Input::Bindings
