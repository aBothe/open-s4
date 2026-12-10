/*
 * game/ObjectBase_Save.cpp - ObjectBase::Save (0x472720, the object's record in a save: the virtual slot 1 that the save
 * writer calls for every object of the shared table). The record is text: each field is a space, the value, and a space.
 * The first part is the stamp of the object (0x408740, the object's slot 0 value), then the fields below. The write order
 * and the operators are those of the original (the stream's operator<< for char, unsigned, unsigned short and int).
 */
#include "s4.h"
#include "game/ObjectBase.hpp"
#include "game/SaveStream.hpp"

namespace game::simulation {

/* 0x472720 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void ObjectBase::Save(void *stream)
{
    ((void (CC_THISCALL *)(void *, void *))0x00408740)(this, stream);   /* the stamp: a space, slot 0's value, a space */

    SaveSpace(stream); SAVE_UINT(stream, 2); SaveSpace(stream);         /* the record's version (2) */
    SaveSpace(stream); SAVE_USHORT(stream, id); SaveSpace(stream);      /* +0x08 */
    SaveSpace(stream); SAVE_USHORT(stream, word0C); SaveSpace(stream);  /* +0x0C */
    SaveSpace(stream); SAVE_INT(stream, pos); SaveSpace(stream);        /* +0x18 */
    SaveSpace(stream); SAVE_INT(stream, byte21); SaveSpace(stream);     /* +0x21 */
    SaveSpace(stream); SAVE_INT(stream, kind); SaveSpace(stream);       /* +0x0A */
    SaveSpace(stream); SAVE_INT(stream, byte20); SaveSpace(stream);     /* +0x20 */
    SaveSpace(stream); SAVE_INT(stream, field14); SaveSpace(stream);    /* +0x14 */
    SaveSpace(stream); SAVE_INT(stream, serial); SaveSpace(stream);     /* +0x04 */
}

}

/* the hook entry (thiscall, one argument) */
void CC_THISCALL S4R_ObjectBase_Save(game::simulation::ObjectBase *self, void *stream) { self->Save(stream); }
