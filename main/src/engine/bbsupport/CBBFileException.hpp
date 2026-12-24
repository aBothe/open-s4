/*
 * CBBFileException.hpp - engine::bbsupport::CBBFileException (BB_Support.dll, image base 0x18000000). Derives from CBBException.
 * Vtable 0x180051E8. Size 0x118: the vtable, the cause (+4) and the file name buffer (+8, 0x110 bytes).
 * The constructor taking (cause, name) at 0x180016CF installs an SEH frame and is not rebuilt; neither is the wrapper 0x18001157.
 */
#ifndef S4R_ENGINE_BBSUPPORT_CBBFILEEXCEPTION_HPP
#define S4R_ENGINE_BBSUPPORT_CBBFILEEXCEPTION_HPP

#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"

namespace engine {
namespace bbsupport {

class CBBFileException : public CBBException {
public:
    /* 0x18001129 (thiscall, ret 4): operator=, copies the cause and the file name; the vtable is not changed; returns this */
    CBBFileException *Assign(const CBBFileException *src);
    /* 0x180010FF (thiscall, ret 4): copy constructor, sets the base vtable, copies the cause and the name, then sets its own vtable;
       returns this in eax */
    CBBFileException *CopyConstruct(const CBBFileException *src);
    /* 0x18001712 (thiscall, plain ret): sets the vtable to 0x180051E8, then CBBException::Destruct (0x18001698) */
    void Destruct();
    /* 0x1800171D (thiscall, ret 8; virtual GetErrorMessage(char *, unsigned)): formats the message of the cause into a 0x408 byte
       stack buffer with wsprintfA and copies it to the caller's buffer through CopyBoundedString; returns true */
    bool GetErrorMessage(char *buffer, unsigned size);
    /* 0x18001157 is not rebuilt (see the header); Cause (0x180010F7) and FileName (0x180010FB) are 4 bytes long and are not hooked */
    unsigned Cause() const { return static_cast<unsigned>(cause); }
    const char *FileName() const { return fileName; }

    int32_t cause;      /* +0x04: 1, 2 or 3 selects the message format, others use the generic one */
    char fileName[0x110]; /* +0x08: the file name, copied with CopyBoundedString */
};

static_assert(offsetof(CBBFileException, cause) == 0x04, "CBBFileException::cause");
static_assert(offsetof(CBBFileException, fileName) == 0x08, "CBBFileException::fileName");
static_assert(sizeof(CBBFileException) == 0x118, "CBBFileException size");

} /* namespace bbsupport */
} /* namespace engine */

#endif
