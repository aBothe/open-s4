/*
 * ObjectDrawProc.hpp - the signature of the software object draws of GfxEngine.dll (the seven entries of
 * GfxHardwareState::ObjectProcs): cdecl, the result in al. They read up
 * to six stack arguments (0x18C16B70 five, 0x18C17350 six, the others four); the first is the shade factor most of them hand to PixelShade::Scale. A caller removes
 * its own arguments, so one six-argument signature serves all seven.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWPROC_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWPROC_HPP

#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

typedef uint8_t(CC_CDECL *ObjectDrawProc)(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t fifthArgument, uint32_t sixthArgument);

} /* namespace engine::gfxengine::objectdraw */

#endif
