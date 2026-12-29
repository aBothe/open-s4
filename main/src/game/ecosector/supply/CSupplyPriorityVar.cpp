/**
 * @file CSupplyPriorityVar.cpp
 * @brief CSupplyPriorityVar (CSupplyPriorityVar.hpp): the constructor and the static initializers of the variables
 *        of the section BUILDINGSUPPLYPRIORITY.
 */
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ecosector/supply/CSupplyPriorityVar.hpp"
#include "game/ecosector/supply/SupplyPriorityVars.hpp"

namespace game::ecosector::supply {

namespace {

/* the original strings: the section BUILDINGSUPPLYPRIORITY (0x64EDE0), and the keys (see the initializers) */
const char *At(uintptr_t address) { return reinterpret_cast<const char *>(address); }

}

/* 0x48B3C0 (thiscall, ret 0x20): the base part with the flags 2 and 6, then the vtable 0x5D68E0 and the ints */
CSupplyPriorityVar::CSupplyPriorityVar(const char *section, const char *key, int shared, int byTribe0, int byTribe1,
    int byTribe2, int byTribe3, int byTribe4)
    : config::CConfigVar(section, key, 2, 6)
{
    m_vptr = VTBL_CSupplyPriorityVar;
    m_shared = shared;
    m_byTribe[0] = byTribe0;
    m_byTribe[1] = byTribe1;
    m_byTribe[2] = byTribe2;
    m_byTribe[3] = byTribe3;
    m_byTribe[4] = byTribe4;
}

CSupplyPriorityVar *CSupplyPriorityVar::Place(SupplyPriorityVariable variable, const char *key, int shared, int byTribe0, int byTribe1,
    int byTribe2, int byTribe3, int byTribe4)
{
    CSupplyPriorityVar *var = &SupplyPriorityVars::At(variable);
    return new (var) CSupplyPriorityVar("BUILDINGSUPPLYPRIORITY", key, shared, byTribe0, byTribe1, byTribe2, byTribe3, byTribe4);
}

/* the initializers: the ints are the six after the two strings, the first pushed last (shared, then the tribes) */
CSupplyPriorityVar *CSupplyPriorityVar::InitLogCharcoalmaker() { return Place(SupplyPriorityVariable::LogCharcoalmaker, "LOG_CHARCOALMAKER", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitLogSawmill() { return Place(SupplyPriorityVariable::LogSawmill, "LOG_SAWMILL", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainAnimalranch() { return Place(SupplyPriorityVariable::GrainAnimalranch, "GRAIN_ANIMALRANCH", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainDonkeyfarm() { return Place(SupplyPriorityVariable::GrainDonkeyfarm, "GRAIN_DONKEYFARM", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainMill() { return Place(SupplyPriorityVariable::GrainMill, "GRAIN_MILL", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterBakery() { return Place(SupplyPriorityVariable::WaterBakery, "WATER_BAKERY", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterAnimalfarm() { return Place(SupplyPriorityVariable::WaterAnimalfarm, "WATER_ANIMALFARM", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterDonkeyfarm() { return Place(SupplyPriorityVariable::WaterDonkeyfarm, "WATER_DONKEYFARM", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterMeadmakerhut() { return Place(SupplyPriorityVariable::WaterMeadmakerhut, "WATER_MEADMAKERHUT", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterTequilamakehut() { return Place(SupplyPriorityVariable::WaterTequilamakehut, "WATER_TEQUILAMAKEHUT", 0, 0, 0, 0x19, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadCoalmine() { return Place(SupplyPriorityVariable::BreadCoalmine, "BREAD_COALMINE", 0x55, 0x55, 0x64, 0x4B, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadGoldmine() { return Place(SupplyPriorityVariable::BreadGoldmine, "BREAD_GOLDMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadIronmine() { return Place(SupplyPriorityVariable::BreadIronmine, "BREAD_IRONMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadSulfurmine() { return Place(SupplyPriorityVariable::BreadSulfurmine, "BREAD_SULFURMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadStonemine() { return Place(SupplyPriorityVariable::BreadStonemine, "BREAD_STONEMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatCoalmine() { return Place(SupplyPriorityVariable::MeatCoalmine, "MEAT_COALMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatGoldmine() { return Place(SupplyPriorityVariable::MeatGoldmine, "MEAT_GOLDMINE", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatIronmine() { return Place(SupplyPriorityVariable::MeatIronmine, "MEAT_IRONMINE", 0, 0, 0, 0, 0, 0); }

/* 0x48B390, 0x48B480, 0x48B4F0, 0x48B560 (cdecl, plain ret; each calls the constructor 0x48B3C0 on its variable with its
   key and six zeros, and returns the eax of that call, the object): the four coal variables */
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalWeaponsmith() { return Place(SupplyPriorityVariable::CoalWeaponsmith, "COAL_WEAPONSMITH", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalToolsmith() { return Place(SupplyPriorityVariable::CoalToolsmith, "COAL_TOOLSMITH", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalIronmelt() { return Place(SupplyPriorityVariable::CoalIronmelt, "COAL_IRONMELT", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalGoldmelt() { return Place(SupplyPriorityVariable::CoalGoldmelt, "COAL_GOLDMELT", 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalAmmomakerhut() { return Place(SupplyPriorityVariable::CoalAmmomakerhut, "COAL_AMMOMAKERHUT", 0, 0, 0, 0, 0, 0); }     /* 0x48B5D0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarWeaponsmith() { return Place(SupplyPriorityVariable::IronbarWeaponsmith, "IRONBAR_WEAPONSMITH", 0, 0, 0, 0, 0, 0); }   /* 0x48B640 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarToolsmith() { return Place(SupplyPriorityVariable::IronbarToolsmith, "IRONBAR_TOOLSMITH", 0, 0, 0, 0, 0, 0); }     /* 0x48B6B0 */

/* the ten initializers at 0x48B720 .. 0x48C2F0 (cdecl, no arguments; plain ret; eax is the object): the same shape, all six ints 0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarShipyard() { return Place(SupplyPriorityVariable::IronbarShipyard, "IRONBAR_SHIPYARD", 0, 0, 0, 0, 0, 0); }   /* 0x48B720 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarVehiclehall() { return Place(SupplyPriorityVariable::IronbarVehiclehall, "IRONBAR_VEHICLEHALL", 0, 0, 0, 0, 0, 0); } /* 0x48B790 */
CSupplyPriorityVar *CSupplyPriorityVar::InitLogAmmomakerhut() { return Place(SupplyPriorityVariable::LogAmmomakerhut, "LOG_AMMOMAKERHUT", 0, 0, 0, 0, 0, 0); }   /* 0x48B800 */
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatSulfurmine() { return Place(SupplyPriorityVariable::MeatSulfurmine, "MEAT_SULFURMINE", 0, 0, 0, 0, 0, 0); }    /* 0x48C050 */
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatStonemine() { return Place(SupplyPriorityVariable::MeatStonemine, "MEAT_STONEMINE", 0, 0, 0, 0, 0, 0); }     /* 0x48C0C0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishCoalmine() { return Place(SupplyPriorityVariable::FishCoalmine, "FISH_COALMINE", 0, 0, 0, 0, 0, 0); }      /* 0x48C130 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishGoldmine() { return Place(SupplyPriorityVariable::FishGoldmine, "FISH_GOLDMINE", 0, 0, 0, 0, 0, 0); }      /* 0x48C1A0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishIronmine() { return Place(SupplyPriorityVariable::FishIronmine, "FISH_IRONMINE", 0, 0, 0, 0, 0, 0); }      /* 0x48C210 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishSulfurmine() { return Place(SupplyPriorityVariable::FishSulfurmine, "FISH_SULFURMINE", 0, 0, 0, 0, 0, 0); }    /* 0x48C280 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishStonemine() { return Place(SupplyPriorityVariable::FishStonemine, "FISH_STONEMINE", 0, 0, 0, 0, 0, 0); }     /* 0x48C2F0 */

}

/* hook entries: the static initializers (cdecl, no arguments, plain ret), each returns the object as the original leaves it in eax */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogCharcoalmaker()
{ return game::ecosector::supply::CSupplyPriorityVar::InitLogCharcoalmaker(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogSawmill()
{ return game::ecosector::supply::CSupplyPriorityVar::InitLogSawmill(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainAnimalranch()
{ return game::ecosector::supply::CSupplyPriorityVar::InitGrainAnimalranch(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainDonkeyfarm()
{ return game::ecosector::supply::CSupplyPriorityVar::InitGrainDonkeyfarm(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainMill()
{ return game::ecosector::supply::CSupplyPriorityVar::InitGrainMill(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterBakery()
{ return game::ecosector::supply::CSupplyPriorityVar::InitWaterBakery(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterAnimalfarm()
{ return game::ecosector::supply::CSupplyPriorityVar::InitWaterAnimalfarm(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterDonkeyfarm()
{ return game::ecosector::supply::CSupplyPriorityVar::InitWaterDonkeyfarm(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterMeadmakerhut()
{ return game::ecosector::supply::CSupplyPriorityVar::InitWaterMeadmakerhut(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterTequilamakehut()
{ return game::ecosector::supply::CSupplyPriorityVar::InitWaterTequilamakehut(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadCoalmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitBreadCoalmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadGoldmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitBreadGoldmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadIronmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitBreadIronmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadSulfurmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitBreadSulfurmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadStonemine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitBreadStonemine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatCoalmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitMeatCoalmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatGoldmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitMeatGoldmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatIronmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitMeatIronmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarShipyard()
{ return game::ecosector::supply::CSupplyPriorityVar::InitIronbarShipyard(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarVehiclehall()
{ return game::ecosector::supply::CSupplyPriorityVar::InitIronbarVehiclehall(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogAmmomakerhut()
{ return game::ecosector::supply::CSupplyPriorityVar::InitLogAmmomakerhut(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatSulfurmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitMeatSulfurmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatStonemine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitMeatStonemine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishCoalmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitFishCoalmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishGoldmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitFishGoldmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishIronmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitFishIronmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishSulfurmine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitFishSulfurmine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishStonemine()
{ return game::ecosector::supply::CSupplyPriorityVar::InitFishStonemine(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalWeaponsmith()
{ return game::ecosector::supply::CSupplyPriorityVar::InitCoalWeaponsmith(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalToolsmith()
{ return game::ecosector::supply::CSupplyPriorityVar::InitCoalToolsmith(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalIronmelt()
{ return game::ecosector::supply::CSupplyPriorityVar::InitCoalIronmelt(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalGoldmelt()
{ return game::ecosector::supply::CSupplyPriorityVar::InitCoalGoldmelt(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalAmmomakerhut()
{ return game::ecosector::supply::CSupplyPriorityVar::InitCoalAmmomakerhut(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarWeaponsmith()
{ return game::ecosector::supply::CSupplyPriorityVar::InitIronbarWeaponsmith(); }
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarToolsmith()
{ return game::ecosector::supply::CSupplyPriorityVar::InitIronbarToolsmith(); }

namespace game::ecosector::supply {

/* 0x48BE80 (cdecl, no arguments; plain ret): call InitBreadStonemine (0x48BE90), then atexit of the destructor 0x48BED0 */

}

/* 0x48B3C0 (thiscall, eight stack arguments, ret 0x20): the constructor as a hook thunk; the object is returned in eax */
game::ecosector::supply::CSupplyPriorityVar *CC_THISCALL S4R_CSupplyPriorityVar_Ctor(game::ecosector::supply::CSupplyPriorityVar *self,
    const char *section, const char *key, int shared, int byTribe0, int byTribe1, int byTribe2, int byTribe3, int byTribe4)
{
    new (self) game::ecosector::supply::CSupplyPriorityVar(section, key, shared, byTribe0, byTribe1, byTribe2, byTribe3, byTribe4);
    /* not a tail call: the object is returned in eax, as the original leaves it there */
    S4R_NO_TAIL_JUMP();
    return self;
}
