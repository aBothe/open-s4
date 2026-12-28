/*
 * BBSupportSymbolHandler.cpp - bodies of the symbol handler set-up of BB_Support.dll (engine::bbsupport::BBSupportSymbolHandler).
 * See BBSupportSymbolHandler.hpp for the globals and the addresses.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportFileNames.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBSupportSymbolHandler.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007B3C: the library kind (0 none, -1 loading, 1 DbgHelp, 2 ImageHlp) */
inline int32_t &LibraryKind() { return GAME_VAR(int32_t, 0x18007B3Cu); }
/* 0x18007B40: the module handle of the library */
inline void *&ModuleHandle() { return GAME_VAR(void *, 0x18007B40u); }
/* 0x18007B44: the gate of the stack trace (set to 1 when the symbol handler is up) */
inline int32_t &StackTraceGate() { return GAME_VAR(int32_t, 0x18007B44u); }

/* 0x18007B4C: SymSetOptions */
inline void *&SymSetOptionsProcedure() { return GAME_VAR(void *, 0x18007B4Cu); }
/* 0x18007B50: SymInitialize */
inline void *&SymInitializeProcedure() { return GAME_VAR(void *, 0x18007B50u); }
/* 0x18007B6C: SymSetSearchPath */
inline void *&SymSetSearchPathProcedure() { return GAME_VAR(void *, 0x18007B6Cu); }

using SymSetOptionsFunction = DWORD(CC_STDCALL *)(DWORD options);
using SymInitializeFunction = BOOL(CC_STDCALL *)(HANDLE process, PCSTR searchPath, BOOL invadeProcess);
using SymSetSearchPathFunction = BOOL(CC_STDCALL *)(HANDLE process, PCSTR searchPath);

/* the DLL's own string at address (the names of the procedures, the library names, the messages) */
inline const char *DllText(uintptr_t address) { return reinterpret_cast<const char *>(address); }

/* the original's 0x2000-byte _NT_ALT_SYMBOL_PATH update: the module directory is appended (after a ';' when the path is not empty)
   unless the path already contains it; the buffer is 0x2000 bytes, the update is skipped when it would not fit */
void AddModuleDirectoryToAltSymbolPath(const char *directory, unsigned directoryLength)
{
    const DWORD bufferSize = 0x2000;
    char path[0x2000];
    BB_memset(path, 0, bufferSize);
    const char *variableName = DllText(0x180074F4u);
    const DWORD length = ::GetEnvironmentVariableA(variableName, path, bufferSize);
    if (length >= bufferSize) {
        return;
    }
    size_t pathLength = BB_strlen(path);
    if (pathLength + directoryLength + 1 >= bufferSize) {
        return;
    }
    if (BB_strstr(path, directory) != nullptr) {
        return;
    }
    /* the original stores the ';' one byte past the end of the path (its index is the old length + 1), so the NUL that
       GetEnvironmentVariableA wrote at the old length stays and the variable keeps only the old path: kept as it is */
    if (pathLength != 0 && path[pathLength - 1] != ';') {
        pathLength++;
        path[pathLength] = ';';
    }
    BB_memcpy(path + pathLength, directory, directoryLength);
    pathLength += directoryLength;
    path[pathLength] = '\0';
    ::SetEnvironmentVariableA(variableName, path);
}

} /* namespace */

/* 0x18002613 (cdecl, plain ret): see the header. The ImageHlp.dll attempt follows a DbgHelp.dll that fails to load or to resolve. */
void BBSupportSymbolHandler::LoadDbgHelpLibrary()
{
    if (LibraryKind() != 0) {
        return;
    }
    LibraryKind() = -1;
    ModuleHandle() = ::LoadLibraryA(DllText(0x180073C0u));
    if (ModuleHandle() != nullptr) {
        if (!ResolveProcedures()) {
            ::FreeLibrary(static_cast<HMODULE>(ModuleHandle()));
            ModuleHandle() = nullptr;
        }
        if (ModuleHandle() != nullptr) {
            LibraryKind() = 1;
            return;
        }
    }
    ModuleHandle() = ::LoadLibraryA(DllText(0x180073B0u));
    if (ModuleHandle() == nullptr) {
        return;
    }
    if (ResolveProcedures()) {
        LibraryKind() = 2;
        return;
    }
    ::FreeLibrary(static_cast<HMODULE>(ModuleHandle()));
    ModuleHandle() = nullptr;
}

/* 0x180026A9 (cdecl, plain ret): the procedures in the original's order; each result is stored before it is tested, and the
   first missing one ends the search */
bool BBSupportSymbolHandler::ResolveProcedures()
{
    struct ProcedureEntry {
        void **slot;
        const char *name;
    };
    static const ProcedureEntry kEntries[] = {
        {reinterpret_cast<void **>(0x18007B4Cu), "SymSetOptions"},
        {reinterpret_cast<void **>(0x18007B50u), "SymInitialize"},
        {reinterpret_cast<void **>(0x18007B54u), "SymCleanup"},
        {reinterpret_cast<void **>(0x18007B58u), "StackWalk"},
        {reinterpret_cast<void **>(0x18007B5Cu), "SymFunctionTableAccess"},
        {reinterpret_cast<void **>(0x18007B60u), "SymGetModuleBase"},
        {reinterpret_cast<void **>(0x18007B64u), "SymGetSymFromAddr"},
        {reinterpret_cast<void **>(0x18007B68u), "SymGetLineFromAddr"},
        {reinterpret_cast<void **>(0x18007B6Cu), "SymSetSearchPath"},
        {reinterpret_cast<void **>(0x18007B70u), "ImagehlpApiVersion"},
    };
    if (ModuleHandle() == nullptr) {
        return false;
    }
    for (const ProcedureEntry &entry : kEntries) {
        void *procedure = reinterpret_cast<void *>(::GetProcAddress(static_cast<HMODULE>(ModuleHandle()), entry.name));
        *entry.slot = procedure;
        if (procedure == nullptr) {
            return false;
        }
    }
    return true;
}

/* 0x180027AD (stdcall, ret 4): see the header. Trace level 1 receives the two failure messages (the original's TracePrint). */
void BBSupportSymbolHandler::InitializeSymbols(int32_t requestedMode)
{
    if (LibraryKind() <= 0) {
        return;
    }
    if (StackTraceGate() != 0) {
        return;
    }
    StackTraceGate() = -1;
    const int32_t mode = (requestedMode > 2 || requestedMode < 0) ? 0 : requestedMode;
    ProcessHandle() = nullptr;

    char moduleDirectory[0x104];
    const unsigned directoryLength = BBSupportFileNames::ModuleDirectory(nullptr, moduleDirectory, sizeof moduleDirectory);
    if (mode == 2 && directoryLength != 0) {
        AddModuleDirectoryToAltSymbolPath(moduleDirectory, directoryLength);
    }

    reinterpret_cast<SymSetOptionsFunction>(SymSetOptionsProcedure())(0x16);
    const HANDLE currentProcess = ::GetCurrentProcess();
    const BOOL duplicated = ::DuplicateHandle(currentProcess, currentProcess, currentProcess,
                                              reinterpret_cast<HANDLE *>(&ProcessHandle()), 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (duplicated == 0) {
        ProcessHandle() = nullptr;
    }

    if (ProcessHandle() == nullptr) {
        RebuiltBBSupport::TracePrint(1, DllText(0x18007480u));
        return;
    }
    const BOOL initialized = reinterpret_cast<SymInitializeFunction>(SymInitializeProcedure())(ProcessHandle(), nullptr, TRUE);
    if (initialized == 0) {
        ::CloseHandle(static_cast<HANDLE>(ProcessHandle()));
        ProcessHandle() = nullptr;
        RebuiltBBSupport::TracePrint(1, DllText(0x180074CCu));
        return;
    }
    StackTraceGate() = 1;
    if (mode == 1 && directoryLength != 0) {
        reinterpret_cast<SymSetSearchPathFunction>(SymSetSearchPathProcedure())(ProcessHandle(), moduleDirectory);
    }
}

/* ---- hook thunks ---- */

void CC_CDECL S4R_BBSupportSymbolHandler_LoadDbgHelpLibrary()
{
    BBSupportSymbolHandler::LoadDbgHelpLibrary();
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_BBSupportSymbolHandler_ResolveProcedures()
{
    bool result = BBSupportSymbolHandler::ResolveProcedures();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_STDCALL S4R_BBSupportSymbolHandler_InitializeSymbols(int32_t mode)
{
    BBSupportSymbolHandler::InitializeSymbols(mode);
    S4R_NO_TAIL_JUMP();
}

} /* namespace bbsupport */
} /* namespace engine */
