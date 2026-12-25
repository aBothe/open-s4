/*
 * GfxSurfaceVTables.cpp - the two surface wrapper vtables of GfxEngine.dll (0x18C331C0 and 0x18C33214, 21 slots each),
 * defined in the rebuild: the constructors 0x18C04420 and 0x18C049A0 store these in place of the DLL's. The order is the
 * DLL's; each slot names the original it replaces. Because the slots point at the rebuilt functions, S4REBUILD_SKIP of a
 * surface hook no longer reaches calls made through a wrapper's vtable.
 */
#include "s4.h"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"

namespace engine::gfxengine {

void *const GfxSurfaceNonNt4::kVtableNonNt4[kSlotCount] = {
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_Destroy), /* +0x00 0x18C04990 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_Restore), /* +0x04 0x18C04980 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_IsLost), /* +0x08 0x18C04970 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_FillRect), /* +0x0C 0x18C04850 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_ColorFill), /* +0x10 0x18C047F0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_Blit), /* +0x14 0x18C04600 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_FlipWait), /* +0x18 0x18C045F0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_Lock), /* +0x1C 0x18C04910 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_Unlock), /* +0x20 0x18C04960 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetDC), /* +0x24 0x18C048C0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_ReleaseDC), /* +0x28 0x18C048F0 */
    reinterpret_cast<void *>(&engine::S4R_GfxCreateSurface), /* +0x2C 0x18C04450 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_SetColorKey), /* +0x30 0x18C046D0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetPixelFormat), /* +0x34 0x18C046F0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetBitDepth), /* +0x38 0x18C04780 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetSize), /* +0x3C 0x18C047C0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_SetClipper), /* +0x40 0x18C046B0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetSurface4), /* +0x44 0x18C04650 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_SetSurface4), /* +0x48 0x18C04660 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetBackBuffer), /* +0x4C 0x18C04670 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetFlag), /* +0x50 0x18C04440 */
};

void *const GfxSurfaceNonNt4::kVtableNt4[kSlotCount] = {
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerRelease), /* +0x00 0x18C04EE0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerRestore), /* +0x04 0x18C04ED0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerIsLost), /* +0x08 0x18C04EC0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_FillRect), /* +0x0C 0x18C04DA0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_FillSurface), /* +0x10 0x18C04D40 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_BlitWrapped), /* +0x14 0x18C04B60 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_FlipWaitWrapped), /* +0x18 0x18C04B50 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerLock), /* +0x1C 0x18C04E60 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerUnlock), /* +0x20 0x18C04EB0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerGetDC), /* +0x24 0x18C04E10 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerReleaseDC), /* +0x28 0x18C04E40 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_CreateSurface), /* +0x2C 0x18C049D0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerSetColorKey), /* +0x30 0x18C04C20 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InitSolidFills), /* +0x34 0x18C04C40 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerGetRgbBitCount), /* +0x38 0x18C04CD0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerGetSize), /* +0x3C 0x18C04D10 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerSetClipper), /* +0x40 0x18C04C00 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetWrapped), /* +0x44 0x18C04BB0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_SetWrapped), /* +0x48 0x18C04BC0 */
    reinterpret_cast<void *>(&S4R_GfxSurface_InnerBackBuffer), /* +0x4C 0x18C04BD0 */
    reinterpret_cast<void *>(&S4R_GfxSurfaceNonNt4_GetFlagSecond), /* +0x50 0x18C049C0 */
};

} /* namespace engine::gfxengine */
