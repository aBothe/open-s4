/**
 * @file CAINormalSectorAI_GiveTarget.cpp
 * @brief CAINormalSectorAI::GiveNodeTarget (0x510E90): gives a squad node its target (the owner-side part of the squads tick).
 * @details
 *   Thiscall on the sector AI, three stack arguments (the node, value, count), ret 0xC, no result.
 *   The node's virtual slot 4 (thiscall, one argument) is called for the keys 2, 3, 4 and 5 (r1, r2, r3, r4), in that order.
 *   Then the counts (+0xC) of the objects at this+0x28, +0x2C, +0x30 and +0x34 are read (A, B, C, D), all signed.
 *   The Assign 0x510D90 (not rebuilt, called by its address) runs for key 2 with a count t and for key 3 with the rest n, then, when (r1 + r2) / 6 - r3 is above
 *   zero and C is above zero, for key 4 with a count of at most 4 and C; then, when r4 is below 1 and D is at least 1, the picker
 *   0x510CD0 (not rebuilt; thiscall, four arguments, ret 0x10) runs for key 5 with the limit 9999.
 *   The owner's list fields (+0x20 array, +0x28..+0x34 objects) are not named yet.
 */

#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/AIConstants.hpp"

/* the picker of 0x510CD0: thiscall on the owner, four stack arguments (the node, value, the list kind, the limit; ret 0x10); it
   returns the node it took (eax) or null. Not rebuilt; called by its address. */
#define FUN_00510CD0_TakeNode ((void *(CC_THISCALL *)(void *owner, void *node, uint32_t value, uint32_t kind, uint32_t limit))0x00510CD0)

namespace {

/* the dword at +0xC of the object that the owner's field at +offset points to (the signed count of that object) */
int32_t CountOfField(const void *owner, uint32_t offset)
{
    const void *const object = *reinterpret_cast<void *const *>(static_cast<const uint8_t *>(owner) + offset);
    return *reinterpret_cast<const int32_t *>(static_cast<const uint8_t *>(object) + 0x0C);
}

/* the node's virtual slot 4 (thiscall, one argument, ret 4): the key's value. The vtable is read at each call, as the original does. */
int32_t NodeKey(void *node, uint32_t key)
{
    void **const vtable = *reinterpret_cast<void ***>(node);
    return reinterpret_cast<int32_t (CC_THISCALL *)(void *, uint32_t)>(vtable[4])(node, key);
}

} /* namespace */

namespace game::ai::sectors {

/* 0x510E90 (thiscall, three stack arguments: node, value, count; ret 0xC). The divisions by 2 and 3 are the signed ones of the
   original (truncation toward zero); every compare is signed (jl, jle, jge). The count is first clamped to A + B, then the
   value t is taken from the key 2 and key 3 values and the clamped count, and clamped to 0 .. A (the rest goes to B). */
void CAINormalSectorAI::GiveNodeTarget(void *node, uint32_t value, uint32_t count)
{
    const int32_t r1 = NodeKey(node, 2);
    const int32_t r2 = NodeKey(node, 3);
    const int32_t r3 = NodeKey(node, 4);
    const int32_t r4 = NodeKey(node, 5);

    /* the owner's counts, read after the four key calls and before the first Assign */
    const int32_t A = CountOfField(this, 0x28);
    const int32_t B = CountOfField(this, 0x2C);
    const int32_t C = CountOfField(this, 0x30);
    const int32_t D = CountOfField(this, 0x34);

    int32_t n = static_cast<int32_t>(count);
    if (n > A + B)
        n = A + B;

    /* t = max(0, (r1 / 2 - r2 + n) / 2) */
    int32_t t = (r1 / 2 - r2 + n) / 2;
    if (t < 0)
        t = 0;

    n -= t;
    if (t > A) {
        n += t - A;
        t = A;
    } else if (n > B) {
        n -= B;
        t += n;
        n = B;
    }
    FUN_00510D90_Assign(this, node, value, 2, static_cast<uint32_t>(t));
    FUN_00510D90_Assign(this, node, value, 3, static_cast<uint32_t>(n));

    /* the key 4 part: q = (r1 + r2) / 6 (the original's multiply by 0x2AAAAAAB without a shift, with the sign fix), q - r3 above 0 and C above 0 */
    const int32_t q = static_cast<int32_t>(static_cast<uint32_t>(r1) + static_cast<uint32_t>(r2)) / 6;
    const int32_t diff = q - r3;
    if (diff > 0 && C > 0) {
        int32_t cnt = diff;
        if (cnt > 4)
            cnt = 4;
        if (cnt > C)
            cnt = C;
        FUN_00510D90_Assign(this, node, value, 4, static_cast<uint32_t>(cnt));
    }

    /* the key 5 part: r4 below 1 and D at least 1 */
    if (r4 < 1 && D >= 1)
        FUN_00510CD0_TakeNode(this, node, value, 5, 9999);
}

} /* namespace game::ai::sectors */

/* 0x510E90: thunk to CAINormalSectorAI::GiveNodeTarget (thiscall, three stack arguments, ret 0xC) */
void CC_THISCALL S4R_CAINormalSectorAI_GiveNodeTarget(game::ai::sectors::CAINormalSectorAI *self, void *node, uint32_t value, uint32_t count)
{
    self->GiveNodeTarget(node, value, count);
    S4R_NO_TAIL_JUMP();
}
