#include "bindings/binding_guard.h"
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main() {
    using Input::Bindings::wrongBindingSource;
    int vehicle{}, infantry{}, air{}, edits{};
    auto* registered = &vehicle;
    auto find = [&](const char* name) -> const void* {
        if (!std::strcmp(name, "Vehicle Inputs")) return registered;
        if (!std::strcmp(name, "infantry")) return &infantry;
        if (!std::strcmp(name, "air")) return &air;
        return nullptr;
    };
    const auto* rejected = wrongBindingSource("Vehicle Inputs", &infantry, find);
    CHECK(rejected && !std::strcmp(rejected, "infantry"));
    rejected = wrongBindingSource("Vehicle Inputs", &air, find);
    CHECK(rejected && !std::strcmp(rejected, "air"));
    CHECK(!wrongBindingSource("Vehicle Inputs", &vehicle, find));
    CHECK(!wrongBindingSource("Vehicle Inputs", &edits, find));
    CHECK(!wrongBindingSource("infantry", &infantry, find));
    CHECK(!wrongBindingSource("air", &vehicle, find));
    CHECK(!wrongBindingSource(nullptr, &vehicle, find));
    CHECK(!wrongBindingSource("Vehicle Inputs", nullptr, find));
    registered = nullptr;
    CHECK(!wrongBindingSource("Vehicle Inputs", &infantry, find));
    registered = &infantry;
    CHECK(!wrongBindingSource("Vehicle Inputs", &infantry, find));
    puts("PASS: foreign map, normal edits, unrelated saves, missing and aliased maps");
}
