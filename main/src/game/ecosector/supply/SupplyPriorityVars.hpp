/* game/ecosector/supply/SupplyPriorityVars.hpp - SupplyPriorityVars: the 35 variables of the section BUILDINGSUPPLYPRIORITY, by their
   key <GOOD>_<BUILDING> (addresses and keys from their static initializers) */
#ifndef S4R_SUPPLYPRIORITYVARS_HPP
#define S4R_SUPPLYPRIORITYVARS_HPP

#include "game/ecosector/supply/CSupplyPriorityVar.hpp"

namespace game::ecosector::supply {

struct SupplyPriorityVars {
    static const CSupplyPriorityVar &BreadCoalmine() { return GAME_VAR(CSupplyPriorityVar, 0x007795B0u); }
    static const CSupplyPriorityVar &BreadGoldmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779618u); }
    static const CSupplyPriorityVar &BreadIronmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779738u); }
    static const CSupplyPriorityVar &BreadStonemine() { return GAME_VAR(CSupplyPriorityVar, 0x00779798u); }
    static const CSupplyPriorityVar &BreadSulfurmine() { return GAME_VAR(CSupplyPriorityVar, 0x007796B8u); }
    static const CSupplyPriorityVar &CoalAmmomakerhut() { return GAME_VAR(CSupplyPriorityVar, 0x007797B8u); }
    static const CSupplyPriorityVar &CoalGoldmelt() { return GAME_VAR(CSupplyPriorityVar, 0x007793F0u); }
    static const CSupplyPriorityVar &CoalIronmelt() { return GAME_VAR(CSupplyPriorityVar, 0x007795D8u); }
    static const CSupplyPriorityVar &CoalToolsmith() { return GAME_VAR(CSupplyPriorityVar, 0x00779430u); }
    static const CSupplyPriorityVar &CoalWeaponsmith() { return GAME_VAR(CSupplyPriorityVar, 0x00779818u); }
    static const CSupplyPriorityVar &FishCoalmine() { return GAME_VAR(CSupplyPriorityVar, 0x007797D8u); }
    static const CSupplyPriorityVar &FishGoldmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779490u); }
    static const CSupplyPriorityVar &FishIronmine() { return GAME_VAR(CSupplyPriorityVar, 0x007794B0u); }
    static const CSupplyPriorityVar &FishStonemine() { return GAME_VAR(CSupplyPriorityVar, 0x00779658u); }
    static const CSupplyPriorityVar &FishSulfurmine() { return GAME_VAR(CSupplyPriorityVar, 0x007797F8u); }
    static const CSupplyPriorityVar &GrainAnimalranch() { return GAME_VAR(CSupplyPriorityVar, 0x00779590u); }
    static const CSupplyPriorityVar &GrainDonkeyfarm() { return GAME_VAR(CSupplyPriorityVar, 0x00779450u); }
    static const CSupplyPriorityVar &GrainMill() { return GAME_VAR(CSupplyPriorityVar, 0x00779638u); }
    static const CSupplyPriorityVar &IronbarShipyard() { return GAME_VAR(CSupplyPriorityVar, 0x007794D0u); }
    static const CSupplyPriorityVar &IronbarToolsmith() { return GAME_VAR(CSupplyPriorityVar, 0x00779550u); }
    static const CSupplyPriorityVar &IronbarVehiclehall() { return GAME_VAR(CSupplyPriorityVar, 0x007795F8u); }
    static const CSupplyPriorityVar &IronbarWeaponsmith() { return GAME_VAR(CSupplyPriorityVar, 0x00779470u); }
    static const CSupplyPriorityVar &LogAmmomakerhut() { return GAME_VAR(CSupplyPriorityVar, 0x00779410u); }
    static const CSupplyPriorityVar &LogCharcoalmaker() { return GAME_VAR(CSupplyPriorityVar, 0x00779838u); }
    static const CSupplyPriorityVar &LogSawmill() { return GAME_VAR(CSupplyPriorityVar, 0x00779758u); }
    static const CSupplyPriorityVar &MeatCoalmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779718u); }
    static const CSupplyPriorityVar &MeatGoldmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779530u); }
    static const CSupplyPriorityVar &MeatIronmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779778u); }
    static const CSupplyPriorityVar &MeatStonemine() { return GAME_VAR(CSupplyPriorityVar, 0x007796D8u); }
    static const CSupplyPriorityVar &MeatSulfurmine() { return GAME_VAR(CSupplyPriorityVar, 0x00779698u); }
    static const CSupplyPriorityVar &WaterAnimalfarm() { return GAME_VAR(CSupplyPriorityVar, 0x007796F8u); }
    static const CSupplyPriorityVar &WaterBakery() { return GAME_VAR(CSupplyPriorityVar, 0x007794F0u); }
    static const CSupplyPriorityVar &WaterDonkeyfarm() { return GAME_VAR(CSupplyPriorityVar, 0x00779570u); }
    static const CSupplyPriorityVar &WaterMeadmakerhut() { return GAME_VAR(CSupplyPriorityVar, 0x00779678u); }
    static const CSupplyPriorityVar &WaterTequilamakehut() { return GAME_VAR(CSupplyPriorityVar, 0x00779510u); }
};

}

#endif
