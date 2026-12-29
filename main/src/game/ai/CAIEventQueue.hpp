/* game/ai/CAIEventQueue.hpp - CAIEventQueue (vtable 0x5F6470; the RTTI name "CAIEventQueue" is in the exe): the AI's queue of
   events. It holds a read index (+4, the head) into a vector of 16-byte items (the vector header is at +8: an unused dword,
   then first at +0xC, last at +0x10, end at +0x14; the size is (last - first) / 16). An item is read at the head; when the
   head reaches the size, the vector is emptied (last = first) and the head goes back to 0.
   A real C++ class: the vtable (slot 0 Load 0x509E60, slot 1 Save 0x50A0D0, slot 2 Front 0x509D20, in that order) is the
   compiler's. Front copies the item at the head to the caller's buffer and, when the flag is set, takes it. Save writes a
   chunk with the tag 0x221AE300, the head, the count, the items, and the end tag 0x221AE301. Load empties the vector, reads
   the items and grows the storage when it is full. The class has no base and no virtual destructor (the original's
   destructor is not in the vtable). The field names are guesses from the code. Namespace game::ai. */
#ifndef S4R_CAIEVENTQUEUE_HPP
#define S4R_CAIEVENTQUEUE_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai {
class CAIEventQueue {
public:
    /* one item of the queue: 16 bytes (four dwords; the game's event data) */
    struct Item {
        uint32_t w[4];
    };

    /* the vector header of the items (at +8; the first dword is not used here) */
    struct Items {
        uint32_t unused;   /* +0x00 */
        Item    *first;    /* +0x04 (the object's +0xC) */
        Item    *last;     /* +0x08 (the object's +0x10) */
        Item    *end;      /* +0x0C (the object's +0x14) */

        /* 0x50A170 (thiscall, no stack arguments; ret 0; returns eax): Size. The number of items, (last - first) / 16; zero when the
           storage is absent (first is null). The same value as CAIEventQueue::Count. */
        int32_t Size() const
        {
            if (first == nullptr)
                return 0;
            return static_cast<int32_t>(last - first);
        }

        /* 0x50DAA0 (thiscall, two stack arguments: first, last; ret 8; returns first): vector::erase(first, last). The items from
           the second argument up to the end move down to first, and the end moves to first plus the number of moved items.
           The original also stores the old end in its first argument's stack slot; no caller reads that slot, so it is not
           reproduced. */
        Item *EraseRange(Item *dest, const Item *from)
        {
            const Item *const oldLast = last;
            Item *out = dest;
            for (const Item *src = from; src != oldLast; ++src)
                *out++ = *src;
            last = out;
            return dest;
        }
    };

    /* the vtable (the compiler's): the slots in declaration order */
    /* 0x509E60 (slot 0, ret 8): Load */
    virtual void CC_STDCALL Load(io::stream::CMemStream &stream);
    /* 0x50A0D0 (slot 1, ret 8): Save */
    virtual void CC_STDCALL Save(io::stream::CMemStream &stream);
    /* 0x509D20 (slot 2, ret 0xC): Front */
    virtual bool CC_STDCALL Front(Item *out, uint8_t consume);

    int32_t  head;         /* +0x04: the read index of the next item (the vptr is at +0x00) */
    Items    items;        /* +0x08 */

    /* 0x509C10 (thiscall, no stack arguments; ret 0; returns this): the constructor. Constructs the object in place (the vptr), empties
       the vector and gives it a block of 8 items (0x80 bytes). Used by CAIEcoSectorAIEx (the queue at its +0x10). */
    CAIEventQueue *Construct();
    /* 0x509DD0 (thiscall, one stack argument: consume; ret 4): the address of the item at the head, or null when there is no item
       at the head (head >= count). With consume != 0 the head moves on by one (the returned item is the one at the old head). When
       the head is outside the items and is not 0, the vector is emptied (last = first) and the head goes back to 0; with head 0
       nothing changes. */
    Item *Pop(uint8_t consume);

    /* 0x50A1A0 (stdcall, ret 0xC; first, last, dest): copies the items of [first, last) to dest, one item per step, and
       returns dest advanced by the number of items (dest itself when first == last). A null dest copies nothing but still
       advances, as the original. The original's Load (0x509E60) grows its storage with it; the rebuilt Load writes the same steps itself. */
    static Item *CopyItems(const Item *first, const Item *last, Item *dest);
    /* 0x50A1F0 (stdcall, ret 0xC; dest, count, value): stores count copies of *value at dest, one item per step; count 0 does
       nothing. A null dest copies nothing but still advances, as the original. Returns nothing. */
    static void FillItems(Item *dest, uint32_t count, const Item *value);
    /* 0x50A190 (stdcall, ret 8; begin, end): DestroyItems. An empty function in the original: nothing is freed or changed. */
    static void DestroyItems(Item *begin, Item *end);

    /* the number of items: (last - first) / 16, zero when there is no storage */
    int32_t Count() const
    {
        return items.Size();
    }
};
}

static_assert(sizeof(game::ai::CAIEventQueue) == 0x18, "CAIEventQueue is 0x18 bytes (vptr, head, items)");
static_assert(offsetof(game::ai::CAIEventQueue, head) == 0x04, "CAIEventQueue layout");
static_assert(offsetof(game::ai::CAIEventQueue, items) == 0x08, "CAIEventQueue layout");
static_assert(sizeof(game::ai::CAIEventQueue::Item) == 0x10, "one item is 16 bytes");
static_assert(sizeof(game::ai::CAIEventQueue::Items) == 0x10, "the vector header is 16 bytes");

/* hook entry points (the rebuilt code of CAIEventQueue.cpp; stdcall with the object as the first argument) */
bool CC_STDCALL S4R_CAIEventQueue_Front(game::ai::CAIEventQueue *self, game::ai::CAIEventQueue::Item *out, uint8_t consume); /* 0x509D20 (slot 2, ret 0xC) */
void CC_STDCALL S4R_CAIEventQueue_Load(game::ai::CAIEventQueue *self, io::stream::CMemStream *stream);                                         /* 0x509E60 (slot 0, ret 8) */
void CC_STDCALL S4R_CAIEventQueue_Save(game::ai::CAIEventQueue *self, io::stream::CMemStream *stream);                                         /* 0x50A0D0 (slot 1, ret 8) */
game::ai::CAIEventQueue::Item *CC_THISCALL S4R_CAIEventQueue_Pop(game::ai::CAIEventQueue *self, uint8_t consume);                              /* 0x509DD0 (thiscall, ret 4) */
game::ai::CAIEventQueue *CC_THISCALL S4R_CAIEventQueue_Construct(game::ai::CAIEventQueue *self);                                                  /* 0x509C10 (thiscall, ret 0) */
/* the vector helpers of the original's Load (stdcall, no object: the items are the arguments) */
game::ai::CAIEventQueue::Item *CC_STDCALL S4R_CAIEventQueue_CopyItems(const game::ai::CAIEventQueue::Item *first, const game::ai::CAIEventQueue::Item *last, game::ai::CAIEventQueue::Item *dest); /* 0x50A1A0 (ret 0xC) */
void CC_STDCALL S4R_CAIEventQueue_FillItems(game::ai::CAIEventQueue::Item *dest, uint32_t count, const game::ai::CAIEventQueue::Item *value); /* 0x50A1F0 (ret 0xC) */
int32_t CC_THISCALL S4R_CAIEventQueue_Items_Size(const game::ai::CAIEventQueue::Items *self);                                                   /* 0x50A170 (thiscall, ret 0; eax) */
game::ai::CAIEventQueue::Item *CC_THISCALL S4R_CAIEventQueue_Items_EraseRange(game::ai::CAIEventQueue::Items *self, game::ai::CAIEventQueue::Item *first, const game::ai::CAIEventQueue::Item *last); /* 0x50DAA0 (thiscall, ret 8; returns first) */
void CC_STDCALL S4R_CAIEventQueue_DestroyItems(game::ai::CAIEventQueue::Item *begin, game::ai::CAIEventQueue::Item *end);                       /* 0x50A190 (ret 8) */

#endif
