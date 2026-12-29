/* game/ai/CAIScripting.hpp - CAIScripting (the original vtable was 0x5F6F78; no base, the RTTI name is in the exe). The AI's scripting object.
   A real C++ class, final: its only data is the vptr of the compiler.
   Slots 1 (0x50FFB0) and 2 (0x50FFC0) are no-ops, `ret 4` with one stack argument; slot 3 (0x50FFD0) returns the Adler-32
   of a memory stream that the object fills through its slot 2 (see Slot3).
   Slot 0 (0x50FEC0, Slot0) registers the Lua library "AI": it calls CAIPlayerSlotTable::InitDefaultRows, then makes a
   global table "AI" filled with the constants of the table at 0x5F6E60 (name, int) and the C functions of the tables at
   0x5F6EC0 and 0x5F6EE8 (name, function). It uses no `this`. The class declares no fields.
   Namespace game::ai. */
#ifndef S4R_CAISCRIPTING_HPP
#define S4R_CAISCRIPTING_HPP

#include "msvc6.h"

/* the global object of CAIScripting, its vptr only (0x805F40 in the original); CAIMain slot 2 names the symbol */
extern "C" uint32_t S4R_AIScriptingObject;

namespace game::ai {
class CAIScripting final {
public:
    /* the virtual slots, in the original's slot order (the naked jump of CAIMain slot 2 calls slot 0 of the global object) */
    /* 0x50FEC0 (slot 0, thiscall, no arguments; ret 0): registers the Lua library "AI" (see the header comment). No `this` use. */
    virtual void Slot0();
    virtual void Slot1(uint32_t arg); /* 0x50FFB0 (slot 1, ret 4): no body */
    __attribute__((noinline)) virtual void Slot2(uint32_t arg); /* 0x50FFC0 (slot 2, ret 4): no body */
    /* 0x50FFD0 (slot 3, ret 4): a memory stream is filled twice through this object's slot 2 (the first pass sizes it,
       the second writes it), and the Adler-32 of its buffer is returned, seeded with the argument */
    virtual uint32_t Slot3(uint32_t seed);

    /* 0x510080 (cdecl, no arguments; ret 0): constructs the global object at S4R_AIScriptingObject (placement new: its only
       data is the vptr, which the compiler stores) */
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
    /* 0x50F670 (Lua DefineRegion, ret 0): the index 1..15, then the values a and b (both below the map stride) and the used
       value (above 0) go to CAIAreaTable::SetEntry (0x50AB80); the result is the table's highest index before that call */
    static uint32_t DefineRegion();
    /* 0x50FE20 (Lua DbgSaveCfgVars, ret 0): the config object's slot 9 with the section "AI" and "Log\AICfgVars.txt" */
    static uint32_t DbgSaveCfgVars();
    /* 0x50F960 (guess name; cdecl, six stack arguments (a, lo, hi, out0, out1, out2), plain ret): reads the arguments a, a+1
       and a+2 with 0x50FA10 (-1 when not a number, -2 when negative) and clamps the first three to lo..hi (the first two
       only when not negative). A -1 in the second or third value takes the value before it. The outs get the three values;
       eax is the third value with its low byte replaced by 1 when all three are >= 0 */
    static uint32_t ReadThreeArgs(int32_t a, int32_t lo, int32_t hi, int32_t *out0, int32_t *out1, int32_t *out2);

    /* 0x50FA10 (cdecl, one argument: the Lua index; ret 0; the name is a guess, ArgNonNegative): -1 when the argument is not
       a number (lua_isnumber, 0x5A39D0), else the truncated number, or -2 when that is below 0 */
    static int32_t ArgNonNegative(int index);
    /* 0x50FA50 (Lua CastGratisSpell, ret 0): the player is ReadFirstArg; without HasPlayer (slot 10) the raw eax of that
       call is returned. Else CPriestRole::CastSpell (0x4B6E50) with (player, arg 2, arg 3, arg 4, flags 1, id 0); its result */
    static uint32_t CastGratisSpell();
    /* 0x50FAC0 (Lua DbgPrt, ret 0): the first argument goes to the AI manager's slot 14 (thiscall, ret 4); its eax is returned */
    static uint32_t DbgPrt();
    /* 0x50FAE0 (Lua AttackNow, ret 0): HasPlayer (slot 10) for the player, else its raw eax. Then the event slot 11 (Event)
       with (0x1B, player, arg 2, arg 3) and the slot's eax is returned */
    static uint32_t AttackNow();
    /* 0x50FB40 (Lua SetFlagBits, ret 0): HasPlayer, else the raw eax. Then arg 2 (the value) is read; a player out of 1..8
       returns the value; else flagBits of that slot gets the value ORed in, and the value is returned */
    static uint32_t SetFlagBits();
    /* 0x50FBA0 (Lua ClearFlagBits, ret 0): as SetFlagBits, but flagBits gets the complement of the value ANDed in, and the
       complement is returned (the value itself for a player out of 1..8) */
    static uint32_t ClearFlagBits();
    /* 0x50FC00 (Lua DarkTribeUseDarkGardeners, ret 0): as DarkTribeUseShamans, with bit 0x10000000 */
    static uint32_t DarkTribeUseDarkGardeners();
};
}

static_assert(sizeof(game::ai::CAIScripting) == 4, "CAIScripting is the vptr only");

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
uint32_t CC_CDECL S4R_CAIScripting_DefineRegion(void);             /* 0x50F670 */
uint32_t CC_CDECL S4R_CAIScripting_DbgSaveCfgVars(void);           /* 0x50FE20 */
uint32_t CC_CDECL S4R_CAIScripting_ReadThreeArgs(int32_t a, int32_t lo, int32_t hi, int32_t *out0, int32_t *out1, int32_t *out2); /* 0x50F960 */
int32_t CC_CDECL S4R_CAIScripting_ArgNonNegative(int32_t index);     /* 0x50FA10 (cdecl; ret 0) */
uint32_t CC_CDECL S4R_CAIScripting_CastGratisSpell(void);            /* 0x50FA50 */
uint32_t CC_CDECL S4R_CAIScripting_DbgPrt(void);                     /* 0x50FAC0 */
uint32_t CC_CDECL S4R_CAIScripting_AttackNow(void);                  /* 0x50FAE0 */
uint32_t CC_CDECL S4R_CAIScripting_SetFlagBits(void);                /* 0x50FB40 */
uint32_t CC_CDECL S4R_CAIScripting_ClearFlagBits(void);              /* 0x50FBA0 */
uint32_t CC_CDECL S4R_CAIScripting_DarkTribeUseDarkGardeners(void);  /* 0x50FC00 */

#endif
