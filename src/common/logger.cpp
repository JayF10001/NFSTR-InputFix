#include "logger.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {
SRWLOCK lock = SRWLOCK_INIT;
HANDLE file = INVALID_HANDLE_VALUE;
} // namespace

namespace Logger {
void Open(const std::wstring& path) noexcept {
    // InitializeASI pins the module and opens the log once per process.
    file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                       nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
}

void Write(const char* format, ...) noexcept {
    AcquireSRWLockExclusive(&lock);
    char body[2048]{};
    va_list args;
    va_start(args, format);
    vsnprintf(body, sizeof(body), format, args);
    va_end(args);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char line[2304]{};
    snprintf(line, sizeof(line),
             "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [pid=%lu tid=%lu] %s\r\n",
             now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
             now.wMilliseconds, GetCurrentProcessId(), GetCurrentThreadId(), body);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>(strlen(line)), &written, nullptr);
        FlushFileBuffers(file);
    } else {
        OutputDebugStringA(line);
    }
    ReleaseSRWLockExclusive(&lock);
}
} // namespace Logger
