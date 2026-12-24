/* game/unnamed/CUnnamedVptrA.hpp - a class without a known name (dummy name, see the notes). Its vtable is 0x00604CD4 (no RTTI).
   The destructor at 0x58A890 calls the base-part store below before it frees the object. */
#ifndef S4R_CUNNAMEDVPTRA_HPP
#define S4R_CUNNAMEDVPTRA_HPP

#include "msvc6.h"

namespace game::unnamed {
class CUnnamedVptrA {
public:
    /* 0x0058A8B0 (thiscall, no arguments; ret 0): stores the vptr 0x00604CD4 at +0x00 and nothing else */
    void SetVtableOnly();

    /* 0x0058A870 (thiscall, no arguments; ret 0; guess: the constructor part): stores the vptr 0x00604CD4 at +0x00 and the fields
       +0x04 = 0, +0x10 = 1, +0x14 = 0, +0x18 = 0; returns this in eax */
    void *Construct();

    /* 0x0058A890 (thiscall, one argument: flags; ret 4; guess: the scalar deleting destructor): SetVtableOnly, then operator
       delete (0x5AFEF6) of the object when bit 0 of flags is set; returns this in eax */
    void *ScalarDeletingDtor(uint32_t flags);

    uint32_t vtable00;  /* +0x00: the vptr (see SetVtableOnly) */
    uint32_t field04;   /* +0x04: name not known */
    uint32_t field08;   /* +0x08: name not known, not written by the functions above */
    uint32_t field0C;   /* +0x0C: name not known, not written by the functions above */
    uint32_t field10;   /* +0x10: name not known */
    uint32_t field14;   /* +0x14: name not known */
    uint32_t field18;   /* +0x18: name not known */
};
static_assert(offsetof(CUnnamedVptrA, field04) == 0x04, "CUnnamedVptrA::field04");
static_assert(offsetof(CUnnamedVptrA, field10) == 0x10, "CUnnamedVptrA::field10");
static_assert(offsetof(CUnnamedVptrA, field14) == 0x14, "CUnnamedVptrA::field14");
static_assert(offsetof(CUnnamedVptrA, field18) == 0x18, "CUnnamedVptrA::field18");
}

/* hook thunk of CUnnamedVptrA::SetVtableOnly (0x0058A8B0) */
void CC_THISCALL S4R_CUnnamedVptrA_SetVtableOnly(game::unnamed::CUnnamedVptrA *self);
void *CC_THISCALL S4R_CUnnamedVptrA_Construct(game::unnamed::CUnnamedVptrA *self);                /* 0x58A870 */
void *CC_THISCALL S4R_CUnnamedVptrA_ScalarDeletingDtor(game::unnamed::CUnnamedVptrA *self, uint32_t flags); /* 0x58A890 */

#endif
