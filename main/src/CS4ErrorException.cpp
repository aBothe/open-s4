/**
 * @file CS4ErrorException.cpp
 * @brief CS4ErrorException (global namespace): construction, destruction and the message.
 */

#include "game/CErrorMessages.hpp"
#include "msvc6.h"
#include "CS4ErrorException.hpp"
#include "BBSupportImports.h"

CS4ErrorException::~CS4ErrorException()
{
    BBSupportExceptionDestruct(this);
}

void *CC_THISCALL S4R_CS4ErrorException_ConstructFrom(CS4ErrorException *self, const uint32_t *source)
{
    ::new (static_cast<void *>(self)) CS4ErrorException(source);
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CC_THISCALL S4R_CS4ErrorException_DeletingDestructor(CS4ErrorException *self, uint8_t flags)
{
    self->CS4ErrorException::~CS4ErrorException();
    if (flags & 1)
        msvc6::OperatorDelete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4E3B90 (vtable slot 1; thiscall, two stack arguments; ret 8). Listing: buf NULL or size 0 returns true; buf[0] = 0;
 * the text is slot 0 of the global object at 0x654550 (its pointer is loaded from that address), called with ecx = the
 * object and the argument this + 4; a NULL text returns true. Then limit = size - 1 (unsigned) and count = 0; the loop
 * copies one byte per step while count < limit, and once count reached the limit it stops at a NUL; buf[count] = 0.
 * Bug of the original fixed: below the limit its copy went on past a NUL, and past the limit it copied up to a NUL, so a
 * longer text overran buf; here the copy stops at the limit or the NUL. */
bool CS4ErrorException::CopyTextTo(char *buf, uint32_t size)
{
    if (buf == nullptr || size == 0)
        return true;
    buf[0] = 0;
    CErrorMessages *const provider = CErrorMessages::Instance();
    const char *src = provider->Text(&errorCode);
    if (src == nullptr)
        return true;
    const uint32_t limit = size - 1;
    uint32_t count = 0;
    while (count < limit && *src != '\0') {
        buf[count] = *src;
        count++;
        src++;
    }
    buf[count] = '\0';
    return true;
}

/* 0x4E3B90 (hook entry; slot 1; thiscall, two stack arguments; ret 8) */
bool CC_THISCALL S4R_CS4ErrorException_CopyTextTo(CS4ErrorException *self, char *buf, uint32_t size)
{
    bool r = self->CS4ErrorException::CopyTextTo(buf, size);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
