/**
 * @file ISoundEngine.cpp
 * @brief ISoundEngine (namespace engine): the scalar deleting destructor of the interface.
 */

/*
 * ISoundEngine.cpp - the deleting destructor of ISoundEngine (0x4EC8E0, vtable 0x5E879C, slot 0). The interface's own
 * destructor is the one of SoundEngine.dll (IAT 0x5C1814, ??1ISoundEngine@@UAE@XZ); the game calls it first, then frees the
 * object when bit 0 of the flags is set. The methods are the IAT wrappers of ISoundEngine.hpp.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "engine/ISoundEngine.hpp"

using engine::ISoundEngine;

/* 0x5C1814 (thiscall, no stack argument): the base destructor in SoundEngine.dll */
#define ISoundEngine_BaseDestructor(self) ((void (CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C1814)))((self))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void *ISoundEngine::DeletingDestructor(uint8_t flags)
{
    ISoundEngine_BaseDestructor(this);
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(ISoundEngine *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
