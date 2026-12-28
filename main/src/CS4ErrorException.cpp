/**
 * @file CS4ErrorException.cpp
 * @brief CS4ErrorException (global namespace): the destructor body and the scalar deleting destructor.
 */

/*
 * CS4ErrorException.cpp - the deleting destructor of CS4ErrorException (0x4E3B60). It calls the body (0x4E3B80), which calls
 * the base destructor in IAT 0x5C1068, then frees the object when bit 0 of the flags is set.
 */
#include "engine/ExeImage.hpp"
#include "game/CErrorMessages.hpp"
#include "s4.h"
#include "CS4ErrorException.hpp"
#include "BBSupportImports.h"

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))
/* IAT 0x5C1068 (thiscall, no stack argument): the base destructor */
#define CS4ErrorException_BaseDestructor(self) BBSupportExceptionDestruct((self))

void CS4ErrorException::DtorBody()
{
    CS4ErrorException_BaseDestructor(this);
}

/* 0x4E3B30 (thiscall, one stack argument; ret 4; returns this). The base object is written with the import's vptr, then the
 * dword at +4 is copied (the listing's 0x4E3AD0 with ecx = this + 4), then this class's vptr is stored. */
void CS4ErrorException::ConstructFrom(const uint32_t *source)
{
    *reinterpret_cast<uintptr_t *>(this) = reinterpret_cast<uintptr_t>(IAT_PTR(EXE_ADDRESS(0x005C1044)));
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 4) = *source;
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005DC0F0u);
}

void *CC_THISCALL S4R_CS4ErrorException_ConstructFrom(CS4ErrorException *self, const uint32_t *source)
{
    self->ConstructFrom(source);
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CS4ErrorException::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CS4ErrorException_DeletingDestructor(CS4ErrorException *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E3B90 (vtable slot 1; thiscall, two stack arguments; ret 8). Listing: buf NULL or size 0 returns true; buf[0] = 0;
 * the text is slot 0 of the global object at 0x654550 (its pointer is loaded from that address), called with ecx = the
 * object and the argument this + 4; a NULL text returns true. Then limit = size - 1 (unsigned) and count = 0; the loop
 * copies one byte per step while count < limit, and once count reached the limit it stops at a NUL; buf[count] = 0.
 * Bug of the original kept: below the limit the copy goes on past a NUL, and past the limit it copies up to a NUL, so a
 * longer text overruns buf. */
bool CS4ErrorException::CopyTextTo(char *buf, uint32_t size)
{
    if (buf == nullptr || size == 0)
        return true;
    buf[0] = 0;
    CErrorMessages *const provider = *reinterpret_cast<CErrorMessages *const *>(static_cast<uintptr_t>(EXE_ADDRESS(0x00654550)));
    const char *src = provider->CallText(reinterpret_cast<const uint32_t *>(reinterpret_cast<char *>(this) + 4));
    if (src == nullptr)
        return true;
    const uint32_t limit = size - 1;
    uint32_t count = 0;
    while (!(count >= limit && *src == '\0')) {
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
    bool r = self->CopyTextTo(buf, size);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
