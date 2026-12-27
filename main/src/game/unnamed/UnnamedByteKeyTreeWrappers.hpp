/* game/unnamed/UnnamedByteKeyTreeWrappers.hpp - two wrappers (ret 0; they take the entry ecx) that call the MSVC6 tree insert of a map of two bytes
   (0x408E60 and 0x40C560: thiscall on the tree, two stack pointers, ret 8; they return the tree in eax) on a fixed tree.
     0x408610: the tree at 0x6829E0 (the persistence registry tree, see CPersistenceRegistry.hpp).
     0x40BF60: the tree at 0x682A08 (the loaded-object map tree, see CLoadedObjectMap.hpp).
   The original passes the addresses of two bytes of its own `push ecx` temporary, so the node's key and value are bytes 2 and 3 of
   the ecx on entry. The hooks therefore take that ecx as their one register argument (thiscall with no stack argument: the caller's
   cdecl `ret 0` is unchanged). */
#ifndef S4R_GAME_UNNAMED_UNNAMEDBYTEKEYTREEWRAPPERS_HPP
#define S4R_GAME_UNNAMED_UNNAMEDBYTEKEYTREEWRAPPERS_HPP

#include "msvc6.h"

/* 0x408610 (ecx = the entry ecx, no stack argument; ret 0; returns the tree in eax) */
void *CC_THISCALL S4R_ByteKeyTreeInsert408610(uintptr_t entryEcx);
/* 0x40BF60 (ecx = the entry ecx, no stack argument; ret 0; returns the tree in eax) */
void *CC_THISCALL S4R_ByteKeyTreeInsert40BF60(uintptr_t entryEcx);

#endif
