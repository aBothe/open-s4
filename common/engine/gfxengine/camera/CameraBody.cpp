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


bool CameraBody::Run(CameraBlock addr)
{
    while (addr != CameraBlock::Done) {
        if (addr >= CameraBlock::Start && addr < CameraBlock::SampleCorners)
            addr = CameraBody::BeginColumn(addr);
        else if (addr < CameraBlock::SelectFirstTexture)
            addr = CameraBody::SampleCorners(addr);
        else if (addr < CameraBlock::EmitFirstTriangle)
            addr = CameraBody::SelectFirstTexture(addr);
        else if (addr < CameraBlock::SelectSecondTexture)
            addr = CameraBody::EmitFirstTriangle(addr);
        else if (addr < CameraBlock::EmitSecondTriangle)
            addr = CameraBody::SelectSecondTexture(addr);
        else
            addr = CameraBody::EmitSecondTriangle(addr);
    }
    return state_.result;
}

} // namespace engine::gfxengine::camera
