/* game/roles/CHJBRole.hpp - the CHJBRole class (RTTI CHJBRole; the HJB helper role). It has two vtables: the primary one, 0x5C7674,
   is declared at +0; the second one (0x5C768C) is not mapped yet. Only the slots rebuilt so far are here. */
#ifndef S4R_CHJBROLE_HPP
#define S4R_CHJBROLE_HPP

#include "msvc6.h"

class CHJBRole {
public:
    /* +0: the primary vtable pointer (0x5C7674) */
    uintptr_t vtable;
    uint8_t  pad04[0x12 - 0x04];
    uint16_t word12;    /* +0x12: the id of the object whose health Slot17 reads (ISettlerRole's word12 is at the same offset) */

    /* 0x44E4A0 (thiscall, no arguments, ret; virtual slot 39): returns true. The name is a guess from the slot. */
    bool Slot39();

    /* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C (its name is not known).
       The name is a guess from the slot. */
    int32_t Slot6();

    /* 0x44E8E0 (thiscall, one argument: the amount, read from the stack; ret 4; virtual slot 17 of the second vtable 0x5C768C).
       goal = AdjustForGoal(amount) (0x452DF0, slot 17 of ISelectableSettlerRole, hooked); goal <= 0 -> 0; else step = goal <= 3 ? 1
       : goal - 3. The object of the id at the word +0x12 of this (CObjectList): none -> 0; its health at +0x21 <= 1 -> 0;
       else step < health ? step : health - 1. The name is a guess from the slot. */
    int32_t Slot17(int32_t amount);
};

/* the hook entries (thiscall) */
bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self);
int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self);
int32_t CC_THISCALL S4R_CHJBRole_Slot17(CHJBRole *self, int32_t amount);

#endif
