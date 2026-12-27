/**
 * @file CPlayerKindCursor.cpp
 * @brief CPlayerKindCursor (CPlayerKindCursor.hpp): the three Next functions 0x50BCD0, 0x50BFA0 and 0x50C270.
 */
#include "s4.h"
#include "game/ai/CPlayerKindCursor.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/simulation/CSettlers.hpp"

using game::simulation::ObjectFlags;

namespace game::ai {

namespace {

/* the next id of an object's chain: the word at +0x2A (MovingEntity::nextListId; a building's nextInList is the same word) */
uint32_t ChainNext(uint32_t id)
{
    return static_cast<const game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id])->nextListId;
}

/* the object counts when its dword at +0x14 has bit 24 or 25 set (0x3000000) */
bool CountsForKind(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id]->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
}

/* the word table at 0x732058, index kind + 6 * player: the list head of the kind of the player (0 when none) */
uint32_t WordHead(uint32_t player, uint32_t kind)
{
    return game::simulation::KindHeadTable::Head(kind, player);
}

} /* namespace */

/* the shared walk of 0x50BCD0, 0x50BFA0 and 0x50C270. The chain of found is walked first; when it ends, the kind counts up (past
   kindLimit the cursor is done: found and the result are 0) and the first object of the kind is headOf(player, kind); a kind with no
   object is skipped. An object of the chain that lacks the counting bits is skipped too. */
template <typename HeadOf>
uint32_t CPlayerKindCursor::NextWith(HeadOf headOf, bool skipChainAtZero)
{
    uint32_t candidate = (skipChainAtZero && found == 0) ? 0 : ChainNext(found);
    for (;;) {
        if (candidate == 0) {
            ++kind;
            if (static_cast<int32_t>(kind) > kindLimit) {
                found = 0;
                return 0;
            }
            candidate = headOf(player, kind);
            if (candidate == 0)
                continue;
        }
        if (CountsForKind(candidate)) {
            found = candidate;
            return candidate;
        }
        candidate = ChainNext(candidate);
    }
}

/* 0x50BCD0 (thiscall; ret 0): NextSettler. See the header. */
uint32_t CPlayerKindCursor::NextSettler()
{
    return NextWith(
        [](uint32_t p, uint32_t k) { return game::simulation::CSettlers::Instance().Lookup(p, k); }, false);
}

/* 0x50BFA0 (thiscall; ret 0): NextWordHead. See the header. */
uint32_t CPlayerKindCursor::NextWordHead()
{
    return NextWith([](uint32_t p, uint32_t k) { return WordHead(p, k); }, false);
}

/* 0x50C270 (thiscall; ret 0): NextBuilding. See the header. The original tests found first: 0 goes straight to the kind counter. */
uint32_t CPlayerKindCursor::NextBuilding()
{
    return NextWith(
        [](uint32_t p, uint32_t k) {
            return static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(p), static_cast<int>(k)));
        },
        true);
}

/* 0x50C1A0 (thiscall; ret 0): SeekCounted. See the header. The loop tests found first (the original's order). */
uint32_t CPlayerKindCursor::SeekCounted()
{
    uint32_t id = found;
    while (id != 0 && !CountsForKind(id))
        id = ChainNext(id);
    found = id;
    return id;
}

/* 0x50BED0 (thiscall; ret 0): SeekCountedAfterFound. See the header. The original reads the next id of found first, then loops
   on the test only: bug of the original kept, an object without the counting bits is never left (BUGS.md row 242). Reached from
   0x50BF00 only when found does not count. */
uint32_t CPlayerKindCursor::SeekCountedAfterFound()
{
    uint32_t id = ChainNext(found);
    while (id != 0 && !CountsForKind(id)) {
        /* bug of the original kept: no ChainNext here, so the same id is tested again. The empty asm keeps the compiler from
           assuming the loop ends (forward progress), so the endless loop stays a loop. */
        __asm__ volatile("" ::: "memory");
    }
    found = id;
    return id;
}

} /* namespace game::ai */

uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekCounted(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->SeekCounted();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextSettler(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->NextSettler();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextWordHead(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->NextWordHead();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_NextBuilding(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->NextBuilding();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekCountedAfterFound(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->SeekCountedAfterFound();
    S4R_NO_TAIL_JUMP();
    return result;
}
