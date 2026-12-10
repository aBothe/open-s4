/* game/SaveStream.hpp - the text save's stream operators of the object records (MSVCP60, through the game's IAT). A field
   is a space, the value and a space. The writers: char (cdecl, the stream first) and unsigned, bool, int, unsigned short
   (thiscall members, the stream in ecx, the value as the one argument). The readers take the address of the value
   (operator>> of the istream: unsigned, bool, int, unsigned short). */
#ifndef S4R_GAME_SAVESTREAM_HPP
#define S4R_GAME_SAVESTREAM_HPP

#include "msvc6.h"

namespace game {

#define SAVE_CHAR(stream, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((stream), (c))
#define SAVE_UINT(stream, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((stream), (unsigned)(v))
#define SAVE_BOOL(stream, v)    ((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))((stream), (bool)(v))
#define SAVE_INT(stream, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((stream), (int)(v))
#define SAVE_USHORT(stream, v)  ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))((stream), (unsigned)(v))

#define LOAD_UINT(stream, p)    ((void *(CC_THISCALL *)(void *, unsigned *))IAT_PTR(0x005C1584))((stream), (p))
#define LOAD_BOOL(stream, p)    ((void *(CC_THISCALL *)(void *, bool *))IAT_PTR(0x005C1554))((stream), (bool *)(p))
#define LOAD_SHORT(stream, p)   ((void *(CC_THISCALL *)(void *, short *))IAT_PTR(0x005C151C))((stream), (p))   /* operator>>(short&) */
#define LOAD_INT(stream, p)     ((void *(CC_THISCALL *)(void *, int *))IAT_PTR(0x005C1588))((stream), (p))     /* operator>>(int&) */
#define LOAD_USHORT(stream, p)  ((void *(CC_THISCALL *)(void *, uint16_t *))IAT_PTR(0x005C1580))((stream), (p))

/* one separator: a space */
inline void SaveSpace(void *stream) { SAVE_CHAR(stream, ' '); }

}

#endif
