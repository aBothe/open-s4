/* game/ai/CAIEventQueue.hpp - CAIEventQueue (vtable 0x5F6470; the RTTI name "CAIEventQueue" is in the exe): the AI's queue of
   events. It holds a read index (+4, the head) into a vector of 16-byte items (the vector header is at +8: an unused dword,
   then first at +0xC, last at +0x10, end at +0x14; the size is (last - first) / 16). An item is read at the head; when the
   head reaches the size, the vector is emptied (last = first) and the head goes back to 0.
   Rebuilt: slot 2 (0x509D20, Front: copies the item at the head to the caller's buffer and, when the flag is set, takes it)
   and slot 1 (0x50A0D0, Save: a chunk with the tag 0x221AE300, the head, the count, the items, and the end tag 0x221AE301).
   Slot 0 (0x509E60, Load) is rebuilt too: it empties the vector, reads the items and grows the storage when it is full.
   Both rebuilt slots are stdcall with the object as the first stack argument (ret 0xC and ret 8). The stream's calls are
   stdcall with the stream as the first argument. The field names are guesses from the code. The class has no base.
   Namespace game::ai. */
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
    };

    uint32_t vptr;         /* +0x00: the vtable 0x5F6470 (set by the constructor; not read by the rebuilt slots) */
    int32_t  head;         /* +0x04: the read index of the next item */
    Items    items;        /* +0x08 */

    /* the functions; the hook thunks S4R_CAIEventQueue_* below call these */
    bool Front(Item *out, uint8_t consume);  /* 0x509D20 (slot 2, ret 0xC) */
    void Save(io::stream::CMemStream &stream);                 /* 0x50A0D0 (slot 1, ret 8) */
    void Load(io::stream::CMemStream &stream);                 /* 0x509E60 (slot 0, ret 8) */

    /* the number of items: (last - first) / 16, zero when there is no storage */
    int32_t Count() const
    {
        if (items.first == nullptr)
            return 0;
        return static_cast<int32_t>(items.last - items.first);
    }
};
}

static_assert(offsetof(game::ai::CAIEventQueue, vptr) == 0x00, "CAIEventQueue layout");
static_assert(offsetof(game::ai::CAIEventQueue, head) == 0x04, "CAIEventQueue layout");
static_assert(offsetof(game::ai::CAIEventQueue, items) == 0x08, "CAIEventQueue layout");
static_assert(sizeof(game::ai::CAIEventQueue::Item) == 0x10, "one item is 16 bytes");
static_assert(sizeof(game::ai::CAIEventQueue::Items) == 0x10, "the vector header is 16 bytes");

/* hook entry points (the rebuilt code of CAIEventQueue.cpp; stdcall with the object as the first argument) */
bool CC_STDCALL S4R_CAIEventQueue_Front(game::ai::CAIEventQueue *self, game::ai::CAIEventQueue::Item *out, uint8_t consume); /* 0x509D20 (slot 2, ret 0xC) */
void CC_STDCALL S4R_CAIEventQueue_Load(game::ai::CAIEventQueue *self, io::stream::CMemStream *stream);                                         /* 0x509E60 (slot 0, ret 8) */
void CC_STDCALL S4R_CAIEventQueue_Save(game::ai::CAIEventQueue *self, io::stream::CMemStream *stream);                                         /* 0x50A0D0 (slot 1, ret 8) */

#endif
