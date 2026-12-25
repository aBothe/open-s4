/*
 * BodyBlock.hpp - the blocks of the landscape draw (Body): where a block method starts and which block it hands on to. The
 * values are the original addresses, so their order is the order of the code, which Body::Run uses to pick the method.
 * The names come from the comments at the blocks and are partly guesses.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_BODYBLOCK_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_BODYBLOCK_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

enum class BodyBlock : uint32_t {
    Done = 0, /* the draw has returned */
    Start = 0x18C23568,
    ColumnSetup = 0x18C23590,
    DirtyRectTest = 0x18C235D7,
    StartDirect3D = 0x18C23620,
    ColumnFlag = 0x18C23765,
    SampleCorners = 0x18C23ADB,
    CornerOutsideMap = 0x18C23BC9,
    NextCorner = 0x18C23C28,
    SelectFirstTexture = 0x18C23DB9,
    FirstTextureCursor = 0x18C241F9,
    EmitFirstTriangle = 0x18C24203,
    FirstTriangleCheckTile = 0x18C2427F,
    FirstTriangleReload = 0x18C2432D,
    FirstTriangleSecondCopy = 0x18C24337,
    FirstTriangleStore = 0x18C24603,
    SelectSecondTexture = 0x18C2492B,
    SecondTextureFromFirstTriangle = 0x18C24944,
    SecondTextureFromFirstSelect = 0x18C2494B,
    EmitSecondTriangle = 0x18C24C21,
    SecondTriangleLoaded = 0x18C24C2B,
    SecondTriangleCheckSlot = 0x18C24C91,
    SecondTriangleNewSlot = 0x18C24D39,
    SecondTriangleNewSlotLoaded = 0x18C24D43,
    Tail = 0x18C24FEA,
    TailLoaded = 0x18C24FEE,
    FlushCheck = 0x18C25300,
    ColumnTail = 0x18C2549A,
    NextRow = 0x18C254BF,
    Finish = 0x18C254D6
};

} /* namespace engine::gfxengine::landscape */

#endif
