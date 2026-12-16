/* game/ecosector/CEcoPointerList.cpp - CEcoPointerList::Size (0x4FE3E0) and CEcoPointerList::At (0x4FE400), with their thunks. */
#include "game/ecosector/CEcoPointerList.hpp"

namespace game::ecosector {

/* 0x4FE3E0: mov edx, [ecx + 4]; test edx, edx; jne +; xor eax, eax; ret; +: mov eax, [ecx + 8]; sub eax, edx; sar eax, 2; ret. */
uint32_t CEcoPointerList::Size() const
{
    if (begin == 0)
        return 0;
    return static_cast<uint32_t>((static_cast<int32_t>(end - begin)) >> 2);
}

/* 0x4FE400 (ret 4): the size is taken with Size(); index >= size or index < 0 returns 0; otherwise the element at begin + index * 4. */
uint32_t CEcoPointerList::At(int32_t index) const
{
    const int32_t size = static_cast<int32_t>(Size());
    if (index >= size || index < 0)
        return 0;
    return *reinterpret_cast<const uint32_t *>(begin + static_cast<uint32_t>(index) * 4);
}

} /* namespace game::ecosector */

uint32_t CC_THISCALL S4R_CEcoPointerList_Size(const game::ecosector::CEcoPointerList *self)
{
    return self->Size();
}

uint32_t CC_THISCALL S4R_CEcoPointerList_At(const game::ecosector::CEcoPointerList *self, int32_t index)
{
    return self->At(index);
}
