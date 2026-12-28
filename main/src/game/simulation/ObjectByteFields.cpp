/* game/simulation/ObjectByteFields.cpp - three accessors of an object of unnamed class (owner not named yet). GetDwordB8 (0x468BD0, thiscall, no
   arguments; returns the dword at +0xB8), SetByteB4 (0x468BE0) and SetByteB5 (0x468BF0): thiscall with one byte argument (ret 4) that
   store the byte at +0xB4 and +0xB5. The original reads the argument as a byte (the low byte of the stack word), so the thunks take it
   as unsigned and store the low byte. SetDwordB8 (0x468BC0) is in ObjectTaskArm.cpp. Checked: checkrets 0 mismatches; romans1
   identical; random-map runs through. */
#include "s4.h"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/objects/CTransportShip.hpp"
using game::simulation::CTransportShip;
#include "game/objects/CTransportShip.hpp"
using game::simulation::CTransportShip;

namespace game::simulation {

/* 0x468BD0 (thiscall, no arguments; ret 0) */
uint32_t GetDwordB8(void *self)
{
    return static_cast<CTransportShip *>(self)->loadState;
}

/* 0x468BC0 (thiscall, one argument; ret 4) */
void SetDwordB8(void *self, uint32_t value)
{
    static_cast<CTransportShip *>(self)->loadState = value;
}

/* 0x468BE0 (thiscall, one argument; ret 4) */
void SetByteB4(void *self, uint8_t value)
{
    static_cast<CTransportShip *>(self)->pendingTaskOnIdAc = value;
}

/* 0x468BF0 (thiscall, one argument; ret 4) */
void SetByteB5(void *self, uint8_t value)
{
    static_cast<CTransportShip *>(self)->pendingSecondaryTasks = value;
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
