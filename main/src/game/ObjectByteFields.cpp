/* game/ObjectByteFields.cpp - the accessors 0x468BD0, 0x468BE0 and 0x468BF0 (see the header). The original reads the argument
   as a byte (the low byte of the stack word), so the thunks take it as unsigned and store the low byte. */
#include "s4.h"
#include "game/ObjectByteFields.hpp"

namespace game::simulation {

/* 0x468BD0 (thiscall, no arguments; ret 0) */
uint32_t GetDwordB8(void *self)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0xB8);
}

/* 0x468BC0 (thiscall, one argument; ret 4) */
void SetDwordB8(void *self, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0xB8) = value;
}

/* 0x468BE0 (thiscall, one argument; ret 4) */
void SetByteB4(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0xB4) = value;
}

/* 0x468BF0 (thiscall, one argument; ret 4) */
void SetByteB5(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0xB5) = value;
}

}

CC_THISCALL uint32_t S4R_ObjectByteFields_GetDwordB8(void *self)
{
    return game::simulation::GetDwordB8(self);
}

CC_THISCALL void S4R_ObjectByteFields_SetDwordB8(void *self, unsigned value)
{
    game::simulation::SetDwordB8(self, value);
}

CC_THISCALL void S4R_ObjectByteFields_SetByteB4(void *self, unsigned value)
{
    game::simulation::SetByteB4(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_ObjectByteFields_SetByteB5(void *self, unsigned value)
{
    game::simulation::SetByteB5(self, static_cast<uint8_t>(value));
}
