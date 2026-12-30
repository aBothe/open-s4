/* game/unnamed/CUnnamedVptrB.hpp - a class without a known name (dummy name, see the notes). Its vtable is 0x00604CDC (no RTTI).
   The destructor at 0x58AA90 calls the base-part store below before it frees the object. */
#ifndef S4R_CUNNAMEDVPTRB_HPP
#define S4R_CUNNAMEDVPTRB_HPP

#include "msvc6.h"

namespace game::unnamed {
class CUnnamedVptrB {
public:
    /* our copy of the one-slot vtable: slot 0 is ScalarDeletingDtor */
    static const void *Vtable();

    /* 0x00594070 (thiscall, no arguments; ret 0): stores the vptr 0x00604CDC at +0x00 and nothing else */
    void SetVtableOnly();

    /* 0x594060 (thiscall, no arguments; ret 0): the same store as SetVtableOnly, preceded by mov eax, ecx, so eax is this on return */
    void *SetVtableOnlyReturnThis();

    /* 0x0058AA90 (thiscall, one argument: flags; ret 4; guess: the scalar deleting destructor): SetVtableOnly, then operator
       delete (0x5AFEF6) of the object when bit 0 of flags is set; returns this in eax */
    void *ScalarDeletingDtor(uint32_t flags);
};
}

/* hook thunk of CUnnamedVptrB::SetVtableOnly (0x00594070) */
void CC_THISCALL S4R_CUnnamedVptrB_SetVtableOnly(game::unnamed::CUnnamedVptrB *self);
void *CC_THISCALL S4R_CUnnamedVptrB_SetVtableOnlyReturnThis(game::unnamed::CUnnamedVptrB *self); /* 0x594060 */
void *CC_THISCALL S4R_CUnnamedVptrB_ScalarDeletingDtor(game::unnamed::CUnnamedVptrB *self, uint32_t flags); /* 0x58AA90 */

#endif
