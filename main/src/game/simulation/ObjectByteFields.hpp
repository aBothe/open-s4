/* game/simulation/ObjectByteFields.hpp - three accessors of an object's fields at +0xB4 (a byte), +0xB5 (a byte) and +0xB8 (a dword). The
   owner class is not named yet, so the functions take the object as void *. All are thiscall. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x468BD0 (thiscall, no arguments; ret 0; returns the dword at +0xB8) */
uint32_t GetDwordB8(void *self);

/* 0x468BC0 (thiscall, one argument: the dword; ret 4): stores the dword at +0xB8 (a null object is written at 0xB8, as the
   original does: unverified in the game, see the README row) */
void SetDwordB8(void *self, uint32_t value);

/* 0x468BE0 (thiscall, one argument: the byte; ret 4): stores the byte at +0xB4 */
void SetByteB4(void *self, uint8_t value);

/* 0x468BF0 (thiscall, one argument: the byte; ret 4): stores the byte at +0xB5 */
void SetByteB5(void *self, uint8_t value);

}

CC_THISCALL uint32_t S4R_ObjectByteFields_GetDwordB8(void *self);
CC_THISCALL void S4R_ObjectByteFields_SetDwordB8(void *self, unsigned value);
CC_THISCALL void S4R_ObjectByteFields_SetByteB4(void *self, unsigned value);
CC_THISCALL void S4R_ObjectByteFields_SetByteB5(void *self, unsigned value);
