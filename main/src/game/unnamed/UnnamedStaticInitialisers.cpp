/* game/unnamed/UnnamedStaticInitialisers.cpp - the four static initialisers of UnnamedStaticInitialisers.hpp */
#include "game/ecosector/supply/SupplyPriorityVars.hpp"
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/unnamed/UnnamedStaticInitialisers.hpp"

namespace {

const uintptr_t kDwordPairAddress = 0x007792C8u;
const uintptr_t kKindFlagTableAddress = 0x00681CF8u;
const uintptr_t kConfigVarOnceFlagsAddress = 0x007793E9u;

void WriteKindFlag(uint32_t kind, uint8_t value)
{
    *reinterpret_cast<uint8_t *>(kKindFlagTableAddress + kind) = value;
}

} /* namespace */

int32_t CC_CDECL S4R_ZeroDwordPairAt7792C8()
{
    *reinterpret_cast<uint32_t *>(kDwordPairAddress) = 0;
    *reinterpret_cast<uint32_t *>(kDwordPairAddress + 4) = 0;
    return 0;
}

/* The writes of the listing, in its order: the first nine kinds get 0x12, then single kinds get 1 and 5, and four kinds get 0x11. */
void CC_CDECL S4R_KindFlagTableAt681CF8_Init()
{
    for (uint32_t kind = 0; kind <= 8; ++kind) {
        WriteKindFlag(kind, 0x12);
    }
    WriteKindFlag(0x10, 1);
    WriteKindFlag(0x30, 1);
    WriteKindFlag(0x18, 1);
    WriteKindFlag(0x19, 1);
    WriteKindFlag(0x12, 1);
    WriteKindFlag(0x15, 1);
    WriteKindFlag(0x40, 1);
    WriteKindFlag(0x41, 1);
    WriteKindFlag(0x14, 1);
    WriteKindFlag(0x90, 1);
    WriteKindFlag(0x91, 1);
    WriteKindFlag(0x17, 1);
    WriteKindFlag(0x60, 1);
    WriteKindFlag(0x61, 1);
    WriteKindFlag(0x62, 1);
    WriteKindFlag(0x63, 1);
    WriteKindFlag(0x1C, 1);
    WriteKindFlag(0x1D, 1);
    WriteKindFlag(0x20, 5);
    WriteKindFlag(0x11, 5);
    WriteKindFlag(0x21, 5);
    WriteKindFlag(0x23, 5);
    WriteKindFlag(0x81, 0x11);
    WriteKindFlag(0x80, 0x11);
    WriteKindFlag(0x50, 0x11);
    WriteKindFlag(0x51, 0x11);
}

void CC_CDECL S4R_ConfigVarOnceGuardAt779818()
{
    config::CConfigVar::OnceVtableGuard(kConfigVarOnceFlagsAddress, 0x01, reinterpret_cast<uintptr_t>(&game::ecosector::supply::SupplyPriorityVars::At(
        game::ecosector::supply::SupplyPriorityVariable::CoalWeaponsmith)));
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_UnloadPassengersOfBucketsHead()
{
    const int32_t id = *reinterpret_cast<const int32_t *>(&game::simulation::FlyingEntityBuckets::Instance());
    game::simulation::IFlyingEntity *const entity =
        reinterpret_cast<game::simulation::IFlyingEntity *>(game::simulation::FlyingEntityOfId(id));
    entity->UnloadPassengers();
}
