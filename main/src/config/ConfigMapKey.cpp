/* config/ConfigMapKey.cpp - see ConfigMapKey.hpp */
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_runtime.hpp"
#include "config/ConfigMapKey.hpp"

/* 0x59AE70 (thiscall, one stack argument: the flags; ret 4; returns this) (original listing, to its last ret):
 *   0059ae70 push esi
 *   0059ae71 mov esi, ecx
 *   0059ae73 call 0x599e60
 *   0059ae78 test byte ptr [esp + 8], 1
 *   0059ae7d je 0x59ae88
 *   0059ae7f push esi
 *   0059ae80 call 0x5afef6
 *   0059ae85 add esp, 4
 *   0059ae88 mov eax, esi
 *   0059ae8a pop esi
 *   0059ae8b ret 4
 */
msvc6::MsvcString *CC_THISCALL S4R_ConfigMapKey_Destruct(msvc6::MsvcString *self, uint8_t flags)
{
    /* ReleaseShared (0x599E60): the reference count of the buffer, or the buffer itself, is released */
    self->ReleaseShared();
    if (flags & 1)
        msvc6::OperatorDelete(self); /* operator delete (0x5AFEF6) of the block */
    S4R_NO_TAIL_JUMP();
    return self;
}
