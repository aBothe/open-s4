/* game/roles/ReadFloatTokenThunk.cpp - the hook thunk of 0x460200 (the stream read of one float token, cdecl, two arguments).
   The body is game::roles::ReadFloatToken (ISettlerRole.cpp), which the rebuilt loaders already use: it skips the spaces, reads the
   token up to the next space (256-byte buffer, as the original's stack frame of 0x100), converts it with atof and the result is
   stored as a float (fstp dword in the original). */
#include "msvc6.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/ReadFloatTokenThunk.hpp"

void CC_CDECL S4R_ReadFloatTokenOut(io::stream::TextReader *stream, float *out)
{
    *out = game::roles::ReadFloatToken(*stream);
    S4R_NO_TAIL_JUMP();
}
