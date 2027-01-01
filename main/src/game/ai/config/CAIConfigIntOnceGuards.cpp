/* game/ai/config/CAIConfigIntOnceGuards.cpp - the once-guards of the static CAIConfigInt objects (nine of them, cdecl, no arguments,
 * ret 0). Each tests one bit of a flag byte; when the bit is clear it sets it and stores the CConfigVar vptr 0x5C5A40 into the object
 * (CConfigVar::SetVtableOnly, the original's 0x431300 / 0x48B430). The original's callers are the game's static initialisers; they
 * read nothing from eax, so the thunks return nothing.
 *   0x431380: bit 0x01 of 0x72C358, object 0x72C380 (DTManakopterRequiredMana)
 *   0x4313E0: bit 0x02 of 0x72C358, object 0x72C360 (DTManakopterRequiredBoards)
 *   0x431440: bit 0x04 of 0x72C358, object 0x72C370 (DTManakopterRequiredIron)
 *   0x4599B0: bit 0x01 of 0x731D98, object 0x731DA0 (DTManaCostRot)
 *   0x459A10: bit 0x02 of 0x731D98, object 0x731DB0 (DTManaCostTeleport)
 *   0x459A70: bit 0x04 of 0x731D98, object 0x731DC0 (DTManaCostEnslave)
 *   0x459AD0: bit 0x08 of 0x731D98, object 0x731DD0 (DTShamanManaPool)
 *   0x46F640: bit 0x01 of 0x732C58, object 0x732C70 (DTManakopterHitpoints)
 *   0x46F6A0: bit 0x02 of 0x732C58, object 0x732C60 (DTManakopterArmor)
 * The flag bytes are the guards' own state; their names come from the objects they guard (see CAIConfigInt.hpp).
 */
#include "msvc6.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigInt.hpp"

using game::ai::config::CAIConfigInt;

namespace {

uint8_t flagsDarkTribeManakopterConfig = 0; /* 0x72C358 */
uint8_t flagsDarkTribeManaCost = 0; /* 0x731D98 */
uint8_t flagsDarkTribeManakopterStats = 0; /* 0x732C58 */

uintptr_t ObjectDTManakopterRequiredMana() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManakopterRequiredManaVar()); }
uintptr_t ObjectDTManakopterRequiredBoards() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManakopterRequiredBoardsVar()); }
uintptr_t ObjectDTManakopterRequiredIron() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManakopterRequiredIronVar()); }
uintptr_t ObjectDTManaCostRot() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManaCostRotVar()); }
uintptr_t ObjectDTManaCostTeleport() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManaCostTeleportVar()); }
uintptr_t ObjectDTManaCostEnslave() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManaCostEnslaveVar()); }
uintptr_t ObjectDTShamanManaPool() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTShamanManaPoolVar()); }
uintptr_t ObjectDTManakopterHitpoints() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManakopterHitpointsVar()); }
uintptr_t ObjectDTManakopterArmor() { return reinterpret_cast<uintptr_t>(&CAIConfigInt::DTManakopterArmorVar()); }

} /* namespace */

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredMana()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManakopterConfig), 0x01, ObjectDTManakopterRequiredMana());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredBoards()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManakopterConfig), 0x02, ObjectDTManakopterRequiredBoards());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredIron()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManakopterConfig), 0x04, ObjectDTManakopterRequiredIron());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostRot()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManaCost), 0x01, ObjectDTManaCostRot());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostTeleport()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManaCost), 0x02, ObjectDTManaCostTeleport());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostEnslave()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManaCost), 0x04, ObjectDTManaCostEnslave());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardShamanManaPool()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManaCost), 0x08, ObjectDTShamanManaPool());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterHitpoints()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManakopterStats), 0x01, ObjectDTManakopterHitpoints());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterArmor()
{
    config::CConfigVar::OnceVtableGuard(reinterpret_cast<uintptr_t>(&flagsDarkTribeManakopterStats), 0x02, ObjectDTManakopterArmor());
    S4R_NO_TAIL_JUMP();
}
