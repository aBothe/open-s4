/*
 * CBBSupportLogFile_Deleting.cpp - the vector deleting destructor of CBBSupportLogFile (BB_Support.dll, 0x1800126E; vtable slot 0).
 * See CBBSupportLogFile.hpp. Elements are 0x128 bytes; the element destructor is the body of CBBSupportLogFile::~CBBSupportLogFile
 * (0x180017BE, Destruct).
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBSupportLogFile.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x180017BE: the body of CBBSupportLogFile::~CBBSupportLogFile, the element destructor of the vector form */
inline void CC_THISCALL DestructElement(void *element)
{
    reinterpret_cast<CBBSupportLogFile *>(element)->Destruct();
}

} /* namespace */

/* 0x18001252 (thiscall, one argument, ret 4): Destruct, then operator delete (eax = this) when bit 0 is set */
CBBSupportLogFile *CBBSupportLogFile::ScalarDeletingDestructor(unsigned flags)
{
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunk of the scalar form: keeps the thiscall convention and the ret 4 of its original entry */
CBBSupportLogFile *CC_THISCALL S4R_CBBSupportLogFile_ScalarDeletingDestructor(CBBSupportLogFile *self, unsigned flags)
{
    return self->ScalarDeletingDestructor(flags);
}

/* 0x1800126E (thiscall, one argument, ret 4): with bit 1 the array of 0x128-byte elements is destroyed and its base freed when bit 0 is
   set (eax = the base); without bit 1 Destruct and, for bit 0, operator delete (eax = this) */
CBBSupportLogFile *CBBSupportLogFile::VectorDeletingDestructor(unsigned flags)
{
    if ((flags & 2u) != 0) {
        uint8_t *base = reinterpret_cast<uint8_t *>(this) - 4;
        unsigned count = *reinterpret_cast<unsigned *>(base);
        BB_vector_destructor_iterator(this, 0x128u, count, DestructElement);
        if ((flags & 1u) != 0) {
            BB_operator_delete(base);
        }
        return reinterpret_cast<CBBSupportLogFile *>(base);
    }
    Destruct();
    if ((flags & 1u) != 0) {
        BB_operator_delete(this);
    }
    return this;
}

/* the hook thunk: keeps the thiscall convention and the ret 4 of its original entry */
CBBSupportLogFile *CC_THISCALL S4R_CBBSupportLogFile_VectorDeletingDestructor(CBBSupportLogFile *self, unsigned flags)
{
    return self->VectorDeletingDestructor(flags);
}

} /* namespace bbsupport */
} /* namespace engine */
