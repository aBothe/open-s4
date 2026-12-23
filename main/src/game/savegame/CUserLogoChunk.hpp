/* game/savegame/CUserLogoChunk.hpp - CUserLogoChunk (RTTI, vtable 0x5D9914): the savegame chunk that carries the player
   logo files Gfx\1<extension>. The object is only its vtable; both slots are stdcall (object, stream). */
#ifndef S4R_CUSERLOGOCHUNK_HPP
#define S4R_CUSERLOGOCHUNK_HPP

#include "msvc6.h"
#include "io/stream/CMemStream.hpp"

namespace game::savegame {

class CUserLogoChunk {
public:
    static void Load(io::stream::CMemStream &stream); /* slot 0, 0x40CF00: writes the files from the stream */
    static void Save(io::stream::CMemStream &stream); /* slot 1, 0x40D1D0: writes the files to the stream */
};

}

void CC_STDCALL S4R_CUserLogoChunk_Load(void *self, io::stream::CMemStream *stream);
void CC_STDCALL S4R_CUserLogoChunk_Save(void *self, io::stream::CMemStream *stream);

#endif
