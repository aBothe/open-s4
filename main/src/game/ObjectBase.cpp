/*
 * ObjectBase.cpp - ObjectBase (ObjectBase.hpp): the constructor 0x4724C0.
 */
#include "s4.h"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"

namespace game {

#define OBJECT_BASE_VTBL ((void *)0x005CBEE0)

/* 0x4724C0 (thiscall, one argument) */
ObjectBase *ObjectBase::Construct(int id)
{
    serial = -1;
    this->id = (uint16_t)id;
    flag = 0;
    word0C = 0;
    field10 = 0;
    field14 = 0;
    pos = 0;
    field1C = 0xFFFF;
    byte20 = 0;
    byte21 = 0;
    vtbl = OBJECT_BASE_VTBL;
    RegisterObject(id, this, true);
    return this;
}

}

/* the hook entry */
game::ObjectBase *CC_THISCALL S4R_ObjectBase_Construct(game::ObjectBase *self, int id) { return self->Construct(id); }
