#include "memory.h"
#include <windows.h>

namespace Game {
bool Read(uintptr_t address, void* buffer, size_t size) noexcept {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), buffer, size, &got) && got == size;
}

namespace {
// Check every region touched by the read, including ranges spanning page boundaries.
bool mapped(uintptr_t base, uintptr_t rva, size_t length, DWORD access) noexcept {
    if (!base || rva > UINTPTR_MAX - base || length > UINTPTR_MAX - (base + rva)) return false;
    auto cursor = base + rva;
    const auto end = cursor + length;
    while (cursor < end) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<const void*>(cursor), &info, sizeof(info)) ||
            reinterpret_cast<uintptr_t>(info.AllocationBase) != base || info.Type != MEM_IMAGE ||
            info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD) || !(info.Protect & access)) return false;
        const auto available = info.RegionSize - (cursor - reinterpret_cast<uintptr_t>(info.BaseAddress));
        if (available >= end - cursor) return true;
        cursor += available;
    }
    return false;
}

constexpr DWORD code = PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
constexpr DWORD data = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | code;
} // namespace

bool Image::readable(uintptr_t rva, size_t length) const noexcept {
    return contains(rva, length) && mapped(base, rva, length, data);
}

bool Image::executable(uintptr_t rva, size_t length) const noexcept {
    return contains(rva, length) && mapped(base, rva, length, code);
}

Image MainImage() noexcept {
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    if (!mapped(base, 0, sizeof(dos), data) || !Read(base, &dos, sizeof(dos)) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < static_cast<LONG>(sizeof(dos))) return {};
    const auto offset = static_cast<uintptr_t>(dos.e_lfanew);
    if (!mapped(base, offset, sizeof(nt), data) || !Read(base + offset, &nt, sizeof(nt)) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt.FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER32) ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return {};

    const auto& header = nt.OptionalHeader;
    if (header.SizeOfHeaders < offset + sizeof(nt) || header.SizeOfHeaders > header.SizeOfImage ||
        header.SizeOfImage > UINTPTR_MAX - base) return {};
    return {base, header.SizeOfImage};
}
} // namespace Game
