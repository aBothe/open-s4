/* game/ecosector/supply/SupplyPriorityVars.hpp - SupplyPriorityVars: the 35 variables of the section BUILDINGSUPPLYPRIORITY, by their
   key <GOOD>_<BUILDING> (addresses and keys from their static initializers) */
#ifndef S4R_SUPPLYPRIORITYVARS_HPP
#define S4R_SUPPLYPRIORITYVARS_HPP

#include "game/ecosector/supply/CSupplyPriorityVar.hpp"

namespace game::ecosector::supply {

struct SupplyPriorityVars {
    static const CSupplyPriorityVar &BreadCoalmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007795B0)); }
    static const CSupplyPriorityVar &BreadGoldmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779618)); }
    static const CSupplyPriorityVar &BreadIronmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779738)); }
    static const CSupplyPriorityVar &BreadStonemine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779798)); }
    static const CSupplyPriorityVar &BreadSulfurmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007796B8)); }
    static const CSupplyPriorityVar &CoalAmmomakerhut() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007797B8)); }
    static const CSupplyPriorityVar &CoalGoldmelt() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007793F0)); }
    static const CSupplyPriorityVar &CoalIronmelt() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007795D8)); }
    static const CSupplyPriorityVar &CoalToolsmith() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779430)); }
    static const CSupplyPriorityVar &CoalWeaponsmith() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779818)); }
    static const CSupplyPriorityVar &FishCoalmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007797D8)); }
    static const CSupplyPriorityVar &FishGoldmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779490)); }
    static const CSupplyPriorityVar &FishIronmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007794B0)); }
    static const CSupplyPriorityVar &FishStonemine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779658)); }
    static const CSupplyPriorityVar &FishSulfurmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007797F8)); }
    static const CSupplyPriorityVar &GrainAnimalranch() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779590)); }
    static const CSupplyPriorityVar &GrainDonkeyfarm() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779450)); }
    static const CSupplyPriorityVar &GrainMill() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779638)); }
    static const CSupplyPriorityVar &IronbarShipyard() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007794D0)); }
    static const CSupplyPriorityVar &IronbarToolsmith() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779550)); }
    static const CSupplyPriorityVar &IronbarVehiclehall() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007795F8)); }
    static const CSupplyPriorityVar &IronbarWeaponsmith() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779470)); }
    static const CSupplyPriorityVar &LogAmmomakerhut() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779410)); }
    static const CSupplyPriorityVar &LogCharcoalmaker() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779838)); }
    static const CSupplyPriorityVar &LogSawmill() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779758)); }
    static const CSupplyPriorityVar &MeatCoalmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779718)); }
    static const CSupplyPriorityVar &MeatGoldmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779530)); }
    static const CSupplyPriorityVar &MeatIronmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779778)); }
    static const CSupplyPriorityVar &MeatStonemine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007796D8)); }
    static const CSupplyPriorityVar &MeatSulfurmine() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779698)); }
    static const CSupplyPriorityVar &WaterAnimalfarm() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007796F8)); }
    static const CSupplyPriorityVar &WaterBakery() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x007794F0)); }
    static const CSupplyPriorityVar &WaterDonkeyfarm() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779570)); }
    static const CSupplyPriorityVar &WaterMeadmakerhut() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779678)); }
    static const CSupplyPriorityVar &WaterTequilamakehut() { return GAME_VAR(CSupplyPriorityVar, EXE_ADDRESS(0x00779510)); }
};

}

#endif
