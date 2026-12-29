/* engine/CEvn_LogicEntry.hpp - the game's own CEvn_Logic class (RTTI ".?AVCEvn_Logic@@", derived from IS4ChunkObject) as far as
   its virtuals go. Only the entries of the logic event ring get it: CEvn_Logic::ConstructDefault constructs it over the event
   that EventEngine.dll built. It has no data member, so the construction stores the vptr and nothing else; the data is that of
   engine::CEvn_Logic (IEventEngine.hpp). The class name is a guess. */
#ifndef S4R_CEVN_LOGICENTRY_HPP
#define S4R_CEVN_LOGICENTRY_HPP

#include "msvc6.h"
#include "io/ISaveChunkObject.hpp"

namespace engine {

class CEvn_LogicEntry final : public io::ISaveChunkObject {
public:
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* slot 0: the rebuilt eventengine::CEvn_Logic::Load (0x18401DD1) */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* slot 1: the rebuilt eventengine::CEvn_Logic::Save (0x18401D70) */
    virtual void *VectorDeletingDestructor(uint8_t flags);         /* slot 2: 0x402FE0 (thiscall, ret 4) */
};

}

#endif
