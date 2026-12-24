/* game/ai/config/CAIConfigInt.hpp - CAIConfigInt (vtable 0x5C5A14; the base CConfigVar has the vtable 0x5C5A40 and is set back by
   the destructor). An integer configuration variable of the AI: the CConfigVar base (8 bytes: vptr and four flag bytes), then the
   value at +8. Its constructor 0x431150 (ret 8; the key and the default) registers the variable with the configuration manager.
   Rebuilt: slot 0 (GetValue 0x431290), slot 1 (GetFloat 0x4312A0, a float return on the x87 stack), slot 7 (SetFromFloat 0x4312C0,
   the float argument truncated like _ftol, stored at +8), slot 8 (SetValue 0x4312B0), slot 9 (the deleting destructor 0x4312E0).
   The slots 3 to 6 (0x431260, 0x431250, 0x431280, 0x431270) are the CConfigVar defaults shared by all config variables; they are
   rebuilt in config/CConfigVar.cpp.
   Rebuilt as a member, not hooked: the constructor 0x431150 (Construct).
   Stays original: slot 2 (0x431180, an empty std::string through the hidden pointer; the same code is
   the slot 2 of CConfigVar and CAIConfigIntEx) and the base destructor body 0x431300 (inlined in the rebuilt destructor).
   Namespace game::ai::config. */
#ifndef S4R_CAICONFIGINT_HPP
#define S4R_CAICONFIGINT_HPP

#include "msvc6.h"

namespace game::ai::config {
class CAIConfigInt {
public:
    int32_t GetValue();                              /* 0x431290 (slot 0, ret 0) */
    float   GetFloat();                              /* 0x4312A0 (slot 1, ret 0; x87 return) */
    void SetFromFloat(float value);                  /* 0x4312C0 (slot 7, ret 4) */
    void SetValue(int32_t value);                    /* 0x4312B0 (slot 8, ret 4) */
    CAIConfigInt *DeletingDestructor(int32_t flags); /* 0x4312E0 (slot 9, ret 4) */
    /* 0x431150 (thiscall, two arguments: the key and the default value; ret 8; returns this): the constructor. It calls the
       ConfigVarBase constructor 0x599320 with the section "AI" (the string at 0x628DAC), the key, 1 and 1, then stores the
       vtable 0x5C5A14 and the value at +8. */
    CAIConfigInt *Construct(const char *key, int32_t value);

    /* the three static registrars of the DT mana costs (cdecl, no arguments; ret 0; eax = the object): each constructs its
       global with the key and the default 5 (the globals are guessed names: DT mana cost of Rot, Teleport and Enslave) */
    static CAIConfigInt *RegisterDTManaCostRot();        /* 0x459980 (global 0x731DA0, key "DTManaCostRot") */
    static CAIConfigInt *RegisterDTManaCostTeleport();   /* 0x4599E0 (global 0x731DB0, key "DTManaCostTeleport") */
    static CAIConfigInt *RegisterDTManaCostEnslave();    /* 0x459A40 (global 0x731DC0, key "DTManaCostEnslave") */
    /* 0x50A360 (cdecl, no arguments; ret 0; eax = the object): the registration of "DTCostShaman" (value 0xA) at the global 0x007D8FB8 */
    static CAIConfigInt *RegisterDTCostShaman();
    static CAIConfigInt *RegisterDTManakopterRequiredBoards();   /* 0x4313B0 (cdecl; ret 0; global 0x72C360) */
    static CAIConfigInt *RegisterDTManakopterRequiredIron();   /* 0x431410 (cdecl; ret 0; global 0x72C370) */

    const void *m_vptr;   /* +0x00: the vtable 0x5C5A14 (set by the constructor) */
    uint8_t     m_valid;  /* +0x04: the CConfigVar base flags */
    uint8_t     m_flag5, m_flag6, m_flag7;
    int32_t     m_value;  /* +0x08: the value (GetValue and the setters) */
};
}

static_assert(offsetof(game::ai::config::CAIConfigInt, m_value) == 0x08, "CAIConfigInt layout");
static_assert(sizeof(game::ai::config::CAIConfigInt) == 0x0C, "CAIConfigInt layout");

/* hook entry points (the rebuilt code of CAIConfigInt.cpp; thiscall, with the stack arguments of each slot) */
game::ai::config::CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_Construct(game::ai::config::CAIConfigInt *self, const char *key, int32_t value);
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostShaman(); /* 0x50A360 (cdecl; ret 0; eax = the object) */
int32_t CC_THISCALL S4R_CAIConfigInt_GetValue(game::ai::config::CAIConfigInt *self);
float CC_THISCALL S4R_CAIConfigInt_GetFloat(game::ai::config::CAIConfigInt *self);
void CC_THISCALL S4R_CAIConfigInt_SetFromFloat(game::ai::config::CAIConfigInt *self, float value);
void CC_THISCALL S4R_CAIConfigInt_SetValue(game::ai::config::CAIConfigInt *self, int32_t value);
game::ai::config::CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_DeletingDestructor(game::ai::config::CAIConfigInt *self, int32_t flags);

/* cdecl, no arguments; ret 0; eax = the object */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostRot();        /* 0x459980 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostTeleport();   /* 0x4599E0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostEnslave();    /* 0x459A40 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredBoards();   /* 0x4313B0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredIron();   /* 0x431410 */

#endif
