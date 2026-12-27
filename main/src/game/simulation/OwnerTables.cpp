/* game/simulation/OwnerTables.cpp - OwnerTables::Construct (0x46B620; thiscall, no arguments, ret 0, returns this).
 *
 * The original, in order:
 *   1. a stack list of ten dwords (the sizes above) is made as a vector: the first element comes from the allocator helper
 *      0x410AB0 (its allocator byte is the low byte of the vector's own address, which nothing reads here, since the list is
 *      freed by hand), the other nine are inserted at the end (0x410860).
 *   2. the largest element (0x46B5E0) is the block size of the pool at this (0x588820: size, 0x20 per chunk, no debug).
 *   3. the list is freed (0x5AFEF6 on its first element; first, last and end are zeroed).
 *   4. ClearOwnerTables (0x46BCD0) on this.
 * EH frame (0x5B4130): once the pool is made, an unwind releases the pool (0x588870); once the list is alive, an unwind frees
 * it (0x40E0C0 on the list). The pool release is dismissed at the end, as is the list's guard after its own free.
 */
#include "game/simulation/OwnerTables.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "msvc6_vector.h"
#include "UnwindGuard.hpp"
#include "util/DwordVector.hpp"
#include "util/DwordListMax.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"

namespace game::simulation {

/* 0x46B620 */
OwnerTables *OwnerTables::Construct()
{
    /* the ten block sizes, in the order the original inserts them */
    const uint32_t sizes[10] = {0x140u, 0xC4u, 0xC4u, 0xC4u, 0xD4u, 0x128u, 0xD4u, 0xD4u, 0xD4u, 0x140u};

    /* step 1: the list (a stack object in the original) */
    util::DwordVector sizeList;
    sizeList.alloc = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&sizeList));
    uint32_t *const firstBlock = static_cast<uint32_t *>(game_new(4));
    if (firstBlock != nullptr)
        *firstBlock = sizes[0];
    sizeList.first = firstBlock;
    /* the helper's end is first + 4 bytes even when the allocation failed (a null first then gives last = end = 4) */
    sizeList.last = reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(firstBlock) + 4u);
    sizeList.end = sizeList.last;
    msvc6::UnwindGuard freeSizeList([&sizeList] {
        if (sizeList.first != nullptr)
            game_delete(sizeList.first);
        sizeList.first = nullptr;
        sizeList.last = nullptr;
        sizeList.end = nullptr;
    });
    for (int index = 1; index < 10; ++index)
        sizeList.InsertN(sizeList.last, 1u, &sizes[index]);

    /* step 2: the pool gets the largest size */
    pool.Init(util::DwordListMax::Largest(&sizeList), 0x20, 0);
    msvc6::UnwindGuard releasePool([this] { pool.ReleaseChunks(); });

    /* step 3: the list is freed by hand */
    game_delete(sizeList.first);
    sizeList.first = nullptr;
    sizeList.last = nullptr;
    sizeList.end = nullptr;
    freeSizeList.Dismiss();

    /* step 4 */
    ClearOwnerTables(this);
    releasePool.Dismiss();
    return this;
}

} /* namespace game::simulation */

/* 0x46B620 (thiscall, no arguments; ret 0; returns self) */
game::simulation::OwnerTables *CC_THISCALL S4R_OwnerTables_Construct(game::simulation::OwnerTables *self)
{
    return self->Construct();
}
