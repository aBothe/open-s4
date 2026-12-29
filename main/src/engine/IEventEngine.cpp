/**
 * @file IEventEngine.cpp
 * @brief IEventEngine (namespace engine): the scalar deleting destructor of the interface.
 */

/*
 * IEventEngine.cpp - the deleting destructor of IEventEngine (0x583230, slot 0). The interface's own
 * destructor is the one of EventEngine.dll (IAT 0x5C108C, ??1IEventEngine@@UAE@XZ); the game calls it first, then frees the
 * object when bit 0 of the flags is set. The methods are the IAT wrappers of IEventEngine.hpp.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"

using engine::IEventEngine;

/* 0x5C108C (thiscall, no stack argument): the base destructor in EventEngine.dll */
#define IEventEngine_BaseDestructor(self) ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C108Cu))((self))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

IEventEngine::~IEventEngine()
{
    IEventEngine_BaseDestructor(this);
}

void *IEventEngine::DeletingDestructor(uint8_t flags)
{
    this->IEventEngine::~IEventEngine();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_IEventEngine_DeletingDestructor(IEventEngine *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
