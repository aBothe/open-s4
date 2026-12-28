/*
 * BBSupportSymbolHandler.hpp - engine::bbsupport::BBSupportSymbolHandler: the symbol handler set-up of BB_Support.dll (image base
 * 0x18000000): the DbgHelp or ImageHlp library, its procedures and the process handle of the symbol calls. The class is a guess
 * from the globals it fills. Globals: 0x18007B3C the library kind (0 none, -1 loading, 1 DbgHelp, 2 ImageHlp), 0x18007B40 the
 * library module, 0x18007B44 the gate of the stack trace (see BBSupportStackTraceGate), 0x18007B48 the process handle, 0x18007B4C
 * to 0x18007B70 the procedures (SymSetOptions, SymInitialize, SymCleanup, StackWalk, SymFunctionTableAccess, SymGetModuleBase,
 * SymGetSymFromAddr, SymGetLineFromAddr, SymSetSearchPath, ImagehlpApiVersion), in that order, 4 bytes apart.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTSYMBOLHANDLER_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTSYMBOLHANDLER_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportSymbolHandler {
public:
    /* 0x18002613 (cdecl, no arguments, plain ret): loads DbgHelp.dll, else ImageHlp.dll, and resolves the procedures; does nothing
       when the library kind is already set */
    static void LoadDbgHelpLibrary();
    /* 0x180026A9 (cdecl, no arguments, plain ret, al): GetProcAddress of the twelve procedure names from the module; true when all
       are found (the names are the DLL's own strings) */
    static bool ResolveProcedures();
    /* 0x180027AD (stdcall, one argument: the mode 0..2, else 0; ret 4): sets the symbol search path when mode 2 (the module
       directory is added to _NT_ALT_SYMBOL_PATH), makes a duplicate of the process handle, SymInitialize, sets the gate to 1 and
       for mode 1 the search path of the module directory; reports a failure at trace level 1 */
    static void InitializeSymbols(int32_t mode);
    /* 0x18007B48: the duplicated process handle the symbol calls take */
    static void *&ProcessHandle() { return GAME_VAR(void *, 0x18007B48u); }
};

/* the hook thunks: each keeps the calling convention and the ret N of its original entry */
void CC_CDECL S4R_BBSupportSymbolHandler_LoadDbgHelpLibrary();
bool CC_CDECL S4R_BBSupportSymbolHandler_ResolveProcedures();
void CC_STDCALL S4R_BBSupportSymbolHandler_InitializeSymbols(int32_t mode);

} /* namespace bbsupport */
} /* namespace engine */

#endif
