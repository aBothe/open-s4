/*
 * RebuiltBBSupport.hpp - engine::bbsupport::RebuiltBBSupport (BB_Support.dll, image base 0x18000000): the rebuilt exports and their
 * state. Only the functions listed here are rebuilt; the rest of BB_Support.dll stays as the original (see BBSupportHooks.cpp).
 * Globals used (DLL addresses): 0x18007B20 warning-box flag (byte), 0x18007CC0 trace level flags (one byte per level, 200 levels),
 * 0x18007D88 trace object pointer (the gate of the trace functions), 0x18005238 the version string, 0x18007B2C a buffer freed on
 * out-of-memory, 0x18007B30 the error handling mode, 0x18007B34 the memory error mode (1 or -1), 0x18007B38 a flag set by
 * SetErrorHandlingMode.
 */
#ifndef S4R_ENGINE_BBSUPPORT_REBUILTBBSUPPORT_HPP
#define S4R_ENGINE_BBSUPPORT_REBUILTBBSUPPORT_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class RebuiltBBSupport {
public:
    /* the number of trace levels; levels at or above it are rejected (0xC8 is also the "no level" answer of ReserveTraceLevel) */
    static const unsigned kTraceLevelCount = 0xC8;
    /* the number of levels ReserveTraceLevel scans (0x64) */
    static const unsigned kReserveScanCount = 0x64;

    /* 0x18001FCA (stdcall, plain ret): the BB_Support version number, 0x146 */
    static unsigned DllVersion();
    /* 0x18001FD0 (cdecl, plain ret): the version string, the DLL's own string at 0x18005238 */
    static const char *DllVersionString();
    /* 0x1800168C (stdcall, ret 4): stores the low byte of the argument in the warning-box flag */
    static void WarningMessageBoxes(uint8_t value);
    /* 0x18003A52 (stdcall, plain ret): marks the first free level below 0x64 as used and returns it; 0xC8 when the gate is 0 or
       no level is free */
    static unsigned ReserveTraceLevel();
    /* 0x18003A7A (stdcall, ret 4): sets bit 4 of the flags of level when the gate is set and level < 0xC8 */
    static void EnableTraceLevel(unsigned level);
    /* 0x18003AA0 (stdcall, ret 4): clears bit 4 of the flags of level under the same condition */
    static void DisableTraceLevel(unsigned level);

    /* the byte at 0x18007CC0 + level */
    static uint8_t &TraceLevelFlags(unsigned level) { return GAME_VAR(uint8_t, 0x18007CC0u + level); }
    /* the dword at 0x18007D88 */
    static unsigned &TraceGate() { return GAME_VAR(unsigned, 0x18007D88u); }
    /* the byte at 0x18007B20 */
    static uint8_t &WarningBoxes() { return GAME_VAR(uint8_t, 0x18007B20u); }

    /* 0x18001BCD (stdcall, ret 0xC): copies at most size - 1 characters of src to dst and terminates dst; does nothing when dst is
       null or size is 0 */
    static void CopyBoundedString(char *dst, const char *src, unsigned size);
    /* 0x18001B66 (stdcall, ret 4): malloc(size); when that fails, ThrowMemoryError(size) */
    static void *BBMalloc(unsigned size);
    /* 0x18001B88 (stdcall, ret 4): free(p) when p is not null */
    static void BBFree(void *p);
    /* 0x18001B1D (cdecl, no ret: it throws): releases the buffer at 0x18007B2C, prints the out-of-memory message at trace level 3 and
       throws a CBBMemoryException through _CxxThrowException (type info 0x180055D0) */
    static void ThrowMemoryError(unsigned size);
    /* 0x18001D7B (plain ret, no arguments): on the first call sets the memory error mode word 0x18007B34 to 1 or -1 (from 0x18002044),
       then returns whether it is greater than 0 */
    static bool IsMemoryErrorModeSet();
    /* 0x180021B0 (stdcall, ret 4): sets the error handling mode 0x18007B30 (-1 keeps the current one, other values outside 0..3 become 0)
       and the flag 0x18007B38 */
    static void SetErrorHandlingMode(int mode);
    /* 0x180038E5 (stdcall, ret 8): writes one trace line for a level; not rebuilt, called through its address */
    static void TracePrint(int level, const char *message);
    /* the body of 0x18003A12: formats fmt with args into 0x800 bytes and prints it at level; does nothing when fmt is null */
    static void TracePrintV(int level, const char *fmt, va_list args);
    /* 0x18003A12 (cdecl, plain ret): TracePrintV with the variable arguments */
    static void TracePrintF(int level, const char *fmt, ...);
    /* 0x180038B5 (stdcall, ret 8): the trace object at 0x18007D88 supplies the path (virtual slot 12); without it the path is empty */
    static unsigned GetTraceFilePath(char *dst, unsigned size);
    /* 0x1800361C (stdcall, ret 8): SetErrorHandlingMode(-1); when the trace object exists and its field +0x10 is 0, virtual slot 3 */
    static void OpenTraceFile(const char *first, const char *second);
};

} /* namespace bbsupport */
} /* namespace engine */

#endif
