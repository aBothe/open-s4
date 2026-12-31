/*
 * IGfxEngine.cpp - the methods of engine::IGfxEngine, the game's view of the graphics engine: each one calls the rebuilt
 * engine (RebuiltGfxEngine). They replace the imports of GfxEngine.dll, whose stdcall exports took the object as the first
 * stack argument; the casts narrow an argument to the type the export read.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"

namespace engine {

using gfxengine::RebuiltGfxEngine;

IGfxEngine *IGfxEngine::Construct(void *memory)
{
    return new (memory) RebuiltGfxEngine();
}

void IGfxEngine::Destruct()
{
    RebuiltGfxEngine::From(this)->Destruct();
}

unsigned IGfxEngine::InterfaceVersion()
{
    return RebuiltGfxEngine::InterfaceVersion();
}

bool IGfxEngine::EnableCameraWindow(bool enable, int x, int y, int width, int height)
{
    return RebuiltGfxEngine::EnableCameraWindow(static_cast<uint8_t>(enable), x, y, width, height);
}

void IGfxEngine::SetCameraTriangleSize(int size)
{
    RebuiltGfxEngine::From(this)->SetCameraTriangleSize(size);
}

void IGfxEngine::ConvertMapPositionToWorldScreenOffsets(int x, int y, float &offsetX, float &offsetY)
{
    RebuiltGfxEngine::From(this)->ConvertMapPositionToWorldScreenOffsets(x, y, offsetX, offsetY);
}

bool IGfxEngine::InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &softwareError, int &hardwareError, int &objectHardwareError)
{
    return RebuiltGfxEngine::From(this)->InitEngine(cfg, mmx, softwareError, hardwareError, objectHardwareError);
}

bool IGfxEngine::RebuildRenderEnvironment(SGfxRenderConfiguration cfg)
{
    return RebuiltGfxEngine::From(this)->RebuildRenderEnvironment(cfg);
}

bool IGfxEngine::CheckRenderConfiguration(SGfxRenderConfiguration cfg)
{
    return gfxengine::RenderConfigurationCheck::CheckRenderConfiguration(this, cfg);
}

int IGfxEngine::GetGfxMode()
{
    return RebuiltGfxEngine::From(this)->GetGfxMode();
}

void IGfxEngine::SetTriangleSize(int size)
{
    RebuiltGfxEngine::From(this)->SetTriangleSize(size);
}

void IGfxEngine::SetCameraMode(int mode)
{
    RebuiltGfxEngine::SetCameraMode(mode);
}

void IGfxEngine::SetScrollOffsets(int x, int y)
{
    RebuiltGfxEngine::SetScrollOffsets(x, y);
}

int IGfxEngine::GetRenderHeight(int height)
{
    return RebuiltGfxEngine::From(this)->GetRenderHeight(height);
}

void IGfxEngine::SetCameraViewPosition(int x, int y)
{
    RebuiltGfxEngine::SetCameraViewPosition(x, y);
}

bool IGfxEngine::EnableMiniMap(bool on, int a, int b, HWND wnd)
{
    return RebuiltGfxEngine::From(this)->EnableMiniMap(on, a, b, wnd);
}

void IGfxEngine::SetGfxLayerAccess(int mapSize, void *landscape)
{
    RebuiltGfxEngine::From(this)->SetGfxLayerAccess(mapSize, landscape);
}

void IGfxEngine::SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
{
    RebuiltGfxEngine::From(this)->SetObjectLayerAccess(proc, objects, layer2);
}

void IGfxEngine::SetMiniMapColorCallback(GfxMiniMapColorProc proc)
{
    RebuiltGfxEngine::From(this)->SetMiniMapColorCallback(proc);
}

void IGfxEngine::SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
{
    RebuiltGfxEngine::From(this)->SetIconCallbacks(select, get);
}

void IGfxEngine::EnableIconLayer(bool on)
{
    RebuiltGfxEngine::From(this)->EnableIconLayer(on);
}

void IGfxEngine::SetReloadCallback(GfxReloadProc proc)
{
    RebuiltGfxEngine::From(this)->SetReloadCallback(proc);
}

void IGfxEngine::SetOwnerIDCallback(GfxOwnerIdProc proc)
{
    RebuiltGfxEngine::From(this)->SetOwnerIDCallback(proc);
}

bool IGfxEngine::IsGuiMode()
{
    return RebuiltGfxEngine::From(this)->IsGuiMode();
}

bool IGfxEngine::IsResolutionPossible(ScreenMode::Id mode)
{
    return RebuiltGfxEngine::From(this)->IsResolutionPossible(mode);
}

void IGfxEngine::SetCursorShape(bool show, CursorShape shape)
{
    RebuiltGfxEngine::From(this)->SetCursorShape(show, static_cast<int>(shape));
}

bool IGfxEngine::RenderFrame(bool a, bool b)
{
    return RebuiltGfxEngine::From(this)->RenderFrame(static_cast<uint8_t>(a), static_cast<uint8_t>(b));
}

bool IGfxEngine::ShowFrame()
{
    return RebuiltGfxEngine::From(this)->ShowFrame();
}

bool IGfxEngine::EnableVideoMode(bool on)
{
    return RebuiltGfxEngine::From(this)->EnableVideoMode(static_cast<uint8_t>(on));
}

uint16_t *IGfxEngine::BeginWriteToVideoSurface(unsigned &pitch)
{
    return RebuiltGfxEngine::From(this)->BeginWriteToVideoSurface(&pitch);
}

bool IGfxEngine::EndWriteToVideoSurface()
{
    return RebuiltGfxEngine::From(this)->EndWriteToVideoSurface();
}

bool IGfxEngine::IsGfxEngineRebuilded()
{
    return RebuiltGfxEngine::From(this)->IsGfxEngineRebuilded();
}

CursorShape IGfxEngine::GetCursorShape()
{
    return static_cast<CursorShape>(RebuiltGfxEngine::From(this)->GetCursorShape());
}

void IGfxEngine::FixCursor(bool fix, bool hide)
{
    RebuiltGfxEngine::From(this)->FixCursor(fix, hide);
}

void IGfxEngine::DrawRectangle(RECT *rect, uint16_t color)
{
    RebuiltGfxEngine::DrawRectangle(rect, color);
}

int IGfxEngine::GetScreenOffsetsByMapIndices(int x, int y, int &offX, int &offY)
{
    return RebuiltGfxEngine::GetScreenOffsetsByMapIndices(x, y, offX, offY);
}

int IGfxEngine::GetOutputWidth()
{
    return RebuiltGfxEngine::From(this)->GetOutputWidth();
}

int IGfxEngine::GetOutputHeight()
{
    return RebuiltGfxEngine::From(this)->GetOutputHeight();
}

int IGfxEngine::GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
{
    return RebuiltGfxEngine::From(this)->GetClosestMapPoint(x, y, mapX, mapY);
}

uint16_t IGfxEngine::ConvertRgbToHicol(int r, int g, int b)
{
    return RebuiltGfxEngine::ConvertRgbToHicol(r, g, b);
}

int IGfxEngine::CreateGuiSurface(GfxGuiSurfaceDescription *desc)
{
    return RebuiltGfxEngine::From(this)->CreateGuiSurface(desc);
}

bool IGfxEngine::SetVisibilityOfGuiSurface(int surface, bool visible)
{
    return RebuiltGfxEngine::From(this)->SetVisibilityOfGuiSurface(surface, static_cast<uint8_t>(visible));
}

bool IGfxEngine::DestroyGuiSurface(int surface)
{
    return RebuiltGfxEngine::From(this)->DestroyGuiSurface(surface);
}

bool IGfxEngine::GetGuiSurfaceDC(int surface, HDC *dc)
{
    return RebuiltGfxEngine::GetGuiSurfaceDC(surface, dc);
}

bool IGfxEngine::ReleaseGuiSurfaceDC(int surface, HDC dc)
{
    return RebuiltGfxEngine::ReleaseGuiSurfaceDC(surface, dc);
}

void IGfxEngine::SetTickCounterAdress(uint32_t *counter)
{
    RebuiltGfxEngine::From(this)->SetTickCounterAddress(counter);
}

void IGfxEngine::SetFoggingUpdateMode(int mode)
{
    RebuiltGfxEngine::From(this)->SetFoggingUpdateMode(static_cast<uint32_t>(mode));
}

void IGfxEngine::SetFoggingRange(int firstRow, int lastRow)
{
    RebuiltGfxEngine::From(this)->SetFoggingRange(firstRow, lastRow);
}

void IGfxEngine::SetFoggingFadingStep(int step)
{
    RebuiltGfxEngine::From(this)->SetFoggingFadingStep(step);
}

void IGfxEngine::SetWindowPosition(int x, int y)
{
    RebuiltGfxEngine::SetWindowPosition(x, y);
}

void IGfxEngine::SetIndexWave(int wave, int first, int count)
{
    RebuiltGfxEngine &engine = *RebuiltGfxEngine::From(this);
    const uint32_t index = static_cast<uint32_t>(first);
    const uint8_t value = static_cast<uint8_t>(count);
    switch (wave) {
    case 1: engine.SetIndexWave1(index, value); break;
    case 2: engine.SetIndexWave2(index, value); break;
    case 3: engine.SetIndexWave3(index, value); break;
    case 4: engine.SetIndexWave4(index, value); break;
    case 5: engine.SetIndexWave5(index, value); break;
    case 6: engine.SetIndexWave6(index, value); break;
    case 7: engine.SetIndexWave7(index, value); break;
    case 8: engine.SetIndexWave8(index, value); break;
    case 9: engine.SetIndexWave9(index, value); break;
    case 10: engine.SetIndexWave10(index, value); break;
    case 11: engine.SetIndexWave11(index, value); break;
    case 12: engine.SetIndexWave12(index, value); break;
    case 13: engine.SetIndexWave13(index, value); break;
    case 14: engine.SetIndexWave14(index, value); break;
    case 15: engine.SetIndexWave15(index, value); break;
    case 16: engine.SetIndexWave16(index, value); break;
    default: break;
    }
}

void IGfxEngine::SetIndexBorderstone(int first, int count)
{
    RebuiltGfxEngine::From(this)->SetIndexBorderstone(static_cast<uint32_t>(first), static_cast<uint8_t>(count));
}

void IGfxEngine::SetDarkLand(int x, int y, uint32_t flag)
{
    RebuiltGfxEngine::From(this)->SetDarkLand(x, y, flag);
}

void IGfxEngine::ShowCachePage(int page, int frame)
{
    RebuiltGfxEngine::ShowCachePage(static_cast<uint32_t>(page), static_cast<uint8_t>(frame));
}

bool IGfxEngine::GetPlayerColor(int player, uint32_t *rgb)
{
    return RebuiltGfxEngine::From(this)->GetPlayerColor(player, rgb);
}

bool IGfxEngine::PutLandscapeObject(int id, void *image, void *palette)
{
    return RebuiltGfxEngine::From(this)->PutLandscapeObject(static_cast<uint32_t>(id), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(image)),
                                                          static_cast<uint32_t>(reinterpret_cast<uintptr_t>(palette)));
}

bool IGfxEngine::PutAccessoryIcon(int id, void *image, void *palette)
{
    return RebuiltGfxEngine::From(this)->PutAccessoryIcon(id, image, palette);
}

bool IGfxEngine::Use4444Palettes()
{
    return RebuiltGfxEngine::From(this)->Use4444Palettes() != 0;
}

float IGfxEngine::GetCurrentZoomFactor()
{
    return RebuiltGfxEngine::From(this)->GetCurrentZoomFactor();
}

void IGfxEngine::SetGfxObject(void *object)
{
    RebuiltGfxEngine::From(this)->SetGfxObject(static_cast<const uint32_t *>(object));
}

void IGfxEngine::SetEffectSystemInterfacePtr(void *effects)
{
    RebuiltGfxEngine::From(this)->SetEffectSystemInterfacePtr(effects);
}

bool IGfxEngine::CanChangeGround(int x, int y, int z)
{
    return RebuiltGfxEngine::CanChangeGround(x, y, z);
}

void IGfxEngine::UpdateWorldPosition(int cell)
{
    RebuiltGfxEngine::UpdateWorldPositionByIndex(cell);
}

void IGfxEngine::UpdateWorldPosition(int x, int y)
{
    RebuiltGfxEngine::UpdateWorldPosition(x, y);
}

} /* namespace engine */
