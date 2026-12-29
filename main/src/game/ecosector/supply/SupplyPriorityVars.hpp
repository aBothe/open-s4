/* game/ecosector/supply/SupplyPriorityVars.hpp - SupplyPriorityVars: the 35 variables of the section BUILDINGSUPPLYPRIORITY, by their
   key <GOOD>_<BUILDING> (keys from their static initializers;
   in the original each variable is a global of its own) */
#ifndef S4R_SUPPLYPRIORITYVARS_HPP
#define S4R_SUPPLYPRIORITYVARS_HPP

#include "game/ecosector/supply/CSupplyPriorityVar.hpp"
#include "game/ecosector/supply/SupplyPriorityVariable.hpp"

namespace game::ecosector::supply {

struct SupplyPriorityVars {
    static CSupplyPriorityVar &At(SupplyPriorityVariable variable)
    {
        return reinterpret_cast<CSupplyPriorityVar *>(storage_)[static_cast<uint32_t>(variable)];
    }

    static const CSupplyPriorityVar &BreadCoalmine() { return At(SupplyPriorityVariable::BreadCoalmine); }
    static const CSupplyPriorityVar &BreadGoldmine() { return At(SupplyPriorityVariable::BreadGoldmine); }
    static const CSupplyPriorityVar &BreadIronmine() { return At(SupplyPriorityVariable::BreadIronmine); }
    static const CSupplyPriorityVar &BreadStonemine() { return At(SupplyPriorityVariable::BreadStonemine); }
    static const CSupplyPriorityVar &BreadSulfurmine() { return At(SupplyPriorityVariable::BreadSulfurmine); }
    static const CSupplyPriorityVar &CoalAmmomakerhut() { return At(SupplyPriorityVariable::CoalAmmomakerhut); }
    static const CSupplyPriorityVar &CoalGoldmelt() { return At(SupplyPriorityVariable::CoalGoldmelt); }
    static const CSupplyPriorityVar &CoalIronmelt() { return At(SupplyPriorityVariable::CoalIronmelt); }
    static const CSupplyPriorityVar &CoalToolsmith() { return At(SupplyPriorityVariable::CoalToolsmith); }
    static const CSupplyPriorityVar &CoalWeaponsmith() { return At(SupplyPriorityVariable::CoalWeaponsmith); }
    static const CSupplyPriorityVar &FishCoalmine() { return At(SupplyPriorityVariable::FishCoalmine); }
    static const CSupplyPriorityVar &FishGoldmine() { return At(SupplyPriorityVariable::FishGoldmine); }
    static const CSupplyPriorityVar &FishIronmine() { return At(SupplyPriorityVariable::FishIronmine); }
    static const CSupplyPriorityVar &FishStonemine() { return At(SupplyPriorityVariable::FishStonemine); }
    static const CSupplyPriorityVar &FishSulfurmine() { return At(SupplyPriorityVariable::FishSulfurmine); }
    static const CSupplyPriorityVar &GrainAnimalranch() { return At(SupplyPriorityVariable::GrainAnimalranch); }
    static const CSupplyPriorityVar &GrainDonkeyfarm() { return At(SupplyPriorityVariable::GrainDonkeyfarm); }
    static const CSupplyPriorityVar &GrainMill() { return At(SupplyPriorityVariable::GrainMill); }
    static const CSupplyPriorityVar &IronbarShipyard() { return At(SupplyPriorityVariable::IronbarShipyard); }
    static const CSupplyPriorityVar &IronbarToolsmith() { return At(SupplyPriorityVariable::IronbarToolsmith); }
    static const CSupplyPriorityVar &IronbarVehiclehall() { return At(SupplyPriorityVariable::IronbarVehiclehall); }
    static const CSupplyPriorityVar &IronbarWeaponsmith() { return At(SupplyPriorityVariable::IronbarWeaponsmith); }
    static const CSupplyPriorityVar &LogAmmomakerhut() { return At(SupplyPriorityVariable::LogAmmomakerhut); }
    static const CSupplyPriorityVar &LogCharcoalmaker() { return At(SupplyPriorityVariable::LogCharcoalmaker); }
    static const CSupplyPriorityVar &LogSawmill() { return At(SupplyPriorityVariable::LogSawmill); }
    static const CSupplyPriorityVar &MeatCoalmine() { return At(SupplyPriorityVariable::MeatCoalmine); }
    static const CSupplyPriorityVar &MeatGoldmine() { return At(SupplyPriorityVariable::MeatGoldmine); }
    static const CSupplyPriorityVar &MeatIronmine() { return At(SupplyPriorityVariable::MeatIronmine); }
    static const CSupplyPriorityVar &MeatStonemine() { return At(SupplyPriorityVariable::MeatStonemine); }
    static const CSupplyPriorityVar &MeatSulfurmine() { return At(SupplyPriorityVariable::MeatSulfurmine); }
    static const CSupplyPriorityVar &WaterAnimalfarm() { return At(SupplyPriorityVariable::WaterAnimalfarm); }
    static const CSupplyPriorityVar &WaterBakery() { return At(SupplyPriorityVariable::WaterBakery); }
    static const CSupplyPriorityVar &WaterDonkeyfarm() { return At(SupplyPriorityVariable::WaterDonkeyfarm); }
    static const CSupplyPriorityVar &WaterMeadmakerhut() { return At(SupplyPriorityVariable::WaterMeadmakerhut); }
    static const CSupplyPriorityVar &WaterTequilamakehut() { return At(SupplyPriorityVariable::WaterTequilamakehut); }

    /* the once-guard bits of the destructors that reset the variables at exit (startup/InitialiserList.inc), eight a byte
       (the exe's bytes at 0x7793E8 to 0x7793EC, initially 0) */
    static uint8_t &DestructionFlags(uint32_t byte) { return destructionFlags_[byte]; }

private:
    static_assert(sizeof(CSupplyPriorityVar) == 0x20, "CSupplyPriorityVar is 0x20 bytes");
    static inline uint8_t destructionFlags_[5] = {};
    alignas(4) static inline uint8_t storage_[sizeof(CSupplyPriorityVar) *
                                             static_cast<uint32_t>(SupplyPriorityVariable::Count)] = {};
};

}

#endif
