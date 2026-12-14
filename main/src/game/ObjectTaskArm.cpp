/* game/ObjectTaskArm.cpp - 0x43F7C0 and 0x43F810 (see the header). The object is g_objects[id] (the table at 0x738A4C); it
   is passed as `this` to the original 0x468BC0 (SetDwordB8), which writes its dword at +0xB8. */
#include "s4.h"
#include "game/ObjectTaskArm.hpp"
#include "game/ObjectByteFields.hpp"

namespace {

/* the object table: the object pointer of an id (0x738A4C) */
void *ObjectOf(unsigned id)
{
    return reinterpret_cast<void *const *>(0x00738A4C)[id];
}

/* the object that gets the value: the object of the id when its kind (byte +0xA) is 2 or 4, else null */
void *TaskTargetOf(void *object)
{
    if (object == nullptr)
        return nullptr;
    uint8_t kind = *(static_cast<uint8_t *>(object) + 0xA);
    return (kind == 4 || kind == 2) ? object : nullptr;
}

}

namespace game::simulation {

/* 0x43F7C0 (thiscall, the id; ret 4) */
void ArmObjectTaskA(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x27C] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x278) = id;
    SetDwordB8(TaskTargetOf(ObjectOf(id)), 4);
}

/* 0x43F810 (thiscall, the id; ret 4) */
void ArmObjectTaskB(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x27D] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x280) = id;
    SetDwordB8(TaskTargetOf(ObjectOf(id)), 3);
}

}

CC_THISCALL void S4R_ObjectTaskArm_A(void *self, unsigned id)
{
    game::simulation::ArmObjectTaskA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_B(void *self, unsigned id)
{
    game::simulation::ArmObjectTaskB(self, id);
}
