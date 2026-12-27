/* game/simulation/CDecoObjects_Construct.cpp - CDecoObjects::Construct (0x40DF80; thiscall, no arguments, ret 0, returns this).
 *
 * The original, in order:
 *   1. a stack list of seven block sizes (0x50, 0x50, 0x50, 0x50, 0x48, 0x50, 0x54) is made as a vector: the first element comes
 *      from the allocator helper 0x410AB0, the others are inserted at the end (0x410860).
 *   2. the largest element (0x40DF00, util::MaxDword) is the block size of the pool (0x588820: size, 0x20 per chunk, no debug).
 *   3. the list is freed (0x5AFEF6 on its first element).
 *   4. the counter at +0x18 and the flag at +0x1C are zeroed, and 0x246 dwords from +0x962C (rep stosd).
 *   5. ClearCells (0x40E100) on this.
 * EH frame (0x5B17E0): an unwind frees the list (0x40E0C0) while it is alive, and releases the pool (0x588870) once the
 * pool is made. Both guards are dismissed at the end.
 */
#include "game/simulation/CDecoObjects.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "UnwindGuard.hpp"
#include "util/BlockPool.hpp"
#include "util/DwordVector.hpp"

namespace game::simulation {

/* 0x40DF80 */
CDecoObjects *CDecoObjects::Construct()
{
    /* the seven block sizes, in the order the original inserts them */
    const uint32_t sizes[7] = {0x50u, 0x50u, 0x50u, 0x50u, 0x48u, 0x50u, 0x54u};

    /* step 1: the list (a stack object in the original) */
    util::DwordVector sizeList;
    sizeList.alloc = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&sizeList));
    uint32_t *const firstBlock = static_cast<uint32_t *>(game_new(4));
    if (firstBlock != nullptr)
        *firstBlock = sizes[0];
    sizeList.first = firstBlock;
    /* the helper's end is first + 4 bytes even when the allocation failed */
    sizeList.last = reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(firstBlock) + 4u);
    sizeList.end = sizeList.last;
    msvc6::UnwindGuard freeSizeList([&sizeList] {
        if (sizeList.first != nullptr)
            game_delete(sizeList.first);
        sizeList.first = nullptr;
        sizeList.last = nullptr;
        sizeList.end = nullptr;
    });
    for (int index = 1; index < 7; ++index)
        sizeList.InsertN(sizeList.last, 1u, &sizes[index]);

    /* step 2: the pool gets the largest size */
    pool.Init(util::MaxDword(&sizeList), 0x20, 0);
    msvc6::UnwindGuard releasePool([this] { pool.ReleaseChunks(); });

    /* step 3: the list is freed by hand */
    game_delete(sizeList.first);
    sizeList.first = nullptr;
    sizeList.last = nullptr;
    sizeList.end = nullptr;
    freeSizeList.Dismiss();

    /* step 4 */
    __builtin_memset(pad18, 0, sizeof(pad18));
    flag1C = 0;
    __builtin_memset(reinterpret_cast<uint8_t *>(this) + 0x962C, 0, 0x246u * sizeof(uint32_t));

    /* step 5 */
    ClearCells();
    releasePool.Dismiss();
    return this;
}

} /* namespace game::simulation */

/* 0x40DF80 (thiscall, no arguments; ret 0; returns self) */
game::simulation::CDecoObjects *CC_THISCALL S4R_CDecoObjects_Construct(game::simulation::CDecoObjects *self)
{
    return self->Construct();
}
