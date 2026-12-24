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

    /* The C functions of the Lua library "AI" (the tables at 0x5F6EC0 and 0x5F6EE8). Each is cdecl with no stack
       arguments (the Lua state is the global at 0x7792A0) and its eax is the count the Lua call reads, so every exit
       returns the value the original leaves in eax. */
    /* 0x5A35A0 (cdecl, index) and 0x5A3A50 (cdecl, the stack index) give the number of a Lua argument; _ftol truncates it */
    static int32_t ArgInt(int index);
    /* 0x50F7D0 (cdecl, ret 0): ArgInt(1) after the store of **(L + 0xC) at 0xA340E4 (the Lua frame the helpers read) */
    static int32_t ReadFirstArg();
    /* 0x50F720 (Lua NewSquad, 4 arguments, ret 0): calls the AI manager's slot 11 with (0x1C, kind, a, b << 16 | c) */
    static uint32_t NewSquad();
    /* 0x50FC90 (Lua DarkTribeUseShamans, ret 0): sets (value 0) or clears bit 0x20000000 of the slot's flags, and returns the slot's address */
    static uint32_t DarkTribeUseShamans();
    /* 0x50FD20 (Lua DarkTribeDbgIgnoreFighters, ret 0): the same with bit 0x40000000 (set when the value is not 0) */
    static uint32_t DarkTribeDbgIgnoreFighters();
    /* 0x50FDB0 (Lua GuardRegion, ret 0): sets bit 0 of the entry kind * 16 + value of the table at 0x7D8D54 */
    static uint32_t GuardRegion();
    /* 0x50FE20 (Lua DbgSaveCfgVars, ret 0): the config object's slot 9 with the section "AI" and "Log\AICfgVars.txt" */
    static uint32_t DbgSaveCfgVars();
};
}

/* hook entry points (the rebuilt code of CAIScripting.cpp; thiscall, the stack argument of each slot) */
void CC_THISCALL S4R_CAIScripting_Slot1(game::ai::CAIScripting *self, uint32_t arg);
void CC_THISCALL S4R_CAIScripting_Slot2(game::ai::CAIScripting *self, uint32_t arg);
uint32_t CC_THISCALL S4R_CAIScripting_Slot3(game::ai::CAIScripting *self, uint32_t seed);
void CC_THISCALL S4R_CAIScripting_Slot0(game::ai::CAIScripting *self);

void CC_CDECL S4R_CAIScripting_InitGlobal(); /* 0x510080 (cdecl; ret 0) */

/* the Lua C functions of the library "AI" (cdecl, no arguments, ret 0; eax is the result count) */
int32_t CC_CDECL S4R_CAIScripting_ReadFirstArg(void);              /* 0x50F7D0 */
uint32_t CC_CDECL S4R_CAIScripting_NewSquad(void);                 /* 0x50F720 */
uint32_t CC_CDECL S4R_CAIScripting_DarkTribeUseShamans(void);      /* 0x50FC90 */
uint32_t CC_CDECL S4R_CAIScripting_DarkTribeDbgIgnoreFighters(void); /* 0x50FD20 */
uint32_t CC_CDECL S4R_CAIScripting_GuardRegion(void);              /* 0x50FDB0 */
uint32_t CC_CDECL S4R_CAIScripting_DbgSaveCfgVars(void);           /* 0x50FE20 */

#endif
