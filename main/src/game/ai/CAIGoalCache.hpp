/* game/ai/CAIGoalCache.hpp - CAIGoalCache (vtable 0x5F73FC; the RTTI name "CAIGoalCache" is in the exe): the AI's goal cache.
   It holds one dword (+4) and a block of 0x180 bytes (+8). The block and the dword are saved and loaded with the stream
   between fixed check values (1, 0x20, 0xC). Rebuilt: both virtual slots, Load (slot 0, 0x50B720) and Save (slot 1,
   0x50B770). Both are stdcall with the object as the first stack argument and the stream as the second (ret 8).
   The cache's use is in the owner's code (the vtable stores are at 0x512688 to 0x5126CC); its meaning is not known yet.
   The names are guesses. The class has no base. Namespace game::ai. */
#ifndef S4R_CAIGOALCACHE_HPP
#define S4R_CAIGOALCACHE_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai {
class CAIGoalCache {
public:
    uint32_t vptr;          /* +0x00: the vtable 0x5F73FC (set by the constructor; not read by the rebuilt slots) */
    uint32_t value4;        /* +0x04: the dword saved between the check values (0x20 and 0) */
    uint8_t  block[0x180];  /* +0x08: the 0x180 bytes saved after the dword */

    /* the functions; the hook thunks S4R_CAIGoalCache_* below call these */
    void Load(io::stream::CMemStream &stream);  /* 0x50B720 (slot 0) */
    void Save(io::stream::CMemStream &stream);  /* 0x50B770 (slot 1) */
};
}

static_assert(offsetof(game::ai::CAIGoalCache, vptr) == 0x00, "CAIGoalCache layout");
static_assert(offsetof(game::ai::CAIGoalCache, value4) == 0x04, "CAIGoalCache layout");
static_assert(offsetof(game::ai::CAIGoalCache, block) == 0x08, "CAIGoalCache layout");

/* hook entry points (the rebuilt code of CAIGoalCache.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIGoalCache_Load(game::ai::CAIGoalCache *self, io::stream::CMemStream *stream); /* 0x50B720 (slot 0) */
void CC_STDCALL S4R_CAIGoalCache_Save(game::ai::CAIGoalCache *self, io::stream::CMemStream *stream); /* 0x50B770 (slot 1) */

#endif
