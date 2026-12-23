/* game/simulation/FlyingEntityBuckets.hpp - the flying entities by owner and sub-kind (the object at 0x732BC0; the name is a guess from the
   use: the save writes it as the flying entity chunk, SaveGameWriter::SaveFlyingEntities).

   Layout: 18 buckets. The head of bucket i (an object id, 0 = none) is the dword at +4 + 4 * i; its count is the dword at
   +0x4C + 4 * i (the count is decremented by 0x46F540, not rebuilt). The bucket of an entity is word +0x0C + 2 * owner, where
   the owner is the high nibble of the byte at +0x20. Each object's next id in its bucket is the word at +0x2A. */
#ifndef S4R_GAME_FLYINGENTITYBUCKETS_HPP
#define S4R_GAME_FLYINGENTITYBUCKETS_HPP

#include "msvc6.h"

namespace game {
namespace simulation {

class FlyingEntityBuckets {
public:
    uint32_t unknown0;   /* +0: not read by the rebuilt functions */
    uint32_t heads[18];  /* +4 */
    uint32_t counts[18]; /* +0x4C */

    /* 0x46F4C0 (thiscall: this is the list; five stack arguments: owner, sub, x, y, mask; ret 0x14): the nearest object of
       the bucket (owner + 2 * sub, see the header) to the position (x, y): the distance is game::map::HexDistance of the
       differences to the object's position (the low word of +0x18 is x, the high word y). An object is taken when its
       flags word (+0x50) has a bit of the mask, or when the mask is 0. A nearer object wins; equal distances keep the first.
       Returns the id of the nearest object, or 0 when the bucket is empty or no object is taken. */
    int FindNearest(int owner, int sub, int x, int y, unsigned mask);

    /* 0x46F440 (thiscall: this is the list; three stack arguments: owner, sub, id; ret 0xC): unlinks the object id from the
       bucket owner + 2 * sub. Its previous id (word +0x28) is joined to its next id (word +0x2A); when it was the head, the
       head becomes the next id. Both of its links are then cleared. The count is not changed here (0x46F540). The id is not
       checked, as in the original. The objects are read through CObjectList. */
    void Remove(int owner, int sub, uint32_t id);

    /* 0x46F540 (thiscall: this is the list; one stack argument: the id; ret 4): the count of the object's bucket goes down by one
       (the bucket is sub + 2 * owner, with sub the word +0x0C of the object and owner the high nibble of its byte +0x20), then
       Remove runs with the same owner, sub and id. */
    void RemoveCounted(uint32_t id);

    /* 0x46EDE0 (thiscall: this is the list; no arguments; ret 0): zeroes the 18 heads (+4) and the 18 counts (+0x4C). The
       dword at +0 is not touched. */
    void ClearBuckets();
};

}
}

/* the hook entry: thiscall, the list in ecx, five stack arguments (ret 0x14) */
int CC_THISCALL S4R_FlyingEntityBuckets_FindNearest(game::simulation::FlyingEntityBuckets *self, int owner, int sub, int x, int y,
                                                    unsigned mask);
/* the hook entry of Remove: thiscall, the list in ecx, three stack arguments (ret 0xC; 0x46F440) */
void CC_THISCALL S4R_FlyingEntityBuckets_Remove(game::simulation::FlyingEntityBuckets *self, int owner, int sub, uint32_t id);
/* the hook entry of RemoveCounted: thiscall, the list in ecx, one stack argument (ret 4; 0x46F540) */
void CC_THISCALL S4R_FlyingEntityBuckets_RemoveCounted(game::simulation::FlyingEntityBuckets *self, uint32_t id);
/* the hook entry of ClearBuckets: thiscall, the list in ecx, no stack arguments (ret 0; 0x46EDE0) */
void CC_THISCALL S4R_FlyingEntityBuckets_ClearBuckets(game::simulation::FlyingEntityBuckets *self);

#endif
