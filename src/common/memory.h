#pragma once
#include <cstddef>
#include <cstdint>

namespace Game {
bool Read(uintptr_t address, void* buffer, size_t size) noexcept;
bool IsExecutable(uintptr_t address) noexcept;
} // namespace Game
