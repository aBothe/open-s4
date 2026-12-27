/* game/unnamed/VptrBlockRecord.hpp - an object with a vtable pointer at +0 and one heap block at +4. The owner is not known; the
   name says what the record holds. Its release 0x4A9980 is the unwind action of CInputProcessor::Construct (EH funclets
   0x5B6333, 0x5B6373, 0x5BE2F3, 0x5BE343): it reads the block, stores the final vtable 0x5D7608 and frees the block. */
#ifndef S4R_GAME_UNNAMED_VPTRBLOCKRECORD_HPP
#define S4R_GAME_UNNAMED_VPTRBLOCKRECORD_HPP

#include "msvc6.h"

namespace game::unnamed {

struct VptrBlockRecord {
    uint32_t vptr;  /* +0x00: stored by ReleaseBlock */
    void    *block; /* +0x04: freed by ReleaseBlock */

    /* 0x4A9980 (thiscall, no arguments; ret 0): reads the block, stores the vtable 0x5D7608, then operator delete(block) */
    void ReleaseBlock();
};

static_assert(offsetof(VptrBlockRecord, vptr) == 0x00, "vptr");
static_assert(offsetof(VptrBlockRecord, block) == 0x04, "block");

} /* namespace game::unnamed */

/* hook thunk of VptrBlockRecord::ReleaseBlock (0x4A9980) */
void CC_THISCALL S4R_VptrBlockRecord_ReleaseBlock(game::unnamed::VptrBlockRecord *self);

#endif
