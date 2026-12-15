/* game/ai/CAIScripting.hpp - CAIScripting (vtable 0x5F6F78; no base, the RTTI name is in the exe). The AI's scripting object.
   Slots 1 (0x50FFB0) and 2 (0x50FFC0) are no-ops, `ret 4` with one stack argument; slot 3 (0x50FFD0) returns the Adler-32
   of a memory stream that the object fills through its slot 2 (see Slot3).
   Slot 0 (0x50FEC0) is a teardown of the global script tables (0x5F6E60, 0x5F6EC0, 0x5F6EE8) with no `this` use and
   stays original. The layout of the object is not known; the class declares no fields.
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
};
}

/* hook entry points (the rebuilt code of CAIScripting.cpp; thiscall, the stack argument of each slot) */
void CC_THISCALL S4R_CAIScripting_Slot1(game::ai::CAIScripting *self, uint32_t arg);
void CC_THISCALL S4R_CAIScripting_Slot2(game::ai::CAIScripting *self, uint32_t arg);
uint32_t CC_THISCALL S4R_CAIScripting_Slot3(game::ai::CAIScripting *self, uint32_t seed);

#endif
