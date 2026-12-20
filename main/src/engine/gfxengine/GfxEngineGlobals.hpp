/*
 * GfxEngineGlobals.hpp - the globals of GfxEngine.dll (image base 0x18C00000) and the original helpers that the
 * rebuilt functions call at their addresses (the boundary of the rebuild: see README.md in this folder).
 *
 * Conventions (from tools\rets.py and the prologues of the helpers):
 *   cdecl:     0x18C04390 NewSurface(bool), 0x18C0FC80 ReportError(hr, what), 0x18C10520(cfg*), 0x18C119D0(),
 *              0x18C0F350() -> bool, 0x18C06D30(), 0x18C08A40(self), 0x18C2FF00 new(size), 0x18C2FEE8 delete(p)
 *   thiscall:  0x18C0EE50 / 0x18C0EF70 (device ctor / dtor), 0x18C0D140, 0x18C0DD10, 0x18C0DEA0, 0x18C0F780
 *              (-> bool, on the device object), 0x18C01E90 (cleanup), 0x18C10340 (3 args), 0x18C07720 (-> bool, on IGfxEngine)
 *   stdcall:   0x18C0F9A0 (self, int, int), 0x18C07E00 (self, int), the DirectDrawCreate thunk 0x18C2FEDC
 *   BB_Support: IAT slot 0x18C31000 (BBSupportTracePrintF(level, fmt, ...))
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXENGINEGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_GFXENGINEGLOBALS_HPP

#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

/* the image base of GfxEngine.dll the rebuild assumes (its absolute addresses); checked when the hooks are installed */
constexpr uintptr_t kImageBase = 0x18C00000;

/* the render configuration copy of GfxEngine (InitEngine copies its cfg here; the fields are named in IGfxEngine.hpp) */
inline engine::SGfxRenderConfiguration &RenderConfig() { return GAME_VAR(engine::SGfxRenderConfiguration, 0x18C38FC8); }
/* the landscape hardware bit (GFX_CFG_LANDSCAPE_HW, bit 0 of RenderConfig().flags, which the original reads as the low
 * byte at 0x18C38FCC): nonzero when the landscape draw takes the Direct3D path */
inline uint32_t LandscapeHwBit() { return RenderConfig().flags & GFX_CFG_LANDSCAPE_HW; }

/* the map layer that the game attaches with IGfxEngine::SetGfxLayerAccess (export 0x18C05020, which writes these three
 * globals and sets the redraw flag): the map size in cells (the row stride), the game's cell array (4 bytes per cell,
 * game::map::Landscape::Bytes()) and the full-redraw flag. The export is the evidence; the cell array's byte meanings
 * are read by the landscape draw (GfxLandscapeBody.cpp, TileByte). */
inline int32_t &LayerMapSize() { return GAME_VAR(int32_t, 0x18C39008); }
inline uint32_t &LayerCells() { return GAME_VAR(uint32_t, 0x18C3900C); }
inline uint8_t &LayerFullRedraw() { return GAME_VAR(uint8_t, 0x18C3906B); }

/* the IDirectDraw object of the engine (the device object keeps a copy at +0x04) */
inline void *&DirectDrawGlobal() { return GAME_VAR(void *, 0x18C40958); }

/* BBSupportTracePrintF of BB_Support.dll, through GfxEngine's import slot */
typedef void(CC_CDECL *GfxTraceFn)(unsigned level, const char *fmt, ...);
#define GFX_TRACE(...) (((engine::gfxengine::GfxTraceFn)IAT_PTR(0x18C31000))(1, __VA_ARGS__))

/* DirectDrawCreate (ddraw.dll, imported through the thunk 0x18C2FEDC) */
typedef uint32_t(CC_STDCALL *DirectDrawCreateFn)(void *guid, void **dd, void *outer);
inline uint32_t DirectDrawCreate(void **dd) { return ((DirectDrawCreateFn)0x18C2FEDC)(NULL, dd, NULL); }

/* original helpers of GfxEngine.dll (addresses in the comments) */
inline void ReportError(uint32_t hr, const char *what)                                  /* 0x18C0FC80, cdecl */
{ ((void(CC_CDECL *)(uint32_t, const char *))0x18C0FC80)(hr, what); }
inline GfxSurface *NewSurface(bool videoMemory)                                            /* 0x18C04390, cdecl */
{ return static_cast<GfxSurface *>(((void *(CC_CDECL *)(unsigned char))0x18C04390)(videoMemory ? 1 : 0)); }
inline void *GfxNew(uint32_t size)                                                     /* 0x18C2FF00, cdecl (MSVCRT operator new) */
{ return ((void *(CC_CDECL *)(uint32_t))0x18C2FF00)(size); }
inline void GfxDelete(void *p)                                                         /* 0x18C2FEE8, cdecl (delete) */
{ ((void(CC_CDECL *)(void *))0x18C2FEE8)(p); }
inline void *DeviceCtor(void *self)                                                    /* 0x18C0EE50, thiscall, returns this */
{ return ((void *(CC_THISCALL *)(void *))0x18C0EE50)(self); }
inline void DeviceDtor(void *self)                                                     /* 0x18C0EF70, thiscall */
{ ((void(CC_THISCALL *)(void *))0x18C0EF70)(self); }
inline void DeviceCleanup(void *self)                                                  /* 0x18C01E90, thiscall */
{ ((void(CC_THISCALL *)(void *))0x18C01E90)(self); }
/* 0x18C0EA50, thiscall (ecx = the device), no stack arguments: the frame blit of the non-surface path (not rebuilt yet) */
inline bool DeviceRenderFrame(void *device)
{ return ((bool(CC_THISCALL *)(void *))0x18C0EA50)(device); }

/* installs the hooks above into GfxEngine.dll mapped at base (GfxEngineHooks.cpp); once per process */
bool S4R_GfxInstallHooks(unsigned char *base);

/* the landscape grid globals of GfxEngine.dll, set by the grid setter 0x18C2E89A (GfxLandscapeGrid.cpp) */
inline uint32_t &GridMode() { return GAME_VAR(uint32_t, 0x18C3A72C); }
inline uint32_t &GridFlags() { return GAME_VAR(uint32_t, 0x18C3A730); }
inline float &GridWidth() { return GAME_VAR(float, 0x18C3A734); }
inline float &GridHeight() { return GAME_VAR(float, 0x18C3A738); }

/* 0x18C2E89A (rebuilt): stores the landscape grid parameters */
void S4R_GfxSetLandscapeGrid(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags);

} /* namespace engine::gfxengine */

#endif
