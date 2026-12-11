/*
 * game/ObjectBase_Save.cpp - ObjectBase::Save (0x472720, the object's record in a save: the virtual slot 1 that the save
 * writer calls for every object of the shared table). The record is text: each field is a space, the value, and a space.
 * The first part is the stamp of the object (0x408740, the object's slot 0 value), then the fields below. The write order
 * and the operators are those of the original (the stream's operator<< for char, unsigned, unsigned short and int).
 */
#include "s4.h"
#include "game/ObjectBase.hpp"
#include "msvc6_stream.h"

namespace game::simulation {

/* 0x472720 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void ObjectBase::Save(msvc6::OStream *stream)
{
    ((void (CC_THISCALL *)(void *, void *))0x00408740)(this, stream);   /* the stamp: a space, slot 0's value, a space */

    stream->OutSpace(); *stream << (unsigned)(2); stream->OutSpace();         /* the record's version (2) */
    stream->OutSpace(); *stream << (uint16_t)(id); stream->OutSpace();      /* +0x08 */
    stream->OutSpace(); *stream << (uint16_t)(word0C); stream->OutSpace();  /* +0x0C */
    stream->OutSpace(); *stream << (int)(pos); stream->OutSpace();        /* +0x18 */
    stream->OutSpace(); *stream << (int)(byte21); stream->OutSpace();     /* +0x21 */
    stream->OutSpace(); *stream << (int)((int)kind); stream->OutSpace();       /* +0x0A */
    stream->OutSpace(); *stream << (int)(byte20); stream->OutSpace();     /* +0x20 */
    stream->OutSpace(); *stream << (int)(field14); stream->OutSpace();    /* +0x14 */
    stream->OutSpace(); *stream << (int)(serial); stream->OutSpace();     /* +0x04 */
}

}

/* the hook entry (thiscall, one argument) */
void CC_THISCALL S4R_ObjectBase_Save(game::simulation::ObjectBase *self, void *stream) { self->Save((msvc6::OStream *)stream); }
