/* util/MinHeap.hpp - a binary min-heap of (key, value) pairs, the open list of the path search (guess: named after its job;
   the game's own name is not known). Layout: the count at +0, then the items: item i (1-based) at +4 + 8*i, its key at
   +0 and its value at +4 of the item. Item 0 is a sentinel whose key is no larger than any key, so the sift up stops at it.
   Rebuilt and hooked: SiftUp (0x51A0D0, the element at an index moves up while its parent's key is larger) and SiftDown
   (0x51A120, the element at an index moves down to the smaller child while its key is larger). Neither changes the count.
   The open list of the search is at 0x8079E0 (its callers are the search loop at 0x519530 and 0x519600, still original). */
#ifndef S4R_MINHEAP_HPP
#define S4R_MINHEAP_HPP

#include "msvc6.h"

namespace util {

class MinHeap {
public:
    struct Item {
        int key;
        int value;
    };

    /* 0x51A0D0 (thiscall, one argument: the index; ret 4): sift up the item at the index (its key and value are already set) */
    void SiftUp(int index);
    /* 0x51A120 (thiscall, one argument: the index; ret 4): sift down the item at the index to restore the order below it */
    void SiftDown(int index);

    int count;          /* +0: the number of items (the items are 1..count) */

    /* item i (0 is the sentinel): the items start at +4 */
    Item &At(int i) { return items[i]; }
    Item items[];
};

static_assert(offsetof(MinHeap, count) == 0, "count");
static_assert(offsetof(MinHeap, items) == 4, "items");

}

/* the hook entries (thiscall, one argument) */
void CC_THISCALL S4R_MinHeap_SiftUp(util::MinHeap *self, int index);
void CC_THISCALL S4R_MinHeap_SiftDown(util::MinHeap *self, int index);

#endif
