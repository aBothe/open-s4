/*
 * game/objects/ObjectBase_Save.cpp - ObjectBase::Save (0x472720, the object's record in a save: the virtual slot 1 that the save
 * writer calls for every object of the shared table). The record is text: each field is a space, the value, and a space.
 * The first part is the stamp of the object (0x408740, the object's slot 0 value), then the fields below. The write order
 * and the operators are those of the original (the stream's operator<< for char, unsigned, unsigned short and int).
 */
#include "s4.h"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"

namespace game::simulation {

/* 0x408740 (thiscall, one argument: the stream; ret 4): the stamp of the object; see ObjectBase.hpp. Slot 0 is called first. */
void ObjectBase::WriteStamp(msvc6::OStream &stream)
{
    int value = ((int (CC_THISCALL *)(void *))VFUNC(this, 0))(this);
    stream.OutSpace();
    stream << (unsigned)value;   /* the import at 0x5C14E4 is operator<<(unsigned int), not the int overload */
    stream.OutSpace();
}

/* 0x472720 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void ObjectBase::Save(msvc6::OStream &stream)
{
    WriteStamp(stream);

    stream.OutSpace(); stream << (unsigned)(2); stream.OutSpace();         /* the record's version (2) */
    stream.OutSpace(); stream << (uint16_t)(id); stream.OutSpace();      /* +0x08 */
    stream.OutSpace(); stream << (uint16_t)(this->type); stream.OutSpace();  /* +0x0C */
    stream.OutSpace(); stream << pos; stream.OutSpace();        /* +0x18 */
    stream.OutSpace(); stream << (int)(health); stream.OutSpace();     /* +0x21 */
    stream.OutSpace(); stream << (int)((int)kind); stream.OutSpace();       /* +0x0A */
    stream.OutSpace(); stream << (int)(byte20); stream.OutSpace();     /* +0x20 */
    stream.OutSpace(); stream << (int)(this->flags); stream.OutSpace();    /* +0x14 */
    stream.OutSpace(); stream << (int)(serial); stream.OutSpace();     /* +0x04 */
}

}

/* the hook entry (thiscall, one argument) */
void CC_THISCALL S4R_ObjectBase_Save(game::simulation::ObjectBase *self, void *stream) { self->Save(*(msvc6::OStream *)stream); }

void CC_THISCALL S4R_ObjectBase_WriteStamp(game::simulation::ObjectBase *self, void *stream)
{
    self->WriteStamp(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
