/**
 * @file CAINormalSectorAI_AddSectorChildren.cpp
 * @brief CAINormalSectorAI::AddSectorChildren (0x513B80, thiscall, no argument, ret 0; namespace game::ai::sectors).
 */
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/sectors/CAIEcoSectorAIEx.hpp"
#include "game/ecosector/EcoSectorKeyScan.hpp"

namespace game::ai::sectors {

/* 0x513B80 (thiscall, no argument, ret 0): AddSectorChildren. Walks the eco sector ids of this object's sector number (kSectorNumber)
   with FindSectorIdByKey (0x5098F0): the first call has the previous id -1, each next call the id before. An id that is not yet a
   child (HasChild, 0x513970) and passes OwnsSectorStrongly (0x5139B0) gets a child made by CAIEcoSectorAIEx::Create (0x507D00, with
   this as the parent), which is appended to kChildren. The walk stops at an id of zero or less. */
void CAINormalSectorAI::AddSectorChildren()
{
    char *self = reinterpret_cast<char *>(this);
    const uint32_t sectorNumber = *reinterpret_cast<const uint32_t *>(self + kSectorNumber);
    int32_t id = S4R_FindSectorIdByKey(sectorNumber, -1);
    while (id > 0) {
        const uint32_t key = static_cast<uint32_t>(id);
        if (!HasChild(key) && OwnsSectorStrongly(key)) {
            void *child = CAIEcoSectorAIEx::Create(this, key);
            int32_t &count = *reinterpret_cast<int32_t *>(self + kChildCount);
            reinterpret_cast<void **>(self + kChildren)[count] = child;
            ++count;
        }
        id = S4R_FindSectorIdByKey(sectorNumber, id);
    }
}

} /* namespace game::ai::sectors */

/* 0x513B80: thunk to CAINormalSectorAI::AddSectorChildren (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_AddSectorChildren(game::ai::sectors::CAINormalSectorAI *self)
{
    self->AddSectorChildren();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
