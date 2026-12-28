/*
 * BBSupportHooks.cpp - installs the rebuilt functions of BB_Support.dll (engine::bbsupport). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. Every entry is 5 bytes or longer and was checked
 * against the disassembly of BB_Support.dll (calling convention, ret N, stored values, return values).
 * The SEH functions (CBBFileException::Construct, GetModuleTimeDateStamp, TraceDumpModules, FormatFrameSymbol, WalkFrame) are guarded
 * with the shared helpers (msvc6.h CATCH_ALL_TRY, UnwindGuard.hpp). Not hooked: BBSupportActivateDbgReportHook
 * (1 byte), LoadDbgHelpDll 0x180025E3 and the DbgHelp/Activate functions with frames (0x18003392, 0x180033A5, 0x18002B2D, 0x18002C5D,
 * 0x18002D2F, 0x180031DF), the CBBSupportLogFile functions listed in
 * its header, the trace printing 0x180038E5 and SmartOpenTraceFile 0x18003643, and the 4-byte functions Cause (0x180010F7) and
 * FileName (0x180010FB).
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "engine/bbsupport/CBBMemoryException.hpp"
#include "engine/bbsupport/CBBFileException.hpp"
#include "engine/bbsupport/CBBSupportLogFile.hpp"
#include "engine/bbsupport/BBStackWalk.hpp"
#include "engine/bbsupport/BBSupportHooks.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBSupportFileNames.hpp"
#include "engine/bbsupport/BBSupportEnvironment.hpp"
#include "engine/bbsupport/BBSupportStackTraceGate.hpp"
#include "engine/bbsupport/BBSupportText.hpp"
#include "engine/bbsupport/BBSupportTraceFile.hpp"
#include "engine/bbsupport/BBSupportReport.hpp"
#include "engine/bbsupport/BBSupportSymbolHandler.hpp"
#include "engine/bbsupport/BBSupportStackDump.hpp"

/* ---- the thunks: each keeps the calling convention and the ret N of its original entry ---- */
namespace {

using engine::bbsupport::CBBException;
using engine::bbsupport::CBBFileException;
using engine::bbsupport::CBBMemoryException;
using engine::bbsupport::BBStackWalk;
using engine::bbsupport::CBBSupportLogFile;
using engine::bbsupport::RebuiltBBSupport;

/* 0x18001FCA: BBSupportDllVersion (stdcall, plain ret) */
unsigned CC_STDCALL BBSupportHook_DllVersion() { return RebuiltBBSupport::DllVersion(); }
/* 0x18001FD0: BBSupportDllVersionString (cdecl, plain ret) */
const char *CC_CDECL BBSupportHook_DllVersionString() { return RebuiltBBSupport::DllVersionString(); }
/* 0x1800168C: BBSupportWarningMessageBoxes (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_WarningMessageBoxes(uint8_t value) { RebuiltBBSupport::WarningMessageBoxes(value); }
/* 0x18003A52: BBSupportReserveTraceLevel (stdcall, plain ret) */
unsigned CC_STDCALL BBSupportHook_ReserveTraceLevel() { return RebuiltBBSupport::ReserveTraceLevel(); }
/* 0x18003A7A: BBSupportEnableTraceLevel (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_EnableTraceLevel(unsigned level) { RebuiltBBSupport::EnableTraceLevel(level); }
/* 0x18003AA0: BBSupportDisableTraceLevel (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_DisableTraceLevel(unsigned level) { RebuiltBBSupport::DisableTraceLevel(level); }

/* 0x180016CF: CBBFileException::CBBFileException(int, const char *) (thiscall, ret 8; eax = this) */
CBBFileException *CC_THISCALL BBSupportHook_CBBFileException_Construct(CBBFileException *self, int32_t cause, const char *name)
{
    return self->Construct(static_cast<io::FileExceptionCause>(cause), name);
}
/* 0x18001157: the default-argument closure of the constructor (thiscall, plain ret; eax = this) */
CBBFileException *CC_THISCALL BBSupportHook_CBBFileException_ConstructDefault(CBBFileException *self) { return self->ConstructDefault(); }
/* 0x18001FD6: BBSupportGetModuleTimeDateStamp (stdcall, ret 4) */
unsigned CC_STDCALL BBSupportHook_GetModuleTimeDateStamp(const void *module) { return RebuiltBBSupport::GetModuleTimeDateStamp(module); }
/* 0x18002044: BBSupportIsDevelopmentMachine (stdcall, plain ret, al = bool) */
bool CC_STDCALL BBSupportHook_IsDevelopmentMachine() { return RebuiltBBSupport::IsDevelopmentMachine(); }
/* 0x180020FB: BBSupportDevelopmentMachineId (stdcall, plain ret) */
unsigned CC_STDCALL BBSupportHook_DevelopmentMachineId() { return RebuiltBBSupport::DevelopmentMachineId(); }
/* 0x18002204: BBSupportTraceDumpModules (stdcall, plain ret) */
void CC_STDCALL BBSupportHook_TraceDumpModules() { RebuiltBBSupport::TraceDumpModules(); }
/* 0x18002317: the symbol text of one address (stdcall, ret 8) */
int CC_STDCALL BBSupportHook_FormatFrameSymbol(char *out, unsigned address) { return RebuiltBBSupport::FormatFrameSymbol(out, address); }
/* 0x1800251D: one StackWalk step with its text (cdecl, plain ret) */
int CC_CDECL BBSupportHook_WalkFrame(char *out, void *process, void *thread, void *frame, void *context)
{
    return RebuiltBBSupport::WalkFrame(out, process, thread, frame, context);
}

/* 0x18001000: CBBException::CBBException() (thiscall, plain ret; eax = this) */
CBBException *CC_THISCALL BBSupportHook_CBBException_Construct(CBBException *self) { return self->Construct(); }
/* 0x18001009: CBBException::CBBException(const CBBException &) (thiscall, ret 4; eax = this) */
CBBException *CC_THISCALL BBSupportHook_CBBException_CopyConstruct(CBBException *self, const CBBException *src)
{
    return self->CopyConstruct(src);
}
/* 0x18001014: CBBException::operator= (thiscall, ret 4) */
CBBException *CC_THISCALL BBSupportHook_CBBException_Assign(CBBException *self, const CBBException *src) { return self->Assign(src); }
/* 0x18001698: CBBException::~CBBException() (thiscall, plain ret) */
void CC_THISCALL BBSupportHook_CBBException_Destruct(CBBException *self) { self->Destruct(); }
/* 0x1800169F: CBBException::GetErrorMessage (thiscall, ret 8) */
bool CC_THISCALL BBSupportHook_CBBException_GetErrorMessage(CBBException *self, char *buffer, unsigned size)
{
    return self->GetErrorMessage(buffer, size);
}

/* 0x180016A4: CBBMemoryException::CBBMemoryException() (thiscall, plain ret; eax = this) */
CBBMemoryException *CC_THISCALL BBSupportHook_CBBMemoryException_Construct(CBBMemoryException *self) { return self->Construct(); }
/* 0x18001080: CBBMemoryException::CBBMemoryException(const CBBMemoryException &) (thiscall, ret 4; eax = this) */
CBBMemoryException *CC_THISCALL BBSupportHook_CBBMemoryException_CopyConstruct(CBBMemoryException *self, const CBBMemoryException *src)
{
    return self->CopyConstruct(src);
}
/* 0x1800108B: CBBMemoryException::operator= (thiscall, ret 4) */
CBBMemoryException *CC_THISCALL BBSupportHook_CBBMemoryException_Assign(CBBMemoryException *self, const CBBMemoryException *src)
{
    return self->Assign(src);
}
/* 0x180016AD: CBBMemoryException::~CBBMemoryException() (thiscall, plain ret) */
void CC_THISCALL BBSupportHook_CBBMemoryException_Destruct(CBBMemoryException *self) { self->Destruct(); }

/* 0x180016B8: CBBMemoryException::GetErrorMessage (thiscall, ret 8) */
bool CC_THISCALL BBSupportHook_CBBMemoryException_GetErrorMessage(CBBMemoryException *self, char *buffer, unsigned size)
{
    return self->GetErrorMessage(buffer, size);
}

/* 0x180010FF: CBBFileException::CBBFileException(const CBBFileException &) (thiscall, ret 4; eax = this) */
CBBFileException *CC_THISCALL BBSupportHook_CBBFileException_CopyConstruct(CBBFileException *self, const CBBFileException *src)
{
    return self->CopyConstruct(src);
}
/* 0x18001129: CBBFileException::operator= (thiscall, ret 4) */
CBBFileException *CC_THISCALL BBSupportHook_CBBFileException_Assign(CBBFileException *self, const CBBFileException *src)
{
    return self->Assign(src);
}
/* 0x18001712: CBBFileException::~CBBFileException() body (thiscall, plain ret) */
void CC_THISCALL BBSupportHook_CBBFileException_Destruct(CBBFileException *self) { self->Destruct(); }
/* 0x1800171D: CBBFileException::GetErrorMessage (thiscall, ret 8) */
bool CC_THISCALL BBSupportHook_CBBFileException_GetErrorMessage(CBBFileException *self, char *buffer, unsigned size)
{
    return self->GetErrorMessage(buffer, size);
}

/* 0x180011DA: CBBSupportLogFile copy constructor (thiscall, ret 4; eax = this) */
CBBSupportLogFile *CC_THISCALL BBSupportHook_CBBSupportLogFile_CopyConstruct(CBBSupportLogFile *self, const CBBSupportLogFile *src)
{
    return self->CopyConstruct(src);
}
/* 0x18001210: CBBSupportLogFile::operator= (thiscall, ret 4) */
CBBSupportLogFile *CC_THISCALL BBSupportHook_CBBSupportLogFile_Assign(CBBSupportLogFile *self, const CBBSupportLogFile *src)
{
    return self->Assign(src);
}
/* 0x18001791: CBBSupportLogFile default constructor (thiscall, plain ret; eax = this) */
CBBSupportLogFile *CC_THISCALL BBSupportHook_CBBSupportLogFile_Construct(CBBSupportLogFile *self) { return self->Construct(); }
/* 0x180017BE: CBBSupportLogFile destructor body (thiscall, plain ret) */
void CC_THISCALL BBSupportHook_CBBSupportLogFile_Destruct(CBBSupportLogFile *self) { self->Destruct(); }
/* 0x180017F4: SetName (stdcall, ret 8) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_SetName(CBBSupportLogFile *self, const char *name) { self->SetName(name); }
/* 0x18001A72: Close (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_Close(CBBSupportLogFile *self) { self->Close(); }
/* 0x18001A50: DeleteLogFile (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_DeleteLogFile(CBBSupportLogFile *self) { self->DeleteLogFile(); }
/* 0x1800196B: Flush (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_Flush(CBBSupportLogFile *self) { self->Flush(); }
/* 0x1800194A: EnsureNewLine (cdecl, plain ret) */
void CC_CDECL BBSupportHook_CBBSupportLogFile_EnsureNewLine(CBBSupportLogFile *self) { self->EnsureNewLine(); }
/* 0x180017CB: SetMode (stdcall, ret 8) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_SetMode(CBBSupportLogFile *self, int mode) { self->SetMode(mode); }
/* 0x180018C4: Write (stdcall, ret 8) */
void CC_STDCALL BBSupportHook_CBBSupportLogFile_Write(CBBSupportLogFile *self, const char *str) { self->Write(str); }

/* 0x18002477: BBStackWalk constructor (thiscall, ret 0xC; eax = this) */
BBStackWalk *CC_THISCALL BBSupportHook_BBStackWalk_Construct(BBStackWalk *self, void *process, void *thread, const BBStackWalk::Context *source)
{
    return self->Construct(process, thread, source);
}
/* 0x180024F1: BBStackWalk::Next (thiscall, plain ret) */
char *CC_THISCALL BBSupportHook_BBStackWalk_Next(BBStackWalk *self) { return self->Next(); }

/* 0x18001BCD: CopyBoundedString (stdcall, ret 0xC) */
void CC_STDCALL BBSupportHook_CopyBoundedString(char *dst, const char *src, unsigned size)
{
    RebuiltBBSupport::CopyBoundedString(dst, src, size);
}
/* 0x18001B66: BBMalloc (stdcall, ret 4) */
void *CC_STDCALL BBSupportHook_BBMalloc(unsigned size) { return RebuiltBBSupport::BBMalloc(size); }
/* 0x18001B88: BBFree (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_BBFree(void *p) { RebuiltBBSupport::BBFree(p); }
/* 0x18001B1D: out-of-memory helper, never returns (cdecl) */
void CC_CDECL BBSupportHook_ThrowMemoryError(unsigned size) { RebuiltBBSupport::ThrowMemoryError(size); }
/* 0x18001D7B: IsMemoryErrorModeSet (plain ret, al = bool) */
bool CC_CDECL BBSupportHook_IsMemoryErrorModeSet() { return RebuiltBBSupport::IsMemoryErrorModeSet(); }
/* 0x180021B0: SetErrorHandlingMode (stdcall, ret 4) */
void CC_STDCALL BBSupportHook_SetErrorHandlingMode(int mode) { RebuiltBBSupport::SetErrorHandlingMode(mode); }
/* 0x18003A12: TracePrintF (cdecl, plain ret, varargs) */
void CC_CDECL BBSupportHook_TracePrintF(int level, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    RebuiltBBSupport::TracePrintV(level, fmt, args);
    va_end(args);
}
/* 0x180038B5: GetTraceFilePath (stdcall, ret 8) */
unsigned CC_STDCALL BBSupportHook_GetTraceFilePath(char *dst, unsigned size) { return RebuiltBBSupport::GetTraceFilePath(dst, size); }
/* 0x1800361C: OpenTraceFile (stdcall, ret 8) */
void CC_STDCALL BBSupportHook_OpenTraceFile(const char *first, const char *second)
{
    RebuiltBBSupport::OpenTraceFile(first, second);
}

/* the table of the hooks: the entry, its first 5 bytes, the replacement and the S4REBUILD_SKIP tag */
const engine::DllHook kHooks[] = {
    {0x18001FCA, {0xB8, 0x46, 0x01, 0x00, 0x00}, (void *)BBSupportHook_DllVersion, "BBSupport::BBSupportDllVersion"},
    {0x18001FD0, {0xB8, 0x38, 0x52, 0x00, 0x18}, (void *)BBSupportHook_DllVersionString, "BBSupport::BBSupportDllVersionString"},
    {0x1800168C, {0x8A, 0x44, 0x24, 0x04, 0xA2}, (void *)BBSupportHook_WarningMessageBoxes, "BBSupport::BBSupportWarningMessageBoxes"},
    {0x18003A52, {0x83, 0x3D, 0x88, 0x7D, 0x00}, (void *)BBSupportHook_ReserveTraceLevel, "BBSupport::BBSupportReserveTraceLevel"},
    {0x18003A7A, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)BBSupportHook_EnableTraceLevel, "BBSupport::BBSupportEnableTraceLevel"},
    {0x18003AA0, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)BBSupportHook_DisableTraceLevel, "BBSupport::BBSupportDisableTraceLevel"},
    {0x18002477, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)BBSupportHook_BBStackWalk_Construct, "BBSupport::BBStackWalk::Construct"},
    {0x180024F1, {0x8D, 0x41, 0x08, 0x56, 0x50}, (void *)BBSupportHook_BBStackWalk_Next, "BBSupport::BBStackWalk::Next"},
    {0x180016CF, {0xB8, 0xE0, 0x3F, 0x00, 0x18}, (void *)BBSupportHook_CBBFileException_Construct, "BBSupport::CBBFileException::Construct"},
    {0x18001157, {0x6A, 0x00, 0x6A, 0x00, 0xE8}, (void *)BBSupportHook_CBBFileException_ConstructDefault, "BBSupport::CBBFileException::ConstructDefault"},
    {0x18001FD6, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)BBSupportHook_GetModuleTimeDateStamp, "BBSupport::BBSupportGetModuleTimeDateStamp"},
    {0x18002044, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)BBSupportHook_IsDevelopmentMachine, "BBSupport::BBSupportIsDevelopmentMachine"},
    {0x180020FB, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)BBSupportHook_DevelopmentMachineId, "BBSupport::BBSupportDevelopmentMachineId"},
    {0x18002204, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, (void *)BBSupportHook_TraceDumpModules, "BBSupport::BBSupportTraceDumpModules"},
    {0x18002317, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)BBSupportHook_FormatFrameSymbol, "BBSupport::FormatFrameSymbol"},
    {0x1800251D, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)BBSupportHook_WalkFrame, "BBSupport::WalkFrame"},
    {0x18001000, {0x8B, 0xC1, 0xC7, 0x00, 0xD0}, (void *)BBSupportHook_CBBException_Construct, "BBSupport::CBBException::Construct"},
    {0x18001009, {0x8B, 0xC1, 0xC7, 0x00, 0xD0}, (void *)BBSupportHook_CBBException_CopyConstruct, "BBSupport::CBBException::CopyConstruct"},
    {0x18001014, {0x8B, 0xC1, 0xC2, 0x04, 0x00}, (void *)BBSupportHook_CBBException_Assign, "BBSupport::CBBException::operator="},
    {0x18001698, {0xC7, 0x01, 0xD0, 0x51, 0x00}, (void *)BBSupportHook_CBBException_Destruct, "BBSupport::CBBException::Destruct"},
    {0x1800169F, {0x32, 0xC0, 0xC2, 0x08, 0x00}, (void *)BBSupportHook_CBBException_GetErrorMessage, "BBSupport::CBBException::GetErrorMessage"},
    {0x180016A4, {0x8B, 0xC1, 0xC7, 0x00, 0xDC}, (void *)BBSupportHook_CBBMemoryException_Construct, "BBSupport::CBBMemoryException::Construct"},
    {0x18001080, {0x8B, 0xC1, 0xC7, 0x00, 0xDC}, (void *)BBSupportHook_CBBMemoryException_CopyConstruct, "BBSupport::CBBMemoryException::CopyConstruct"},
    {0x1800108B, {0x8B, 0xC1, 0xC2, 0x04, 0x00}, (void *)BBSupportHook_CBBMemoryException_Assign, "BBSupport::CBBMemoryException::operator="},
    {0x180016AD, {0xC7, 0x01, 0xDC, 0x51, 0x00}, (void *)BBSupportHook_CBBMemoryException_Destruct, "BBSupport::CBBMemoryException::Destruct"},
    {0x180010FF, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)BBSupportHook_CBBFileException_CopyConstruct, "BBSupport::CBBFileException::CopyConstruct"},
    {0x18001129, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)BBSupportHook_CBBFileException_Assign, "BBSupport::CBBFileException::operator="},
    {0x18001712, {0xC7, 0x01, 0xE8, 0x51, 0x00}, (void *)BBSupportHook_CBBFileException_Destruct, "BBSupport::CBBFileException::Destruct"},
    {0x1800171D, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, (void *)BBSupportHook_CBBFileException_GetErrorMessage, "BBSupport::CBBFileException::GetErrorMessage"},
    {0x180016B8, {0xFF, 0x74, 0x24, 0x08, 0x68}, (void *)BBSupportHook_CBBMemoryException_GetErrorMessage, "BBSupport::CBBMemoryException::GetErrorMessage"},
    {0x180011DA, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)BBSupportHook_CBBSupportLogFile_CopyConstruct, "BBSupport::CBBSupportLogFile::CopyConstruct"},
    {0x18001210, {0x8B, 0xC1, 0x56, 0x8B, 0x4C}, (void *)BBSupportHook_CBBSupportLogFile_Assign, "BBSupport::CBBSupportLogFile::operator="},
    {0x180017CB, {0x8B, 0x4C, 0x24, 0x04, 0x83}, (void *)BBSupportHook_CBBSupportLogFile_SetMode, "BBSupport::CBBSupportLogFile::SetMode"},
    {0x18001791, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)BBSupportHook_CBBSupportLogFile_Construct, "BBSupport::CBBSupportLogFile::Construct"},
    {0x180017BE, {0x51, 0xC7, 0x01, 0xF4, 0x51}, (void *)BBSupportHook_CBBSupportLogFile_Destruct, "BBSupport::CBBSupportLogFile::Destruct"},
    {0x180017F4, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)BBSupportHook_CBBSupportLogFile_SetName, "BBSupport::CBBSupportLogFile::SetName"},
    {0x18001A72, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)BBSupportHook_CBBSupportLogFile_Close, "BBSupport::CBBSupportLogFile::Close"},
    {0x18001A50, {0x56, 0xFF, 0x15, 0x14, 0x50}, (void *)BBSupportHook_CBBSupportLogFile_DeleteLogFile, "BBSupport::CBBSupportLogFile::DeleteLogFile"},
    {0x1800196B, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)BBSupportHook_CBBSupportLogFile_Flush, "BBSupport::CBBSupportLogFile::Flush"},
    {0x1800194A, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)BBSupportHook_CBBSupportLogFile_EnsureNewLine, "BBSupport::CBBSupportLogFile::EnsureNewLine"},
    {0x180018C4, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)BBSupportHook_CBBSupportLogFile_Write, "BBSupport::CBBSupportLogFile::Write"},
    {0x18001BCD, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)BBSupportHook_CopyBoundedString, "BBSupport::CopyBoundedString"},
    {0x18001B66, {0x56, 0xFF, 0x74, 0x24, 0x08}, (void *)BBSupportHook_BBMalloc, "BBSupport::BBMalloc"},
    {0x18001B88, {0x83, 0x7C, 0x24, 0x04, 0x00}, (void *)BBSupportHook_BBFree, "BBSupport::BBFree"},
    {0x18001B1D, {0x55, 0x8B, 0xEC, 0xE8, 0x28}, (void *)BBSupportHook_ThrowMemoryError, "BBSupport::ThrowMemoryError"},
    {0x18001D7B, {0x83, 0x3D, 0x34, 0x7B, 0x00}, (void *)BBSupportHook_IsMemoryErrorModeSet, "BBSupport::IsMemoryErrorModeSet"},
    {0x180021B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)BBSupportHook_SetErrorHandlingMode, "BBSupport::SetErrorHandlingMode"},
    {0x18003A12, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, (void *)BBSupportHook_TracePrintF, "BBSupport::TracePrintF"},
    {0x180038B5, {0xA1, 0x88, 0x7D, 0x00, 0x18}, (void *)BBSupportHook_GetTraceFilePath, "BBSupport::GetTraceFilePath"},
    {0x1800361C, {0x6A, 0xFF, 0xE8, 0x8D, 0xEB}, (void *)BBSupportHook_OpenTraceFile, "BBSupport::OpenTraceFile"},
    {0x180011CB, {0x8B, 0x4C, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_HasHandle), "BBSupport::CBBSupportLogFile::HasHandle (0x180011CB)"},
    {0x180012E9, {0x55, 0x8B, 0xEC, 0xB8, 0x04}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportReport_ReportLine), "BBSupport::BBSupportReport::ReportLine (0x180012E9)"},
    {0x18001637, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportReport_ReportFormatted), "BBSupport::BBSupportReport::ReportFormatted (0x18001637)"},
    {0x18001C18, {0x53, 0x57, 0x8B, 0x7C, 0x24}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportFileNames_FileNamePart), "BBSupport::BBSupportFileNames::FileNamePart (0x18001C18)"},
    {0x18001C63, {0x55, 0x8B, 0xEC, 0x56, 0x8B}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportFileNames_ModuleDirectory), "BBSupport::BBSupportFileNames::ModuleDirectory (0x18001C63)"},
    {0x18001CBF, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportFileNames_ModuleBaseName), "BBSupport::BBSupportFileNames::ModuleBaseName (0x18001CBF)"},
    {0x18001D41, {0x53, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportFileNames_IsExistingDirectory), "BBSupport::BBSupportFileNames::IsExistingDirectory (0x18001D41)"},
    {0x18001DA2, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportEnvironment_WindowCoversScreen), "BBSupport::BBSupportEnvironment::WindowCoversScreen (0x18001DA2)"},
    {0x18001E04, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportEnvironment_DeveloperFlags), "BBSupport::BBSupportEnvironment::DeveloperFlags (0x18001E04)"},
    {0x18001EDF, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportEnvironment_SupportFlags), "BBSupport::BBSupportEnvironment::SupportFlags (0x18001EDF)"},
    {0x18001F5C, {0x56, 0x57, 0xFF, 0x74, 0x24}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportEnvironment_CopyTextToClipboard), "BBSupport::BBSupportEnvironment::CopyTextToClipboard (0x18001F5C)"},
    {0x180022FB, {0x33, 0xC0, 0x39, 0x05, 0x44}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportStackTraceGate_IsEnabled), "BBSupport::BBSupportStackTraceGate::IsEnabled (0x180022FB)"},
    {0x18002307, {0x33, 0xC0, 0x39, 0x05, 0x44}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportStackTraceGate_ProcessIfEnabled), "BBSupport::BBSupportStackTraceGate::ProcessIfEnabled (0x18002307)"},
    {0x18002613, {0x83, 0x3D, 0x3C, 0x7B, 0x00}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportSymbolHandler_LoadDbgHelpLibrary), "BBSupport::BBSupportSymbolHandler::LoadDbgHelpLibrary (0x18002613)"},
    {0x180026A9, {0xA1, 0x40, 0x7B, 0x00, 0x18}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportSymbolHandler_ResolveProcedures), "BBSupport::BBSupportSymbolHandler::ResolveProcedures (0x180026A9)"},
    {0x180027AD, {0x55, 0x8B, 0xEC, 0xB8, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportSymbolHandler_InitializeSymbols), "BBSupport::BBSupportSymbolHandler::InitializeSymbols (0x180027AD)"},
    {0x1800296C, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportStackDump_DumpCurrentThreadStack), "BBSupport::BBSupportStackDump::DumpCurrentThreadStack (0x1800296C)"},
    {0x180035E9, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportTraceFile_CloseTraceFile), "BBSupport::BBSupportTraceFile::CloseTraceFile (0x180035E9)"},
    {0x18003872, {0x8B, 0x54, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportText_ParseThreeDigitNumber), "BBSupport::BBSupportText::ParseThreeDigitNumber (0x18003872)"},
    {0x18001019, {0x56, 0x8B, 0xF1, 0xE8, 0x77}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBException_ScalarDeletingDestructor), "BBSupport::CBBException::ScalarDeletingDestructor (0x18001019)"},
    {0x18001035, {0x53, 0x8A, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBException_VectorDeletingDestructor), "BBSupport::CBBException::VectorDeletingDestructor (0x18001035)"},
    {0x18001090, {0x56, 0x8B, 0xF1, 0xE8, 0x15}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBMemoryException_ScalarDeletingDestructor), "BBSupport::CBBMemoryException::ScalarDeletingDestructor (0x18001090)"},
    {0x180010AC, {0x53, 0x8A, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBMemoryException_VectorDeletingDestructor), "BBSupport::CBBMemoryException::VectorDeletingDestructor (0x180010AC)"},
    {0x1800117D, {0x53, 0x8A, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBFileException_VectorDeletingDestructor), "BBSupport::CBBFileException::VectorDeletingDestructor (0x1800117D)"},
    {0x1800126E, {0x53, 0x8A, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_VectorDeletingDestructor), "BBSupport::CBBSupportLogFile::VectorDeletingDestructor (0x1800126E)"},
    {0x180012BC, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_OpenIfNecessary), "BBSupport::CBBSupportLogFile::OpenIfNecessary (0x180012BC)"},
    {0x18001832, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_SetFileModeAndPath), "BBSupport::CBBSupportLogFile::SetFileModeAndPath (0x18001832)"},
    {0x1800186B, {0x55, 0x8B, 0xEC, 0x33, 0xC0}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_WriteBytes), "BBSupport::CBBSupportLogFile::WriteBytes (0x1800186B)"},
    {0x180018EA, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_PrintF), "BBSupport::CBBSupportLogFile::PrintF (0x180018EA)"},
    {0x18001161, {0x56, 0x8B, 0xF1, 0xE8, 0xA9}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBFileException_ScalarDeletingDestructor), "BBSupport::CBBFileException::ScalarDeletingDestructor (0x18001161)"},
    {0x18001252, {0x56, 0x8B, 0xF1, 0xE8, 0x64}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_ScalarDeletingDestructor), "BBSupport::CBBSupportLogFile::ScalarDeletingDestructor (0x18001252)"},
    {0x180035A9, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportTraceFile_OpenTraceFile), "BBSupport::BBSupportTraceFile::OpenTraceFile (0x180035A9)"},
    {0x18002A1B, {0x55, 0x8B, 0xEC, 0xB8, 0x48}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportStackDump_ThreadStackDumpProcedure), "BBSupport::BBSupportStackDump::ThreadStackDumpProcedure (0x18002A1B)"},
    {0x18001994, {0x53, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_Open), "BBSupport::CBBSupportLogFile::Open (0x18001994)"},
    {0x18001AAE, {0x55, 0x8B, 0xEC, 0x8B, 0x4D}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_GetFilePath), "BBSupport::CBBSupportLogFile::GetFilePath (0x18001AAE)"},
    {0x18001AED, {0x6A, 0x00, 0xFF, 0x15, 0x18}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupport_ActivateNewHandler), "BBSupport::ActivateNewHandler (0x18001AED)"},
    {0x18001B4D, {0xA1, 0x2C, 0x7B, 0x00, 0x18}, reinterpret_cast<void *>(engine::bbsupport::S4R_RebuiltBBSupport_ReleaseMemoryErrorBuffer), "BBSupport::ReleaseMemoryErrorBuffer (0x18001B4D)"},
    {0x180025E3, {0x83, 0x3D, 0x3C, 0x7B, 0x00}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupport_LoadDbgHelpDll), "BBSupport::LoadDbgHelpDll (0x180025E3)"},
    {0x18003392, {0x6A, 0xFF, 0xE8, 0x17, 0xEE}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupport_ActivateUnhandledExceptionFilter), "BBSupport::ActivateUnhandledExceptionFilter (0x18003392)"},
    {0x180033A5, {0x6A, 0xFF, 0xE8, 0x04, 0xEE}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupport_ActivateSETranslator), "BBSupport::ActivateSETranslator (0x180033A5)"},
    {0x18003534, {0x8B, 0x44, 0x24, 0x08, 0x85}, reinterpret_cast<void *>(engine::bbsupport::S4R_CBBSupportLogFile_SetFilePath), "BBSupport::CBBSupportLogFile::SetFilePath (0x18003534)"},
    {0x18003555, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(engine::bbsupport::S4R_BBSupportTraceFile_WriteTimeStamp), "BBSupport::BBSupportTraceFile::WriteTimeStamp (0x18003555)"},
};

} /* namespace */

namespace engine {
namespace bbsupport {

void S4R_InstallBBSupportHooks()
{
    engine::InstallDllHooks("BB_Support.dll", 0x18000000, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace bbsupport */
} /* namespace engine */
