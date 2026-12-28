/*
 * CBBFileException_Deleting.cpp - the vector deleting destructor of CBBFileException (BB_Support.dll, 0x1800117D). See
 * CBBFileException.hpp. Elements are 0x118 bytes; the count is the cookie at this - 4; the element destructor is the body of
 * CBBFileException::~CBBFileException (0x18001712) and the scalar path calls Destruct.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBFileException.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18001712: the body of CBBFileException::~CBBFileException, the element destructor of the vector form */
inline void CC_THISCALL DestructElement(void *element)
{
    reinterpret_cast<CBBFileException *>(element)->Destruct();
}

} /* namespace */

/* 0x18001161 (thiscall, one argument, ret 4): Destruct, then operator delete (eax = this) when bit 0 is set */
CBBFileException *CBBFileException::ScalarDeletingDestructor(unsigned flags)
{
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunk of the scalar form: keeps the thiscall convention and the ret 4 of its original entry */
CBBFileException *CC_THISCALL S4R_CBBFileException_ScalarDeletingDestructor(CBBFileException *self, unsigned flags)
{
    return self->ScalarDeletingDestructor(flags);
}

/* 0x1800117D (thiscall, one argument, ret 4): with bit 1 the array of 0x118-byte elements is destroyed and its base freed when bit 0 is
   set (eax = the base); without bit 1 Destruct and, for bit 0, operator delete (eax = this) */
CBBFileException *CBBFileException::VectorDeletingDestructor(unsigned flags)
{
    if ((flags & 2u) != 0) {
        uint8_t *base = reinterpret_cast<uint8_t *>(this) - 4;
        unsigned count = *reinterpret_cast<unsigned *>(base);
        BB_vector_destructor_iterator(this, 0x118u, count, DestructElement);
        if ((flags & 1u) != 0) {
            BB_operator_delete(base);
        }
        return reinterpret_cast<CBBFileException *>(base);
    }
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunk: keeps the thiscall convention and the ret 4 of its original entry */
CBBFileException *CC_THISCALL S4R_CBBFileException_VectorDeletingDestructor(CBBFileException *self, unsigned flags)
{
    return self->VectorDeletingDestructor(flags);
}

} /* namespace bbsupport */
} /* namespace engine */
