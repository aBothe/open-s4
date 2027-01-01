/**
 * @file CBBObject.cpp
 * @brief util (CBBObject)
 * @details
 *   CBBObject (`util/CBBObject.hpp`): the hook entry points of its destructor (0x4A3010) and constructor (0x4A3000).
 */

/* util/CBBObject.cpp - CBBObject: the hook entry points */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/CBBObject.hpp"

/* 0x4A3010 (slot 0, the scalar deleting destructor; ret 4): destroys the object, deletes it when bit 0 of the flags is set
   and returns it. The argument is a dword on the stack; the original reads its low byte. */
util::CBBObject *CC_THISCALL S4R_CBBObject_ScalarDeleting(util::CBBObject *self, uint32_t flags)
{
    self->CBBObject::~CBBObject();
    if (flags & 1)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4A3000 (thiscall, no stack argument; ret 0): the constructor, a vptr store and nothing else */
void CC_THISCALL S4R_CBBObject_SetVtableOnly(util::CBBObject *self)
{
    ::new (self) util::CBBObject();
    S4R_NO_TAIL_JUMP();
}
