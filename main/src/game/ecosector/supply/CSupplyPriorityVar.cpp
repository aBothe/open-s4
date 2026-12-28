/**
 * @file CSupplyPriorityVar.cpp
 * @brief CSupplyPriorityVar (CSupplyPriorityVar.hpp): the constructor and the static initializers of the variables
 *        of the section BUILDINGSUPPLYPRIORITY.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ecosector/supply/CSupplyPriorityVar.hpp"

namespace game::ecosector::supply {

namespace {

/* the original strings: the section BUILDINGSUPPLYPRIORITY (0x64EDE0), and the keys (see the initializers) */
const char *At(uintptr_t address) { return reinterpret_cast<const char *>(address); }

/* the variable object at a fixed address (Place constructs it there) */
CSupplyPriorityVar &SupplyPriorityVariableAt(uint32_t address) { return GAME_VAR(CSupplyPriorityVar, address); }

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

CSupplyPriorityVar *CSupplyPriorityVar::Place(uint32_t address, const char *key, int shared, int byTribe0, int byTribe1,
    int byTribe2, int byTribe3, int byTribe4)
{
    CSupplyPriorityVar *var = &SupplyPriorityVariableAt(address);
    return new (var) CSupplyPriorityVar(At(EXE_ADDRESS(0x0064EDE0)), key, shared, byTribe0, byTribe1, byTribe2, byTribe3, byTribe4);
}

/* the initializers: the ints are the six after the two strings, the first pushed last (shared, then the tribes) */
CSupplyPriorityVar *CSupplyPriorityVar::InitLogCharcoalmaker() { return Place(EXE_ADDRESS(0x00779838), At(EXE_ADDRESS(0x0064EF14)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitLogSawmill() { return Place(EXE_ADDRESS(0x00779758), At(EXE_ADDRESS(0x0064EF28)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainAnimalranch() { return Place(EXE_ADDRESS(0x00779590), At(EXE_ADDRESS(0x0064EF34)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainDonkeyfarm() { return Place(EXE_ADDRESS(0x00779450), At(EXE_ADDRESS(0x0064EF48)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitGrainMill() { return Place(EXE_ADDRESS(0x00779638), At(EXE_ADDRESS(0x0064EF5C)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterBakery() { return Place(EXE_ADDRESS(0x007794F0), At(EXE_ADDRESS(0x0064EF68)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterAnimalfarm() { return Place(EXE_ADDRESS(0x007796F8), At(EXE_ADDRESS(0x0064EF78)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterDonkeyfarm() { return Place(EXE_ADDRESS(0x00779570), At(EXE_ADDRESS(0x0064EF8C)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterMeadmakerhut() { return Place(EXE_ADDRESS(0x00779678), At(EXE_ADDRESS(0x0064EFA0)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitWaterTequilamakehut() { return Place(EXE_ADDRESS(0x00779510), At(EXE_ADDRESS(0x0064EFB4)), 0, 0, 0, 0x19, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadCoalmine() { return Place(EXE_ADDRESS(0x007795B0), At(EXE_ADDRESS(0x0064EFCC)), 0x55, 0x55, 0x64, 0x4B, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadGoldmine() { return Place(EXE_ADDRESS(0x00779618), At(EXE_ADDRESS(0x0064EFDC)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadIronmine() { return Place(EXE_ADDRESS(0x00779738), At(EXE_ADDRESS(0x0064EFEC)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadSulfurmine() { return Place(EXE_ADDRESS(0x007796B8), At(EXE_ADDRESS(0x0064EFFC)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitBreadStonemine() { return Place(EXE_ADDRESS(0x00779798), At(EXE_ADDRESS(0x0064F010)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatCoalmine() { return Place(EXE_ADDRESS(0x00779718), At(EXE_ADDRESS(0x0064F020)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatGoldmine() { return Place(EXE_ADDRESS(0x00779530), At(EXE_ADDRESS(0x0064F030)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatIronmine() { return Place(EXE_ADDRESS(0x00779778), At(EXE_ADDRESS(0x0064F040)), 0, 0, 0, 0, 0, 0); }

/* 0x48B390, 0x48B480, 0x48B4F0, 0x48B560 (cdecl, plain ret; each calls the constructor 0x48B3C0 on its fixed global with its
   key and six zeros, and returns the eax of that call, the object): the four coal variables */
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalWeaponsmith() { return Place(EXE_ADDRESS(0x00779818), At(EXE_ADDRESS(0x0064EDF8)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalToolsmith() { return Place(EXE_ADDRESS(0x00779430), At(EXE_ADDRESS(0x0064EE6C)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalIronmelt() { return Place(EXE_ADDRESS(0x007795D8), At(EXE_ADDRESS(0x0064EE7C)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalGoldmelt() { return Place(EXE_ADDRESS(0x007793F0), At(EXE_ADDRESS(0x0064EE8C)), 0, 0, 0, 0, 0, 0); }
CSupplyPriorityVar *CSupplyPriorityVar::InitCoalAmmomakerhut() { return Place(EXE_ADDRESS(0x007797B8), At(EXE_ADDRESS(0x0064EE9C)), 0, 0, 0, 0, 0, 0); }     /* 0x48B5D0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarWeaponsmith() { return Place(EXE_ADDRESS(0x00779470), At(EXE_ADDRESS(0x0064EEB0)), 0, 0, 0, 0, 0, 0); }   /* 0x48B640 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarToolsmith() { return Place(EXE_ADDRESS(0x00779550), At(EXE_ADDRESS(0x0064EEC4)), 0, 0, 0, 0, 0, 0); }     /* 0x48B6B0 */

/* the ten initializers at 0x48B720 .. 0x48C2F0 (cdecl, no arguments; plain ret; eax is the object): the same shape, all six ints 0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarShipyard() { return Place(EXE_ADDRESS(0x007794D0), At(EXE_ADDRESS(0x0064EED8)), 0, 0, 0, 0, 0, 0); }   /* 0x48B720 */
CSupplyPriorityVar *CSupplyPriorityVar::InitIronbarVehiclehall() { return Place(EXE_ADDRESS(0x007795F8), At(EXE_ADDRESS(0x0064EEEC)), 0, 0, 0, 0, 0, 0); } /* 0x48B790 */
CSupplyPriorityVar *CSupplyPriorityVar::InitLogAmmomakerhut() { return Place(EXE_ADDRESS(0x00779410), At(EXE_ADDRESS(0x0064EF00)), 0, 0, 0, 0, 0, 0); }   /* 0x48B800 */
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatSulfurmine() { return Place(EXE_ADDRESS(0x00779698), At(EXE_ADDRESS(0x0064F050)), 0, 0, 0, 0, 0, 0); }    /* 0x48C050 */
CSupplyPriorityVar *CSupplyPriorityVar::InitMeatStonemine() { return Place(EXE_ADDRESS(0x007796D8), At(EXE_ADDRESS(0x0064F060)), 0, 0, 0, 0, 0, 0); }     /* 0x48C0C0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishCoalmine() { return Place(EXE_ADDRESS(0x007797D8), At(EXE_ADDRESS(0x0064F070)), 0, 0, 0, 0, 0, 0); }      /* 0x48C130 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishGoldmine() { return Place(EXE_ADDRESS(0x00779490), At(EXE_ADDRESS(0x0064F080)), 0, 0, 0, 0, 0, 0); }      /* 0x48C1A0 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishIronmine() { return Place(EXE_ADDRESS(0x007794B0), At(EXE_ADDRESS(0x0064F090)), 0, 0, 0, 0, 0, 0); }      /* 0x48C210 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishSulfurmine() { return Place(EXE_ADDRESS(0x007797F8), At(EXE_ADDRESS(0x0064F0A0)), 0, 0, 0, 0, 0, 0); }    /* 0x48C280 */
CSupplyPriorityVar *CSupplyPriorityVar::InitFishStonemine() { return Place(EXE_ADDRESS(0x00779658), At(EXE_ADDRESS(0x0064F0B0)), 0, 0, 0, 0, 0, 0); }     /* 0x48C2F0 */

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

/* the static initializer wrappers 0x48BEF0 .. 0x48C2E0: call the Init, then register the destructor (the wrapper + 0x50) with
   atexit (0x5B0204, cdecl, one argument); the result of atexit is what the original leaves in eax */
int CSupplyPriorityVar::RegisterAtExit(CSupplyPriorityVar *(*init)(), uint32_t destructor)
{
    init();
    return msvc6::AtExit(reinterpret_cast<void *>(destructor));
}

int CSupplyPriorityVar::RegisterMeatCoalmine() { return RegisterAtExit(&InitMeatCoalmine, EXE_ADDRESS(0x0048BF40u)); }
int CSupplyPriorityVar::RegisterMeatGoldmine() { return RegisterAtExit(&InitMeatGoldmine, EXE_ADDRESS(0x0048BFB0u)); }
int CSupplyPriorityVar::RegisterMeatIronmine() { return RegisterAtExit(&InitMeatIronmine, EXE_ADDRESS(0x0048C020u)); }
int CSupplyPriorityVar::RegisterMeatSulfurmine() { return RegisterAtExit(&InitMeatSulfurmine, EXE_ADDRESS(0x0048C090u)); }
int CSupplyPriorityVar::RegisterMeatStonemine() { return RegisterAtExit(&InitMeatStonemine, EXE_ADDRESS(0x0048C100u)); }
int CSupplyPriorityVar::RegisterFishCoalmine() { return RegisterAtExit(&InitFishCoalmine, EXE_ADDRESS(0x0048C170u)); }
int CSupplyPriorityVar::RegisterFishGoldmine() { return RegisterAtExit(&InitFishGoldmine, EXE_ADDRESS(0x0048C1E0u)); }
int CSupplyPriorityVar::RegisterFishIronmine() { return RegisterAtExit(&InitFishIronmine, EXE_ADDRESS(0x0048C250u)); }
int CSupplyPriorityVar::RegisterFishSulfurmine() { return RegisterAtExit(&InitFishSulfurmine, EXE_ADDRESS(0x0048C2C0u)); }
int CSupplyPriorityVar::RegisterFishStonemine() { return RegisterAtExit(&InitFishStonemine, EXE_ADDRESS(0x0048C330u)); }
int CSupplyPriorityVar::RegisterCoalToolsmith() { return RegisterAtExit(&InitCoalToolsmith, EXE_ADDRESS(0x0048B4C0u)); }
int CSupplyPriorityVar::RegisterCoalIronmelt() { return RegisterAtExit(&InitCoalIronmelt, EXE_ADDRESS(0x0048B530u)); }
int CSupplyPriorityVar::RegisterCoalGoldmelt() { return RegisterAtExit(&InitCoalGoldmelt, EXE_ADDRESS(0x0048B5A0u)); }
int CSupplyPriorityVar::RegisterIronbarShipyard() { return RegisterAtExit(&InitIronbarShipyard, EXE_ADDRESS(0x0048B760u)); }
int CSupplyPriorityVar::RegisterIronbarVehiclehall() { return RegisterAtExit(&InitIronbarVehiclehall, EXE_ADDRESS(0x0048B7D0u)); }
int CSupplyPriorityVar::RegisterLogAmmomakerhut() { return RegisterAtExit(&InitLogAmmomakerhut, EXE_ADDRESS(0x0048B840u)); }
int CSupplyPriorityVar::RegisterLogCharcoalmaker() { return RegisterAtExit(&InitLogCharcoalmaker, EXE_ADDRESS(0x0048B8B0u)); }
int CSupplyPriorityVar::RegisterLogSawmill() { return RegisterAtExit(&InitLogSawmill, EXE_ADDRESS(0x0048B920u)); }
int CSupplyPriorityVar::RegisterGrainAnimalranch() { return RegisterAtExit(&InitGrainAnimalranch, EXE_ADDRESS(0x0048B990u)); }

/* 0x48BE10 (cdecl, no arguments; plain ret): call InitBreadSulfurmine (0x48BE20), then atexit of the destructor 0x48BE60; eax is the
   atexit result. The wrapper's shape is the one of RegisterAtExit (the tail is at 0x48BE50). */
int CSupplyPriorityVar::RegisterBreadSulfurmine() { return RegisterAtExit(&InitBreadSulfurmine, EXE_ADDRESS(0x0048BE60u)); }
/* 0x48BE80 (cdecl, no arguments; plain ret): call InitBreadStonemine (0x48BE90), then atexit of the destructor 0x48BED0 */
int CSupplyPriorityVar::RegisterBreadStonemine() { return RegisterAtExit(&InitBreadStonemine, EXE_ADDRESS(0x0048BED0u)); }
int CSupplyPriorityVar::RegisterCoalAmmomakerhut() { return RegisterAtExit(&InitCoalAmmomakerhut, EXE_ADDRESS(0x0048B610u)); }     /* 0x48B5C0 */
int CSupplyPriorityVar::RegisterIronbarWeaponsmith() { return RegisterAtExit(&InitIronbarWeaponsmith, EXE_ADDRESS(0x0048B680u)); }   /* 0x48B630 */
int CSupplyPriorityVar::RegisterIronbarToolsmith() { return RegisterAtExit(&InitIronbarToolsmith, EXE_ADDRESS(0x0048B6F0u)); }     /* 0x48B6A0 */
int CSupplyPriorityVar::RegisterGrainDonkeyfarm() { return RegisterAtExit(&InitGrainDonkeyfarm, EXE_ADDRESS(0x0048BA00u)); }      /* 0x48B9B0 */
int CSupplyPriorityVar::RegisterGrainMill() { return RegisterAtExit(&InitGrainMill, EXE_ADDRESS(0x0048BA70u)); }                  /* 0x48BA20 */
int CSupplyPriorityVar::RegisterWaterBakery() { return RegisterAtExit(&InitWaterBakery, EXE_ADDRESS(0x0048BAE0u)); }              /* 0x48BA90 */
int CSupplyPriorityVar::RegisterWaterAnimalfarm() { return RegisterAtExit(&InitWaterAnimalfarm, EXE_ADDRESS(0x0048BB50u)); }      /* 0x48BB00 */
int CSupplyPriorityVar::RegisterWaterDonkeyfarm() { return RegisterAtExit(&InitWaterDonkeyfarm, EXE_ADDRESS(0x0048BBC0u)); }      /* 0x48BB70 */
int CSupplyPriorityVar::RegisterWaterMeadmakerhut() { return RegisterAtExit(&InitWaterMeadmakerhut, EXE_ADDRESS(0x0048BC30u)); }  /* 0x48BBE0 */
int CSupplyPriorityVar::RegisterWaterTequilamakehut() { return RegisterAtExit(&InitWaterTequilamakehut, EXE_ADDRESS(0x0048BCA0u)); } /* 0x48BC50 */
int CSupplyPriorityVar::RegisterBreadCoalmine() { return RegisterAtExit(&InitBreadCoalmine, EXE_ADDRESS(0x0048BD10u)); }          /* 0x48BCC0 */
int CSupplyPriorityVar::RegisterBreadGoldmine() { return RegisterAtExit(&InitBreadGoldmine, EXE_ADDRESS(0x0048BD80u)); }          /* 0x48BD30 */
int CSupplyPriorityVar::RegisterBreadIronmine() { return RegisterAtExit(&InitBreadIronmine, EXE_ADDRESS(0x0048BDF0u)); }          /* 0x48BDA0 */

}

int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatCoalmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterMeatCoalmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatGoldmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterMeatGoldmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatIronmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterMeatIronmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatSulfurmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterMeatSulfurmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatStonemine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterMeatStonemine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishCoalmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterFishCoalmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishGoldmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterFishGoldmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishIronmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterFishIronmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishSulfurmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterFishSulfurmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishStonemine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterFishStonemine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalToolsmith() { return game::ecosector::supply::CSupplyPriorityVar::RegisterCoalToolsmith(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalIronmelt() { return game::ecosector::supply::CSupplyPriorityVar::RegisterCoalIronmelt(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalGoldmelt() { return game::ecosector::supply::CSupplyPriorityVar::RegisterCoalGoldmelt(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarShipyard() { return game::ecosector::supply::CSupplyPriorityVar::RegisterIronbarShipyard(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarVehiclehall() { return game::ecosector::supply::CSupplyPriorityVar::RegisterIronbarVehiclehall(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogAmmomakerhut() { return game::ecosector::supply::CSupplyPriorityVar::RegisterLogAmmomakerhut(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogCharcoalmaker() { return game::ecosector::supply::CSupplyPriorityVar::RegisterLogCharcoalmaker(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogSawmill() { return game::ecosector::supply::CSupplyPriorityVar::RegisterLogSawmill(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainAnimalranch() { return game::ecosector::supply::CSupplyPriorityVar::RegisterGrainAnimalranch(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadSulfurmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterBreadSulfurmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadStonemine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterBreadStonemine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalAmmomakerhut() { return game::ecosector::supply::CSupplyPriorityVar::RegisterCoalAmmomakerhut(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarWeaponsmith() { return game::ecosector::supply::CSupplyPriorityVar::RegisterIronbarWeaponsmith(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarToolsmith() { return game::ecosector::supply::CSupplyPriorityVar::RegisterIronbarToolsmith(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainDonkeyfarm() { return game::ecosector::supply::CSupplyPriorityVar::RegisterGrainDonkeyfarm(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainMill() { return game::ecosector::supply::CSupplyPriorityVar::RegisterGrainMill(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterBakery() { return game::ecosector::supply::CSupplyPriorityVar::RegisterWaterBakery(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterAnimalfarm() { return game::ecosector::supply::CSupplyPriorityVar::RegisterWaterAnimalfarm(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterDonkeyfarm() { return game::ecosector::supply::CSupplyPriorityVar::RegisterWaterDonkeyfarm(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterMeadmakerhut() { return game::ecosector::supply::CSupplyPriorityVar::RegisterWaterMeadmakerhut(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterTequilamakehut() { return game::ecosector::supply::CSupplyPriorityVar::RegisterWaterTequilamakehut(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadCoalmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterBreadCoalmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadGoldmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterBreadGoldmine(); }
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadIronmine() { return game::ecosector::supply::CSupplyPriorityVar::RegisterBreadIronmine(); }

/* 0x48B3C0 (thiscall, eight stack arguments, ret 0x20): the constructor as a hook thunk; the object is returned in eax */
game::ecosector::supply::CSupplyPriorityVar *CC_THISCALL S4R_CSupplyPriorityVar_Ctor(game::ecosector::supply::CSupplyPriorityVar *self,
    const char *section, const char *key, int shared, int byTribe0, int byTribe1, int byTribe2, int byTribe3, int byTribe4)
{
    new (self) game::ecosector::supply::CSupplyPriorityVar(section, key, shared, byTribe0, byTribe1, byTribe2, byTribe3, byTribe4);
    /* not a tail call: the object is returned in eax, as the original leaves it there */
    S4R_NO_TAIL_JUMP();
    return self;
}
