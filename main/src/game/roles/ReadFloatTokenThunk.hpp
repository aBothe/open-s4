/* game/roles/ReadFloatTokenThunk.hpp - the hook entry of 0x460200 (ReadFloatTokenThunk.cpp). The C++ function is
   game::roles::ReadFloatToken (ISettlerRole.cpp). */
#ifndef S4R_GAME_ROLES_READFLOATTOKENTHUNK_HPP
#define S4R_GAME_ROLES_READFLOATTOKENTHUNK_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; }

/* 0x460200 (cdecl, two arguments: the stream, the float destination; ret 0): reads one float token from the stream and stores it
   at *out. The original returns nothing in eax (the value is only stored at out); the callers of 0x460200 were not checked for
   eax (not verified). */
void CC_CDECL S4R_ReadFloatTokenOut(io::stream::TextReader *stream, float *out);

#endif
