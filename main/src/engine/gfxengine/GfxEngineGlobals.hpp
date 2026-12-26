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
 *   BB_Support: BBSupportTracePrintF(level, fmt, ...), through GfxImports
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXENGINEGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_GFXENGINEGLOBALS_HPP

#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include "engine/gfxengine/GfxLayerAccess.hpp"

namespace engine::gfxengine {

/* the image base of GfxEngine.dll the rebuild assumes (its absolute addresses); checked when the hooks are installed */
constexpr uintptr_t kImageBase = 0x18C00000;

/* the render configuration copy of GfxEngine (InitEngine copies its cfg here; the fields are named in IGfxEngine.hpp) */
inline engine::SGfxRenderConfiguration &RenderConfig() { return GAME_VAR(engine::SGfxRenderConfiguration, GFX_ADDR(S4R_renderConfig)); }
/* the landscape hardware bit (GraphicsFlags::LandscapeHardware, bit 0 of RenderConfig().flags, which the original reads as the low
 * byte at 0x18C38FCC): set when the landscape draw takes the Direct3D path */
inline bool LandscapeHardwareActive() { return RenderConfig().Has(GraphicsFlags::LandscapeHardware); }
/* the low byte of RenderConfig().flags at 0x18C38FCC, read by the landscape and camera draws as a byte */
inline uint8_t &GraphicsFlagsByte() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_renderConfig) + 0x4)); }
/* 0x18C331B8: the constant 0.5 (its uses are the halves of the minimap and the coordinate code) */
inline const float &HalfConstant() { return constants::kHalf; }
/* 0x18C3345C: the constant 1/32 (MapProjection's comment; the name is a GUESS) */
inline const float &ThirtySecondScale() { return constants::kThirtySecond; }
/* the float constants of the draws and the screen coordinates (their values are not named; the names come from the use) */
inline const float &ConstantC1() { return constants::kConstantC1; }
inline const float &ConstantC2() { return constants::kConstantC2; }
/* 0x18C331B4: the factor of y in the screen row offset (GUESS: name from its use in ConvertMapPositionToWorldScreenOffsets) */
inline const float &ScreenRowFactor() { return constants::kScreenRowFactor; }
/* 0x18C33464: the factor of (x - 0.5 * y) in the screen column offset (GUESS: name from its use) */
inline const float &ScreenColumnFactor() { return constants::kScreenColumnFactor; }

/* the map layer of IGfxEngine::SetGfxLayerAccess (GfxLayerAccess.hpp) */
inline int32_t &LayerMapSize() { return GfxLayerAccess::MapSize(); }
inline uint32_t &LayerCells() { return GfxLayerAccess::Cells(); }
inline uint8_t &LayerFullRedraw() { return GfxLayerAccess::FullRedraw(); }

/* the IDirectDraw object of the engine (the device object keeps a copy at +0x04) */
inline void *s_directDraw = nullptr;   /* 0x18C40958 */
inline void *&DirectDrawGlobal() { return s_directDraw; }

/* BBSupportTracePrintF of BB_Support.dll, through GfxEngine's import slot */
typedef void(CC_CDECL *GfxTraceFn)(unsigned level, const char *fmt, ...);
#define GFX_TRACE(...) (engine::gfxengine::GfxImports::trace(1, __VA_ARGS__))

/* the original helpers of GfxEngine.dll (GfxRuntime.hpp has their addresses) */
inline uint32_t DirectDrawCreate(void **dd) { return GfxRuntime::DirectDrawCreate(dd); }
inline void ReportError(uint32_t hr, const char *what) { GfxRuntime::ReportError(hr, what); }
inline GfxSurface *NewSurface(bool videoMemory) { return GfxRuntime::NewSurface(videoMemory); }
inline void *GfxNew(uint32_t size) { return GfxRuntime::New(size); }
inline void GfxDelete(void *p) { GfxRuntime::Delete(p); }
inline void *DeviceCtor(void *self) { return GfxRuntime::DeviceCtor(self); }
inline void DeviceDtor(void *self) { GfxRuntime::DeviceDtor(self); }
inline void DeviceCleanup(void *self) { GfxRuntime::DeviceCleanup(self); }
inline bool DeviceRenderFrame(void *device) { return GfxRuntime::DeviceRenderFrame(device); }

/* installs the hooks above into GfxEngine.dll mapped at base (GfxEngineHooks.cpp); once per process */
bool S4R_GfxInstallHooks(unsigned char *base);

/* logs what was written to the original variables that S4REBUILD_GFXWIPE filled (nothing without the wipe) */
void S4R_GfxCheckMovedState();

} /* namespace engine::gfxengine */

#endif
