/* game/TaskOwnerFields.cpp - the accessors 0x449340, 0x449350, 0x449360, the setter 0x448DC0 and the value setter 0x4492D0 (see the
   header). The thunks take the byte and dword arguments as unsigned and store the low byte where the original does. */
#include "s4.h"
#include "game/TaskOwnerFields.hpp"

namespace {

/* the object table: the object pointer of an id (0x738A4C) */
void *ObjectOf(unsigned id)
{
    return reinterpret_cast<void *const *>(0x00738A4C)[id];
}

/* the kind-1 object of an id, else null (the original's test: byte +0xA equal to 1) */
void *KindOneOf(unsigned id)
{
    void *object = ObjectOf(id);
    if (object == nullptr)
        return nullptr;
    return (*(static_cast<uint8_t *>(object) + 0xA) == 1) ? object : nullptr;
}

}

namespace game::simulation {

/* 0x449340 (thiscall, no arguments; ret 0) */
uint32_t GetDwordAt40(void *self)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x40);
}

/* 0x449350 (thiscall, one argument; ret 4) */
void SetByteAt2E(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0x2E) = value;
}

/* 0x449360 (thiscall, one argument; ret 4) */
void SetByteAt2F(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0x2F) = value;
}

/* 0x448DC0 (thiscall, one argument; ret 4) */
void SetPtrAt34(void *self, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x34) = value;
}

/* 0x4492D0 (thiscall, one argument; ret 4) */
void SetOwnerValue(void *self, uint32_t value)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    if (value == 0)
    {
        if (*reinterpret_cast<uint32_t *>(s + 0x34) != 0)
            SetPtrAt34(self, value);
        uint8_t *target = static_cast<uint8_t *>(KindOneOf(*reinterpret_cast<uint32_t *>(s + 0x30)));
        target[0x46] = 5;
    }
    else if (value == 3 || value == 4)
    {
        uint8_t *target = static_cast<uint8_t *>(KindOneOf(*reinterpret_cast<uint32_t *>(s + 0x30)));
        target[0x46] = 10;
    }
    *reinterpret_cast<uint32_t *>(s + 0x40) = value;
}

}

CC_THISCALL uint32_t S4R_TaskOwnerFields_GetDwordAt40(void *self)
{
    return game::simulation::GetDwordAt40(self);
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2E(void *self, unsigned value)
{
    game::simulation::SetByteAt2E(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2F(void *self, unsigned value)
{
    game::simulation::SetByteAt2F(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_TaskOwnerFields_SetPtrAt34(void *self, unsigned value)
{
    game::simulation::SetPtrAt34(self, value);
}

CC_THISCALL void S4R_TaskOwnerFields_SetOwnerValue(void *self, unsigned value)
{
    game::simulation::SetOwnerValue(self, value);
}
