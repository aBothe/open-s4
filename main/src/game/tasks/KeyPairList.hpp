/* game/tasks/KeyPairList.hpp - a table of 12-byte records (a key, a value and a third word) at the owner's +0x2A0 (begin) and
   +0x2A4 (end). The owner class is not named yet, so the functions take the owner as void *. Both are thiscall with
   two stack arguments (ret 8). */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x43CF50 (thiscall, the key and the value; ret 8; bool): true when a record has both the key (its first word) and the
   value (its second word). */
bool KeyPairContains(void *self, unsigned key, unsigned value);

/* 0x43D230 (thiscall, the key and the value; ret 8; bool): when KeyPairContains finds the pair, the first record with the
   key is overwritten by the last record and the table shrinks by one record; true. Otherwise false. */
bool KeyPairRemove(void *self, unsigned key, unsigned value);

/* 0x43CFC0 (thiscall, the key, the value and the flag; ret 0xC; bool): false when the pair is already there; otherwise the
   record {key, value, flag} is appended to the vector at +0x29C and true is returned. */
bool KeyPairAdd(void *self, unsigned key, unsigned value, unsigned flag);

/* 0x43C6B0 (thiscall, the id and the kind; ret 8): kinds 1, 2 and 3 call KeyPairRemove with (id, kind); kind 2 then zeroes the
   dword at +0x284, the byte at +0x288 and the dword at +0x28C. Other kinds do nothing. */
void RemoveKindPair(void *self, uint32_t id, uint32_t kind);

}

CC_THISCALL bool S4R_KeyPairList_Contains(void *self, unsigned key, unsigned value);
CC_THISCALL bool S4R_KeyPairList_Remove(void *self, unsigned key, unsigned value);
CC_THISCALL bool S4R_KeyPairList_Add(void *self, unsigned key, unsigned value, unsigned flag);
CC_THISCALL void S4R_KeyPairList_RemoveKind(void *self, uint32_t id, uint32_t kind);
