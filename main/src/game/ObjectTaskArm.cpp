/* game/ObjectTaskArm.cpp - 0x43F7C0 and 0x43F810 (see the header). The object is g_objects[id] (the table at 0x738A4C); it
   is passed as `this` to the original 0x468BC0 (SetDwordB8), which writes its dword at +0xB8. */
#include "s4.h"
#include "game/ObjectTaskArm.hpp"
#include "game/ObjectByteFields.hpp"
#include "game/KeyPairList.hpp"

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

/* 0x43FEE0 (thiscall, the id; ret 4). The original calls the getter 0x468BD0 twice (for the value-2 test and, when that fails,
   for the value-1 test). The getter has no side effects and nothing writes +0xB8 in between, so one read gives the same result. */
void HandleKindOne(void *self, unsigned id)
{
    void *target = TaskTargetOf(ObjectOf(id));
    KeyPairRemove(self, id, 1);
    uint32_t state = GetDwordB8(target);
    if (state == 2)
    {
        uint8_t *t = static_cast<uint8_t *>(target);
        if (*(t + 0xBD) != 0 && *reinterpret_cast<uint32_t *>(t + 0x120) == 2)
            --*reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x2B0);
        ArmObjectTaskA(self, id);
    }
    else if (state == 1)
    {
        ArmObjectTaskB(self, id);
    }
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

CC_THISCALL void S4R_ObjectTaskHandler_KindOne(void *self, unsigned id)
{
    game::simulation::HandleKindOne(self, id);
}
