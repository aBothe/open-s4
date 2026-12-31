/*
 * GfxDevice_InitHardware.hpp - the hardware init of the render engine, 0x18C0DEA0 of GfxEngine.dll
 * (implemented in GfxDevice_InitHardware.cpp). The original is a thiscall on the GfxDevice object with no stack
 * arguments; the rebuild takes the object as a parameter.
 */
#pragma once

#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

/* 0x18C0DEA0: the hardware init. Returns true when the engine is initialized (or already was); false after the first
 * failed step, where the original has reported the error (ReportError or a trace) and returns 0 in al. */
bool InitHardware(GfxDevice *device);

} /* namespace engine::gfxengine */
