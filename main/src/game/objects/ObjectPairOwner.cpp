/* game/objects/ObjectPairOwner.cpp - the object pair check of 0x43CB10 (thiscall: this is ecx, one stack argument: the first
 * object id; ret 4). The second id is the word at this+6. Both objects come from CObjectList (object pointer by id).
 * Returns true when:
 *   - the first object has kind 8 (byte +0x0A) and the second has kind 8 too (else it is treated as absent);
 *   - both objects have flag 0x2000000 (dword +0x14);
 *   - the position (+0x18) of the second object and then of the first is visible (CFogging::IsCellVisible, slot 8; x first);
 *   - the first's type word (+0x0C) is 0x20 and the second's equals it, or the type is 0x20 or 0x21 and the owner words of the two
 *     map cells (grid at 0x681DFC, stride dword 0x6829A8, positions at +0x4C) match in the table at 0x9040FC (20 bytes per entry).
 * The original reads the second object's flags without a null test; here an absent object gives false.
 */
#include "game/roles/IBuildingRole.hpp"
#include "msvc6.h"
#include "game/objects/ObjectPairOwner.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::ObjectFlags;

namespace {

game::simulation::CBuilding *ObjectAt(uint32_t id)
{
    return static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
}

/* the map cell of a position: y (the high word, signed) times the stride plus x (the low word) */
int32_t CellOf(uint32_t position, int32_t stride)
{
    const int32_t y = static_cast<int32_t>(position) >> 16;
    const int32_t x = static_cast<int32_t>(position & 0xFFFFu);
    return y * stride + x;
}

} /* namespace */

/* 0x43CB10 (thiscall, one stack argument; ret 4) */
bool game::objects::ObjectPairOwnerCheck(void *self, uint32_t firstId)
{
    const game::simulation::CBuilding *first = ObjectAt(firstId);
    if (first == nullptr || first->kind != game::simulation::ObjectKind::Building)
        return false;

    const uint32_t secondId = static_cast<const game::roles::IBuildingRole *>(self)->ownerId;
    const game::simulation::CBuilding *second = ObjectAt(secondId);
    if (second != nullptr && second->kind != game::simulation::ObjectKind::Building)
        second = nullptr;

    if (first->HasNoFlag(ObjectFlags::Bit25))
        return false;
    if (second == nullptr || second->HasNoFlag(ObjectFlags::Bit25))
        return false;

    game::map::CFogging *const fogging = game::map::CFogging::Current();
    if (!fogging->IsCellVisible(second->pos.X(), second->pos.Y()))
        return false;
    if (!fogging->IsCellVisible(first->pos.X(), first->pos.Y()))
        return false;

    const uint16_t type = first->type;
    if (type == 0x20u) {
        if (second->type == type)
            return true;
    } else if (type != 0x21u) {
        return false;
    }

    const int32_t stride = game::map::Landscape::Get().Size();
    const uint16_t *grid = game::map::Landscape::Get().TileIds();
    const uint32_t cellFirst = grid[CellOf(static_cast<uint32_t>(first->point4C), stride)];
    const uint32_t cellSecond = grid[CellOf(static_cast<uint32_t>(second->point4C), stride)];
    const uint32_t ownerFirst = game::map::TileRecord::At(cellFirst).Sector();
    const uint32_t ownerSecond = game::map::TileRecord::At(cellSecond).Sector();
    return ((ownerFirst ^ ownerSecond) & 0xFFFFu) == 0;
}

/* the hook entry of 0x43CB10 (thiscall, one stack argument; ret 4) */
bool CC_THISCALL S4R_ObjectPairOwnerCheck43CB10(void *self, uint32_t firstId)
{
    const bool result = game::objects::ObjectPairOwnerCheck(self, firstId);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
