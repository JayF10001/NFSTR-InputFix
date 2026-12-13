#pragma once
#include <string>

namespace Logger {
void Open(const std::wstring& path) noexcept;
void Write(const char* format, ...) noexcept;
} // namespace Logger
