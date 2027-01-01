/**
 * @file CPlayerKindCursor_Begin.cpp
 * @brief The start functions of CPlayerKindCursor (CPlayerKindCursor.hpp): 0x50BC80 (BeginSettler), 0x50BF50 (BeginWordHead),
 *        0x50C220 (BeginBuilding) and 0x50BEB0 (SeekWordHead).
 */
#include "msvc6.h"
#include "game/ai/CPlayerKindCursor.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/simulation/CSettlers.hpp"

using game::simulation::ObjectFlags;

namespace game::ai {

namespace {

/* the object counts when its dword at +0x14 has bit 24 or 25 set (0x3000000), as in CPlayerKindCursor.cpp */
bool CountsForKind(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id]->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
}

} /* namespace */

/* 0x50BC80 (thiscall; ret 0): BeginSettler. kind = startKind and found = CSettlers::Lookup(player, kind). When found is 0 or does
   not count, NextSettler (0x50BCD0) runs. The result in eax is found when it counts, and NextSettler's result
   otherwise. */
uint32_t CPlayerKindCursor::BeginSettler()
{
    kind = startKind;
    found = game::simulation::CSettlers::Instance().Lookup(player, kind);
    if (found != 0 && CountsForKind(found))
        return found;
    return NextSettler();
}

/* 0x50BF50 (thiscall; ret 0): BeginWordHead. The same start with the word table head of (kind, player) at 0x732058 and
   NextWordHead (0x50BFA0). */
uint32_t CPlayerKindCursor::BeginWordHead()
{
    kind = startKind;
    found = game::simulation::KindHeadTable::Head(kind, player);
    if (found != 0 && CountsForKind(found))
        return found;
    return NextWordHead();
}

/* 0x50C220 (thiscall; ret 0): BeginBuilding. The same start with CBuildingLists::FirstObject(player, kind) (0x426020 on 0x6E4F80)
   and NextBuilding (0x50C270). */
uint32_t CPlayerKindCursor::BeginBuilding()
{
    kind = startKind;
    found = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(player), static_cast<int>(kind)));
    if (found != 0 && CountsForKind(found))
        return found;
    return NextBuilding();
}

/* 0x50BEB0 (thiscall, no arguments; ret 0): SeekWordHead (the name is a guess). found = the word table head of (kind, player), kind
   being the cursor's current kind (not startKind). A head that is 0 or counts is the result; otherwise SeekCountedAfterFound (0x50BED0,
   bug of the original kept) runs. Returns found. */
uint32_t CPlayerKindCursor::SeekWordHead()
{
    found = game::simulation::KindHeadTable::Head(kind, player);
    if (found == 0 || CountsForKind(found))
        return found;
    return SeekCountedAfterFound();
}

} /* namespace game::ai */

uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginSettler(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->BeginSettler();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginWordHead(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->BeginWordHead();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_BeginBuilding(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->BeginBuilding();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekWordHead(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->SeekWordHead();
    S4R_NO_TAIL_JUMP();
    return result;
}
