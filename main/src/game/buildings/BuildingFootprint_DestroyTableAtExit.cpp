/* game/buildings/BuildingFootprint_DestroyTableAtExit.cpp - 0x420680, the at-exit destructor of the building table at 0x68CFB0
 * (415 records of 0x350 bytes). The original's guard byte is 0x68CFA8, bit 0. The element destructor is 0x4207C0, which the port
 * reaches as game::unnamed::Lists4207C0::Release (thiscall, no arguments, on the record address). */
#include "msvc6.h"
#include "msvc6_ehvec.h"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/unnamed/Lists4207C0.hpp"

namespace game::buildings {

namespace {

/* the guard byte of the at-exit destructor (bit 0) */
uint8_t &TableDestroyGuard()
{
    return *reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x0068CFA8u));
}

/* the table of 415 records at 0x68CFB0 */
constexpr uint32_t kTableCount = 0x19Fu;

/* the element destructor 0x4207C0 as the CRT iterator calls it (thiscall, the record address) */
void CC_THISCALL ReleaseRecordLists(void *record)
{
    reinterpret_cast<game::unnamed::Lists4207C0 *>(record)->Release();
}

} /* namespace */

/* 0x420680: the guard bit is set before the iterator runs, as the original does */
void BuildingFootprint::DestroyTableAtExit()
{
    uint8_t &guard = TableDestroyGuard();
    if ((guard & 1u) != 0)
        return;
    guard = static_cast<uint8_t>(guard | 1u);
    msvc6::EhVectorDestructorIterator(static_cast<void *>(&At(0)), sizeof(BuildingFootprint), static_cast<int32_t>(kTableCount), ReleaseRecordLists);
}

} /* namespace game::buildings */

/* 0x420680 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_BuildingFootprint_DestroyTableAtExit(void)
{
    game::buildings::BuildingFootprint::DestroyTableAtExit();
    S4R_NO_TAIL_JUMP();
}
