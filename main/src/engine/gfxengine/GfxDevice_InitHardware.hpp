/*
 * GfxDevice_InitHardware.hpp - the hardware (Direct3D) init of the render engine, 0x18C0DEA0 of GfxEngine.dll
 * (implemented in GfxDevice_InitHardware.cpp). The original is a thiscall on the GfxDevice object with no stack
 * arguments; the rebuild takes the object as a parameter.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICE_INITHARDWARE_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICE_INITHARDWARE_HPP

#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

/* 0x18C0DEA0: the hardware init. Returns true when the engine is initialized (or already was); false after the first
 * failed step, where the original has reported the error (ReportError or a trace) and returns 0 in al. */
bool InitHardware(GfxDevice *device);

} /* namespace engine::gfxengine */

#endif
