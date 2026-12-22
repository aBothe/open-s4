/**
 * @file CAITaskForceSquad_PartnerTest.cpp
 * @brief CAITaskForceSquad::PartnerTest (0x515DA0, thiscall, no arguments; ret 0; namespace game::ai::taskforce).
 */
#include "game/map/HexDistance.hpp"
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"

namespace game::ai::taskforce {

namespace {

/* the original 0x514A30 (thiscall, two stack arguments (the low and the high word of a position), ret 8; hooked): it reads the
   position of the object at +0x10 of its this and returns al = 1, or writes -1 twice and returns 0 */
using PositionOut = uint8_t(CC_THISCALL *)(void *self, uint32_t *low, uint32_t *high);
#define AI_TASKFORCE_POSITION_OUT ((PositionOut)0x00514A30)

/* the original 0x516150 (thiscall, one stack argument, ret 4; not rebuilt) */
#define AI_TASKFORCE_FLAG_CALL ((void(CC_THISCALL *)(void *self, uint32_t flag))0x00516150)

/* vtable slot 11 of a task force (thiscall, one stack argument, ret 4) */
void CallSlot11Of(void *self, uint32_t value)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(self);
    reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(vtable[11])(self, value);
}

/* the sector of the tile at a cell index: the tile word table at 0x9A4124, then the record's sector (the low word of the dword at +0) */
uint32_t SectorOfCell(uint32_t cell)
{
    const uint16_t *tileA = game::map::Landscape::Get().TerritoryIndex();
    const uint32_t rec = tileA[cell];
    return game::map::TileRecord::At(rec).Sector();
}

} /* namespace */

/* 0x515DA0 (thiscall, no arguments; ret 0): PartnerTest. The original's positions are the low word (x) and the high word (y) of
   the packed positions from 0x514A30; the cell index is the row times the width at 0x7D8948 plus the column. The return value is
   in al. */
bool CAITaskForceSquad::PartnerTest()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    void *first = *reinterpret_cast<void **>(self + 0x2C);
    if (first == nullptr) {
        CallSlot11Of(this, 0xFFFFFFFFu);
        return false;
    }

    uint32_t low1 = 0, high1 = 0;
    if (AI_TASKFORCE_POSITION_OUT(first, &low1, &high1) == 0) {
        CallSlot11Of(this, 0xFFFFFFFFu);
        return false;
    }
    uint32_t low2 = 0, high2 = 0;
    if (AI_TASKFORCE_POSITION_OUT(this, &low2, &high2) == 0) {
        CallSlot11Of(this, 0xFFFFFFFFu);
        return false;
    }

    const int32_t width = *reinterpret_cast<const int32_t *>(0x007D8948);
    const uint32_t sector2 = SectorOfCell(static_cast<uint32_t>(static_cast<int32_t>(high2) * width + static_cast<int32_t>(low2)));
    /* the original's first cell takes the low word of the first position and the high word of the second (kept as written) */
    const uint32_t cell1 = static_cast<uint32_t>(static_cast<int32_t>(low1) * width + static_cast<int32_t>(high2));
    if (SectorOfCell(cell1) != sector2) {
        CallSlot11Of(this, 0xFFFFFFFFu);
        return false;
    }

    uint32_t flags = *reinterpret_cast<const uint32_t *>(self + 0x38);
    if ((flags & 0x8000000u) != 0) {
        flags &= ~0x8000000u;
        *reinterpret_cast<uint32_t *>(self + 0x38) = flags;
        CallSlot11Of(this, 0xFFFFFFFFu);
    }

    const uint32_t p3 = *reinterpret_cast<const uint32_t *>(self + 0x50);
    if (static_cast<int32_t>(p3) > 0) {
        const int32_t high3 = static_cast<int32_t>(p3) >> 16;
        const uint32_t low3 = p3 & 0xFFFFu;
        const uint32_t cell3 = static_cast<uint32_t>(static_cast<int32_t>(high3) * width + static_cast<int32_t>(low3));
        if (SectorOfCell(cell3) == sector2) {
            const int32_t dist = game::map::HexDistance(static_cast<int32_t>(low1) - static_cast<int32_t>(low3),
                                                           static_cast<int32_t>(high1) - high3);
            if (dist <= 6)
                return true;
            if (dist <= 12) {
                const uint32_t block1 = (static_cast<uint32_t>(static_cast<int32_t>(high1) >> 4) << 6) + (low1 >> 4);
                const uint32_t group = flags & 0xFu;
                const uint32_t teamValue = static_cast<uint32_t>(game::CPlayerManager::Team(group));
                const uint16_t *words = reinterpret_cast<const uint16_t *>(0x00820324);
                const uint16_t wordA = words[teamValue + 9 * block1];
                const uint16_t wordB = words[9 * block1];
                if (wordA == wordB)
                    return true;
            }
        }
    }

    /* the tail: the slot 11 call with the first position, the copy of +0x50 to +0x54, and the 0x516150 call with 1 */
    CallSlot11Of(this, (high1 << 16) + low1);
    const uint32_t p3Now = *reinterpret_cast<const uint32_t *>(self + 0x50);
    *reinterpret_cast<uint32_t *>(self + 0x54) = p3Now;
    AI_TASKFORCE_FLAG_CALL(this, 1u);
    return true;
}

} /* namespace game::ai::taskforce */

bool CC_THISCALL S4R_CAITaskForceSquad_PartnerTest(game::ai::taskforce::CAITaskForceSquad *self)
{
    const bool result = self->PartnerTest();
    S4R_NO_TAIL_JUMP();
    return result;
}
