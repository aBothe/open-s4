/*
 * CameraBody.cpp - CameraBody::Run, the loop over the blocks of the camera window draw body: it runs the block method whose address
 * range holds the next address, until one returns 0 (the draw has returned). The column loop is this loop, not a
 * recursion.
 */
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


bool CameraBody::Run(uint32_t addr)
{
    while (addr != 0) {
        if (addr >= 0x18C2C6A6u && addr < 0x18C2CC40u)
            addr = CameraBody::BeginColumn(addr);
        else if (addr < 0x18C2CF1Eu)
            addr = CameraBody::SampleCorners(addr);
        else if (addr < 0x18C2D362u)
            addr = CameraBody::SelectFirstTexture(addr);
        else if (addr < 0x18C2DA8Au)
            addr = CameraBody::EmitFirstTriangle(addr);
        else if (addr < 0x18C2DD80u)
            addr = CameraBody::SelectSecondTexture(addr);
        else
            addr = CameraBody::EmitSecondTriangle(addr);
    }
    return state_.result;
}

} // namespace engine::gfxengine::camera
