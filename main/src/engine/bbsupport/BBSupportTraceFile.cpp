/*
 * BBSupportTraceFile.cpp - body of engine::bbsupport::BBSupportTraceFile::CloseTraceFile (BB_Support.dll, 0x180035E9).
 * See BBSupportTraceFile.hpp.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportTraceFile.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007AA4: the closing line of the trace file */
inline const char *ClosingLine() { return reinterpret_cast<const char *>(0x18007AA4u); }
/* 0x18007A8C: " Trace file opened.\r\n" */
inline const char *OpeningLine() { return reinterpret_cast<const char *>(0x18007A8Cu); }

} /* namespace */

/* 0x180035E9: mov esi, [esp+8]; cmp [esi+0x10], 0; je; vtable slots 0x1C (cdecl, one argument), 0x34, 0x14 (with the closing line),
   0x20; then CBBSupportLogFile::Close(esi) */
void BBSupportTraceFile::CloseTraceFile(CBBSupportLogFile *traceFile)
{
    if (traceFile->handle != nullptr) {
        void **table = *reinterpret_cast<void ***>(traceFile);
        reinterpret_cast<void(CC_CDECL *)(CBBSupportLogFile *)>(table[7])(traceFile);
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(table[13])(traceFile);
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, const char *)>(table[5])(traceFile, ClosingLine());
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(table[8])(traceFile);
    }
    traceFile->Close();
}

/* 0x180035A9 (stdcall, one argument, ret 4): the object's handle is 0 when the file is not open yet; Open is then called, and when
   the handle is set afterwards the trace lines are written through the vtable, as CloseTraceFile does */
void BBSupportTraceFile::OpenTraceFile(CBBSupportLogFile *traceFile)
{
    if (traceFile->handle == nullptr) {
        traceFile->Open();
        if (traceFile->handle != nullptr) {
            void **table = *reinterpret_cast<void ***>(traceFile);
            reinterpret_cast<void(CC_CDECL *)(CBBSupportLogFile *)>(table[7])(traceFile);
            reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(table[13])(traceFile);
            reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, const char *)>(table[5])(traceFile, OpeningLine());
            reinterpret_cast<void(CC_CDECL *)(CBBSupportLogFile *)>(table[7])(traceFile);
            reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(table[8])(traceFile);
        }
    }
}

/* ---- hook thunk ---- */

void CC_STDCALL S4R_BBSupportTraceFile_OpenTraceFile(CBBSupportLogFile *traceFile)
{
    BBSupportTraceFile::OpenTraceFile(traceFile);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_BBSupportTraceFile_CloseTraceFile(CBBSupportLogFile *traceFile)
{
    BBSupportTraceFile::CloseTraceFile(traceFile);
    S4R_NO_TAIL_JUMP();
}

} /* namespace bbsupport */
} /* namespace engine */
