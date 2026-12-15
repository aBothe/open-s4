/**
 * @file CAIScripting.cpp
 * @brief CAIScripting (namespace game::ai): the no-op slots 1 and 2 (CAIScripting.hpp).
 */

/*
 * CAIScripting.cpp - the no-op slots of CAIScripting (vtable 0x5F6F78). Slot 0 (0x50FEC0) and slot 3 (0x50FFD0) stay original.
 */
#include "s4.h"
#include "game/ai/CAIScripting.hpp"

using game::ai::CAIScripting;

/* 0x50FFB0 (slot 1): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot1(CAIScripting *, uint32_t)
{
}

/* 0x50FFC0 (slot 2): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot2(CAIScripting *, uint32_t)
{
}
