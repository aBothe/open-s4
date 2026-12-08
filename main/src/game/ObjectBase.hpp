/* game/ObjectBase.hpp - the base of the objects of the shared object table (no class of its own in the original:
   a guess from the constructor 0x4724C0, vtable 0x5CBEE0). The walkers and the animals start with this part too. */
#ifndef S4R_OBJECTBASE_HPP
#define S4R_OBJECTBASE_HPP

#include "msvc6.h"

namespace game {

class ObjectBase {
public:
    /* 0x4724C0 (thiscall, one argument: the id): the fields, the vtable, and the registration in the object table
       (serial number set) */
    ObjectBase *Construct(int id);

    /* 0x470C70 (thiscall, one argument; ret 4): the dword at +0x30 gets the object manager's answer for (arg, id) */
    void SetTaskByManager(int arg);

    void     *vtbl;       /* +0x00 */
    int       serial;     /* +0x04: set by the registration */
    uint16_t  id;         /* +0x08 */
    uint8_t   flag;       /* +0x0A: the object kind byte */
    uint16_t  word0C;     /* +0x0C */
    int       field10;    /* +0x10 */
    int       field14;    /* +0x14 */
    int       pos;        /* +0x18: x in bits 4..15, y in bits 20..31 */
    uint32_t  field1C;    /* +0x1C: 0xFFFF when not listed */
    uint8_t   byte20;     /* +0x20 */
    uint8_t   byte21;     /* +0x21 */
    uint8_t   pad22[0x24 - 0x22];
};

static_assert(sizeof(ObjectBase) == 0x24, "object base size");
static_assert(offsetof(ObjectBase, id) == 0x08, "id");
static_assert(offsetof(ObjectBase, pos) == 0x18, "pos");

}

/* the hook entry (thiscall, one argument) */
game::ObjectBase *CC_THISCALL S4R_ObjectBase_Construct(game::ObjectBase *self, int id);
void CC_THISCALL S4R_ObjectBase_SetTaskByManager(game::ObjectBase *self, int arg);

#endif
