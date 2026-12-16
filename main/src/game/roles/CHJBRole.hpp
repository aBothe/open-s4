/* game/roles/CHJBRole.hpp - the CHJBRole class (RTTI CHJBRole; the HJB helper role). It has two vtables: the primary one, 0x5C7674,
   is declared at +0; the second one (0x5C768C) is not mapped yet. Only the slots rebuilt so far are here. */
#ifndef S4R_CHJBROLE_HPP
#define S4R_CHJBROLE_HPP

#include "msvc6.h"

class CHJBRole {
public:
    /* +0: the primary vtable pointer (0x5C7674) */
    uintptr_t vtable;

    /* 0x44E4A0 (thiscall, no arguments, ret; virtual slot 39): returns true. The name is a guess from the slot. */
    bool Slot39();

    /* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C (its name is not known).
       The name is a guess from the slot. */
    int32_t Slot6();
};

/* the hook entries (thiscall) */
bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self);
int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self);

#endif
