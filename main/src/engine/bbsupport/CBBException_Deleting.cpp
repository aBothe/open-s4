/*
 * CBBException_Deleting.cpp - the deleting destructors of CBBException (BB_Support.dll). See CBBException.hpp.
 * The vector form is the MSVC6 one: the element count is the cookie at this - 4, the element destructor is passed to the runtime's
 * vector destructor iterator (0x18003C60) by its address, and operator delete (0x18003C5A) frees the base.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBException.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18001698: the body of CBBException::~CBBException, the element destructor of the vector form */
inline void CC_THISCALL DestructElement(void *element)
{
    reinterpret_cast<CBBException *>(element)->Destruct();
}

} /* namespace */

/* 0x18001019 (thiscall, one argument, ret 4; eax = this): mov esi, ecx; call Destruct; when bit 0 of the flags is set, operator delete */
CBBException *CBBException::ScalarDeletingDestructor(unsigned flags)
{
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* 0x18001035 (thiscall, one argument, ret 4): with bit 1 the array of elements of size 4 is destroyed from the count at this - 4, and
   the base is freed when bit 0 is set (eax = the base); without bit 1 it is the scalar form */
CBBException *CBBException::VectorDeletingDestructor(unsigned flags)
{
    if ((flags & 2u) != 0) {
        uint8_t *base = reinterpret_cast<uint8_t *>(this) - 4;
        unsigned count = *reinterpret_cast<unsigned *>(base);
        BB_vector_destructor_iterator(this, 4u, count, DestructElement);
        if ((flags & 1u) != 0) {
            BB_operator_delete(base);
        }
        return reinterpret_cast<CBBException *>(base);
    }
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunks: keep the thiscall convention and the ret 4 of their original entries */
CBBException *CC_THISCALL S4R_CBBException_ScalarDeletingDestructor(CBBException *self, unsigned flags)
{
    return self->ScalarDeletingDestructor(flags);
}

CBBException *CC_THISCALL S4R_CBBException_VectorDeletingDestructor(CBBException *self, unsigned flags)
{
    return self->VectorDeletingDestructor(flags);
}

} /* namespace bbsupport */
} /* namespace engine */
