/*
 * IS4Chunk.hpp - the chunk interface the save/load code of CEvn_Logic uses (engine::eventengine). Only the two virtual slots used
 * here are named. Both are stdcall with the chunk object as the first stack argument (the exports of CEvn_Logic::Save and Load
 * take IS4Chunk&): slot 0 reads (vtable +0x00), slot 4 writes (vtable +0x10).
 * GUESS: the names Read and Write; the slot numbers and argument order are from the listing.
 */
#ifndef S4R_EVENTENGINE_ISS4CHUNK_HPP
#define S4R_EVENTENGINE_ISS4CHUNK_HPP

#include "msvc6.h"

namespace engine {
namespace eventengine {

class IS4Chunk {
public:
    /* slot 0: read size bytes into buffer */
    static void Read(void *chunk, void *buffer, unsigned size)
    {
        void *const *vt = *static_cast<void *const *const *>(chunk);
        ((void (CC_STDCALL *)(void *, void *, unsigned))vt[0])(chunk, buffer, size);
    }
    /* slot 4: write size bytes from buffer */
    static void Write(void *chunk, const void *buffer, unsigned size)
    {
        void *const *vt = *static_cast<void *const *const *>(chunk);
        ((void (CC_STDCALL *)(void *, const void *, unsigned))vt[4])(chunk, buffer, size);
    }
};

} // namespace eventengine
} // namespace engine

#endif
