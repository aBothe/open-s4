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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigInt.hpp"

using game::ai::config::CAIConfigInt;

namespace {

/* The global objects of the registrations below, one accessor per Register function. Each name is the key of its registration,
 * taken from the function name (the key strings are not decoded here; guess from the names). The address is written only here. */
inline CAIConfigInt &DTCostShamanVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8FB8u)); }
inline CAIConfigInt &DTManaCostRotVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00731DA0u)); }
inline CAIConfigInt &DTManaCostTeleportVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00731DB0u)); }
inline CAIConfigInt &DTManaCostEnslaveVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00731DC0u)); }
inline CAIConfigInt &DTManakopterRequiredBoardsVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x0072C360u)); }
inline CAIConfigInt &DTManakopterRequiredIronVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x0072C370u)); }
inline CAIConfigInt &DTManakopterRequiredManaVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x0072C380u)); }
inline CAIConfigInt &DTShamanManaPoolVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00731DD0u)); }
inline CAIConfigInt &DTManakopterHitpointsVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00732C70u)); }
inline CAIConfigInt &DTManakopterArmorVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00732C60u)); }
inline CAIConfigInt &DTMaxSoldiersPerTaskForceVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2820u)); }
inline CAIConfigInt &DTBowmanToSwordsmanRatio256Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D28A8u)); }
inline CAIConfigInt &DTFightersMinVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D28E8u)); }
inline CAIConfigInt &DTGardenerMax1A256Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2878u)); }
inline CAIConfigInt &DTGardenerMax1BVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2838u)); }
inline CAIConfigInt &DTGardenerMax2A256Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2898u)); }
inline CAIConfigInt &DTGardenerMax2BVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2848u)); }
inline CAIConfigInt &DTGardenerMaxVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D28C8u)); }
inline CAIConfigInt &DTShamanMax1A256Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2888u)); }
inline CAIConfigInt &DTShamanMax1BVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2858u)); }
inline CAIConfigInt &DTShamanMax2A256Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D28B8u)); }
inline CAIConfigInt &DTShamanMax2BVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2868u)); }
inline CAIConfigInt &DTShamanMaxVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D28D8u)); }
inline CAIConfigInt &SquadMinFightersVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2900u)); }
inline CAIConfigInt &SquadMinExtraFightersVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2910u)); }
inline CAIConfigInt &SquadMaxRecruitsVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D2920u)); }
inline CAIConfigInt &DTCostMushroomFarmerVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8FC8u)); }
inline CAIConfigInt &DTCostDarkGardenerVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8968u)); }
inline CAIConfigInt &DTCostSwordmanVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8FA8u)); }
inline CAIConfigInt &DTCostBowmanVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8F98u)); }
inline CAIConfigInt &DTMushroomFarmDelayVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x007D8958u)); }
inline CAIConfigInt &ProtectPortsVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807028u)); }
inline CAIConfigInt &PortTowerMaxDistVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807008u)); }
inline CAIConfigInt &UseWarShipsModeVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807038u)); }
inline CAIConfigInt &MinNoWarShipsMode1Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00806FF8u)); }
inline CAIConfigInt &MaxNoWarShipsMode1Var() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00806FE8u)); }
inline CAIConfigInt &UseWarMachinesVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807018u)); }
inline CAIConfigInt &RomanMilitarySpellChanceAttackVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072D0u)); }
inline CAIConfigInt &RomanMilitarySpellChanceDefenceVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072E0u)); }
inline CAIConfigInt &RomanMilitarySpellChanceSoldierVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807350u)); }
inline CAIConfigInt &RomanMilitarySpellChanceNoneVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072F0u)); }
inline CAIConfigInt &VikingMilitarySpellChanceAttackVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807370u)); }
inline CAIConfigInt &VikingMilitarySpellChanceDefenceVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807290u)); }
inline CAIConfigInt &VikingMilitarySpellChanceSoldierVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072A0u)); }
inline CAIConfigInt &VikingMilitarySpellChanceNoneVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807280u)); }
inline CAIConfigInt &VikingMilitarySpellThorsHammerVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072C0u)); }
inline CAIConfigInt &MayaMilitarySpellChanceAttackVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807330u)); }
inline CAIConfigInt &MayaMilitarySpellChanceDefenceVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807310u)); }
inline CAIConfigInt &MayaMilitarySpellChanceSoldierVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807300u)); }
inline CAIConfigInt &MayaMilitarySpellChanceNoneVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807320u)); }
inline CAIConfigInt &TrojanMilitarySpellChanceDefenceVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807340u)); }
inline CAIConfigInt &TrojanMilitarySpellChanceSoldierVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x00807360u)); }
inline CAIConfigInt &TrojanMilitarySpellChanceNoneVar() { return GAME_VAR(CAIConfigInt, EXE_ADDRESS(0x008072B0u)); }

}

/* 0x431150 (ret 8, returns this): the constructor. The ConfigVarBase constructor 0x599320 (thiscall, four arguments, ret 0x10)
 * gets the section "AI" (0x628DAC), the key, 1 and 1; then the vtable 0x5C5A14 is stored and the default goes to +8 */
CAIConfigInt *CAIConfigInt::Construct(const char *key, int32_t value)
{
    S4R_ConfigVarBase_ctor(reinterpret_cast<::config::CConfigVar *>(this),
        reinterpret_cast<const char *>(EXE_ADDRESS(0x00628DAC)), key, 1, 1);
    this->m_vptr = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C5A14));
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
    return (&DTCostShamanVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED2Cu)), 0xA);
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
    return (&DTManaCostRotVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062BEC8u)), 5);
}

/* 0x4599E0 (cdecl; ret 0; eax = the object): push 5; push "DTManaCostTeleport" (0x62BED8); mov ecx, 0x731DB0; call 0x431150 */
CAIConfigInt *CAIConfigInt::RegisterDTManaCostTeleport()
{
    return (&DTManaCostTeleportVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062BED8u)), 5);
}

/* 0x459A40 (cdecl; ret 0; eax = the object): push 5; push "DTManaCostEnslave" (0x62BEEC); mov ecx, 0x731DC0; call 0x431150 */
CAIConfigInt *CAIConfigInt::RegisterDTManaCostEnslave()
{
    return (&DTManaCostEnslaveVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062BEECu)), 5);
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
    return (&DTManakopterRequiredBoardsVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00628DB0u)), 5);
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
    return (&DTManakopterRequiredIronVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00628DCCu)), 5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredIron()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredIron();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x431130 (cdecl; ret; eax = the object): the registration of "DTManakopterRequiredMana" at the global 0x0072C380 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredMana()
{
    return (&DTManakopterRequiredManaVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00628D08u)), 0x4);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredMana()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterRequiredMana();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x459AA0 (cdecl; ret; eax = the object): the registration of "DTShamanManaPool" at the global 0x00731DD0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanManaPool()
{
    return (&DTShamanManaPoolVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062BF00u)), 0xA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanManaPool()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanManaPool();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46F610 (cdecl; ret; eax = the object): the registration of "DTManakopterHitpoints" at the global 0x00732C70 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTManakopterHitpoints()
{
    return (&DTManakopterHitpointsVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062C654u)), 0xFA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterHitpoints()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterHitpoints();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46F670 (cdecl; ret; eax = the object): the registration of "DTManakopterArmor" at the global 0x00732C60 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTManakopterArmor()
{
    return (&DTManakopterArmorVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0062C66Cu)), 0xA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterArmor()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTManakopterArmor();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x501AB0 (cdecl; ret; eax = the object): the registration of "DTMaxSoldiersPerTaskForce" at the global 0x007D2820 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTMaxSoldiersPerTaskForce()
{
    return (&DTMaxSoldiersPerTaskForceVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E240u)), 0x6);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTMaxSoldiersPerTaskForce()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTMaxSoldiersPerTaskForce();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504280 (cdecl; ret; eax = the object): the registration of "DTBowmanToSwordsmanRatio256" at the global 0x007D28A8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTBowmanToSwordsmanRatio256()
{
    return (&DTBowmanToSwordsmanRatio256Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E634u)), 0x80);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTBowmanToSwordsmanRatio256()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTBowmanToSwordsmanRatio256();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5042D0 (cdecl; ret; eax = the object): the registration of "DTFightersMin" at the global 0x007D28E8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTFightersMin()
{
    return (&DTFightersMinVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E650u)), 0xA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTFightersMin()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTFightersMin();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504320 (cdecl; ret; eax = the object): the registration of "DTGardenerMax1A256" at the global 0x007D2878 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTGardenerMax1A256()
{
    return (&DTGardenerMax1A256Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E660u)), 0x10);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax1A256()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTGardenerMax1A256();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504370 (cdecl; ret; eax = the object): the registration of "DTGardenerMax1B" at the global 0x007D2838 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTGardenerMax1B()
{
    return (&DTGardenerMax1BVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E674u)), 0x0);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax1B()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTGardenerMax1B();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5043C0 (cdecl; ret; eax = the object): the registration of "DTGardenerMax2A256" at the global 0x007D2898 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTGardenerMax2A256()
{
    return (&DTGardenerMax2A256Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E684u)), 0x8);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax2A256()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTGardenerMax2A256();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504410 (cdecl; ret; eax = the object): the registration of "DTGardenerMax2B" at the global 0x007D2848 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTGardenerMax2B()
{
    return (&DTGardenerMax2BVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E698u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax2B()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTGardenerMax2B();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504460 (cdecl; ret; eax = the object): the registration of "DTGardenerMax" at the global 0x007D28C8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTGardenerMax()
{
    return (&DTGardenerMaxVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E6A8u)), 0x15);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTGardenerMax();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5044B0 (cdecl; ret; eax = the object): the registration of "DTShamanMax1A256" at the global 0x007D2888 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanMax1A256()
{
    return (&DTShamanMax1A256Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E6B8u)), 0x10);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax1A256()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanMax1A256();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504500 (cdecl; ret; eax = the object): the registration of "DTShamanMax1B" at the global 0x007D2858 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanMax1B()
{
    return (&DTShamanMax1BVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E6CCu)), 0x0);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax1B()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanMax1B();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x504550 (cdecl; ret; eax = the object): the registration of "DTShamanMax2A256" at the global 0x007D28B8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanMax2A256()
{
    return (&DTShamanMax2A256Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E6DCu)), 0x8);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax2A256()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanMax2A256();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5045A0 (cdecl; ret; eax = the object): the registration of "DTShamanMax2B" at the global 0x007D2868 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanMax2B()
{
    return (&DTShamanMax2BVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E6F0u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax2B()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanMax2B();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5045F0 (cdecl; ret; eax = the object): the registration of "DTShamanMax" at the global 0x007D28D8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTShamanMax()
{
    return (&DTShamanMaxVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E700u)), 0x15);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTShamanMax();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x506CF0 (cdecl; ret; eax = the object): the registration of "SquadMinFighters" at the global 0x007D2900 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterSquadMinFighters()
{
    return (&SquadMinFightersVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065E9F0u)), 0xA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMinFighters()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterSquadMinFighters();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x506D40 (cdecl; ret; eax = the object): the registration of "SquadMinExtraFighters" at the global 0x007D2910 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterSquadMinExtraFighters()
{
    return (&SquadMinExtraFightersVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065EA04u)), 0x2);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMinExtraFighters()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterSquadMinExtraFighters();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x506D90 (cdecl; ret; eax = the object): the registration of "SquadMaxRecruits" at the global 0x007D2920 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterSquadMaxRecruits()
{
    return (&SquadMaxRecruitsVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065EA1Cu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMaxRecruits()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterSquadMaxRecruits();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A2C0 (cdecl; ret; eax = the object): the registration of "DTCostMushroomFarmer" at the global 0x007D8FC8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTCostMushroomFarmer()
{
    return (&DTCostMushroomFarmerVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED00u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostMushroomFarmer()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTCostMushroomFarmer();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A310 (cdecl; ret; eax = the object): the registration of "DTCostDarkGardener" at the global 0x007D8968 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTCostDarkGardener()
{
    return (&DTCostDarkGardenerVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED18u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostDarkGardener()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTCostDarkGardener();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A3B0 (cdecl; ret; eax = the object): the registration of "DTCostSwordman" at the global 0x007D8FA8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTCostSwordman()
{
    return (&DTCostSwordmanVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED3Cu)), 0xF);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostSwordman()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTCostSwordman();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A400 (cdecl; ret; eax = the object): the registration of "DTCostBowman" at the global 0x007D8F98 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTCostBowman()
{
    return (&DTCostBowmanVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED4Cu)), 0xF);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostBowman()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTCostBowman();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A450 (cdecl; ret; eax = the object): the registration of "DTMushroomFarmDelay" at the global 0x007D8958 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterDTMushroomFarmDelay()
{
    return (&DTMushroomFarmDelayVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065ED5Cu)), 0x12C);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTMushroomFarmDelay()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterDTMushroomFarmDelay();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512110 (cdecl; ret; eax = the object): the registration of "ProtectPorts" at the global 0x00807028 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterProtectPorts()
{
    return (&ProtectPortsVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FAF8u)), 0x1);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterProtectPorts()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterProtectPorts();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512160 (cdecl; ret; eax = the object): the registration of "PortTowerMaxDist" at the global 0x00807008 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterPortTowerMaxDist()
{
    return (&PortTowerMaxDistVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FB08u)), 0xC);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterPortTowerMaxDist()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterPortTowerMaxDist();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5121B0 (cdecl; ret; eax = the object): the registration of "UseWarShipsMode" at the global 0x00807038 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterUseWarShipsMode()
{
    return (&UseWarShipsModeVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FB1Cu)), 0x1);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterUseWarShipsMode()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterUseWarShipsMode();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512200 (cdecl; ret; eax = the object): the registration of "MinNoWarShipsMode1" at the global 0x00806FF8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMinNoWarShipsMode1()
{
    return (&MinNoWarShipsMode1Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FB2Cu)), 0x2);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMinNoWarShipsMode1()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMinNoWarShipsMode1();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512250 (cdecl; ret; eax = the object): the registration of "MaxNoWarShipsMode1" at the global 0x00806FE8 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMaxNoWarShipsMode1()
{
    return (&MaxNoWarShipsMode1Var())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FB40u)), 0xA);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMaxNoWarShipsMode1()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMaxNoWarShipsMode1();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5122A0 (cdecl; ret; eax = the object): the registration of "UseWarMachines" at the global 0x00807018 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterUseWarMachines()
{
    return (&UseWarMachinesVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0065FB54u)), 0x1);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterUseWarMachines()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterUseWarMachines();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515680 (cdecl; ret; eax = the object): the registration of "RomanMilitarySpellChanceAttack" at the global 0x008072D0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceAttack()
{
    return (&RomanMilitarySpellChanceAttackVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0066003Cu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceAttack()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceAttack();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5156D0 (cdecl; ret; eax = the object): the registration of "RomanMilitarySpellChanceDefence" at the global 0x008072E0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceDefence()
{
    return (&RomanMilitarySpellChanceDefenceVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0066005Cu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceDefence()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceDefence();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515720 (cdecl; ret; eax = the object): the registration of "RomanMilitarySpellChanceSoldier" at the global 0x00807350 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceSoldier()
{
    return (&RomanMilitarySpellChanceSoldierVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0066007Cu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceSoldier()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceSoldier();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515770 (cdecl; ret; eax = the object): the registration of "RomanMilitarySpellChanceNone" at the global 0x008072F0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceNone()
{
    return (&RomanMilitarySpellChanceNoneVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x0066009Cu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceNone()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterRomanMilitarySpellChanceNone();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5157C0 (cdecl; ret; eax = the object): the registration of "VikingMilitarySpellChanceAttack" at the global 0x00807370 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceAttack()
{
    return (&VikingMilitarySpellChanceAttackVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x006600BCu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceAttack()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceAttack();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515810 (cdecl; ret; eax = the object): the registration of "VikingMilitarySpellChanceDefence" at the global 0x00807290 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceDefence()
{
    return (&VikingMilitarySpellChanceDefenceVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x006600DCu)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceDefence()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceDefence();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515860 (cdecl; ret; eax = the object): the registration of "VikingMilitarySpellChanceSoldier" at the global 0x008072A0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceSoldier()
{
    return (&VikingMilitarySpellChanceSoldierVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660100u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceSoldier()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceSoldier();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5158B0 (cdecl; ret; eax = the object): the registration of "VikingMilitarySpellChanceNone" at the global 0x00807280 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceNone()
{
    return (&VikingMilitarySpellChanceNoneVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660124u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceNone()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellChanceNone();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515900 (cdecl; ret; eax = the object): the registration of "VikingMilitarySpellThorsHammer" at the global 0x008072C0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellThorsHammer()
{
    return (&VikingMilitarySpellThorsHammerVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660144u)), 0xF);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellThorsHammer()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterVikingMilitarySpellThorsHammer();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515950 (cdecl; ret; eax = the object): the registration of "MayaMilitarySpellChanceAttack" at the global 0x00807330 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceAttack()
{
    return (&MayaMilitarySpellChanceAttackVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660164u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceAttack()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceAttack();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5159A0 (cdecl; ret; eax = the object): the registration of "MayaMilitarySpellChanceDefence" at the global 0x00807310 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceDefence()
{
    return (&MayaMilitarySpellChanceDefenceVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660184u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceDefence()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceDefence();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5159F0 (cdecl; ret; eax = the object): the registration of "MayaMilitarySpellChanceSoldier" at the global 0x00807300 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceSoldier()
{
    return (&MayaMilitarySpellChanceSoldierVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x006601A4u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceSoldier()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceSoldier();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515A40 (cdecl; ret; eax = the object): the registration of "MayaMilitarySpellChanceNone" at the global 0x00807320 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceNone()
{
    return (&MayaMilitarySpellChanceNoneVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x006601C4u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceNone()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterMayaMilitarySpellChanceNone();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515A90 (cdecl; ret; eax = the object): the registration of "TrojanMilitarySpellChanceDefence" at the global 0x00807340 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceDefence()
{
    return (&TrojanMilitarySpellChanceDefenceVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x006601E0u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceDefence()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceDefence();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515AE0 (cdecl; ret; eax = the object): the registration of "TrojanMilitarySpellChanceSoldier" at the global 0x00807360 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceSoldier()
{
    return (&TrojanMilitarySpellChanceSoldierVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660204u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceSoldier()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceSoldier();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x515B30 (cdecl; ret; eax = the object): the registration of "TrojanMilitarySpellChanceNone" at the global 0x008072B0 */
game::ai::config::CAIConfigInt *game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceNone()
{
    return (&TrojanMilitarySpellChanceNoneVar())->Construct(reinterpret_cast<const char *>(EXE_ADDRESS(0x00660228u)), 0x5);
}

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceNone()
{
    game::ai::config::CAIConfigInt *const result = game::ai::config::CAIConfigInt::RegisterTrojanMilitarySpellChanceNone();
    S4R_NO_TAIL_JUMP();
    return result;
}
