/*
 * CBBMemoryException.hpp - engine::bbsupport::CBBMemoryException (BB_Support.dll). Derives from CBBException (size 4).
 * Vtable 0x180051DC. GetErrorMessage (0x180016B8) copies the fixed message through CopyBoundedString.
 */
#ifndef S4R_ENGINE_BBSUPPORT_CBBMEMORYEXCEPTION_HPP
#define S4R_ENGINE_BBSUPPORT_CBBMEMORYEXCEPTION_HPP

#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"

namespace engine {
namespace bbsupport {

class CBBMemoryException : public CBBException {
public:
    /* 0x180016A4 (thiscall, plain ret): default constructor, sets the vtable to 0x180051DC; returns this in eax */
    CBBMemoryException *Construct();
    /* 0x18001080 (thiscall, ret 4): copy constructor, sets the vtable only; returns this in eax */
    CBBMemoryException *CopyConstruct(const CBBMemoryException *src);
    /* 0x1800108B (thiscall, ret 4): operator=, changes nothing and returns this */
    CBBMemoryException *Assign(const CBBMemoryException *src);
    /* 0x180016AD (thiscall, plain ret): destructor; sets the vtable to 0x180051DC, then runs CBBException::Destruct */
    void Destruct();
    /* 0x18001090 (thiscall, one argument: the flags, ret 4; eax = this): scalar deleting destructor, Destruct, then delete when bit 0 */
    CBBMemoryException *ScalarDeletingDestructor(unsigned flags);
    /* 0x180010AC (thiscall, one argument: the flags, ret 4; eax = this or the array base): vector deleting destructor (bit 1 array) */
    CBBMemoryException *VectorDeletingDestructor(unsigned flags);
    /* 0x180016B8 (thiscall, ret 8; virtual GetErrorMessage(char *, unsigned)): copies "Out of memory!" to buffer; returns true */
    bool GetErrorMessage(char *buffer, unsigned size);
};

static_assert(sizeof(CBBMemoryException) == 4, "CBBMemoryException size: the vtable pointer only");

/* the hook thunks of the deleting destructors: thiscall, one argument, ret 4, eax = this (or the array base) */
CBBMemoryException *CC_THISCALL S4R_CBBMemoryException_ScalarDeletingDestructor(CBBMemoryException *self, unsigned flags);
CBBMemoryException *CC_THISCALL S4R_CBBMemoryException_VectorDeletingDestructor(CBBMemoryException *self, unsigned flags);

} /* namespace bbsupport */
} /* namespace engine */

#endif
