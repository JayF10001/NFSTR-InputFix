#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Game {
bool Read(uintptr_t address, void* buffer, size_t size) noexcept;

struct Image {
    uintptr_t base;
    size_t size;

    bool contains(uintptr_t rva, size_t length) const noexcept {
        return base && length && rva < size && length <= size - rva;
    }
    bool readable(uintptr_t rva, size_t length) const noexcept;
    bool executable(uintptr_t rva, size_t length) const noexcept;

    template<size_t N>
    bool matchesCode(uintptr_t rva, const unsigned char (&expected)[N]) const noexcept {
        unsigned char actual[N]{};
        return executable(rva, N) && Read(base + rva, actual, N) &&
            std::memcmp(actual, expected, N) == 0;
    }
};

Image MainImage() noexcept;
} // namespace Game
