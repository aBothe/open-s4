/* game/savegame/CUserLogoChunk.hpp - CUserLogoChunk (RTTI): the savegame chunk that carries the player logo files
   Gfx\1<extension>. The object is only its vptr. */
#ifndef S4R_CUSERLOGOCHUNK_HPP
#define S4R_CUSERLOGOCHUNK_HPP

#include "msvc6.h"
#include "io/ISaveChunkObject.hpp"
#include "io/stream/CMemStream.hpp"

namespace game::savegame {

class CUserLogoChunk final : public io::ISaveChunkObject {
public:
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* slot 0, 0x40CF00: writes the files from the stream */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* slot 1, 0x40D1D0: writes the files to the stream */
};

static_assert(sizeof(CUserLogoChunk) == 4, "CUserLogoChunk is its vptr only");

}

void CC_STDCALL S4R_CUserLogoChunk_Load(void *self, io::stream::CMemStream *stream);
void CC_STDCALL S4R_CUserLogoChunk_Save(void *self, io::stream::CMemStream *stream);

#endif
