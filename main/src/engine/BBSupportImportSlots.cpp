/* BBSupportImportSlots.cpp - BBSupportImportSlots: the import slots 0x5C1018 .. 0x5C107C of the game and 0x18C31000 of
 * GfxEngine.dll. The calling conventions are those of the decorated names of BB_Support.dll's exports. The game's throw infos
 * (0x60C650, 0x60D930) and vtables reach the constructors, destructors and GetErrorMessage through these slots. */
#include "s4.h"
#include "BBSupportImports.h"
#include "engine/BBSupport.hpp"
#include "engine/BBSupportImportSlots.hpp"
#include "engine/NoExeMode.hpp"
#include "thrown/CBBException.hpp"
#include "thrown/CBBFileException.hpp"

namespace engine {

namespace {

const uintptr_t kFirstSlot = 0x005C1018u;
constexpr unsigned kSlotCount = 26;
const uintptr_t kGfxEngineTraceSlotOffset = 0x31000u; /* 0x18C31000 at its image base */

void CC_STDCALL SmartOpenTraceFile(const char *first, const char *second) { BBSupportSmartOpenTraceFile(first, second); }
int CC_STDCALL LoadDbgHelpDll(int mode) { return BBSupportLoadDbgHelpDll(mode); }
void CC_STDCALL ActivateUnhandledExceptionFilter() {}
void CC_STDCALL OpenTraceFile(int, const char *) {}
void CC_STDCALL ActivateNewHandler() { BBSupport::ActivateNewHandler(); }
void CC_STDCALL ActivateDbgReportHook() {}
void CC_STDCALL TraceDumpModules() {}
const char *CC_CDECL DllVersionString() { return BBSupport::DllVersionString(); }
uint32_t CC_STDCALL DevelopmentMachineId() { return BBSupport::DevelopmentMachineId(); }
uint32_t CC_STDCALL GetModuleTimeDateStamp(const void *module) { return BBSupport::GetModuleTimeDateStamp(module); }
void CC_STDCALL SetErrorHandlingMode(int) {}
bool CC_STDCALL IsDevelopmentMachine() { return BBSupport::IsDevelopmentMachine(); }
void CC_STDCALL TracePrint(unsigned level, const char *text) { BBSupportTracePrint(level, text); }
int CC_CDECL DbgReportF(int, const char *, unsigned, const char *, ...) { return 0; }
int CC_STDCALL DbgReport(int, const char *, unsigned, const char *) { return 0; }

CBBFileException *CC_THISCALL ConstructFileException(CBBFileException *self, int cause, const char *name)
{
    return ::new (static_cast<void *>(self)) CBBFileException(static_cast<io::FileExceptionCause>(cause), name);
}
void CC_THISCALL DestructFileException(CBBFileException *self) { self->CBBFileException::~CBBFileException(); }
CBBFileException *CC_THISCALL CopyFileException(CBBFileException *self, const CBBFileException *source)
{
    return ::new (static_cast<void *>(self)) CBBFileException(*source);
}
void CC_THISCALL DestructException(CBBException *self) { self->CBBException::~CBBException(); }
bool CC_THISCALL GetErrorMessage(CBBException *self, char *buffer, uint32_t size)
{
    return self->CBBException::GetErrorMessage(buffer, size);
}
CBBException *CC_THISCALL CopyException(CBBException *self, const CBBException *source)
{
    return ::new (static_cast<void *>(self)) CBBException(*source);
}

void CC_STDCALL DisableTraceLevel(uint32_t) {}
void CC_STDCALL EnableTraceLevel(uint32_t) {}
/* no trace file. The path holds "Log\", which the game's problem report searches for without a check; the copy of this folder
   name fails */
bool CC_STDCALL GetTraceFilePath(char *destination, unsigned size)
{
    BBSupport::CopyBoundedString(destination, "Log\\", size);
    return false;
}

bool ImportsBBSupport(const uint8_t *module)
{
    const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(module);
    const IMAGE_NT_HEADERS32 *nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(module + dos->e_lfanew);
    const IMAGE_IMPORT_DESCRIPTOR *descriptor = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(
        module + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; descriptor->Name != 0; ++descriptor)
        if (lstrcmpiA(reinterpret_cast<const char *>(module + descriptor->Name), "BB_Support.dll") == 0)
            return true;
    return false;
}

/* not inlined: the slot addresses would become constants of the code */
__declspec(noinline) bool WriteSlots(uintptr_t first, const void *const *values, unsigned count)
{
    void **slots = reinterpret_cast<void **>(first);
    DWORD old = 0;
    if (!VirtualProtect(slots, count * sizeof *slots, PAGE_READWRITE, &old))
        return false;
    for (unsigned i = 0; i < count; ++i)
        slots[i] = const_cast<void *>(values[i]);
    VirtualProtect(slots, count * sizeof *slots, old, &old);
    return true;
}

void InstallExeSlots()
{
    /* the data import ??_7CBBException: the game stores this vtable into its own objects */
    CBBException prototype;
    const void *const exceptionVtable = *reinterpret_cast<const void *const *>(&prototype);
    /* in the order of the exe's import table */
    const void *const imports[] = {
        reinterpret_cast<const void *>(&SmartOpenTraceFile),               /* 0x5C1018 */
        reinterpret_cast<const void *>(&LoadDbgHelpDll),
        reinterpret_cast<const void *>(&ActivateUnhandledExceptionFilter),
        reinterpret_cast<const void *>(&OpenTraceFile),
        reinterpret_cast<const void *>(&ActivateNewHandler),               /* 0x5C1028 */
        reinterpret_cast<const void *>(&ActivateDbgReportHook),
        reinterpret_cast<const void *>(&TraceDumpModules),
        reinterpret_cast<const void *>(&DllVersionString),
        reinterpret_cast<const void *>(&DevelopmentMachineId),             /* 0x5C1038 */
        reinterpret_cast<const void *>(&GetModuleTimeDateStamp),
        reinterpret_cast<const void *>(&SetErrorHandlingMode),
        exceptionVtable,
        reinterpret_cast<const void *>(&IsDevelopmentMachine),             /* 0x5C1048 */
        reinterpret_cast<const void *>(&TracePrint),
        reinterpret_cast<const void *>(&DbgReportF),
        reinterpret_cast<const void *>(&DbgReport),
        reinterpret_cast<const void *>(&ConstructFileException),           /* 0x5C1058 */
        reinterpret_cast<const void *>(&DestructFileException),
        reinterpret_cast<const void *>(&CopyFileException),
        reinterpret_cast<const void *>(&BBSupportTracePrintF),
        reinterpret_cast<const void *>(&DestructException),                /* 0x5C1068 */
        reinterpret_cast<const void *>(&GetErrorMessage),
        reinterpret_cast<const void *>(&CopyException),
        reinterpret_cast<const void *>(&DisableTraceLevel),
        reinterpret_cast<const void *>(&EnableTraceLevel),                 /* 0x5C1078 */
        reinterpret_cast<const void *>(&GetTraceFilePath),
    };
    static_assert(sizeof imports / sizeof imports[0] == kSlotCount, "one function per import slot");
    if (WriteSlots(kFirstSlot, imports, kSlotCount))
        S4R_Log("BBSupport: %u import slots on the rebuilt functions", kSlotCount);
}

} /* namespace */

void BBSupportImportSlots::InstallIfRequested()
{
    const HMODULE game = GetModuleHandleA(nullptr);
    if (!NoExeMode::Active() && !ImportsBBSupport(reinterpret_cast<const uint8_t *>(game)))
        InstallExeSlots();
    const HMODULE gfxEngine = GetModuleHandleA("GfxEngine.dll");
    if (gfxEngine != nullptr && !ImportsBBSupport(reinterpret_cast<const uint8_t *>(gfxEngine))) {
        const void *const trace[] = {reinterpret_cast<const void *>(&BBSupportTracePrintF)};
        if (WriteSlots(reinterpret_cast<uintptr_t>(gfxEngine) + kGfxEngineTraceSlotOffset, trace, 1))
            S4R_Log("BBSupport: the import slot of GfxEngine.dll on the rebuilt function");
    }
}

} /* namespace engine */
