/**
 * @file MsvcNodeCursor.cpp
 * @brief msvc6::MsvcNodeCursor (guess: a cursor over a node list; owner not known)
 * @details
 *   `src/msvc6/MsvcNodeCursor.cpp` (with `MsvcNodeCursor.hpp`)
 *   the function 0x514FE0 (thiscall, no arguments, ret 0). Its callers are 0x503F2A and 0x58DC59 (not rebuilt).
 *   Hooked.
 */

/*
 * Original code (0x514FE0):
 *   mov eax, [ecx+4]        ; next
 *   test eax, eax
 *   je  none
 *   loop:
 *   mov edx, [eax+0xc]      ; count of the node
 *   test edx, edx
 *   jg  found
 *   mov eax, [eax+0x24]     ; next node
 *   test eax, eax
 *   jne loop
 *   none:
 *   mov [ecx], 0
 *   mov [ecx+4], 0
 *   xor al, al
 *   ret
 *   found:
 *   mov [ecx], eax          ; node = this node
 *   mov eax, [eax+0x24]
 *   mov [ecx+4], eax        ; next = its successor
 *   mov al, 1
 *   ret
 */
#include "msvc6/MsvcNodeCursor.hpp"
#include "s4.h"

namespace msvc6 {

bool MsvcNodeCursor::SeekNonEmpty()
{
    uint8_t *candidate = static_cast<uint8_t *>(next);
    while (candidate != nullptr) {
        if (*reinterpret_cast<const int32_t *>(candidate + 0x0C) > 0) {
            node = candidate;
            next = *reinterpret_cast<void *const *>(candidate + 0x24);
            return true;
        }
        candidate = static_cast<uint8_t *>(*reinterpret_cast<void *const *>(candidate + 0x24));
    }
    node = nullptr;
    next = nullptr;
    return false;
}

bool CC_THISCALL S4R_MsvcNodeCursor_SeekNonEmpty(MsvcNodeCursor *self)
{
    const bool result = self->SeekNonEmpty();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace msvc6 */
