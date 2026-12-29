/* game/ai/CAIGoalCache.hpp - CAIGoalCache (RTTI "CAIGoalCache", derived from IS4ChunkObject): the AI's goal cache.
   It holds one dword (+4) and a block of 0x180 bytes (+8). The block and the dword are saved and loaded with the stream
   between fixed check values (1, 0x20, 0xC). Rebuilt: both virtual slots, Load (slot 0, 0x50B720) and Save (slot 1,
   0x50B770). Both are stdcall with the object as the first stack argument and the stream as the second (ret 8).
   The cache's use is in the owner's code (the constructions are at 0x512688 to 0x5126CC); its meaning is not known yet.
   The names are guesses. CAINormalSectorAI builds five of them and also works on each through CAIKeyedRecordList, a view of the
   same bytes: the list's count is value4, its records are in block, and Reset also clears the dword at +0x188, behind this
   class (the parts are 0x18C bytes apart). Namespace game::ai. */
#ifndef S4R_CAIGOALCACHE_HPP
#define S4R_CAIGOALCACHE_HPP

#include "msvc6.h"
#include "io/ISaveChunkObject.hpp"

namespace game::ai {
class CAIGoalCache final : public io::ISaveChunkObject {
public:
    uint32_t value4;        /* +0x04: the dword saved between the check values (0x20 and 0) */
    uint8_t  block[0x180];  /* +0x08: the 0x180 bytes saved after the dword */

    /* the functions; the hook thunks S4R_CAIGoalCache_* below call these */
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* 0x50B720 (slot 0) */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* 0x50B770 (slot 1) */
};
}

static_assert(offsetof(game::ai::CAIGoalCache, value4) == 0x04, "CAIGoalCache layout");
static_assert(offsetof(game::ai::CAIGoalCache, block) == 0x08, "CAIGoalCache layout");
static_assert(sizeof(game::ai::CAIGoalCache) == 0x188, "CAIGoalCache layout");

/* hook entry points (the rebuilt code of CAIGoalCache.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIGoalCache_Load(game::ai::CAIGoalCache *self, io::stream::CMemStream *stream); /* 0x50B720 (slot 0) */
void CC_STDCALL S4R_CAIGoalCache_Save(game::ai::CAIGoalCache *self, io::stream::CMemStream *stream); /* 0x50B770 (slot 1) */

#endif
