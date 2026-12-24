/* game/ai/CAIScripting.hpp - CAIScripting (vtable 0x5F6F78; no base, the RTTI name is in the exe). The AI's scripting object.
   Slots 1 (0x50FFB0) and 2 (0x50FFC0) are no-ops, `ret 4` with one stack argument; slot 3 (0x50FFD0) returns the Adler-32
   of a memory stream that the object fills through its slot 2 (see Slot3).
   Slot 0 (0x50FEC0, Slot0) registers the Lua library "AI": it calls CAIPlayerSlotTable::InitDefaultRows, then makes a
   global table "AI" filled with the constants of the table at 0x5F6E60 (name, int) and the C functions of the tables at
   0x5F6EC0 and 0x5F6EE8 (name, function). It uses no `this`, so it is static. The layout of the object is not known;
   the class declares no fields.
   Namespace game::ai. */
#ifndef S4R_CAISCRIPTING_HPP
#define S4R_CAISCRIPTING_HPP

#include "msvc6.h"

namespace game::ai {
class CAIScripting {
public:
    void Slot1(uint32_t arg); /* 0x50FFB0 (slot 1, ret 4): no body */
    void Slot2(uint32_t arg); /* 0x50FFC0 (slot 2, ret 4): no body */
    /* 0x50FFD0 (slot 3, ret 4): a memory stream is filled twice through this object's slot 2 (the first pass sizes it,
       the second writes it), and the Adler-32 of its buffer is returned, seeded with the argument */
    uint32_t Slot3(uint32_t seed);
    /* 0x50FEC0 (slot 0, ret 0): registers the Lua library "AI" (see the header comment). No `this` use: static. */
    static void Slot0();
    /* 0x510080 (cdecl, no arguments; ret 0): the vptr store only: the global object at 0x805F40 gets the vtable 0x5F6F78 */
    static void InitGlobal();
};
}

/* hook entry points (the rebuilt code of CAIScripting.cpp; thiscall, the stack argument of each slot) */
void CC_THISCALL S4R_CAIScripting_Slot1(game::ai::CAIScripting *self, uint32_t arg);
void CC_THISCALL S4R_CAIScripting_Slot2(game::ai::CAIScripting *self, uint32_t arg);
uint32_t CC_THISCALL S4R_CAIScripting_Slot3(game::ai::CAIScripting *self, uint32_t seed);
void CC_THISCALL S4R_CAIScripting_Slot0(game::ai::CAIScripting *self);

void CC_CDECL S4R_CAIScripting_InitGlobal(); /* 0x510080 (cdecl; ret 0) */

#endif
