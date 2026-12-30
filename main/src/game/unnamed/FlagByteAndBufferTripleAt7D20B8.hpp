/* game/unnamed/FlagByteAndBufferTripleAt7D20B8.hpp - the globals of one static object: a flag byte at 0x7D20B8 and a buffer triple at
   0x7D20D4 (the buffer pointer, then two dwords at 0x7D20D8 and 0x7D20DC). No class is known for them, so the name is their layout.
   The init at 0x4F5790 sets the byte at 0x7D20D0 and clears the triple; the destructor 0x4F57C0 is registered with atexit by the
   wrapper at 0x4F57B0 (push 0x4F57C0, call the atexit import). The two dwords after the pointer are only cleared here: their meaning
   is not known (the names are their place in the triple). */
#ifndef S4R_GAME_UNNAMED_FLAGBYTEANDBUFFERTRIPLEAT7D20B8_HPP
#define S4R_GAME_UNNAMED_FLAGBYTEANDBUFFERTRIPLEAT7D20B8_HPP

#include "game/SMessageVector.hpp"
#include "msvc6.h"

namespace game::unnamed {

class FlagByteAndBufferTripleAt7D20B8 {
public:
    /* 0x7D20B8: the flag byte; bit 0x01 is set by ReleaseOnce and never cleared */
    static uint8_t &Flags() { static uint8_t flags{}; return flags; }

    /* 0x7D20D4: the buffer, freed with operator delete (also when it is null) */
    static void *&Buffer() { return reinterpret_cast<void *&>(::game::SMessageVector::Instance().first); }

    /* 0x7D20D8 and 0x7D20DC: the two dwords after the buffer pointer (cleared by ReleaseOnce; meaning not known) */
    static uint32_t &BufferSecondDword() { return reinterpret_cast<uint32_t &>(::game::SMessageVector::Instance().last); }
    static uint32_t &BufferThirdDword() { return reinterpret_cast<uint32_t &>(::game::SMessageVector::Instance().end); }

    /* 0x4F57C0 (cdecl, no arguments; ret 0): when bit 0x01 of the flags is already set it returns at once. Otherwise it sets the bit,
       frees the buffer (operator delete 0x5AFEF6, called even when it is null) and clears the pointer and the two dwords after it.
       The original leaves eax as it is on the early return (only al is set there); the atexit caller ignores the result. */
    static void ReleaseOnce();
};

} /* namespace game::unnamed */

/* hook thunk of FlagByteAndBufferTripleAt7D20B8::ReleaseOnce (0x4F57C0, cdecl, no arguments) */
void CC_CDECL S4R_FlagByteAndBufferTripleAt7D20B8_ReleaseOnce(void);

#endif
