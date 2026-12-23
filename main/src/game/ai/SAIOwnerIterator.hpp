/* game/ai/SAIOwnerIterator.hpp - SAIOwnerIterator: the iterator over one of the owner's node lists, a stack object of two
   dwords (cur at +0, next at +4). Begin (0x514FC0: cur = 0, next = the bucket owner + 0x5C + 0x68 + index * 4, called with
   the base owner + 0x5C and the bucket index, ret 8) is rebuilt (SAIOwnerIterator.cpp). Next (0x514FE0: walks next while the
   node's +0xC is not above 0, stores the node as cur and its +0x24 as next, returns 1; at the end cur and next are 0 and it
   returns 0, ret 0) is msvc6::MsvcNodeCursor::SeekNonEmpty. Namespace game::ai. */
#ifndef S4R_SAIOWNERITERATOR_HPP
#define S4R_SAIOWNERITERATOR_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "msvc6/MsvcNodeCursor.hpp"

namespace game::ai {
struct SAIOwnerIterator {
    taskforce::CAITaskForce *cur;             /* +0x00: the node the last Next returned */
    taskforce::CAITaskForce *next;            /* +0x04: the node after it (the Next walks from here) */

    /* 0x514FC0 (thiscall, two stack arguments: the base (owner + 0x5C) and the bucket index; ret 8). See SAIOwnerIterator.cpp. */
    void Begin(void *base, uint32_t index);

    /* the next node with a positive active count; false at the end */
    bool Next()
    {
        /* the same two-dword cursor as msvc6::MsvcNodeCursor */
        return reinterpret_cast<msvc6::MsvcNodeCursor *>(this)->SeekNonEmpty();
    }
};
}

static_assert(offsetof(game::ai::SAIOwnerIterator, cur) == 0x00, "SAIOwnerIterator layout");
static_assert(offsetof(game::ai::SAIOwnerIterator, next) == 0x04, "SAIOwnerIterator layout");
static_assert(sizeof(game::ai::SAIOwnerIterator) == 0x08, "SAIOwnerIterator layout");

/* hook entry point (thiscall, two stack arguments, ret 8; 0x514FC0; SAIOwnerIterator.cpp) */
void CC_THISCALL S4R_SAIOwnerIterator_Begin(game::ai::SAIOwnerIterator *self, void *base, uint32_t index);

#endif
