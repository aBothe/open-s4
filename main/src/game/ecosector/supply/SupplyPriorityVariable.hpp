/* game/ecosector/supply/SupplyPriorityVariable.hpp - SupplyPriorityVariable: the names of the variables of the section
   BUILDINGSUPPLYPRIORITY, <good><building> */
#ifndef S4R_SUPPLYPRIORITYVARIABLE_HPP
#define S4R_SUPPLYPRIORITYVARIABLE_HPP

#include <stdint.h>

namespace game::ecosector::supply {

enum class SupplyPriorityVariable : uint32_t {
    CoalGoldmelt,
    LogAmmomakerhut,
    CoalToolsmith,
    GrainDonkeyfarm,
    IronbarWeaponsmith,
    FishGoldmine,
    FishIronmine,
    IronbarShipyard,
    WaterBakery,
    WaterTequilamakehut,
    MeatGoldmine,
    IronbarToolsmith,
    WaterDonkeyfarm,
    GrainAnimalranch,
    BreadCoalmine,
    CoalIronmelt,
    IronbarVehiclehall,
    BreadGoldmine,
    GrainMill,
    FishStonemine,
    WaterMeadmakerhut,
    MeatSulfurmine,
    BreadSulfurmine,
    MeatStonemine,
    WaterAnimalfarm,
    MeatCoalmine,
    BreadIronmine,
    LogSawmill,
    MeatIronmine,
    BreadStonemine,
    CoalAmmomakerhut,
    FishCoalmine,
    FishSulfurmine,
    CoalWeaponsmith,
    LogCharcoalmaker,
    Count
};

} // namespace game::ecosector::supply

#endif
