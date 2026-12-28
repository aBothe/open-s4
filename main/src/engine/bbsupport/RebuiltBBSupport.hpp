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

    /* 0x18001FD6 (stdcall, ret 4): the TimeDateStamp of the PE header at module (IMAGE_NT_HEADERS + 8), 0 when module is null, is not
       an MZ image, or the read faults (the original's __except(1)) */
    static unsigned GetModuleTimeDateStamp(const void *module);
    /* 0x18002044 (plain ret, al = bool): HKLM\Software\BlueByte, value "Developer" is 0x1BB7353 or 0x29061971 */
    static bool IsDevelopmentMachine();
    /* 0x180020FB (plain ret, eax): the value "DeveloperId" when IsDevelopmentMachine, else 0 */
    static unsigned DevelopmentMachineId();
    /* 0x18002204 (plain ret): lists the modules of the process through the Toolhelp functions of KERNEL32 (looked up by name) at trace
       level 1; when a function is missing or the snapshot fails it writes a message at trace level 2 */
    static void TraceDumpModules();
    /* 0x18002317 (stdcall, ret 8): writes "symbol+offset" or "file(line)" for the address into out (through DbgHelp, the
       functions in 0x18007B64 and 0x18007B68) at the gate 0x18007B44 > 0 and out != null; returns the length written. The body
       is guarded (the original's __except(1)): a fault keeps the length written so far */
    static int FormatFrameSymbol(char *out, unsigned address);
    /* 0x1800251D (cdecl, plain ret, eax): one StackWalk step (0x18007B58) into out at the same gate: the segment:EIP line with the
       four parameters, then FormatFrameSymbol of the PC; returns the length written (0 when StackWalk fails) */
    static int WalkFrame(char *out, void *process, void *thread, void *frame, void *context);

    /* 0x18001B4D (cdecl, plain ret): frees the buffer at 0x18007B2C when it is set and clears the pointer */
    static void ReleaseMemoryErrorBuffer();
    /* 0x18001AED (stdcall, plain ret): _set_new_mode(0); malloc(0x400) into the buffer when it is empty; _set_new_handler(ThrowMemoryError) */
    static void ActivateNewHandler();
    /* 0x18003392 (stdcall, plain ret): SetErrorHandlingMode(-1); SetUnhandledExceptionFilter(0x18002C5D) */
    static void ActivateUnhandledExceptionFilter();
    /* 0x180033A5 (stdcall, plain ret): SetErrorHandlingMode(-1); _set_se_translator(0x18002B0F) */
    static void ActivateSETranslator();
    /* 0x180025E3 (stdcall, one argument: the symbol mode; ret 4): when the library kind (0x18007B3C) is 0, LoadDbgHelpLibrary and
       InitializeSymbols(mode); then the kind when the stack trace gate is positive, else its negative. The original's result is kept */
    static int32_t LoadDbgHelpDll(int32_t mode);
};

/* the hook thunks of the functions above: each keeps the convention and the ret N of its original entry */
void CC_CDECL S4R_RebuiltBBSupport_ReleaseMemoryErrorBuffer();
void CC_STDCALL S4R_BBSupport_ActivateNewHandler();
void CC_STDCALL S4R_BBSupport_ActivateUnhandledExceptionFilter();
void CC_STDCALL S4R_BBSupport_ActivateSETranslator();
int32_t CC_STDCALL S4R_BBSupport_LoadDbgHelpDll(int32_t mode);

} /* namespace bbsupport */
} /* namespace engine */

#endif
