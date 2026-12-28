/*
 * RebuiltBBSupport.cpp - the bodies of the rebuilt BB_Support.dll exports (engine::bbsupport::RebuiltBBSupport).
 * Each body follows the listing of its export; see RebuiltBBSupport.hpp for the addresses.
 */
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBSupportSymbolHandler.hpp"
#include "engine/bbsupport/CBBMemoryException.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

using msvc6::CatchAllFrame;

namespace {

/* Globals of BB_Support.dll that RebuiltBBSupport.hpp does not own (its TraceGate and WarningBoxes accessors stay there).
   The names are by use, as the header and the callers show them; the addresses are written once, here. */

/* 0x18007B2C: the buffer freed on out-of-memory */
inline void *&MemoryErrorBuffer() { return GAME_VAR(void *, 0x18007B2Cu); }
/* 0x18007B30: the error handling mode SetErrorHandlingMode stores */
inline int32_t &ErrorHandlingMode() { return GAME_VAR(int32_t, 0x18007B30u); }
/* 0x18007B34: the memory error mode, 1 or -1 (0 until IsMemoryErrorModeSet runs once) */
inline int32_t &MemoryErrorMode() { return GAME_VAR(int32_t, 0x18007B34u); }
/* 0x18007B38: the flag SetErrorHandlingMode sets */
inline int32_t &ErrorHandlingFlag() { return GAME_VAR(int32_t, 0x18007B38u); }
/* 0x18007B44: the gate of the stack walk and symbol functions (they run only when it is above 0) */
inline int32_t &StackTraceGate() { return GAME_VAR(int32_t, 0x18007B44u); }
/* 0x18007B48: the process handle given to the symbol and stack walk calls */
inline void *&StackTraceProcess() { return GAME_VAR(void *, 0x18007B48u); }
/* 0x18007B58: the StackWalk procedure (imagehlp; the call below passes machine 0x14C and its nine arguments) */
inline void *&StackWalkProc() { return GAME_VAR(void *, 0x18007B58u); }
/* 0x18007B5C: the function table access routine of the StackWalk call */
inline void *&StackWalkFunctionTableProc() { return GAME_VAR(void *, 0x18007B5Cu); }
/* 0x18007B60: the module base routine of the StackWalk call */
inline void *&StackWalkModuleBaseProc() { return GAME_VAR(void *, 0x18007B60u); }
/* 0x18007B64: the SymFromAddr procedure */
inline void *&SymFromAddrProc() { return GAME_VAR(void *, 0x18007B64u); }
/* 0x18007B68: the SymGetLineFromAddr procedure */
inline void *&SymLineFromAddrProc() { return GAME_VAR(void *, 0x18007B68u); }
/* 0x18007D88 (the header's TraceGate, read here as the trace object pointer, which is what its gate is): read only */
inline void *TraceObject() { return reinterpret_cast<void *>(static_cast<uintptr_t>(RebuiltBBSupport::TraceGate())); }

} /* namespace */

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

/* 0x18001B4D (plain ret): frees the buffer at 0x18007B2C when it is set and clears the pointer */
void RebuiltBBSupport::ReleaseMemoryErrorBuffer()
{
    void *buffer = MemoryErrorBuffer();
    if (buffer != nullptr) {
        MemoryErrorBuffer() = nullptr;
        BB_free(buffer);
    }
}

namespace {

/* the trace object (see TraceObject()): its vtable */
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
    if (MemoryErrorMode() == 0) {
        uint8_t available = reinterpret_cast<uint8_t (*)()>(0x18002044u)();
        MemoryErrorMode() = available != 0 ? 1 : -1;
    }
    return MemoryErrorMode() > 0;
}

/* 0x180021B0: mode = (arg == -1) ? 0x18007B30 : (arg in 0..3 ? arg : 0); IsMemoryErrorModeSet(); 0x18007B30 = mode;
   0x18007B38 = mode != 0 ? (mode == 2) : (0x18007B34 > 0) */
void RebuiltBBSupport::SetErrorHandlingMode(int mode)
{
    if (mode == -1) {
        mode = ErrorHandlingMode();
    } else if (mode != 0 && mode != 1 && mode != 2 && mode != 3) {
        mode = 0;
    }
    IsMemoryErrorModeSet();
    ErrorHandlingMode() = mode;
    if (mode != 0) {
        ErrorHandlingFlag() = mode == 2 ? 1 : 0;
    } else {
        ErrorHandlingFlag() = MemoryErrorMode() > 0 ? 1 : 0;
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
    void *obj = TraceObject();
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
    void *obj = TraceObject();
    if (obj != nullptr && *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(obj) + 0x10u) == 0) {
        auto slot = reinterpret_cast<void(CC_STDCALL *)(void *, const char *, const char *)>(TraceObjectVtable(obj)[3]);
        slot(obj, first, second);
    }
}

namespace {

/* a string of the DLL's data at its address */
inline const char *DllString(uintptr_t address)
{
    return reinterpret_cast<const char *>(address);
}

/* IMAGEHLP_LINE (SymGetLineFromAddr), 0x14 bytes */
struct ImageHlpLine {
    uint32_t sizeOfStruct; /* +0x00: 0x14 */
    uint32_t key;          /* +0x04 */
    uint32_t lineNumber;   /* +0x08 */
    const char *fileName;  /* +0x0C */
    uint32_t address;      /* +0x10 */
};
static_assert(offsetof(ImageHlpLine, lineNumber) == 0x08, "ImageHlpLine::lineNumber");
static_assert(offsetof(ImageHlpLine, fileName) == 0x0C, "ImageHlpLine::fileName");
static_assert(sizeof(ImageHlpLine) == 0x14, "ImageHlpLine size");

/* IMAGEHLP_SYMBOL (SymGetSymFromAddr): the name follows the fields; the original's buffer is 0x400 bytes with MaxNameLength 0x3E7 */
struct ImageHlpSymbol {
    uint32_t sizeOfStruct;  /* +0x00: 0x18 */
    uint32_t address;       /* +0x04 */
    uint32_t size;          /* +0x08 */
    uint32_t flags;         /* +0x0C */
    uint32_t maxNameLength; /* +0x10: 0x3E7 */
    char name[4];           /* +0x14 */
};
static_assert(offsetof(ImageHlpSymbol, maxNameLength) == 0x10, "ImageHlpSymbol::maxNameLength");
static_assert(offsetof(ImageHlpSymbol, name) == 0x14, "ImageHlpSymbol::name");
static_assert(sizeof(ImageHlpSymbol) == 0x18, "ImageHlpSymbol size");

/* the 0x400 byte buffer of the symbol lookup */
union SymbolBuffer {
    ImageHlpSymbol symbol;
    unsigned char raw[0x400];
};
static_assert(sizeof(SymbolBuffer) == 0x400, "SymbolBuffer size");

/* MODULEENTRY32 (Module32First/Next), 0x224 bytes */
struct ModuleEntry32 {
    uint32_t dwSize;          /* +0x00: 0x224 */
    uint32_t th32ModuleID;    /* +0x04 */
    uint32_t th32ProcessID;   /* +0x08 */
    uint32_t glblcntUsage;    /* +0x0C */
    uint32_t proccntUsage;    /* +0x10 */
    uint32_t modBaseAddr;     /* +0x14 */
    uint32_t modBaseSize;     /* +0x18 */
    uint32_t hModule;         /* +0x1C */
    char szModule[256];       /* +0x20 */
    char szExePath[260];      /* +0x120 */
};
static_assert(offsetof(ModuleEntry32, modBaseAddr) == 0x14, "ModuleEntry32::modBaseAddr");
static_assert(offsetof(ModuleEntry32, hModule) == 0x1C, "ModuleEntry32::hModule");
static_assert(offsetof(ModuleEntry32, szModule) == 0x20, "ModuleEntry32::szModule");
static_assert(sizeof(ModuleEntry32) == 0x224, "ModuleEntry32 size");

/* the ADDRESS of a STACKFRAME (12 bytes) and the STACKFRAME fields the port reads; the frame is owned by the caller */
struct AddressView {
    uint32_t offset;  /* +0x00 */
    uint16_t segment; /* +0x04 */
    uint32_t mode;    /* +0x08 */
};
static_assert(sizeof(AddressView) == 12, "AddressView size");
struct StackFrameView {
    AddressView addrPc;                         /* +0x00 */
    unsigned char pad[0x34 - sizeof(AddressView)];
    uint32_t params[4];                         /* +0x34 */
};
static_assert(offsetof(StackFrameView, params) == 0x34, "StackFrameView::params");

/* the CONTEXT fields the port reads: SegCs at +0xBC */
struct ContextView {
    unsigned char pad[0xBC];
    uint32_t segCs; /* +0xBC */
};
static_assert(offsetof(ContextView, segCs) == 0xBC, "ContextView::segCs");

typedef int(CC_STDCALL *SymFromAddrFn)(void *process, unsigned address, unsigned *displacement, ImageHlpSymbol *symbol);
typedef int(CC_STDCALL *SymLineFromAddrFn)(void *process, unsigned address, unsigned *displacement, ImageHlpLine *line);
typedef int(CC_STDCALL *StackWalkFn)(unsigned machine, void *process, void *thread, StackFrameView *frame, void *context,
                                     void *readMemory, void *functionTable, void *moduleBase, void *translate);

/* 0x18001FD6, the read: the MZ check and the TimeDateStamp of the PE header. A fault here is caught by the caller's guard. */
__declspec(noinline) void ReadModuleTimeDateStamp(const unsigned char *module, volatile unsigned *stamp)
{
    if (module == nullptr) {
        return;
    }
    if (*reinterpret_cast<const uint16_t *>(module) != 0x5A4D) {
        return;
    }
    const unsigned char *nt = module + *reinterpret_cast<const uint32_t *>(module + 0x3C);
    *stamp = *reinterpret_cast<const uint32_t *>(nt + 8);
}

/* 0x18002044 / 0x180020FB: RegOpenKeyExA(HKLM, "Software\\BlueByte", 0, KEY_ALL_ACCESS, &key); RegQueryValueExA(key, name, 0, &type,
   data, &size); RegCloseKey(key). The strings are the DLL's own (0x18007298 for the key). Returns false when the key does not open or
   the query fails; then *data is 0. The original's 0x10 byte name buffer holds the same name as the literal used here. */
bool ReadBlueByteDword(const char *valueName, unsigned *data)
{
    HKEY key = nullptr;
    const unsigned hklm = 0x80000002u;
    const unsigned keyAllAccess = 0xF003Fu;
    if (engine::winapi::advapi32::RegOpenKeyExA(reinterpret_cast<HKEY>(static_cast<uintptr_t>(hklm)), DllString(0x18007298u), 0, keyAllAccess, &key) != 0) {
        return false;
    }
    DWORD type = 4;
    DWORD size = 4;
    *data = 0;
    long status = engine::winapi::advapi32::RegQueryValueExA(key, valueName, nullptr, &type, reinterpret_cast<LPBYTE>(data), &size);
    engine::winapi::advapi32::RegCloseKey(key);
    if (status != 0) {
        *data = 0;
        return false;
    }
    return true;
}

/* 0x18002317 body: out[0] = 0; symbol lookup; on failure the line lookup; *length is kept up to date for the caller's guard */
__declspec(noinline) void FormatFrameSymbolBody(char *out, unsigned address, volatile int *length)
{
    out[0] = 0;
    void *process = StackTraceProcess();
    SymbolBuffer symbol;
    BB_memset(&symbol, 0, sizeof symbol);
    symbol.symbol.sizeOfStruct = 0x18;
    symbol.symbol.maxNameLength = 0x3E7;
    unsigned displacement = 0;
    auto symFromAddr = reinterpret_cast<SymFromAddrFn>(SymFromAddrProc());
    if (symFromAddr(process, address, &displacement, &symbol.symbol)) {
        *length = engine::winapi::user32::wsprintfA(out, DllString(0x1800737Cu), symbol.symbol.name, displacement);
    }

    ImageHlpLine line;
    BB_memset(&line, 0, sizeof line);
    line.sizeOfStruct = 0x14;
    unsigned lineDisplacement = 0;
    auto symLineFromAddr = reinterpret_cast<SymLineFromAddrFn>(SymLineFromAddrProc());
    if (symLineFromAddr(process, address, &lineDisplacement, &line)) {
        const char *separator = (*length > 0) ? DllString(0x18007378u) : DllString(0x18007B24u);
        *length += engine::winapi::user32::wsprintfA(out + *length, DllString(0x1800736Cu), separator, line.fileName, line.lineNumber);
    }
}

/* 0x1800251D body: the StackWalk step, the line of the frame and the PC text; *length is kept up to date for the caller's guard */
__declspec(noinline) void WalkFrameBody(char *out, void *process, void *thread, void *frameArg, void *contextArg, volatile int *length)
{
    out[0] = 0;
    auto *frame = static_cast<StackFrameView *>(frameArg);
    auto *context = static_cast<ContextView *>(contextArg);
    auto stackWalk = reinterpret_cast<StackWalkFn>(StackWalkProc());
    const unsigned machineI386 = 0x14C;
    if (!stackWalk(machineI386, process, thread, frame, context, nullptr, StackWalkFunctionTableProc(),
                   StackWalkModuleBaseProc(), nullptr)) {
        return;
    }
    *length = engine::winapi::user32::wsprintfA(out, DllString(0x18007384u), context->segCs, frame->addrPc.offset, frame->params[0], frame->params[1],
                           frame->params[2], frame->params[3]);
    *length += RebuiltBBSupport::FormatFrameSymbol(out + *length, frame->addrPc.offset);
}

} /* namespace */

/* 0x18001FD6 (stdcall, ret 4): the guard is the original's __except(1), so a fault returns 0 */
unsigned RebuiltBBSupport::GetModuleTimeDateStamp(const void *module)
{
    volatile unsigned stamp = 0;
    volatile CatchAllFrame guard;
    if (CATCH_ALL_TRY(guard)) {
        ReadModuleTimeDateStamp(static_cast<const unsigned char *>(module), &stamp);
        CatchAll_End(guard);
    }
    return stamp;
}

/* 0x18002044 (plain ret): the value "Developer" is one of the two codes */
bool RebuiltBBSupport::IsDevelopmentMachine()
{
    unsigned value = 0;
    if (!ReadBlueByteDword("Developer", &value)) {
        return false;
    }
    return value == 0x1BB7353u || value == 0x29061971u;
}

/* 0x180020FB (plain ret): IsDevelopmentMachine, then the value "DeveloperId"; 0 when either step fails */
unsigned RebuiltBBSupport::DevelopmentMachineId()
{
    if (!IsDevelopmentMachine()) {
        return 0;
    }
    unsigned value = 0;
    if (!ReadBlueByteDword("DeveloperId", &value)) {
        return 0;
    }
    return value;
}

/* 0x18002204 (plain ret): see RebuiltBBSupport.hpp. The original's MODULEENTRY32 is a stack buffer of 0x224 bytes (memset, then
   dwSize = 0x224) and every failure path writes its message at trace level 2. */
void RebuiltBBSupport::TraceDumpModules()
{
    HMODULE kernel = engine::winapi::kernel32::GetModuleHandleA(DllString(0x1800735Cu));
    if (kernel == nullptr) {
        TracePrintF(2, DllString(0x180072C0u));
        return;
    }
    auto createSnapshot = reinterpret_cast<void *(CC_STDCALL *)(unsigned, unsigned)>(
        engine::winapi::kernel32::GetProcAddress(kernel, DllString(0x18007340u)));
    auto moduleFirst = reinterpret_cast<int(CC_STDCALL *)(void *, ModuleEntry32 *)>(engine::winapi::kernel32::GetProcAddress(kernel, DllString(0x18007330u)));
    auto moduleNext = reinterpret_cast<int(CC_STDCALL *)(void *, ModuleEntry32 *)>(engine::winapi::kernel32::GetProcAddress(kernel, DllString(0x18007320u)));
    if (createSnapshot == nullptr || moduleFirst == nullptr || moduleNext == nullptr) {
        TracePrintF(2, DllString(0x180072C0u));
        return;
    }
    const unsigned th32SnapModule = 8;
    void *snapshot = createSnapshot(th32SnapModule, 0);
    if (snapshot == nullptr) {
        TracePrintF(2, DllString(0x180072E4u));
        return;
    }
    ModuleEntry32 entry;
    BB_memset(&entry, 0, sizeof entry);
    entry.dwSize = sizeof entry;
    if (moduleFirst(snapshot, &entry)) {
        do {
            unsigned stamp = GetModuleTimeDateStamp(reinterpret_cast<const void *>(static_cast<uintptr_t>(entry.hModule)));
            TracePrintF(1, DllString(0x18007304u), entry.modBaseAddr, entry.modBaseSize, entry.szModule, stamp);
        } while (moduleNext(snapshot, &entry));
    }
    engine::winapi::kernel32::CloseHandle(snapshot);
}

/* 0x18002317 (stdcall, ret 8): the gate and the guard; see FormatFrameSymbolBody */
int RebuiltBBSupport::FormatFrameSymbol(char *out, unsigned address)
{
    volatile int length = 0;
    if (StackTraceGate() > 0 && out != nullptr) {
        volatile CatchAllFrame guard;
        if (CATCH_ALL_TRY(guard)) {
            FormatFrameSymbolBody(out, address, &length);
            CatchAll_End(guard);
        }
    }
    return length;
}

/* 0x1800251D (cdecl, plain ret): the gate and the guard; see WalkFrameBody */
int RebuiltBBSupport::WalkFrame(char *out, void *process, void *thread, void *frame, void *context)
{
    volatile int length = 0;
    if (StackTraceGate() > 0 && out != nullptr) {
        volatile CatchAllFrame guard;
        if (CATCH_ALL_TRY(guard)) {
            WalkFrameBody(out, process, thread, frame, context, &length);
            CatchAll_End(guard);
        }
    }
    return length;
}

namespace {

/* 0x18007B3C: the library kind of BBSupportSymbolHandler (0 none, -1 loading, 1 DbgHelp, 2 ImageHlp); the same global its
   LibraryKind() accessor reads, read here for LoadDbgHelpDll */
inline int32_t &DbgHelpLibraryKind() { return GAME_VAR(int32_t, 0x18007B3Cu); }

} /* namespace */

/* 0x18001AED (plain ret): _set_new_mode(0); when the buffer is empty, malloc(0x400) into it; _set_new_handler(0x18001B1D, ThrowMemoryError) */
void RebuiltBBSupport::ActivateNewHandler()
{
    BB_set_new_mode(0);
    if (MemoryErrorBuffer() == nullptr) {
        MemoryErrorBuffer() = BB_malloc(0x400u);
    }
    BB_set_new_handler(reinterpret_cast<void *>(0x18001B1Du));
}

/* 0x18003392 (plain ret): SetErrorHandlingMode(-1); SetUnhandledExceptionFilter(0x18002C5D) */
void RebuiltBBSupport::ActivateUnhandledExceptionFilter()
{
    SetErrorHandlingMode(-1);
    ::SetUnhandledExceptionFilter(reinterpret_cast<LPTOP_LEVEL_EXCEPTION_FILTER>(0x18002C5Du));
}

/* 0x180033A5 (plain ret): SetErrorHandlingMode(-1); _set_se_translator(0x18002B0F) */
void RebuiltBBSupport::ActivateSETranslator()
{
    SetErrorHandlingMode(-1);
    BB_set_se_translator(reinterpret_cast<void *>(0x18002B0Fu));
}

/* 0x180025E3 (stdcall, one argument, ret 4): when the library kind is 0, LoadDbgHelpLibrary() and InitializeSymbols(mode); the result is
   the kind when it is positive (else 0), negated when the stack trace gate (0x18007B44) is not positive */
int32_t RebuiltBBSupport::LoadDbgHelpDll(int32_t mode)
{
    if (DbgHelpLibraryKind() == 0) {
        BBSupportSymbolHandler::LoadDbgHelpLibrary();
        BBSupportSymbolHandler::InitializeSymbols(mode);
    }
    int32_t result = DbgHelpLibraryKind();
    if (result <= 0) {
        result = 0;
    }
    if (StackTraceGate() <= 0) {
        result = -result;
    }
    return result;
}

/* the hook thunks: each keeps the convention and the ret N of its original entry */
void CC_CDECL S4R_RebuiltBBSupport_ReleaseMemoryErrorBuffer()
{
    RebuiltBBSupport::ReleaseMemoryErrorBuffer();
}

void CC_STDCALL S4R_BBSupport_ActivateNewHandler()
{
    RebuiltBBSupport::ActivateNewHandler();
}

void CC_STDCALL S4R_BBSupport_ActivateUnhandledExceptionFilter()
{
    RebuiltBBSupport::ActivateUnhandledExceptionFilter();
}

void CC_STDCALL S4R_BBSupport_ActivateSETranslator()
{
    RebuiltBBSupport::ActivateSETranslator();
}

int32_t CC_STDCALL S4R_BBSupport_LoadDbgHelpDll(int32_t mode)
{
    return RebuiltBBSupport::LoadDbgHelpDll(mode);
}

} /* namespace bbsupport */
} /* namespace engine */
