/**
 * @file CAINormalSectorAI_CollectSectorObjects.cpp
 * @brief CAINormalSectorAI::CollectSectorObjects (0x512530, thiscall, no arguments; namespace game::ai::sectors).
 */
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::ObjectFlags;
using game::simulation::ClassValue;

namespace game::ai::sectors {

namespace {

/* the object of an id (CObjectList) */
const game::simulation::ObjectBase *ObjectOfId(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

/* 0x508360 for the type 0xC: the object has type 0xC and one of the flags 0x3000000 */
bool IsKindTwelveFlagged(uint32_t id)
{
    const game::simulation::ObjectBase *obj = ObjectOfId(id);
    if (obj == nullptr)
        return false;
    const ObjectFlags flags = obj->flags;
    return (flags & ObjectFlags::ClassMask) == ClassValue(0xCu) && Any(flags & (ObjectFlags::Bit24 | ObjectFlags::Bit25));
}

/* 0x508310: the flag 0x2000000 of the object (bit 25) */
bool HasFlag25(uint32_t id)
{
    const game::simulation::ObjectBase *obj = ObjectOfId(id);
    return obj != nullptr && obj->HasFlag(ObjectFlags::Bit25);
}

/* 0x5083A0: the owner group of the object (the high nibble of the byte at +0x20) */
uint32_t OwnerGroupOf(uint32_t id)
{
    return ObjectOfId(id)->OwnerPlayer();
}

/* 0x512530 uses the cell of the object's packed position (+0x4C: row in the high word) and the sector of that cell's tile record */
uint32_t SectorOfObjectCell(uint32_t id)
{
    const uint32_t pos = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(ObjectOfId(id))->point4C);
    const int32_t row = static_cast<int32_t>(pos) >> 16;
    const int32_t col = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t cell = static_cast<uint32_t>(row * width + col);
    const uint16_t *tileA = game::map::Landscape::Get().TerritoryIndex();
    const uint32_t rec = tileA[cell];
    return game::map::TileRecord::At(rec).Sector();
}

} /* namespace */

/* 0x512530 (thiscall, no arguments; ret 0): CollectSectorObjects. See the header. The team table is at 0x8076DC (one dword per
   owner group and per player). The cursor's Next and Begin are the ported CBuildingKindCursor members. */
void CAINormalSectorAI::CollectSectorObjects()
{
    const uint8_t *self = reinterpret_cast<const uint8_t *>(this);
    const uint32_t sectorNumber = *reinterpret_cast<const uint32_t *>(self + kSectorNumber);
    if (sectorNumber == 0)
        return;

    auto *cursor = reinterpret_cast<game::ai::CBuildingKindCursor *>(const_cast<uint8_t *>(self) + 0xD74);
    auto *list420 = reinterpret_cast<CAIKeyedRecordList *>(const_cast<uint8_t *>(self) + kPart420);
    auto *list5AC = reinterpret_cast<CAIKeyedRecordList *>(const_cast<uint8_t *>(self) + kPart5AC);
    auto *list738 = reinterpret_cast<CAIKeyedRecordList *>(const_cast<uint8_t *>(self) + kPart738);
    const uint32_t *teams = reinterpret_cast<const uint32_t *>(&game::CPlayerManager::Team(0));

    uint32_t cur = 0;
    const uint32_t key = *reinterpret_cast<const uint32_t *>(self + 0xD8C);
    bool startedFromKey = false;
    if (key != 0 && IsKindTwelveFlagged(key)) {
        const uint8_t *sectorRef = *reinterpret_cast<const uint8_t *const *>(self + kSectorRef);
        const uint32_t owner = *reinterpret_cast<const uint32_t *>(sectorRef + 0xC);
        if (teams[OwnerGroupOf(key)] != teams[owner]) {
            cur = key;
            startedFromKey = true;
        }
    }
    if (!startedFromKey)
        cur = cursor->Begin();

    uint32_t count = 0;
    while (cur != 0) {
        ++count;
        if (SectorOfObjectCell(cur) == sectorNumber && HasFlag25(cur)) {
            count += 0xD;
            uint32_t out[3] = {};
            if (CellTally(cur, out)) {
                list420->Insert(cur, out[0]);
                list5AC->Insert(cur, out[1]);
                list738->Insert(cur, out[2]);
            }
        }
        cur = cursor->Next();
        if (cur == 0 || static_cast<int32_t>(count) >= 10)
            break;
    }
}

} /* namespace game::ai::sectors */

void CC_THISCALL S4R_CAINormalSectorAI_CollectSectorObjects(game::ai::sectors::CAINormalSectorAI *self)
{
    self->CollectSectorObjects();
    S4R_NO_TAIL_JUMP();
}
