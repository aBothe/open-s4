/* WalkNeighbourCallbacks.cpp - a free function of game::objects (no owner class): 0x459140 (thiscall on the target; two stack
   arguments: the source object and an index of its type's record; ret 8; returns al). The thunk S4R_WalkNeighbourCallbacks is
   declared in game/objects/ObjectBase.hpp, which GameStart.cpp includes. */
#include "game/objects/ObjectBase.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/map/Landscape.hpp"
#include "game/roles/SettlerTables.hpp"

namespace game {
namespace objects {

/* the callback of a record entry: cdecl, three arguments (the cell x, the cell y and 0), returns eax (a signed value) */
using NeighbourCallback = int32_t (CC_CDECL *)(int32_t x, int32_t y, int32_t unused);

/* 0x459140 (thiscall on the target, two stack arguments: the source object and the index of the record entry; ret 8; returns al).
   The name is a guess. The record of the source's type is the dword at 0x72E154 + 4 * (11 * (type + 70 * race)); the entry is
   8 bytes at index * 8 of it: the callback dword at +0, and two signed bytes at +5 and +6 (the offset of the result cell).
   For each of the 500 steps of the offset table (dx, dy), when the cell (x + dx, y + dy) of the source lies inside the map
   (both coordinates below Size(), unsigned), the callback runs with (x + dx, y + dy, 0). A positive result sets the target's
   position to the cell moved by the entry's offset and its word at +0x22 to the result; a negative result does the same with
   the word 0; a zero result goes on with the next step. Without a hit it returns false and writes nothing. */
bool WalkNeighbourCallbacks(game::simulation::ObjectBase *target, game::simulation::ObjectBase *source, int32_t index)
{
    const uint32_t race = static_cast<uint32_t>(source->Race());
    const uint32_t recordIndex = 11u * (static_cast<uint32_t>(source->type) + 70u * race);
    const uint8_t *const record = reinterpret_cast<const uint8_t *>(
        static_cast<uintptr_t>(game::roles::SettlerTables::Instance().entries[recordIndex / 11u].recordAddress));
    const uint8_t *const entry = record + 8 * index;
    const NeighbourCallback callback = *reinterpret_cast<const NeighbourCallback *>(entry);
    const int32_t offsetX = static_cast<int8_t>(entry[0x05]);
    const int32_t offsetY = static_cast<int8_t>(entry[0x06]);

    const int32_t x = source->pos.X();
    const int32_t y = source->pos.Y();
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    for (uint32_t step = 0; step < 500u; ++step) {
        const int32_t cellX = x + game::CellOffsetTable::StepDx(step);
        const int32_t cellY = y + game::CellOffsetTable::StepDy(step);
        if (static_cast<uint32_t>(cellX) >= width || static_cast<uint32_t>(cellY) >= width)
            continue;

        const int32_t result = callback(cellX, cellY, 0);
        if (result == 0)
            continue;

        /* the position is the cell moved by the entry's offset; the low word is x, the high word is y (as MapPosition packs it) */
        const uint32_t packed = (static_cast<uint32_t>(cellY + offsetY) << 16) + static_cast<uint32_t>(cellX + offsetX);
        target->pos = game::map::MapPosition(static_cast<int>(packed));
        *reinterpret_cast<uint16_t *>(&target->pad22) = result > 0 ? static_cast<uint16_t>(result) : static_cast<uint16_t>(0);
        return true;
    }
    return false;
}

}
}

/* the hook thunk is in the global namespace, as the other thunks (declared in game/objects/ObjectBase.hpp) */
bool CC_THISCALL S4R_WalkNeighbourCallbacks(game::simulation::ObjectBase *self, game::simulation::ObjectBase *source, int32_t index)
{
    const bool found = game::objects::WalkNeighbourCallbacks(self, source, index);
    S4R_NO_TAIL_JUMP();
    return found;
}
