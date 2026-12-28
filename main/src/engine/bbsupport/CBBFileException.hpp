/*
 * CBBFileException.hpp - engine::bbsupport::CBBFileException (BB_Support.dll, image base 0x18000000). Derives from CBBException.
 * Vtable 0x180051E8. Size 0x118: the vtable, the cause (+4) and the file name buffer (+8, 0x110 bytes).
 * The constructor taking (cause, name) at 0x180016CF (Construct) and its wrapper 0x18001157 (ConstructDefault) are rebuilt.
 */
#ifndef S4R_ENGINE_BBSUPPORT_CBBFILEEXCEPTION_HPP
#define S4R_ENGINE_BBSUPPORT_CBBFILEEXCEPTION_HPP

#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"
#include "io/FileExceptionCause.hpp"

namespace engine {
namespace bbsupport {

class CBBFileException : public CBBException {
public:
    /* 0x180016CF (thiscall, ret 8; eax = this): the constructor (cause, name). The body is guarded by an unwind action: when it
       is left by a throw, the base part is destroyed (CBBException::Destruct, the vtable back to 0x180051D0). The original's frame
       is an __EH_prolog frame with FuncInfo 0x18005558; it has no try block and no catch. */
    CBBFileException *Construct(io::FileExceptionCause cause_value, const char *name);
    /* 0x18001157 (thiscall, plain ret; eax = this): the constructor with (0, null), as the compiler's closure calls it */
    CBBFileException *ConstructDefault();
    /* 0x18001129 (thiscall, ret 4): operator=, copies the cause and the file name; the vtable is not changed; returns this */
    CBBFileException *Assign(const CBBFileException *src);
    /* 0x180010FF (thiscall, ret 4): copy constructor, sets the base vtable, copies the cause and the name, then sets its own vtable;
       returns this in eax */
    CBBFileException *CopyConstruct(const CBBFileException *src);
    /* 0x18001712 (thiscall, plain ret): sets the vtable to 0x180051E8, then CBBException::Destruct (0x18001698) */
    void Destruct();
    /* 0x1800117D (thiscall, one argument: the flags, ret 4; eax = this or the array base): vector deleting destructor (bit 1 array,
       element size 0x118) */
    /* 0x18001161 (thiscall, one argument: the flags; ret 4): Destruct, then operator delete (eax = this) when bit 0 is set */
    CBBFileException *ScalarDeletingDestructor(unsigned flags);
    CBBFileException *VectorDeletingDestructor(unsigned flags);
    /* 0x1800171D (thiscall, ret 8; virtual GetErrorMessage(char *, unsigned)): formats the message of the cause into a 0x408 byte
       stack buffer with wsprintfA and copies it to the caller's buffer through CopyBoundedString; returns true */
    bool GetErrorMessage(char *buffer, unsigned size);
    /* 0x18001157 is not rebuilt (see the header); Cause (0x180010F7) and FileName (0x180010FB) are 4 bytes long and are not hooked */
    unsigned Cause() const { return static_cast<unsigned>(cause); }
    const char *FileName() const { return fileName; }

    io::FileExceptionCause cause; /* +0x04 */
    char fileName[0x110]; /* +0x08: the file name, copied with CopyBoundedString */
};

static_assert(offsetof(CBBFileException, cause) == 0x04, "CBBFileException::cause");
static_assert(offsetof(CBBFileException, fileName) == 0x08, "CBBFileException::fileName");
static_assert(sizeof(CBBFileException) == 0x118, "CBBFileException size");

/* the hook thunk of the vector deleting destructor: thiscall, one argument, ret 4, eax = this (or the array base) */
CBBFileException *CC_THISCALL S4R_CBBFileException_ScalarDeletingDestructor(CBBFileException *self, unsigned flags);
CBBFileException *CC_THISCALL S4R_CBBFileException_VectorDeletingDestructor(CBBFileException *self, unsigned flags);

} /* namespace bbsupport */
} /* namespace engine */

#endif
