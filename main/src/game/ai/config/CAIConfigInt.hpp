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

    /* the global objects of the registrations (one per key) */
    static CAIConfigInt &DTManakopterRequiredBoardsVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x72C360 */
    static CAIConfigInt &DTManakopterRequiredIronVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x72C370 */
    static CAIConfigInt &DTManakopterRequiredManaVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x72C380 */
    static CAIConfigInt &DTManaCostRotVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x731DA0 */
    static CAIConfigInt &DTManaCostTeleportVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x731DB0 */
    static CAIConfigInt &DTManaCostEnslaveVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x731DC0 */
    static CAIConfigInt &DTShamanManaPoolVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x731DD0 */
    static CAIConfigInt &DTManakopterArmorVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x732C60 */
    static CAIConfigInt &DTManakopterHitpointsVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x732C70 */
    static CAIConfigInt &DTMaxSoldiersPerTaskForceVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2820 */
    static CAIConfigInt &DTGardenerMax1BVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2838 */
    static CAIConfigInt &DTGardenerMax2BVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2848 */
    static CAIConfigInt &DTShamanMax1BVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2858 */
    static CAIConfigInt &DTShamanMax2BVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2868 */
    static CAIConfigInt &DTGardenerMax1A256Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2878 */
    static CAIConfigInt &DTShamanMax1A256Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2888 */
    static CAIConfigInt &DTGardenerMax2A256Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2898 */
    static CAIConfigInt &DTBowmanToSwordsmanRatio256Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D28A8 */
    static CAIConfigInt &DTShamanMax2A256Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D28B8 */
    static CAIConfigInt &DTGardenerMaxVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D28C8 */
    static CAIConfigInt &DTShamanMaxVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D28D8 */
    static CAIConfigInt &DTFightersMinVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D28E8 */
    static CAIConfigInt &SquadMinFightersVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2900 */
    static CAIConfigInt &SquadMinExtraFightersVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2910 */
    static CAIConfigInt &SquadMaxRecruitsVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D2920 */
    static CAIConfigInt &DTMushroomFarmDelayVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8958 */
    static CAIConfigInt &DTCostDarkGardenerVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8968 */
    static CAIConfigInt &DTCostBowmanVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8F98 */
    static CAIConfigInt &DTCostSwordmanVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8FA8 */
    static CAIConfigInt &DTCostShamanVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8FB8 */
    static CAIConfigInt &DTCostMushroomFarmerVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x7D8FC8 */
    static CAIConfigInt &MaxNoWarShipsMode1Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x806FE8 */
    static CAIConfigInt &MinNoWarShipsMode1Var() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x806FF8 */
    static CAIConfigInt &PortTowerMaxDistVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807008 */
    static CAIConfigInt &UseWarMachinesVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807018 */
    static CAIConfigInt &ProtectPortsVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807028 */
    static CAIConfigInt &UseWarShipsModeVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807038 */
    static CAIConfigInt &VikingMilitarySpellChanceNoneVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807280 */
    static CAIConfigInt &VikingMilitarySpellChanceDefenceVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807290 */
    static CAIConfigInt &VikingMilitarySpellChanceSoldierVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072A0 */
    static CAIConfigInt &TrojanMilitarySpellChanceNoneVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072B0 */
    static CAIConfigInt &VikingMilitarySpellThorsHammerVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072C0 */
    static CAIConfigInt &RomanMilitarySpellChanceAttackVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072D0 */
    static CAIConfigInt &RomanMilitarySpellChanceDefenceVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072E0 */
    static CAIConfigInt &RomanMilitarySpellChanceNoneVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x8072F0 */
    static CAIConfigInt &MayaMilitarySpellChanceSoldierVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807300 */
    static CAIConfigInt &MayaMilitarySpellChanceDefenceVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807310 */
    static CAIConfigInt &MayaMilitarySpellChanceNoneVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807320 */
    static CAIConfigInt &MayaMilitarySpellChanceAttackVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807330 */
    static CAIConfigInt &TrojanMilitarySpellChanceDefenceVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807340 */
    static CAIConfigInt &RomanMilitarySpellChanceSoldierVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807350 */
    static CAIConfigInt &TrojanMilitarySpellChanceSoldierVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807360 */
    static CAIConfigInt &VikingMilitarySpellChanceAttackVar() { alignas(4) static uint8_t storage[0x0C]{}; return reinterpret_cast<CAIConfigInt &>(storage); } /* 0x807370 */

    const void *m_vptr;   /* +0x00: the vtable 0x5C5A14 (set by the constructor) */
    uint8_t     m_valid;  /* +0x04: the CConfigVar base flags */
    uint8_t     m_flag5, m_flag6, m_flag7;
    int32_t     m_value;  /* +0x08: the value (GetValue and the setters) */
public:
    /* static registrations: each constructs one global with its key and values */
    static game::ai::config::CAIConfigInt *RegisterDTManakopterRequiredMana();   /* 0x431130 (cdecl; global 0x0072C380) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanManaPool();   /* 0x459AA0 (cdecl; global 0x00731DD0) */
    static game::ai::config::CAIConfigInt *RegisterDTManakopterHitpoints();   /* 0x46F610 (cdecl; global 0x00732C70) */
    static game::ai::config::CAIConfigInt *RegisterDTManakopterArmor();   /* 0x46F670 (cdecl; global 0x00732C60) */
    static game::ai::config::CAIConfigInt *RegisterDTMaxSoldiersPerTaskForce();   /* 0x501AB0 (cdecl; global 0x007D2820) */
    static game::ai::config::CAIConfigInt *RegisterDTBowmanToSwordsmanRatio256();   /* 0x504280 (cdecl; global 0x007D28A8) */
    static game::ai::config::CAIConfigInt *RegisterDTFightersMin();   /* 0x5042D0 (cdecl; global 0x007D28E8) */
    static game::ai::config::CAIConfigInt *RegisterDTGardenerMax1A256();   /* 0x504320 (cdecl; global 0x007D2878) */
    static game::ai::config::CAIConfigInt *RegisterDTGardenerMax1B();   /* 0x504370 (cdecl; global 0x007D2838) */
    static game::ai::config::CAIConfigInt *RegisterDTGardenerMax2A256();   /* 0x5043C0 (cdecl; global 0x007D2898) */
    static game::ai::config::CAIConfigInt *RegisterDTGardenerMax2B();   /* 0x504410 (cdecl; global 0x007D2848) */
    static game::ai::config::CAIConfigInt *RegisterDTGardenerMax();   /* 0x504460 (cdecl; global 0x007D28C8) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanMax1A256();   /* 0x5044B0 (cdecl; global 0x007D2888) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanMax1B();   /* 0x504500 (cdecl; global 0x007D2858) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanMax2A256();   /* 0x504550 (cdecl; global 0x007D28B8) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanMax2B();   /* 0x5045A0 (cdecl; global 0x007D2868) */
    static game::ai::config::CAIConfigInt *RegisterDTShamanMax();   /* 0x5045F0 (cdecl; global 0x007D28D8) */
    static game::ai::config::CAIConfigInt *RegisterSquadMinFighters();   /* 0x506CF0 (cdecl; global 0x007D2900) */
    static game::ai::config::CAIConfigInt *RegisterSquadMinExtraFighters();   /* 0x506D40 (cdecl; global 0x007D2910) */
    static game::ai::config::CAIConfigInt *RegisterSquadMaxRecruits();   /* 0x506D90 (cdecl; global 0x007D2920) */
    static game::ai::config::CAIConfigInt *RegisterDTCostMushroomFarmer();   /* 0x50A2C0 (cdecl; global 0x007D8FC8) */
    static game::ai::config::CAIConfigInt *RegisterDTCostDarkGardener();   /* 0x50A310 (cdecl; global 0x007D8968) */
    static game::ai::config::CAIConfigInt *RegisterDTCostSwordman();   /* 0x50A3B0 (cdecl; global 0x007D8FA8) */
    static game::ai::config::CAIConfigInt *RegisterDTCostBowman();   /* 0x50A400 (cdecl; global 0x007D8F98) */
    static game::ai::config::CAIConfigInt *RegisterDTMushroomFarmDelay();   /* 0x50A450 (cdecl; global 0x007D8958) */
    static game::ai::config::CAIConfigInt *RegisterProtectPorts();   /* 0x512110 (cdecl; global 0x00807028) */
    static game::ai::config::CAIConfigInt *RegisterPortTowerMaxDist();   /* 0x512160 (cdecl; global 0x00807008) */
    static game::ai::config::CAIConfigInt *RegisterUseWarShipsMode();   /* 0x5121B0 (cdecl; global 0x00807038) */
    static game::ai::config::CAIConfigInt *RegisterMinNoWarShipsMode1();   /* 0x512200 (cdecl; global 0x00806FF8) */
    static game::ai::config::CAIConfigInt *RegisterMaxNoWarShipsMode1();   /* 0x512250 (cdecl; global 0x00806FE8) */
    static game::ai::config::CAIConfigInt *RegisterUseWarMachines();   /* 0x5122A0 (cdecl; global 0x00807018) */
    static game::ai::config::CAIConfigInt *RegisterRomanMilitarySpellChanceAttack();   /* 0x515680 (cdecl; global 0x008072D0) */
    static game::ai::config::CAIConfigInt *RegisterRomanMilitarySpellChanceDefence();   /* 0x5156D0 (cdecl; global 0x008072E0) */
    static game::ai::config::CAIConfigInt *RegisterRomanMilitarySpellChanceSoldier();   /* 0x515720 (cdecl; global 0x00807350) */
    static game::ai::config::CAIConfigInt *RegisterRomanMilitarySpellChanceNone();   /* 0x515770 (cdecl; global 0x008072F0) */
    static game::ai::config::CAIConfigInt *RegisterVikingMilitarySpellChanceAttack();   /* 0x5157C0 (cdecl; global 0x00807370) */
    static game::ai::config::CAIConfigInt *RegisterVikingMilitarySpellChanceDefence();   /* 0x515810 (cdecl; global 0x00807290) */
    static game::ai::config::CAIConfigInt *RegisterVikingMilitarySpellChanceSoldier();   /* 0x515860 (cdecl; global 0x008072A0) */
    static game::ai::config::CAIConfigInt *RegisterVikingMilitarySpellChanceNone();   /* 0x5158B0 (cdecl; global 0x00807280) */
    static game::ai::config::CAIConfigInt *RegisterVikingMilitarySpellThorsHammer();   /* 0x515900 (cdecl; global 0x008072C0) */
    static game::ai::config::CAIConfigInt *RegisterMayaMilitarySpellChanceAttack();   /* 0x515950 (cdecl; global 0x00807330) */
    static game::ai::config::CAIConfigInt *RegisterMayaMilitarySpellChanceDefence();   /* 0x5159A0 (cdecl; global 0x00807310) */
    static game::ai::config::CAIConfigInt *RegisterMayaMilitarySpellChanceSoldier();   /* 0x5159F0 (cdecl; global 0x00807300) */
    static game::ai::config::CAIConfigInt *RegisterMayaMilitarySpellChanceNone();   /* 0x515A40 (cdecl; global 0x00807320) */
    static game::ai::config::CAIConfigInt *RegisterTrojanMilitarySpellChanceDefence();   /* 0x515A90 (cdecl; global 0x00807340) */
    static game::ai::config::CAIConfigInt *RegisterTrojanMilitarySpellChanceSoldier();   /* 0x515AE0 (cdecl; global 0x00807360) */
    static game::ai::config::CAIConfigInt *RegisterTrojanMilitarySpellChanceNone();   /* 0x515B30 (cdecl; global 0x008072B0) */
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

game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterRequiredMana();   /* 0x431130 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanManaPool();   /* 0x459AA0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterHitpoints();   /* 0x46F610 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTManakopterArmor();   /* 0x46F670 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTMaxSoldiersPerTaskForce();   /* 0x501AB0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTBowmanToSwordsmanRatio256();   /* 0x504280 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTFightersMin();   /* 0x5042D0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax1A256();   /* 0x504320 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax1B();   /* 0x504370 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax2A256();   /* 0x5043C0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax2B();   /* 0x504410 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTGardenerMax();   /* 0x504460 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax1A256();   /* 0x5044B0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax1B();   /* 0x504500 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax2A256();   /* 0x504550 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax2B();   /* 0x5045A0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTShamanMax();   /* 0x5045F0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMinFighters();   /* 0x506CF0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMinExtraFighters();   /* 0x506D40 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterSquadMaxRecruits();   /* 0x506D90 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostMushroomFarmer();   /* 0x50A2C0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostDarkGardener();   /* 0x50A310 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostSwordman();   /* 0x50A3B0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTCostBowman();   /* 0x50A400 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterDTMushroomFarmDelay();   /* 0x50A450 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterProtectPorts();   /* 0x512110 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterPortTowerMaxDist();   /* 0x512160 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterUseWarShipsMode();   /* 0x5121B0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMinNoWarShipsMode1();   /* 0x512200 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMaxNoWarShipsMode1();   /* 0x512250 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterUseWarMachines();   /* 0x5122A0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceAttack();   /* 0x515680 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceDefence();   /* 0x5156D0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceSoldier();   /* 0x515720 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterRomanMilitarySpellChanceNone();   /* 0x515770 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceAttack();   /* 0x5157C0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceDefence();   /* 0x515810 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceSoldier();   /* 0x515860 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellChanceNone();   /* 0x5158B0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterVikingMilitarySpellThorsHammer();   /* 0x515900 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceAttack();   /* 0x515950 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceDefence();   /* 0x5159A0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceSoldier();   /* 0x5159F0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterMayaMilitarySpellChanceNone();   /* 0x515A40 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceDefence();   /* 0x515A90 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceSoldier();   /* 0x515AE0 */
game::ai::config::CAIConfigInt *CC_CDECL S4R_CAIConfigInt_RegisterTrojanMilitarySpellChanceNone();   /* 0x515B30 */

/* the once-guards of the static objects (cdecl, no arguments, ret 0; CAIConfigIntOnceGuards.cpp) */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredMana();     /* 0x431380 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredBoards();   /* 0x4313E0 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredIron();     /* 0x431440 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostRot();                /* 0x4599B0 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostTeleport();           /* 0x459A10 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostEnslave();            /* 0x459A70 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardShamanManaPool();             /* 0x459AD0 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterHitpoints();        /* 0x46F640 */
void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterArmor();            /* 0x46F6A0 */

#endif
