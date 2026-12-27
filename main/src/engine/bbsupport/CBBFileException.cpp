/*
 * CBBFileException.cpp - bodies of the rebuilt CBBFileException members (BB_Support.dll). See CBBFileException.hpp.
 */
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBFileException.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"
#include "UnwindGuard.hpp"

namespace engine {
namespace bbsupport {

namespace {
const uintptr_t kVtable = 0x180051E8u;
const uintptr_t kBaseVtable = 0x180051D0u;
const uintptr_t kFormatFileNotFound = 0x1800720Cu;   /* "File \"%s\" not found!" */
const uintptr_t kFormatReadError = 0x18007224u;      /* "Error reading file \"%s\"!" */
const uintptr_t kFormatGeneric = 0x18007240u;        /* "An file error occurred (\"%s\")!" */
} /* namespace */

/* 0x180016CF (ret 8): the original stores the cause at +4, sets the vtable to 0x180051E8 and copies the name into +8 with
   CopyBoundedString (0x110 bytes). Its unwind action (FuncInfo 0x18005558, state 0) calls CBBException::Destruct on this when a
   throw leaves the body. The body is msvc6::UnwindGuard; eax returns this. */
CBBFileException *CBBFileException::Construct(io::FileExceptionCause cause_value, const char *name)
{
    msvc6::UnwindGuard onThrow([&] { CBBException::Destruct(); });
    cause = cause_value;
    vtable = reinterpret_cast<void *>(kVtable);
    RebuiltBBSupport::CopyBoundedString(fileName, name, 0x110);
    onThrow.Dismiss();
    return this;
}

/* 0x18001157: push 0; push 0; call 0x180016CF; ret (plain ret, the callee pops the two arguments) */
CBBFileException *CBBFileException::ConstructDefault()
{
    return Construct(io::FileExceptionCause::None, nullptr);
}

/* 0x18001129: cause = src->cause; the 0x110 bytes at src+8 are copied to +8 one by one; ret 4 (eax = this, unchanged) */
CBBFileException *CBBFileException::Assign(const CBBFileException *src)
{
    cause = src->cause;
    char *dst = fileName;
    const char *from = src->fileName;
    for (unsigned i = 0; i < 0x110; ++i) {
        dst[i] = from[i];
    }
    return this;
}

/* 0x180010FF: vtable = 0x180051D0; cause = src->cause; copy 0x44 dwords from src+8 to +8; vtable = 0x180051E8; ret 4 (eax = this) */
CBBFileException *CBBFileException::CopyConstruct(const CBBFileException *src)
{
    vtable = reinterpret_cast<void *>(kBaseVtable);
    cause = src->cause;
    unsigned *dst = reinterpret_cast<unsigned *>(fileName);
    const unsigned *from = reinterpret_cast<const unsigned *>(src->fileName);
    for (unsigned i = 0; i < 0x44; ++i) {
        dst[i] = from[i];
    }
    vtable = reinterpret_cast<void *>(kVtable);
    return this;
}

/* 0x18001712: mov [ecx], 0x180051E8; jmp 0x18001698 (CBBException::Destruct) */
void CBBFileException::Destruct()
{
    vtable = reinterpret_cast<void *>(kVtable);
    CBBException::Destruct();
    S4R_NO_TAIL_JUMP();
}

/* 0x1800171D: the message for the cause, copied to the caller's buffer; returns true */
bool CBBFileException::GetErrorMessage(char *buffer, unsigned size)
{
    char message[0x408];
    BB_memset(message, 0, sizeof message);
    const char *format = reinterpret_cast<const char *>(kFormatGeneric);
    if (cause == io::FileExceptionCause::NotFound) {
        format = reinterpret_cast<const char *>(kFormatFileNotFound);
    } else if (cause == io::FileExceptionCause::ReadError) {
        format = reinterpret_cast<const char *>(kFormatReadError);
    }
    engine::winapi::user32::wsprintfA(message, format, fileName);
    RebuiltBBSupport::CopyBoundedString(buffer, message, size);
    return true;
}

} /* namespace bbsupport */
} /* namespace engine */
