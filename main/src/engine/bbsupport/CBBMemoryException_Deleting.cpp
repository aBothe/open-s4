/*
 * CBBMemoryException_Deleting.cpp - the deleting destructors of CBBMemoryException (BB_Support.dll). See CBBMemoryException.hpp.
 * The vector form works as in CBBException_Deleting.cpp: element size 4, the count at this - 4.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBMemoryException.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x180016AD: the body of CBBMemoryException::~CBBMemoryException, the element destructor of the vector form */
inline void CC_THISCALL DestructElement(void *element)
{
    reinterpret_cast<CBBMemoryException *>(element)->Destruct();
}

} /* namespace */

/* 0x18001090 (thiscall, one argument, ret 4; eax = this): Destruct, then operator delete when bit 0 of the flags is set */
CBBMemoryException *CBBMemoryException::ScalarDeletingDestructor(unsigned flags)
{
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* 0x180010AC (thiscall, one argument, ret 4): the vector form with bit 1 (elements of size 4, count at this - 4), else the scalar form */
CBBMemoryException *CBBMemoryException::VectorDeletingDestructor(unsigned flags)
{
    if ((flags & 2u) != 0) {
        uint8_t *base = reinterpret_cast<uint8_t *>(this) - 4;
        unsigned count = *reinterpret_cast<unsigned *>(base);
        BB_vector_destructor_iterator(this, 4u, count, DestructElement);
        if ((flags & 1u) != 0) {
            BB_operator_delete(base);
        }
        return reinterpret_cast<CBBMemoryException *>(base);
    }
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunks: keep the thiscall convention and the ret 4 of their original entries */
CBBMemoryException *CC_THISCALL S4R_CBBMemoryException_ScalarDeletingDestructor(CBBMemoryException *self, unsigned flags)
{
    return self->ScalarDeletingDestructor(flags);
}

CBBMemoryException *CC_THISCALL S4R_CBBMemoryException_VectorDeletingDestructor(CBBMemoryException *self, unsigned flags)
{
    return self->VectorDeletingDestructor(flags);
}

} /* namespace bbsupport */
} /* namespace engine */
