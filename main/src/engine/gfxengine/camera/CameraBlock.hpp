/*
 * CameraBlock.hpp - the blocks of the camera window draw (CameraBody): where a block method starts and which block it hands on to. The
 * values are the original addresses, so their order is the order of the code, which CameraBody::Run uses to pick the method.
 * The names come from the comments at the blocks and are partly guesses.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_CAMERABLOCK_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_CAMERABLOCK_HPP

#include <stdint.h>

namespace engine::gfxengine::camera {

enum class CameraBlock : uint32_t {
    Done = 0, /* the draw has returned */
    Start = 0x18C2C6A6,
    ColumnSetup = 0x18C2C6EF,
    DirtyRectTest = 0x18C2C72B,
    StartDirect3D = 0x18C2C77C,
    ColumnFlag = 0x18C2C8D9,
    SampleCorners = 0x18C2CC40,
    CornerOutsideMap = 0x18C2CD2E,
    NextCorner = 0x18C2CD8D,
    SelectFirstTexture = 0x18C2CF1E,
    FirstTextureCursor = 0x18C2D358,
    EmitFirstTriangle = 0x18C2D362,
    FirstTriangleCheckTile = 0x18C2D3DE,
    FirstTriangleReload = 0x18C2D48C,
    FirstTriangleSecondCopy = 0x18C2D496,
    FirstTriangleStore = 0x18C2D762,
    SelectSecondTexture = 0x18C2DA8A,
    SecondTextureFromFirstTriangle = 0x18C2DAA3,
    SecondTextureFromFirstSelect = 0x18C2DAAA,
    EmitSecondTriangle = 0x18C2DD80,
    SecondTriangleLoaded = 0x18C2DD8A,
    SecondTriangleCheckSlot = 0x18C2DDF0,
    SecondTriangleNewSlot = 0x18C2DE98,
    SecondTriangleNewSlotLoaded = 0x18C2DEA2,
    Tail = 0x18C2E149,
    TailLoaded = 0x18C2E14D,
    FlushCheck = 0x18C2E453,
    ColumnTail = 0x18C2E654,
    NextRow = 0x18C2E679,
    Finish = 0x18C2E690
};

} /* namespace engine::gfxengine::camera */

#endif
