/* CGeologistRole_CellFree.cpp - CGeologistRole (CGeologistRole.hpp): 0x44D890 (CellFreeOrSearchTarget), the free-cell test of the
   settler's cell that falls back to SearchTarget (0x44D550). */
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game {
namespace roles {
namespace settlers {

/* 0x44D890 (thiscall, one argument: the settler; ret 4; returns al). The original's order of the reads, kept as far as it matters
   (the reads have no side effects, so the order of the checks is not the order of the listing):
   - the flag byte of the cell one row up (x, y - 1) has no bit of 0x59;
   - the terrain kind of that cell has 0x20 in its high nibble;
   - the object-store words of (x - 1, y - 1), (x, y - 1), (x + 1, y - 1), (x - 1, y - 2), (x, y - 2), (x, y) and (x + 1, y) are zero.
   When all hold, the answer is true. Otherwise SearchTarget runs with the same this and the answer is false (its result is not used). */
bool CGeologistRole::CellFreeOrSearchTarget(game::simulation::ObjectBase *settler)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();
    const int32_t above = width * (y - 1) + x;
    const int32_t twoAbove = width * (y - 2) + x;
    const int32_t here = width * y + x;

    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const uint16_t *objects = game::map::Landscape::Get().ObjectStore();
    const bool free = (flags[above] & 0x59) == 0
        && (static_cast<uint8_t>(game::map::Landscape::Get().Cells()[above].kind) & 0xF0) == 0x20
        && objects[above] == 0 && objects[above - 1] == 0 && objects[above + 1] == 0
        && objects[twoAbove] == 0 && objects[twoAbove - 1] == 0
        && objects[here] == 0 && objects[here + 1] == 0;
    if (free)
        return true;

    SearchTarget(settler);
    return false;
}

}
}
}

/* the hook thunk is in the global namespace (declared in CGeologistRole.hpp) */
bool CC_THISCALL S4R_CGeologistRole_CellFreeOrSearchTarget(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    const bool result = self->CellFreeOrSearchTarget(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}
