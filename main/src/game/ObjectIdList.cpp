/* game/ObjectIdList.cpp - see the header. Both walks use the same node layout as msvc6::List (next +0, prev +4, id word +8). */
#include "msvc6.h"
#include "util/GameHeap.hpp"
#include "game/ObjectIdList.hpp"

namespace game::simulation {

namespace {

struct IdNode {
    IdNode *next;   /* +0 */
    IdNode *prev;   /* +4 */
    uint16_t id;    /* +8 */
};

struct IdList {
    uint8_t alloc[4];   /* +0 */
    IdNode *head;       /* +4 */
    uint32_t size;      /* +8 */
};

IdList *AsList(void *list)
{
    return static_cast<IdList *>(list);
}

void *ObjectOf(uint32_t id)
{
    return reinterpret_cast<void *const *>(0x00738A4C)[id];
}

}

/* 0x47A240 (thiscall, one argument; ret 4) */
void NotifyObjectIdsSlot20(void *list, uint32_t arg)
{
    IdList *l = AsList(list);
    IdNode *end = l->head;
    for (IdNode *n = end->next; n != end; n = n->next) {
        void *obj = ObjectOf(n->id);
        void **vtbl = *reinterpret_cast<void ***>(obj);
        ((void (CC_THISCALL *)(void *, uint32_t))vtbl[20])(obj, arg);
    }
}

/* 0x47A160 (thiscall, no arguments; ret 0) */
void NotifyObjectIdsAndClear(void *list)
{
    IdList *l = AsList(list);
    IdNode *head = l->head;
    for (IdNode *n = head->next; n != head; n = n->next) {
        const int32_t id = static_cast<int32_t>(n->id);
        void *obj = (id > 0) ? ObjectOf(static_cast<uint32_t>(id)) : nullptr;
        if (obj != nullptr) {
            void **vtbl = *reinterpret_cast<void ***>(obj);
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))vtbl[17])(obj, 0u, 0u);
        }
    }

    IdNode *n = head->next;
    while (n != head) {
        IdNode *next = n->next;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        game_delete(n);
        l->size -= 1;
        n = next;
    }
}

}

CC_THISCALL void S4R_NotifyObjectIdsSlot20(void *self, uint32_t arg)
{
    game::simulation::NotifyObjectIdsSlot20(self, arg);
}

CC_THISCALL void S4R_NotifyObjectIdsAndClear(void *self)
{
    game::simulation::NotifyObjectIdsAndClear(self);
    S4R_NO_TAIL_JUMP();
}
