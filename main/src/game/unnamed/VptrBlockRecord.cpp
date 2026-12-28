/* game/unnamed/VptrBlockRecord.cpp - 0x4A9980, the release of the vtable record and its block (see the header) */
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "game/unnamed/VptrBlockRecord.hpp"

namespace game::unnamed {

namespace {

/* the final vtable of the record (the one CInputProcessor::Construct stores last) */
const uint32_t kFinalVptr = EXE_ADDRESS(0x005D7608u);

} /* namespace */

/* 0x4A9980 (thiscall, no arguments; ret 0): the original reads the block before it stores the vtable, then frees the block */
void VptrBlockRecord::ReleaseBlock()
{
    void *releasedBlock = block;
    vptr = kFinalVptr;
    msvc6::OperatorDelete(releasedBlock);
}

} /* namespace game::unnamed */

/* 0x4A9980 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_VptrBlockRecord_ReleaseBlock(game::unnamed::VptrBlockRecord *self)
{
    self->ReleaseBlock();
    S4R_NO_TAIL_JUMP();
}
