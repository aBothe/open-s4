/* CMilitaryBuildingRole_ReleaseObjectSlot.cpp - CMilitaryBuildingRole (CMilitaryBuildingRole.hpp): 0x433410 (ReleaseObjectSlot).
   The other parts of the class are in CMilitaryBuildingRole.cpp and its sibling files. */
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "util/ByteRanges.hpp"
#include "util/SUShortVector.hpp"

namespace game {
namespace roles {
namespace buildings {

/* 0x433410 (thiscall, one stack argument: the object; ret 4; void). The name is a guess from the work: the object's id leaves the
   id list at the head of the building (the first word of the list at 0x19C is the id that is looked up in the list at 0x1AC).
   Case A (the counter at +0x17C is 0 and +0x17D is 1, or +0x17C is 1 and +0x17D is 0): the list is cleared and nothing else runs.
   Otherwise, when the object is not an area match (AreaCheckOfObject), its cell is free (no flag bit 0, no cell word), and the type
   entry's count (byte 0xDC) is positive, the first id of the list is searched in the first count entries of the list at 0x1AC.
   When found, the entry is zeroed, the list is shifted left by one word, and the counter pair (+0x180 and +0x17C, or +0x181 and
   +0x17D, by the class of the first id's object in the byte table at 0x72E0B4) is decremented before FillReservedSlot or
   RefillClassTwoSlots runs. The last step is ReleaseIdToSettler with the object and the index. */
void CMilitaryBuildingRole::ReleaseObjectSlot(game::simulation::ObjectBase *obj)
{
    uint16_t *const first = static_cast<uint16_t *>(buffer19C);
    uint16_t *&last = *reinterpret_cast<uint16_t **>(&buffer19CEnd);
    if (first == nullptr || first == last)
        return;

    if ((count == 0 && class2SlotCounter == 1) || (count == 1 && class2SlotCounter == 0)) {
        /* case A: the copy of the empty range [last, last) to first gives first; the destroy call of the vector at 0x198 runs
           between the copy and the store of the end (a no-op on disk) */
        uint16_t *const copyEnd = util::CopyWordsUnchecked(last, last, first);
        S4R_SUShortVector_DestroyRange(reinterpret_cast<util::SUShortVector *>(&ctorFlag), copyEnd, last);
        last = copyEnd;
        return;
    }

    if (AreaCheckOfObject(obj) != 0)
        return;

    const int32_t cell = static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C();
    const game::map::Landscape landscape = game::map::Landscape::Get();
    const uint32_t cellIndex = static_cast<uint32_t>(cell);
    if ((landscape.CellFlags()[cellIndex] & 1) != 0)
        return;
    if (landscape.CellWords()[cellIndex] != 0)
        return;

    const int32_t entryCount = static_cast<const uint8_t *>(typeEntry)[0xDC];
    if (entryCount <= 0)
        return;

    const uint16_t firstWord = *first;
    int32_t index = 0;
    for (; index < entryCount; ++index) {
        if (idsBegin[index] == firstWord)
            break;
    }
    if (index == entryCount)
        return;

    idsBegin[index] = 0;
    /* the list is shifted left by one word over the first word (0x434930 is the destroy call, a no-op on disk) */
    for (uint16_t *position = first + 1; position != last; ++position)
        position[-1] = *position;
    last -= 1;

    game::simulation::ObjectBase *const firstObject = game::simulation::CObjectList::Instance()[firstWord];
    if (game::simulation::TypeByteTable::Entries()[firstObject->type] == 3) {
        class3Capacity = static_cast<uint8_t>(class3Capacity - 1);
        count = static_cast<uint8_t>(count - 1);
        FillReservedSlot();
    } else {
        class2Capacity = static_cast<uint8_t>(class2Capacity - 1);
        class2SlotCounter = static_cast<uint8_t>(class2SlotCounter - 1);
        RefillClassTwoSlots();
    }

    ReleaseIdToSettler(static_cast<game::simulation::CBuilding *>(obj), index);
}

}
}
}

/* the hook thunk is in the global namespace, as the other thunks of CMilitaryBuildingRole (declared in the header) */
CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseObjectSlot(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->ReleaseObjectSlot(obj);
}
