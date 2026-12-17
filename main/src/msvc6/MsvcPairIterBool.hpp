/*
 * MSVC6 std::pair<iterator, bool> (the result of a map insert), as the original 0x4966A0 builds it.
 *
 * Layout (8 bytes; the original writes both fields):
 *   +0x00: first, the iterator (a dword)
 *   +0x04: second, the bool (a byte)
 *
 * Guess: this is the pair constructor behind the map insert 0x496450 (the caller hands it the
 * iterator and the bool from two pointers). No game class owns it, so the name is the library's.
 */
#ifndef S4R_MSVC6_MSVCPAIRITERBOOL_HPP
#define S4R_MSVC6_MSVCPAIRITERBOOL_HPP

#include "msvc6.h"

namespace msvc6 {

struct MsvcPairIterBool {
    uint32_t first;  /* +0x00: the iterator */
    uint8_t  second; /* +0x04: the bool */

    /* 0x4966A0 (thiscall, two stack arguments; ret 8): first = *firstArg (a dword), second = *secondArg (a byte); returns this */
    MsvcPairIterBool *Init(const uint32_t *firstArg, const uint8_t *secondArg);
};

static_assert(offsetof(MsvcPairIterBool, first) == 0x00, "first");
static_assert(offsetof(MsvcPairIterBool, second) == 0x04, "second");
static_assert(sizeof(MsvcPairIterBool) == 0x08, "size of the pair");

/* the thunk of 0x4966A0: the pointer it returns is self (eax = ecx in the original) */
MsvcPairIterBool *CC_THISCALL S4R_MsvcPairIterBool_Init(MsvcPairIterBool *self, const uint32_t *firstArg, const uint8_t *secondArg);

} /* namespace msvc6 */

#endif
