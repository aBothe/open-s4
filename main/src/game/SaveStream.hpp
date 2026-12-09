/* game/SaveStream.hpp - the writers of the text save that the object records use: the MSVCP60 stream operators of the save's
   ostream. A field is a space, the value and a space. The operators are the original's: char (cdecl, the stream first) and
   unsigned, bool, int, unsigned short (thiscall members, the stream in ecx, the value as the one argument). */
#ifndef S4R_GAME_SAVESTREAM_HPP
#define S4R_GAME_SAVESTREAM_HPP

#include "msvc6.h"

namespace game {

#define SAVE_CHAR(stream, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((stream), (c))
#define SAVE_UINT(stream, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((stream), (unsigned)(v))
#define SAVE_BOOL(stream, v)    ((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))((stream), (bool)(v))
#define SAVE_INT(stream, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((stream), (int)(v))
#define SAVE_USHORT(stream, v)  ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))((stream), (unsigned)(v))

/* one separator: a space */
inline void SaveSpace(void *stream) { SAVE_CHAR(stream, ' '); }

}

#endif
