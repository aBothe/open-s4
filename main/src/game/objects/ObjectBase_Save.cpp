/*
 * game/objects/ObjectBase_Save.cpp - ObjectBase::Save (0x472720, the object's record in a save: the virtual slot 1 that the save
 * writer calls for every object of the shared table). The record is text: each field is a space, the value, and a space.
 * The first part is the stamp of the object (0x408740, the object's slot 0 value), then the fields below. The write order
 * and the operators are those of the original (the stream's operator<< for char, unsigned, unsigned short and int).
 */
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "io/stream/TextWriter.hpp"

namespace game::simulation {

/* 0x408740 (thiscall, one argument: the stream; ret 4): the stamp of the object; see ObjectBase.hpp. Slot 0 is called first. */
void ObjectBase::WriteStamp(io::stream::TextWriter &stream)
{
    int value = CallStampValue();
    stream << ' ';
    stream << (unsigned)value;   /* the import at 0x5C14E4 is operator<<(unsigned int), not the int overload */
    stream << ' ';
}

/* 0x472720 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void ObjectBase::Save(io::stream::TextWriter &stream)
{
    WriteStamp(stream);

    stream << ' '; stream << (unsigned)(2); stream << ' ';         /* the record's version (2) */
    stream << ' '; stream << (uint16_t)(id); stream << ' ';      /* +0x08 */
    stream << ' '; stream << (uint16_t)(this->type); stream << ' ';  /* +0x0C */
    stream << ' '; stream << pos; stream << ' ';        /* +0x18 */
    stream << ' '; stream << (int)(health); stream << ' ';     /* +0x21 */
    stream << ' '; stream << (int)((int)kind); stream << ' ';       /* +0x0A */
    stream << ' '; stream << (int)(playerAndRace); stream << ' ';     /* +0x20 */
    stream << ' '; stream << (int)(this->flags); stream << ' ';    /* +0x14 */
    stream << ' '; stream << (int)(serial); stream << ' ';     /* +0x04 */
}

}

/* the hook entry (thiscall, one argument) */
void CC_THISCALL S4R_ObjectBase_Save(game::simulation::ObjectBase *self, void *stream) { self->Save(*(io::stream::TextWriter *)stream); }

void CC_THISCALL S4R_ObjectBase_WriteStamp(game::simulation::ObjectBase *self, void *stream)
{
    self->WriteStamp(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}
