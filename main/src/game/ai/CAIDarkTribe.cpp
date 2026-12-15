/**
 * @file CAIDarkTribe.cpp
 * @brief CAIDarkTribe (namespace game::ai, vtable 0x5F5790): the stand-alone checks of the owner object.
 * @details
 *   Slot 4 (0x4FF3B0, stdcall with the object and a kind; ret 8): for kind 0x31 the object's two dwords at +0x2078 (start)
 *   and +0x207C (end) give a difference; the result is true when that difference, with its two low bits cleared, is above 0.
 *   For any other kind, or when the start is 0, the result is false.
 *   Slot 3 (0x4FF320, stdcall with the object; ret 4): the first id of the object's list (0x5005D0 with index 0) is taken; when
 *   the count at +0x2070 is not 0, every list node with that id is unlinked and deleted (the count goes down by one for each),
 *   and the flag byte +0x24 is set when the count is below 10. The result is the first id (0 when the list is empty).
 *   0x5005D0 (stdcall, object and index; ret 8): the id of the node at the index (the head's next, then the next pointer for each
 *   step); 0 when the index is negative or not below the count.
 */

/* game/ai/CAIDarkTribe.cpp - CAIDarkTribe: slot 4 */
#include "s4.h"
#include "game/ai/CAIDarkTribe.hpp"

/* 0x4FF3B0 */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind)
{
    if (kind != 0x31)
        return false;
    int32_t start = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x2078);
    if (start == 0)
        return false;
    int32_t diff = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x207C) - start;
    return (diff & ~3) > 0;
}

namespace {

/* the list of the object: the head pointer at +0x206C (the sentinel; a node's next at +0, prev at +4, id at +8) */
uint8_t *DarkTribeListHead(void *self)
{
    return *reinterpret_cast<uint8_t **>(static_cast<uint8_t *>(self) + 0x206C);
}

} /* namespace */

/* 0x5005D0 */
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index)
{
    int32_t count = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x2070);
    if (index < 0 || index >= count)
        return 0;
    uint8_t *node = *reinterpret_cast<uint8_t **>(DarkTribeListHead(self));
    for (int32_t i = 0; i < index; ++i)
        node = *reinterpret_cast<uint8_t **>(node);
    return *reinterpret_cast<uint32_t *>(node + 8);
}

/* 0x4FF320 */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    uint32_t first = 0;
    if (*reinterpret_cast<int32_t *>(o + 0x2070) == 0)
        return first;

    first = S4R_CAIDarkTribe_ListIdAt(self, 0);
    uint8_t *head = DarkTribeListHead(self);
    uint8_t *node = *reinterpret_cast<uint8_t **>(head);
    while (node != head) {
        uint8_t *next = *reinterpret_cast<uint8_t **>(node);
        if (*reinterpret_cast<uint32_t *>(node + 8) == first) {
            uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
            *reinterpret_cast<uint8_t **>(prev) = next;        /* prev->next = next */
            *reinterpret_cast<uint8_t **>(next + 4) = prev;    /* next->prev = prev */
            game_delete(node);
            *reinterpret_cast<int32_t *>(o + 0x2070) -= 1;
        }
        node = next;
    }

    if (*reinterpret_cast<int32_t *>(o + 0x2070) < 10)
        o[0x24] = 1;
    return first;
}

/* 0x500460 */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfValue(void *self, uint32_t value)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    uint32_t *begin = *reinterpret_cast<uint32_t **>(o + 0x203C);
    uint32_t *end = *reinterpret_cast<uint32_t **>(o + 0x2040);
    int32_t count = begin ? static_cast<int32_t>(end - begin) : 0;
    for (int32_t i = 0; i < count; ++i) {
        if (begin[i] == value)
            return i;
    }
    return -1;
}

/* 0x501350: the entry (its second argument) is flagged when bit 0 of byte +0x27 is set and one of bytes +0x21 to +0x23 is set */
bool CC_STDCALL S4R_CAIDarkTribe_EntryFlagged(void *self, const void *entry)
{
    (void)self;
    const uint8_t *e = static_cast<const uint8_t *>(entry);
    if ((e[0x27] & 1) == 0)
        return false;
    return e[0x21] != 0 || e[0x22] != 0 || e[0x23] != 0;
}

/*
 * 0x501730 (thiscall on the list object (its count at +8), two stack arguments out and node; ret 8): the node is unlinked
 * (prev->next = next, next->prev = prev), deleted, the count goes down by one, and *out becomes its next pointer.
 */
void CC_THISCALL S4R_CAIDarkTribe_ListRemove(void *list, uint32_t *out, uint8_t *node)
{
    uint8_t *next = *reinterpret_cast<uint8_t **>(node);
    uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
    *reinterpret_cast<uint8_t **>(prev) = next;
    *reinterpret_cast<uint8_t **>(next + 4) = prev;
    game_delete(node);
    *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(list) + 8) -= 1;
    *out = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(next));
}
