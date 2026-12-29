/* game/map/BlockObjectCursor.cpp - see BlockObjectCursor.hpp. Originals: Initialise 0x51C550 (thiscall, five stack arguments, ret
   0x14, returns this) and Next 0x51C5D0 (thiscall, no arguments, ret 0, returns al). */
#include "game/movement/WalkTablesMemory.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/map/BlockObjectCursor.hpp"
#include "game/map/BlockCell.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/AIMaskTables.hpp"

namespace game::map {

namespace {

/* the object table at 0x738A4C (one pointer per object id) and the byte and word offsets of an object record */
constexpr uintptr_t kObjectOwnerOffset = 0x14;     /* dword: the owner in the low nibble */
constexpr uintptr_t kObjectPositionOffset = 0x18;  /* dword: x low word, y high word */
constexpr uintptr_t kObjectKindOffset = 0x20;      /* byte: the kind in the high nibble */
constexpr uintptr_t kObjectNextIdOffset = 0x1E;    /* word: the next object of the block chain */

/* the block table at 0x820324: nine words per block (indexed 9 * block + team) and the head ids at 0x9A4690, 20 bytes per block */
constexpr uint32_t kBlockTeamCountsPerBlock = 9;
constexpr int32_t kMinimumTeamCountDifference = 0x10;

uint8_t *ObjectAt(uint32_t objectId)
{
    return reinterpret_cast<uint8_t *const *>(game::simulation::CObjectList::Instance().entries)[objectId];
}

uint32_t ReadDword(const uint8_t *base, uintptr_t offset)
{
    return *reinterpret_cast<const uint32_t *>(base + offset);
}

uint32_t ReadWord(const uint8_t *base, uintptr_t offset)
{
    return *reinterpret_cast<const uint16_t *>(base + offset);
}

} // namespace

/* 0x51C550 (thiscall, five stack arguments: x, y, radius, playerMask, playerIndex; ret 0x14; returns this). Collect runs
   first; the owner mask is the fourth argument; the team and the search mask are looked up by the player index (fifth). */
BlockObjectCursor *BlockObjectCursor::Initialise(int32_t x, int32_t y, int32_t radius, uint32_t playerMask, uint32_t playerIndex)
{
    Blocks().Collect(x, y, radius);
    positionX_ = x;
    positionY_ = y;
    radius_ = radius;
    playerMask_ = playerMask;
    teamIndex_ = static_cast<uint32_t>(game::CPlayerManager::Team(static_cast<int>(playerIndex)));
    kindMask_ = game::ai::AIMaskTables::SearchMasks()[playerIndex];
    blockCursor_ = 0;
    objectId_ = 0;
    object_ = nullptr;
    return this;
}

/* 0x51C5D0 (thiscall, no arguments; ret 0; returns al). The loop shape is the original's: the id of the current object's
   successor is the start; an id of zero moves on to the next block of the list. A block with fewer than 0x10 objects of the
   difference of its two team counts is skipped (the signed compare of the original). */
bool BlockObjectCursor::Next()
{
    uint32_t objectId = object_ != nullptr ? ReadWord(object_, kObjectNextIdOffset) : 0;
    for (;;)
    {
        while (objectId != 0)
        {
            uint8_t *const object = ObjectAt(objectId);
            const int32_t kindBit = (1 << (object[kObjectKindOffset] >> 4)) >> 1;
            if ((kindMask_ & static_cast<uint32_t>(kindBit)) != 0)
            {
                const uint32_t ownerBit = 1u << (ReadDword(object, kObjectOwnerOffset) & 0xFu);
                if ((playerMask_ & ownerBit) != 0)
                {
                    const uint32_t position = ReadDword(object, kObjectPositionOffset);
                    const int32_t dx = static_cast<int32_t>(position & 0xFFFFu) - positionX_;
                    const int32_t dy = (static_cast<int32_t>(position) >> 16) - positionY_;
                    if (HexDistance(dx, dy) <= radius_)
                    {
                        objectId_ = objectId;
                        object_ = object;
                        return true;
                    }
                }
            }
            objectId = ReadWord(object, kObjectNextIdOffset);
        }

        if (static_cast<int32_t>(blockCursor_) >= static_cast<int32_t>(Blocks().count))
        {
            objectId_ = 0;
            object_ = nullptr;
            return false;
        }

        const BlockCell cell = Blocks().cells[blockCursor_];
        ++blockCursor_;
        const uint32_t blockIndex = (static_cast<uint32_t>(cell.y) << 6) + static_cast<uint32_t>(cell.x);

        const uint16_t teamCountOfBlock = reinterpret_cast<const uint16_t *>(::game::movement::CWalkingCells::Table())[kBlockTeamCountsPerBlock * blockIndex];
        const uint16_t teamCountOfTeam = reinterpret_cast<const uint16_t *>(::game::movement::CWalkingCells::Table())[kBlockTeamCountsPerBlock * blockIndex + teamIndex_];
        if (static_cast<int32_t>(teamCountOfBlock) - static_cast<int32_t>(teamCountOfTeam) < kMinimumTeamCountDifference)
        {
            objectId = 0;
            continue;
        }
        objectId = ReadWord(reinterpret_cast<const uint8_t *>(reinterpret_cast<uintptr_t>(::game::movement::WalkTablesMemory::Instance().FirstCell())), 20u * blockIndex);
    }
}

} // namespace game::map

/* hook entry: 0x51C550 (see BlockObjectCursor::Initialise) */
game::map::BlockObjectCursor *CC_THISCALL S4R_BlockObjectCursor_Initialise(game::map::BlockObjectCursor *self, int32_t x, int32_t y,
                                                                           int32_t radius, uint32_t playerMask, uint32_t playerIndex)
{
    game::map::BlockObjectCursor *const result = self->Initialise(x, y, radius, playerMask, playerIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x51C5D0 (see BlockObjectCursor::Next) */
bool CC_THISCALL S4R_BlockObjectCursor_Next(game::map::BlockObjectCursor *self)
{
    const bool result = self->Next();
    S4R_NO_TAIL_JUMP();
    return result;
}
