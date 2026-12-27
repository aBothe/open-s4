/* msvc6_string_clear.cpp - hook thunk for the std::string clear-and-release at 0x4E9C00 (thiscall, no argument; ret 0).
 *
 * Listing (S4_Main.exe, 0x4E9C00), as the steps are named here:
 *   1. buffer = ptr; if the buffer is shared (its count byte at ptr[-1] is neither 0 nor 0xFF), it is detached: _Tidy(true),
 *      then _Grow(strlen(buffer), false), the strlen bytes of the old buffer are copied and _Eos(n) is called.
 *   2. erase(0, npos) written out inline: erased = min(len, *npos); when erased is not zero, the bytes after it move to the
 *      front, _Grow(len - erased, false) and, on success, len = len - erased with the terminator written.
 *   3. the inline release (BasicString::ReleaseShared): ptr, len and res are cleared.
 *
 * The frame of the original (fs:[0], state -1, then state 0 from the step 1 on) has one unwind action, which destroys the string
 * at [ebp - 0x10]. In this function ebp holds the object pointer (mov ebp, ecx), so the action has no frame to read from. It runs only if
 * _Grow throws, and it is not reproduced (open point). */
#include "msvc6_string.h"

/* thiscall thunk: the string at self, no argument, plain ret in the original */
void CC_THISCALL S4R_MsvcString_ClearAndRelease(msvc6::MsvcString *self)
{
    /* 1. a shared buffer is detached (the count byte is not 0 and not 0xFF) */
    char *buffer = self->ptr;
    if (buffer != 0) {
        uint8_t count = (uint8_t)buffer[-1];
        if (count != 0 && count != 0xFF) {
            msvcp_string_tidy(self, true);
            unsigned bufferLength = msvc6::StringOps<char>::Length(buffer);
            if (msvcp_string_grow(self, bufferLength, false)) {
                __builtin_memcpy(self->ptr, buffer, bufferLength);
                msvcp_string_eos(self, bufferLength);
            }
        }
    }

    /* 2. erase(0, npos): the count is min(len, npos); the tail moves to the front */
    unsigned npos = *msvcp_string_npos;
    unsigned erased = self->len < npos ? self->len : npos;
    if (erased != 0) {
        unsigned remaining = self->len - erased;
        __builtin_memmove(self->ptr, self->ptr + erased, remaining);
        if (msvcp_string_grow(self, remaining, false)) {
            self->len = remaining;
            self->ptr[remaining] = 0;
        }
    }

    /* 3. the release: the buffer is freed or its count goes down, then ptr, len and res are zero */
    self->ReleaseShared();
    S4R_NO_TAIL_JUMP();
}
