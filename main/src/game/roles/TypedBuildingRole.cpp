/* TypedBuildingRole.cpp - the view of the building role's fields after IBuildingRole (TypedBuildingRole.hpp): the mask
   marking helper 0x42A690 (MarkMaskCells). Its callers are CBuilding::Refresh (0x41F270) and CBuildingSiteRole::SetFrameTable
   (0x42B0F0). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/TypedBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/map/CTiling.hpp"

namespace game::roles {

/* 0x42A690 (thiscall, one stack argument: the object; ret 4). Not virtual. The original keeps the record in ecx, the mask
   list (begin at +0x334, end at +0x338) and the row in its frame; the tiling object is read from 0x5F916C on every call. */
void TypedBuildingRole::MarkMaskCells(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(game::simulation::ObjectFlags::OutOfAction))
        return;
    const uint8_t *rec = typeRecord;
    if (rec == nullptr || rec[6] == 0)
        return;

    /* the first column (one before the object's x minus the record's byte 0) and the first row */
    const int32_t x0 = obj->pos.X() - static_cast<int8_t>(rec[0]) - 1;
    int32_t y = obj->pos.Y() - static_cast<int8_t>(rec[1]);

    /* the first mask word: the list's first dword, or 0 when the list is empty */
    uint32_t mask = 0;
    {
        const uint8_t *begin = *reinterpret_cast<const uint8_t *const *>(rec + 0x334);
        const uint8_t *end = *reinterpret_cast<const uint8_t *const *>(rec + 0x338);
        const int32_t count = static_cast<int32_t>(end - begin) >> 2;
        if (begin != nullptr && count != 0)
            mask = *reinterpret_cast<const uint32_t *>(begin);
    }
    uint32_t row = 1;   /* the next dword to read (the original's ebp) */
    int32_t x = x0;

    for (;;) {
        if (mask == 0) {
            /* the next non-zero row: each step moves one row down and back to x0 */
            for (;;) {
                const uint8_t *begin = *reinterpret_cast<const uint8_t *const *>(rec + 0x334);
                if (begin == nullptr)
                    return;
                const uint8_t *end = *reinterpret_cast<const uint8_t *const *>(rec + 0x338);
                const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2);
                if (row >= count)
                    return;
                y += 1;
                x = x0;
                mask = *(reinterpret_cast<const uint32_t *>(begin) + row);
                row += 1;
                if (mask != 0)
                    break;
            }
        }

        /* the top set bit of the word: each shift moves the column on by one */
        while ((mask & 0x80000000u) == 0) {
            mask <<= 1;
            x += 1;
        }
        x += 1;
        game::map::CTiling::Current()->SetCellBit9(x, y);
        mask <<= 1;
    }
}

} /* namespace game::roles */

/* the hook entry of TypedBuildingRole::MarkMaskCells (0x42A690, thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_TypedBuildingRole_MarkMaskCells42A690(game::roles::TypedBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->MarkMaskCells(obj);
    S4R_NO_TAIL_JUMP();
}
