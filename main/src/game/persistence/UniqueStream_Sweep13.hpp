/* game/persistence/UniqueStream_Sweep13.hpp - the stream functions of the unique id (RTTI CUnique, vtable 0x5C2218, whose base
 * CPersistence has the vtable 0x5C2224; the id is the dword at +4). The owner class is not rebuilt yet, so these are free
 * functions in game::persistence (sweep 13). The global at 0x626874 holds the id last read by ReadUniqueIdIfGood. */
#ifndef S4R_GAME_PERSISTENCE_UNIQUESTREAM_SWEEP13_HPP
#define S4R_GAME_PERSISTENCE_UNIQUESTREAM_SWEEP13_HPP

#include "msvc6.h"

namespace game::persistence {

/* 0x40C470 (cdecl, one argument: the stream; ret 0; eax result): when the stream's object is good (no bad and no fail bit in the
 * state dword at +4 of its virtual base), reads the id from the stream into the global 0x626874 and returns the id; otherwise returns
 * the address of the stream's base object. */
uint32_t ReadUniqueIdIfGood(void *stream);

/* 0x40C4B0 (cdecl, one argument: the stream; ret 0; eax result): ' ', then the id of the global 0x626874 (operator<<(unsigned
 * long)), then ' '. Returns the stream (eax). */
void *WriteLastUniqueIdSpaced(void *stream);

/* 0x40C4E0 (thiscall, one argument: the stream; ret 4; returns this): the constructor of CUnique. The vptr 0x5C2224 is stored, the id
 * is read from the stream, then the id goes to +4, the vptr becomes 0x5C2218 and 0x40C090 (cdecl: id, this, as the caller pushes them) runs. */
void *ConstructUniqueFromStream(void *self, void *stream);

/* 0x40C520 (thiscall, one argument: the stream; ret 4; returns the stream as eax): 0x408740 (thiscall, this and the stream), then ' ',
 * the dword at +4 of this, and ' ' on the stream. */
void *WriteUniqueIdOfObject(void *self, void *stream);

}

/* the hook thunks (binary signatures: keep the argument count and the ret size) */
uint32_t CC_CDECL S4R_ReadUniqueIdIfGood(void *stream);                       /* 0x40C470 (cdecl; ret 0) */
void *CC_CDECL S4R_WriteLastUniqueIdSpaced(void *stream);                     /* 0x40C4B0 (cdecl; ret 0) */
void *CC_THISCALL S4R_ConstructUniqueFromStream(void *self, void *stream);    /* 0x40C4E0 (thiscall; ret 4) */
void *CC_THISCALL S4R_WriteUniqueIdOfObject(void *self, void *stream);        /* 0x40C520 (thiscall; ret 4) */

#endif
