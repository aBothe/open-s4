/* game/ai/CAIScripting.hpp - CAIScripting (vtable 0x5F6F78; no base, the RTTI name is in the exe). The AI's scripting object.
   Only the two no-op slots are rebuilt so far: slot 1 (0x50FFB0) and slot 2 (0x50FFC0), both `ret 4` with one stack argument.
   Slot 0 (0x50FEC0) is a teardown of the global script tables (0x5F6E60, 0x5F6EC0, 0x5F6EE8) with no `this` use; slot 3
   (0x50FFD0) has an SEH frame, calls the string helpers 0x408100, 0x408170, 0x4081A0, 0x4083E0 and 0x4081E0, and returns the
   object's result. Both are left original for now. The layout of the object is not known; the class declares no fields.
   Namespace game::ai. */
#ifndef S4R_CAISCRIPTING_HPP
#define S4R_CAISCRIPTING_HPP

#include "msvc6.h"

namespace game::ai {
class CAIScripting {
public:
    void Slot1(uint32_t arg); /* 0x50FFB0 (slot 1, ret 4): no body */
    void Slot2(uint32_t arg); /* 0x50FFC0 (slot 2, ret 4): no body */
};
}

/* hook entry points (the rebuilt code of CAIScripting.cpp; thiscall, the stack argument of each slot) */
void CC_THISCALL S4R_CAIScripting_Slot1(game::ai::CAIScripting *self, uint32_t arg);
void CC_THISCALL S4R_CAIScripting_Slot2(game::ai::CAIScripting *self, uint32_t arg);

#endif
