/*
 * DeltaBlock.hpp - the blocks of the landscape delta draw (DeltaBody): where a block method starts and which block it hands on to. The
 * values are the original addresses, so their order is the order of the code, which DeltaBody::Run uses to pick the method.
 * The names come from the comments at the blocks and are partly guesses.
 */
#ifndef S4R_ENGINE_GFXENGINE_DELTA_DELTABLOCK_HPP
#define S4R_ENGINE_GFXENGINE_DELTA_DELTABLOCK_HPP

#include <stdint.h>

namespace engine::gfxengine::delta {

enum class DeltaBlock : uint32_t {
    Done = 0, /* the draw has returned */
    Draw = 0x18C25610,
    RowLoop = 0x18C25838,
    BeginCell = 0x18C258C0,
    SelectFirstTexture = 0x18C25D38,
    FirstTextureRowCheck = 0x18C25D52,
    FirstTextureCursor = 0x18C2639A,
    EmitFirstTriangle = 0x18C263A4,
    FirstTriangleCheckTile = 0x18C26420,
    FirstTriangleReload = 0x18C264CA,
    FirstTriangleSecondCopy = 0x18C264D4,
    FirstTriangleStore = 0x18C267A1,
    SelectSecondTexture = 0x18C26AAA,
    SecondTextureFromFirstTriangle = 0x18C26AC3,
    EmitSecondTriangle = 0x18C26DB0,
    SecondTriangleLoaded = 0x18C26DBA,
    SecondTriangleCheckSlot = 0x18C26E20,
    SecondTriangleNewSlot = 0x18C26EC8,
    SecondTriangleNewSlotLoaded = 0x18C26ED2,
    Tail = 0x18C27179,
    TailLoaded = 0x18C2717D,
    FlushCheck = 0x18C27477,
    ColumnTail = 0x18C27609,
    NextRow = 0x18C27637,
    EndOfRows = 0x18C27649,
    Finish = 0x18C2764F,
    End = 0x18C2774A
};

} /* namespace engine::gfxengine::delta */

#endif
