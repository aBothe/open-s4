/**
 * @file CAIConfigInt.cpp
 * @brief CAIConfigInt (namespace game::ai::config): the integer configuration variable of the AI (CAIConfigInt.hpp).
 */

/*
 * CAIConfigInt.cpp - rebuilt slots of CAIConfigInt (vtable 0x5C5A14) and its constructor Construct (0x431150, not hooked). The slot 2
 * (0x431180) stays original. The slots 3 to 6 are the CConfigVar defaults (config/CConfigVar.cpp). The base destructor body 0x50ED20 (the store of
 * the base vtable 0x5C5A40) is called as the rebuilt CConfigVar body.
 * The float conversion of slot 7 is the plain (int) cast, the truncation that the game's _ftol (0x5B043E) performs; NaN and
 * out-of-range inputs are not checked against _ftol's result, and no game path reaches them.
 */
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigInt.hpp"

using game::ai::config::CAIConfigInt;

/* 0x431150 (ret 8, returns this): the constructor. The ConfigVarBase constructor 0x599320 (thiscall, four arguments, ret 0x10)
 * gets the section "AI" (0x628DAC), the key, 1 and 1; then the vtable 0x5C5A14 is stored and the default goes to +8 */
CAIConfigInt *CAIConfigInt::Construct(const char *key, int32_t value)
{
    S4R_ConfigVarBase_ctor(reinterpret_cast<::config::CConfigVar *>(this),
        reinterpret_cast<const char *>(0x00628DAC), key, 1, 1);
    this->m_vptr = reinterpret_cast<const void *>(0x005C5A14);
    this->m_value = value;
    return this;
}

CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_Construct(CAIConfigInt *self, const char *key, int32_t value)
{
    CAIConfigInt *result = self->Construct(key, value);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x50A360 (cdecl; ret 0; eax = the object): the registration of "DTCostShaman" (value 0xA). It pushes 0xA, then the key, and
 * calls the constructor 0x431150 on the global at 0x007D8FB8 (thiscall, ret 8; eax = this), and returns that eax */
CAIConfigInt *CAIConfigInt::RegisterDTCostShaman()
{
    return (&GAME_VAR(CAIConfigInt, 0x007D8FB8u))->Construct(reinterpret_cast<const char *>(0x0065ED2Cu), 0xA);
}

CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostShaman()
{
    CAIConfigInt *const result = CAIConfigInt::RegisterDTCostShaman();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x431290 (slot 0): returns the value (mov eax, [ecx+8]; ret) */
int32_t CC_THISCALL S4R_CAIConfigInt_GetValue(CAIConfigInt *self)
{
    return self->m_value;
}

/* 0x4312A0 (slot 1): returns the value as a float on the x87 stack (fild [ecx+8]; ret) */
float CC_THISCALL S4R_CAIConfigInt_GetFloat(CAIConfigInt *self)
{
    return static_cast<float>(self->m_value);
}

/* 0x4312C0 (slot 7): the float argument, truncated (fld [esp+4]; call _ftol; mov [esi+8], eax; ret 4) */
void CC_THISCALL S4R_CAIConfigInt_SetFromFloat(CAIConfigInt *self, float value)
{
    self->m_value = static_cast<int32_t>(value);
}

/* 0x4312B0 (slot 8): mov eax, [esp+4]; mov [ecx+8], eax; ret 4 */
void CC_THISCALL S4R_CAIConfigInt_SetValue(CAIConfigInt *self, int32_t value)
{
    self->m_value = value;
}

/* 0x4312E0 (slot 9): scalar deleting destructor. The base destructor body (0x50ED20, the store of the base vtable 0x5C5A40)
 * runs, then the object is deleted when flags bit 0 is set (test byte [esp+8], 1; call 0x5AFEF6). Returns the object. */
CAIConfigInt *CC_THISCALL S4R_CAIConfigInt_DeletingDestructor(CAIConfigInt *self, int32_t flags)
{
    reinterpret_cast<::config::CConfigVar *>(self)->DtorBody();
    if (flags & 1)
        operator delete(self);
    return self;
}

/* 0x459980 (cdecl; ret 0; eax = the object): push 5; push "DTManaCostRot" (0x62BEC8); mov ecx, 0x731DA0; call 0x431150 (Construct) */
CAIConfigInt *CAIConfigInt::RegisterDTManaCostRot()
{
    return (&GAME_VAR(CAIConfigInt, 0x00731DA0u))->Construct(reinterpret_cast<const char *>(0x0062BEC8u), 5);
}

/* 0x4599E0 (cdecl; ret 0; eax = the object): push 5; push "DTManaCostTeleport" (0x62BED8); mov ecx, 0x731DB0; call 0x431150 */
CAIConfigInt *CAIConfigInt::RegisterDTManaCostTeleport()
{
    return (&GAME_VAR(CAIConfigInt, 0x00731DB0u))->Construct(reinterpret_cast<const char *>(0x0062BED8u), 5);
}

/* 0x459A40 (cdecl; ret 0; eax = the object): push 5; push "DTManaCostEnslave" (0x62BEEC); mov ecx, 0x731DC0; call 0x431150 */
CAIConfigInt *CAIConfigInt::RegisterDTManaCostEnslave()
{
    return (&GAME_VAR(CAIConfigInt, 0x00731DC0u))->Construct(reinterpret_cast<const char *>(0x0062BEECu), 5);
}

CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostRot()
{
    CAIConfigInt *const result = CAIConfigInt::RegisterDTManaCostRot();
    S4R_NO_TAIL_JUMP();
    return result;
}

CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostTeleport()
{
    CAIConfigInt *const result = CAIConfigInt::RegisterDTManaCostTeleport();
    S4R_NO_TAIL_JUMP();
    return result;
}

CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManaCostEnslave()
{
    CAIConfigInt *const result = CAIConfigInt::RegisterDTManaCostEnslave();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4313B0 (cdecl; ret 0; eax = the object): push 5; push "DTManakopterRequiredBoards" (0x628DB0); mov ecx, 0x72C360; call 0x431150 (Construct) */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredBoards()
{
    return (&GAME_VAR(game::ai::config::CAIConfigInt, 0x0072C360u))->Construct(reinterpret_cast<const char *>(0x00628DB0u), 5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredBoards()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredBoards();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431410 (cdecl; ret 0; eax = the object): push 5; push "DTManakopterRequiredIron" (0x628DCC); mov ecx, 0x72C370; call 0x431150 (Construct) */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredIron()
{
    return (&GAME_VAR(game::ai::config::CAIConfigInt, 0x0072C370u))->Construct(reinterpret_cast<const char *>(0x00628DCCu), 5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredIron()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredIron();
    S4R_NO_TAIL_JUMP();
    return result;
}
