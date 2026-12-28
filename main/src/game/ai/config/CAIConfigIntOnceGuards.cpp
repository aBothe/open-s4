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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "config/CConfigVar.hpp"
#include "game/ai/config/CAIConfigInt.hpp"

namespace {

const uintptr_t kFlagsDarkTribeManakopterConfig = EXE_ADDRESS(0x0072C358u);
const uintptr_t kFlagsDarkTribeManaCost = EXE_ADDRESS(0x00731D98u);
const uintptr_t kFlagsDarkTribeManakopterStats = EXE_ADDRESS(0x00732C58u);

const uintptr_t kObjectDTManakopterRequiredMana = EXE_ADDRESS(0x0072C380u);
const uintptr_t kObjectDTManakopterRequiredBoards = EXE_ADDRESS(0x0072C360u);
const uintptr_t kObjectDTManakopterRequiredIron = EXE_ADDRESS(0x0072C370u);
const uintptr_t kObjectDTManaCostRot = EXE_ADDRESS(0x00731DA0u);
const uintptr_t kObjectDTManaCostTeleport = EXE_ADDRESS(0x00731DB0u);
const uintptr_t kObjectDTManaCostEnslave = EXE_ADDRESS(0x00731DC0u);
const uintptr_t kObjectDTShamanManaPool = EXE_ADDRESS(0x00731DD0u);
const uintptr_t kObjectDTManakopterHitpoints = EXE_ADDRESS(0x00732C70u);
const uintptr_t kObjectDTManakopterArmor = EXE_ADDRESS(0x00732C60u);

} /* namespace */

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredMana()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManakopterConfig, 0x01, kObjectDTManakopterRequiredMana);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredBoards()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManakopterConfig, 0x02, kObjectDTManakopterRequiredBoards);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterRequiredIron()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManakopterConfig, 0x04, kObjectDTManakopterRequiredIron);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostRot()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManaCost, 0x01, kObjectDTManaCostRot);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostTeleport()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManaCost, 0x02, kObjectDTManaCostTeleport);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManaCostEnslave()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManaCost, 0x04, kObjectDTManaCostEnslave);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardShamanManaPool()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManaCost, 0x08, kObjectDTShamanManaPool);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterHitpoints()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManakopterStats, 0x01, kObjectDTManakopterHitpoints);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAIConfigInt_OnceGuardManakopterArmor()
{
    config::CConfigVar::OnceVtableGuard(kFlagsDarkTribeManakopterStats, 0x02, kObjectDTManakopterArmor);
    S4R_NO_TAIL_JUMP();
}
