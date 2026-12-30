/* engine/NoExeMode.cpp - see NoExeMode.hpp */
#include "s4.h"
#include "engine/NoExeMode.hpp"

namespace engine {

bool NoExeMode::s_active = false;

namespace {

const IMAGE_NT_HEADERS32 &Headers()
{
    const uintptr_t base = NoExeMode::ImageBase();
    return *reinterpret_cast<const IMAGE_NT_HEADERS32 *>(base + reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
}

/* the name of the section of the exe that holds the offset; "headers" when none does */
void SectionName(uint32_t offset, char (&name)[IMAGE_SIZEOF_SHORT_NAME + 1])
{
    const IMAGE_NT_HEADERS32 &headers = Headers();
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(&headers);
    lstrcpyA(name, "headers");
    for (unsigned n = 0; n < headers.FileHeader.NumberOfSections; n++, section++)
        if (offset - section->VirtualAddress < section->Misc.VirtualSize) {
            __builtin_memcpy(name, section->Name, IMAGE_SIZEOF_SHORT_NAME);
            name[IMAGE_SIZEOF_SHORT_NAME] = '\0';
        }
}

} // namespace

void NoExeMode::Read()
{
    char value[4] = "";
    s_active = GetEnvironmentVariableA("S4REBUILD_NOEXE", value, sizeof value) != 0 && value[0] == '1';
    if (s_active && GetEnvironmentVariableA("S4REBUILD", value, sizeof value) != 0 && value[0] == '0')
        s_active = false;
    if (s_active)
        S4R_Log("S4REBUILD_NOEXE=1: only the entry point of the exe is redirected, its code and data are closed");
}

uintptr_t NoExeMode::ImageBase() { return reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)); }

bool NoExeMode::Holds(uintptr_t address) { return address - ImageBase() < Headers().OptionalHeader.SizeOfImage; }

void NoExeMode::ProtectExeImage()
{
    const IMAGE_NT_HEADERS32 &headers = Headers();
    const uint32_t pageMask = headers.OptionalHeader.SectionAlignment - 1;
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(&headers);
    for (unsigned n = 0; n < headers.FileHeader.NumberOfSections; n++, section++) {
        char name[IMAGE_SIZEOF_SHORT_NAME + 1] = "";
        __builtin_memcpy(name, section->Name, IMAGE_SIZEOF_SHORT_NAME);
        if (lstrcmpA(name, ".text") != 0 && lstrcmpA(name, ".rdata") != 0 && lstrcmpA(name, ".data") != 0)
            continue;
        const uintptr_t start = ImageBase() + section->VirtualAddress;
        const uint32_t size = (section->Misc.VirtualSize + pageMask) & ~pageMask;
        DWORD old = 0;
        if (VirtualProtect(reinterpret_cast<void *>(start), size, PAGE_NOACCESS, &old))
            S4R_Log("no exe: %s closed, %08X-%08X", name, static_cast<unsigned>(start), static_cast<unsigned>(start + size));
        else
            S4R_Log("no exe: cannot close %s (error %lu)", name, GetLastError());
    }
}

void NoExeMode::LogImageUse(const EXCEPTION_RECORD &record)
{
    if (record.ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record.NumberParameters < 2)
        return;
    const uintptr_t address = record.ExceptionInformation[1];
    if (!Holds(address))
        return;
    const uintptr_t instruction = reinterpret_cast<uintptr_t>(record.ExceptionAddress);
    HMODULE module = nullptr;
    char path[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(instruction), &module))
        GetModuleFileNameA(module, path, MAX_PATH);
    const char *fileName = path;
    for (const char *at = path; *at; ++at)
        if (*at == '\\')
            fileName = at + 1;
    const uint32_t offset = static_cast<uint32_t>(address - ImageBase());
    char section[IMAGE_SIZEOF_SHORT_NAME + 1];
    SectionName(offset, section);
    const ULONG_PTR access = record.ExceptionInformation[0]; /* 0 read, 1 write, 8 execute */
    S4R_Log("CRASH the exe image was used: %s of exe+%08X (%s) from %s+%08X",
            access == 8 ? "execution" : access == 1 ? "write" : "read", offset, section, fileName,
            static_cast<unsigned>(instruction - reinterpret_cast<uintptr_t>(module)));
}

} // namespace engine
