/*
 * RebuiltBBSupport.cpp - the bodies of the rebuilt BB_Support.dll exports (engine::bbsupport::RebuiltBBSupport).
 * Each body follows the listing of its export; see RebuiltBBSupport.hpp for the addresses.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBMemoryException.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

/* 0x18001FCA: mov eax, 0x146; ret */
unsigned RebuiltBBSupport::DllVersion()
{
    return 0x146;
}

/* 0x18001FD0: mov eax, 0x18005238; ret */
const char *RebuiltBBSupport::DllVersionString()
{
    return reinterpret_cast<const char *>(0x18005238u);
}

/* 0x1800168C: mov al, [esp+4]; mov [0x18007B20], al; ret 4 */
void RebuiltBBSupport::WarningMessageBoxes(uint8_t value)
{
    WarningBoxes() = value;
}

/* 0x18003A52: if (gate == 0) return 0xC8; for (i = 0; i < 0x64; ++i) if (flags[i] == 0) { flags[i] = 1; return i; } return 0xC8; */
unsigned RebuiltBBSupport::ReserveTraceLevel()
{
    if (TraceGate() == 0) {
        return kTraceLevelCount;
    }
    for (unsigned i = 0; i < kReserveScanCount; ++i) {
        if (TraceLevelFlags(i) == 0) {
            TraceLevelFlags(i) = 1;
            return i;
        }
    }
    return kTraceLevelCount;
}

/* 0x18003A7A: if (gate != 0 && level < 0xC8) flags[level] |= 4; (the level compare is unsigned: cmp/sbb) */
void RebuiltBBSupport::EnableTraceLevel(unsigned level)
{
    if (TraceGate() != 0 && level < kTraceLevelCount) {
        TraceLevelFlags(level) |= 4;
    }
}

/* 0x18003AA0: if (gate != 0 && level < 0xC8) flags[level] &= 0xFB; */
void RebuiltBBSupport::DisableTraceLevel(unsigned level)
{
    if (TraceGate() != 0 && level < kTraceLevelCount) {
        TraceLevelFlags(level) &= 0xFB;
    }
}

namespace {

/* 0x18001B4D (plain ret): frees the buffer at 0x18007B2C when it is set and clears the pointer */
void ReleaseMemoryErrorBuffer()
{
    void *buffer = GAME_VAR(void *, 0x18007B2Cu);
    if (buffer != nullptr) {
        GAME_VAR(void *, 0x18007B2Cu) = nullptr;
        BB_free(buffer);
    }
}

/* the trace object (0x18007D88): its vtable */
void **TraceObjectVtable(void *obj)
{
    return *reinterpret_cast<void ***>(obj);
}

} /* namespace */

/* 0x18001BCD: if (dst && size) { max = size - 1; i = 0; if (src && *src && max) while (src[i]) { dst[i] = src[i]; if (++i >= max) break; }
   dst[i] = 0 } */
void RebuiltBBSupport::CopyBoundedString(char *dst, const char *src, unsigned size)
{
    if (dst == nullptr || size == 0) {
        return;
    }
    unsigned max = size - 1;
    unsigned i = 0;
    if (src != nullptr && src[0] != 0 && max != 0) {
        for (;;) {
            char c = src[i];
            if (c == 0) {
                break;
            }
            dst[i] = c;
            ++i;
            if (i >= max) {
                break;
            }
        }
    }
    dst[i] = 0;
}

/* 0x18001B66: p = malloc(size); if (!p) ThrowMemoryError(size); return p */
void *RebuiltBBSupport::BBMalloc(unsigned size)
{
    void *p = BB_malloc(size);
    if (p == nullptr) {
        ThrowMemoryError(size);
    }
    return p;
}

/* 0x18001B88: if (p) free(p) */
void RebuiltBBSupport::BBFree(void *p)
{
    if (p != nullptr) {
        BB_free(p);
    }
}

/* 0x18001B1D: ReleaseMemoryErrorBuffer(); TracePrintF(3, "OUT OF MEMORY! Tried to allocate %u bytes.", size); CBBMemoryException e;
   e.Construct(); _CxxThrowException(&e, 0x180055D0) */
void RebuiltBBSupport::ThrowMemoryError(unsigned size)
{
    ReleaseMemoryErrorBuffer();
    TracePrintF(3, reinterpret_cast<const char *>(0x18007264u), size);
    CBBMemoryException error;
    error.Construct();
    BB_CxxThrowException(&error, reinterpret_cast<void *>(0x180055D0u));
    S4R_NO_TAIL_JUMP();
}

/* 0x18001D7B: if (mode == 0) mode = (0x18002044() != 0) ? 1 : -1; return mode > 0 (mode is 0x18007B34) */
bool RebuiltBBSupport::IsMemoryErrorModeSet()
{
    if (GAME_VAR(int32_t, 0x18007B34u) == 0) {
        uint8_t available = reinterpret_cast<uint8_t (*)()>(0x18002044u)();
        GAME_VAR(int32_t, 0x18007B34u) = available != 0 ? 1 : -1;
    }
    return GAME_VAR(int32_t, 0x18007B34u) > 0;
}

/* 0x180021B0: mode = (arg == -1) ? 0x18007B30 : (arg in 0..3 ? arg : 0); IsMemoryErrorModeSet(); 0x18007B30 = mode;
   0x18007B38 = mode != 0 ? (mode == 2) : (0x18007B34 > 0) */
void RebuiltBBSupport::SetErrorHandlingMode(int mode)
{
    if (mode == -1) {
        mode = GAME_VAR(int32_t, 0x18007B30u);
    } else if (mode != 0 && mode != 1 && mode != 2 && mode != 3) {
        mode = 0;
    }
    IsMemoryErrorModeSet();
    GAME_VAR(int32_t, 0x18007B30u) = mode;
    if (mode != 0) {
        GAME_VAR(int32_t, 0x18007B38u) = mode == 2 ? 1 : 0;
    } else {
        GAME_VAR(int32_t, 0x18007B38u) = GAME_VAR(int32_t, 0x18007B34u) > 0 ? 1 : 0;
    }
}

/* 0x180038E5 (stdcall level, message): called through its address; the body is not rebuilt yet */
void RebuiltBBSupport::TracePrint(int level, const char *message)
{
    reinterpret_cast<void(CC_STDCALL *)(int, const char *)>(0x180038E5u)(level, message);
    S4R_NO_TAIL_JUMP();
}

/* 0x18003A12: if (fmt) { _vsnprintf(buf, 0x7FF, fmt, args); buf[0x7FF] = 0; TracePrint(level, buf); } */
void RebuiltBBSupport::TracePrintV(int level, const char *fmt, va_list args)
{
    if (fmt == nullptr) {
        return;
    }
    char buf[0x800];
    BB_vsnprintf(buf, 0x7FF, fmt, args);
    buf[0x7FF] = 0;
    TracePrint(level, buf);
}

/* 0x18003A12 (cdecl, plain ret) */
void RebuiltBBSupport::TracePrintF(int level, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    TracePrintV(level, fmt, args);
    va_end(args);
}

/* 0x180038B5: obj = 0x18007D88; if (obj) return obj->vtable[12](obj, dst, size); CopyBoundedString(dst, "", size); return 0 */
unsigned RebuiltBBSupport::GetTraceFilePath(char *dst, unsigned size)
{
    void *obj = GAME_VAR(void *, 0x18007D88u);
    if (obj != nullptr) {
        auto slot = reinterpret_cast<unsigned(CC_STDCALL *)(void *, char *, unsigned)>(TraceObjectVtable(obj)[12]);
        return slot(obj, dst, size);
    }
    CopyBoundedString(dst, reinterpret_cast<const char *>(0x18007B24u), size);
    return 0;
}

/* 0x1800361C: SetErrorHandlingMode(-1); obj = 0x18007D88; if (obj && obj->+0x10 == 0) obj->vtable[3](obj, first, second) */
void RebuiltBBSupport::OpenTraceFile(const char *first, const char *second)
{
    SetErrorHandlingMode(-1);
    void *obj = GAME_VAR(void *, 0x18007D88u);
    if (obj != nullptr && GAME_VAR(int32_t, reinterpret_cast<uintptr_t>(obj) + 0x10u) == 0) {
        auto slot = reinterpret_cast<void(CC_STDCALL *)(void *, const char *, const char *)>(TraceObjectVtable(obj)[3]);
        slot(obj, first, second);
    }
}

} /* namespace bbsupport */
} /* namespace engine */
