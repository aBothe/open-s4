/* game/ecosector/CEcoPairList.cpp - CEcoPairList (new, provisional name): the inner vector of 8-byte items at +0x40 of
   CEcoRecord. Assign (0x4FBFF0, operator=) is rebuilt by the three cases of the original, with its thunk. */
#include "game/ecosector/CEcoPairList.hpp"

namespace game::ecosector {

/* 0x4FBFF0: the original's three cases, by item count (end - begin) / 8 (0 for a null begin):
   - source not larger than the current count: copy the source items into the begin, end = begin + count;
   - source larger than the count but fits the storage: copy the existing count, append the rest;
   - source larger than the storage: free the storage (delete, even when null), allocate exactly count items, copy them. */
CEcoPairList &CEcoPairList::Assign(const CEcoPairList &src)
{
    if (this == &src)
        return *this;

    const int32_t srcCount = src.begin != 0 ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(src.end) - reinterpret_cast<uintptr_t>(src.begin)) >> 3 : 0;
    const int32_t dstCount = begin != 0 ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin)) >> 3 : 0;
    const int32_t dstCap = begin != 0 ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(storageEnd) - reinterpret_cast<uintptr_t>(begin)) >> 3 : 0;

    if (srcCount <= dstCount) {
        uint32_t *out = begin;
        for (const uint32_t *from = src.begin; from != 0 && from != src.end && out != 0; from += 2, out += 2) {
            out[0] = from[0];
            out[1] = from[1];
        }
        end = begin + srcCount * 2;
        return *this;
    }

    if (srcCount <= dstCap) {
        uint32_t *out = begin;
        const uint32_t *from = src.begin;
        for (int32_t i = 0; i < dstCount; ++i, from += 2, out += 2) {
            out[0] = from[0];
            out[1] = from[1];
        }
        for (; from != src.end; from += 2, out += 2) {
            out[0] = from[0];
            out[1] = from[1];
        }
        end = begin + srcCount * 2;
        return *this;
    }

    ((void (CC_CDECL *)(void *))0x005AFEF6)(begin);
    const int32_t bytes = srcCount < 0 ? 0 : srcCount * 8;
    uint32_t *storage = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(static_cast<uint32_t>(bytes)));
    begin = storage;
    uint32_t *out = storage;
    for (const uint32_t *from = src.begin; from != 0 && from != src.end; from += 2, out += 2) {
        out[0] = from[0];
        out[1] = from[1];
    }
    end = out;
    storageEnd = out;
    return *this;
}

} /* namespace game::ecosector */

game::ecosector::CEcoPairList *CC_THISCALL S4R_CEcoPairList_Assign(game::ecosector::CEcoPairList *self, const game::ecosector::CEcoPairList *src)
{
    return &self->Assign(*src);
}
