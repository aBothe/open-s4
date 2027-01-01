/*
 * CAIDarkTribeCells.cpp - the cell vector of CAIDarkTribe (0x4FEAD0, thiscall on the vector, no arguments; ret 0; returns
 * the vector). See CAIDarkTribe.hpp: the vector is the member `cells` (+0x2074) and the cell slots follow it (+0x2084).
 */
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"

namespace game::ai::darktribe {

namespace {
/* the block the vector reserves at once: 0x400 bytes, that is 0x100 dwords */
constexpr uint32_t kCellsReserveBytes = 0x400;
} /* namespace */

/* 0x4FEAD0 (thiscall on the cell vector, no arguments; ret 0; returns this). The original reads an uninitialised stack byte
 * as the allocator object: MSVC6's empty allocator object is a zero byte, so the allocator is stored as 0 here. The original
 * then zeroes first, last and end, allocates the 0x400-byte block, copies the old elements (none: the three pointers were
 * just zeroed, so the copy and the free of the old block, a null pointer, do nothing), sets first and last to the block and
 * end to the block + 0x400, and zeroes the 0x800 dwords that follow the vector (cellSlots). The original's exception frame
 * (it runs the unwinding when the allocation throws) is not kept. */
util::DwordVector *CAIDarkTribeCellsConstruct(util::DwordVector *cells)
{
    cells->alloc = 0;
    cells->first = nullptr;
    cells->last = nullptr;
    cells->end = nullptr;

    uint32_t *block = static_cast<uint32_t *>(msvc6::OperatorNew(kCellsReserveBytes));
    cells->first = block;
    cells->last = block;
    cells->end = block + kCellsReserveBytes / sizeof(uint32_t);

    CAIDarkTribe *const self =
        reinterpret_cast<CAIDarkTribe *>(reinterpret_cast<uint8_t *>(cells) - offsetof(CAIDarkTribe, cells));
    __builtin_memset(self->cellSlots, 0, sizeof(self->cellSlots));
    return cells;
}

} /* namespace game::ai::darktribe */

/* 0x4FEAD0 (thiscall on the cell vector, no arguments; ret 0; returns this): the hook thunk */
util::DwordVector *CC_THISCALL S4R_CAIDarkTribe_CellsConstruct_4FEAD0(util::DwordVector *self)
{
    game::ai::darktribe::CAIDarkTribeCellsConstruct(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
