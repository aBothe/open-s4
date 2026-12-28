/*
 * BBSupportEnvironment.cpp - bodies of the BB_Support.dll environment helpers (engine::bbsupport::BBSupportEnvironment).
 * See BBSupportEnvironment.hpp for the addresses.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportEnvironment.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007290: the cache DeveloperFlags stores */
inline uint32_t &DeveloperFlagsCache() { return GAME_VAR(uint32_t, 0x18007290u); }
/* 0x18007294: the cache SupportFlags stores */
inline uint32_t &SupportFlagsCache() { return GAME_VAR(uint32_t, 0x18007294u); }

/* The original's HKLM key "Software\BlueByte" (the DLL string at 0x18007298), KEY_ALL_ACCESS; the value is read as a DWORD
   (type and size start at 4, data at 0); the top bit is cleared before it is stored in the cache. The cache is only written
   when the key opens and the value is read. */
void ReadBlueByteFlags(const char *valueName, uint32_t &cache)
{
    const DWORD keyAllAccess = 0xF003F;
    HKEY key = nullptr;
    if (::RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software\\BlueByte", 0, keyAllAccess, &key) == ERROR_SUCCESS) {
        DWORD type = 4;
        DWORD data = 0;
        DWORD size = 4;
        if (::RegQueryValueExA(key, valueName, nullptr, &type, reinterpret_cast<LPBYTE>(&data), &size) == ERROR_SUCCESS) {
            cache = data & 0x7FFFFFFFu;
        }
        ::RegCloseKey(key);
    }
}

} /* namespace */

/* 0x18001EDF: cache = 0x80000000; the value "SupportFlags" when the key opens; returns the cache */
unsigned BBSupportEnvironment::SupportFlags()
{
    SupportFlagsCache() = 0x80000000u;
    ReadBlueByteFlags("SupportFlags", SupportFlagsCache());
    return SupportFlagsCache();
}

/* 0x18001E04: cache = 0x80000000; when the memory error mode is set, the value "DeveloperFlags"; returns the cache */
unsigned BBSupportEnvironment::DeveloperFlags()
{
    DeveloperFlagsCache() = 0x80000000u;
    if (RebuiltBBSupport::IsMemoryErrorModeSet()) {
        ReadBlueByteFlags("DeveloperFlags", DeveloperFlagsCache());
    }
    return DeveloperFlagsCache();
}

/* 0x18001DA2: GetSystemMetrics(SM_CXSCREEN = 0) and (SM_CYSCREEN = 1), both above 0; GetWindowRect; left 0, top 0, right = width,
   bottom = height */
bool BBSupportEnvironment::WindowCoversScreen(void *window)
{
    if (window == nullptr) {
        return false;
    }
    const int screenWidth = ::GetSystemMetrics(SM_CXSCREEN);
    const int screenHeight = ::GetSystemMetrics(SM_CYSCREEN);
    if (screenWidth <= 0 || screenHeight <= 0) {
        return false;
    }
    RECT rectangle;
    if (::GetWindowRect(static_cast<HWND>(window), &rectangle) == 0) {
        return false;
    }
    return rectangle.left == 0 && rectangle.top == 0 && rectangle.right == screenWidth && rectangle.bottom == screenHeight;
}

/* 0x18001F5C: length 1..0x1000 only; OpenClipboard(0), EmptyClipboard, GlobalAlloc(GMEM_MOVEABLE, length + 1), GlobalLock, copy
   with the terminator, GlobalUnlock, SetClipboardData(CF_TEXT, handle), CloseClipboard. A failed allocation skips the data but still
   closes the clipboard. */
void BBSupportEnvironment::CopyTextToClipboard(const char *text)
{
    const size_t maximumLength = 0x1000;
    const size_t length = BB_strlen(text);
    if (length == 0 || length > maximumLength) {
        return;
    }
    if (::OpenClipboard(nullptr) == 0) {
        return;
    }
    ::EmptyClipboard();
    const size_t sizeWithTerminator = length + 1;
    const HGLOBAL handle = ::GlobalAlloc(GMEM_MOVEABLE, sizeWithTerminator);
    if (handle != nullptr) {
        void *memory = ::GlobalLock(handle);
        BB_memcpy(memory, text, sizeWithTerminator);
        ::GlobalUnlock(handle);
        ::SetClipboardData(CF_TEXT, handle);
    }
    ::CloseClipboard();
}

/* ---- hook thunks ---- */

unsigned CC_CDECL S4R_BBSupportEnvironment_SupportFlags()
{
    unsigned result = BBSupportEnvironment::SupportFlags();
    S4R_NO_TAIL_JUMP();
    return result;
}

unsigned CC_CDECL S4R_BBSupportEnvironment_DeveloperFlags()
{
    unsigned result = BBSupportEnvironment::DeveloperFlags();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_BBSupportEnvironment_WindowCoversScreen(void *window)
{
    bool result = BBSupportEnvironment::WindowCoversScreen(window);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_STDCALL S4R_BBSupportEnvironment_CopyTextToClipboard(const char *text)
{
    BBSupportEnvironment::CopyTextToClipboard(text);
    S4R_NO_TAIL_JUMP();
}

} /* namespace bbsupport */
} /* namespace engine */
