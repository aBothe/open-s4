/**
 * @file FindLandingForListedObject.cpp
 * @brief game::astar::FindLandingForListedObject (0x4679E0, cdecl, ret 0; see FindLandingForListedObject.hpp). The name is a guess.
 */

#include "msvc6.h"
#include "game/astar/FindLandingForListedObject.hpp"
#include "game/astar/FindPathLandingCell.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::astar {

namespace {
/* the object type word the choice looks for (the +0x0C word of the object) */
constexpr uint16_t kChosenObjectType = 0x2C;
}

int FindLandingForListedObject(const ObjectIdVector *ids, unsigned goal, int32_t *out)
{
    /* the original's count is the byte span of the list shifted right as a signed value */
    const int32_t byteSpan = static_cast<int32_t>(reinterpret_cast<uintptr_t>(ids->end) - reinterpret_cast<uintptr_t>(ids->first));
    const int32_t count = byteSpan >> 1;
    if (ids->first == nullptr || count <= 0) {
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        return 0;
    }

    /* the index of the first matching id, -1 when none matches. The original also tracks a second candidate for a kind byte of 4;
       that branch is dead (a matching object has an odd kind byte, 4 is even), so it is not kept. */
    int32_t firstMatchIndex = -1;
    for (int32_t index = 0; index < count; ++index) {
        const uint16_t id = ids->first[index];
        const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
        if (object->type == kChosenObjectType && (static_cast<uint8_t>(object->kind) & 1u) != 0u) {
            if (firstMatchIndex < 0) {
                firstMatchIndex = index;
            }
        }
    }

    const uint16_t chosenId = (firstMatchIndex < 0) ? ids->first[0] : ids->first[firstMatchIndex];
    const game::simulation::ObjectBase *chosen = game::simulation::CObjectList::Instance()[chosenId];
    const unsigned start = static_cast<unsigned>(static_cast<int>(chosen->pos));
    return FindPathLandingCell(start, goal, out);
}

} // namespace game::astar

/* the hook entry (cdecl, three arguments; plain ret; eax is the result) */
int CC_CDECL S4R_FindLandingForListedObject(const game::astar::ObjectIdVector *ids, unsigned goal, int32_t *out)
{
    return game::astar::FindLandingForListedObject(ids, goal, out);
}
