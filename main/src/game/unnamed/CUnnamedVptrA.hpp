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
};
}

/* hook thunk of CUnnamedVptrA::SetVtableOnly (0x0058A8B0) */
void CC_THISCALL S4R_CUnnamedVptrA_SetVtableOnly(game::unnamed::CUnnamedVptrA *self);

#endif
