/*
 * BBSupport.cpp - BBSupport, after the listing of BB_Support.dll (image base 0x18000000); the addresses name its functions.
 */
#include "engine/BBSupport.hpp"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "s4.h"
#include "thrown/CBBMemoryException.hpp"

/* <new.h> declares these for C++ with <exception>, which is not there */
using NewHandler = int(__cdecl *)(size_t);
extern "C" int __cdecl _set_new_mode(int mode);
extern "C" NewHandler __cdecl _set_new_handler(NewHandler handler);

namespace engine {

using msvc6::CatchAllFrame;

namespace {

/* 0x18007B2C: the reserve freed on out-of-memory, on the C runtime's heap */
void *g_memoryReserve;

/* 0x18001B4D */
void ReleaseMemoryReserve()
{
    void *reserve = g_memoryReserve;
    if (reserve != nullptr) {
        g_memoryReserve = nullptr;
        crt_free(reserve);
    }
}

/* 0x18001B1D: the new handler */
int CC_CDECL ThrowMemoryError(size_t size)
{
    ReleaseMemoryReserve();
    S4R_Log("OUT OF MEMORY! Tried to allocate %u bytes.", static_cast<unsigned>(size));
    throw CBBMemoryException();
}

/* the value of HKLM\Software\BlueByte as a DWORD (0x18002044, 0x180020FB); false when it cannot be read */
bool ReadBlueByteValue(const char *valueName, uint32_t *value)
{
    HKEY key = nullptr;
    *value = 0;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software\\BlueByte", 0, KEY_ALL_ACCESS, &key) != 0)
        return false;
    DWORD type = REG_DWORD;
    DWORD size = sizeof *value;
    const LONG status = RegQueryValueExA(key, valueName, nullptr, &type, reinterpret_cast<BYTE *>(value), &size);
    RegCloseKey(key);
    if (status != 0) {
        *value = 0;
        return false;
    }
    return true;
}

/* 0x18001FD6, the read: a fault here is caught by the caller */
__declspec(noinline) void ReadModuleTimeDateStamp(const unsigned char *module, volatile uint32_t *stamp)
{
    if (module == nullptr)
        return;
    const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(module);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return;
    *stamp = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(module + dos->e_lfanew)->FileHeader.TimeDateStamp;
}

} /* namespace */

/* 0x18001BCD */
void BBSupport::CopyBoundedString(char *destination, const char *source, uint32_t size)
{
    if (destination == nullptr || size == 0)
        return;
    uint32_t i = 0;
    if (source != nullptr) {
        for (; i < size - 1 && source[i] != 0; ++i)
            destination[i] = source[i];
    }
    destination[i] = 0;
}

/* the part of BBSupportSmartOpenTraceFile (0x18003643) outside the trace file */
void BBSupport::CreateLogDirectory()
{
    CreateDirectoryA("Log\\", nullptr);
}

/* 0x18001AED */
void BBSupport::ActivateNewHandler()
{
    _set_new_mode(0);
    if (g_memoryReserve == nullptr)
        g_memoryReserve = crt_malloc(0x400);
    _set_new_handler(&ThrowMemoryError);
}

/* 0x18001FD0: the string at 0x18005238 */
const char *BBSupport::DllVersionString()
{
    return "1.46";
}

/* 0x18002044 */
bool BBSupport::IsDevelopmentMachine()
{
    uint32_t value = 0;
    if (!ReadBlueByteValue("Developer", &value))
        return false;
    return value == 0x1BB7353u || value == 0x29061971u;
}

/* 0x180020FB */
uint32_t BBSupport::DevelopmentMachineId()
{
    if (!IsDevelopmentMachine())
        return 0;
    uint32_t value = 0;
    ReadBlueByteValue("DeveloperId", &value);
    return value;
}

/* 0x18001FD6 (the original's __except(1): a fault returns 0) */
uint32_t BBSupport::GetModuleTimeDateStamp(const void *module)
{
    volatile uint32_t stamp = 0;
    volatile CatchAllFrame guard;
    if (CATCH_ALL_TRY(guard)) {
        ReadModuleTimeDateStamp(static_cast<const unsigned char *>(module), &stamp);
        CatchAll_End(guard);
    }
    return stamp;
}

} /* namespace engine */
