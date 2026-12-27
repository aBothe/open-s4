/* game/unnamed/FlagByteAndBufferTripleAt7D20B8.cpp - 0x4F57C0, the atexit destructor of the static object with the flag byte and the
   buffer triple (see the header).

   Listing (abridged): 0x4F57C0 push ecx; mov cl, [0x7D20B8]; mov al, 1; test al, cl; jne 0x4F57FA (pop ecx; ret).
   Otherwise: dl = cl | 1; eax = [0x7D20D4]; [0x7D20B8] = dl; operator delete(eax); eax = 0; [0x7D20D4] = [0x7D20D8] = [0x7D20DC] = 0. */
#include "msvc6.h"
#include "game/unnamed/FlagByteAndBufferTripleAt7D20B8.hpp"

namespace game::unnamed {

/* 0x4F57C0 (cdecl, no arguments; ret 0) */
void FlagByteAndBufferTripleAt7D20B8::ReleaseOnce()
{
    const uint8_t flags = Flags();
    if ((flags & 0x01) != 0)
        return;

    /* the bit is stored before the buffer is freed, as the original does */
    Flags() = static_cast<uint8_t>(flags | 0x01);
    msvc6::OperatorDelete(Buffer());
    Buffer() = nullptr;
    BufferSecondDword() = 0;
    BufferThirdDword() = 0;
}

} /* namespace game::unnamed */

/* 0x4F57C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_FlagByteAndBufferTripleAt7D20B8_ReleaseOnce(void)
{
    game::unnamed::FlagByteAndBufferTripleAt7D20B8::ReleaseOnce();
    S4R_NO_TAIL_JUMP();
}
