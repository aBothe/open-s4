/* GfxStaticInit.cpp - the static initializers of GfxEngine.dll in C++. The one at 0x18C03250 is empty. */
#include <string.h>
#include <xmmintrin.h>
#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxGlobalSetters.hpp"
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/LandscapeShadeTable.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"
#include "engine/gfxengine/MiniMapRenderer.hpp"
#include "engine/gfxengine/TerrainColourTable.hpp"
#include "engine/gfxengine/TileTransitionTable.hpp"
#include "util/Log.hpp"

namespace engine::gfxengine {

void GfxStaticInit::RunOnce()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    if (!GfxImports::Load())
        S4R_Log("GfxEngine: an import of GfxImports is missing");
    Run();
}

void GfxStaticInit::Run()
{
    /* the initializers ran under the process's default x87 control word (53 bits, round to nearest); the fistp of the
     * colour ramps depends on it */
    uint16_t saved;
    const uint16_t atLoad = 0x027F;
    /* the port's float code is SSE: MXCSR must round to nearest too, as the original's load did (0x1F80: nearest, all
     * exceptions masked). The drawing code runs with MXCSR 0x7FA0 (truncate), so the previous value comes back at the end. */
    const unsigned savedMxcsr = _mm_getcsr();
    _mm_setcsr(0x1F80u);
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    __asm__ volatile("fldcw %0" : : "m"(atLoad));
    GfxGlobalSetters::Scaled3AF40();
    MapViewGeometry::UpdateCellScreenScale();
    MiniMapPlacement::UpdateScreenRect();
    GfxGlobalSetters::Scaled40B80();
    GfxSurfaceDescPair::StaticPair().Construct();
    GfxGlobalSetters::Scaled40EA4();
    GfxTable40ED8::Instance()->Clear();
    GfxCacheManager::UpdateTextureScale();
    DdBltFx::FillA().Construct();
    DdBltFx::FillB().Construct();
    GfxSurfaceDescPair::Static407A8().Construct();
    DdBltFx::StaticFill().Construct();
    GfxGlobalSetters::Scaled65EC4();
    DdBltFx::PresentFill().Construct();
    GfxGlobalSetters::Scaled6D14C();
    TerrainColourTable::Instance().Construct();
    GfxGlobalSetters::Scaled7545C();
    MiniMapRenderer::CopyOwnerColours();
    GfxGlobalSetters::ScaledCA07F4();
    LandscapeColourRamps::Instance()->Fill();
    TileTransitionTable::Instance().Construct();
    LandscapeColourRamps::Instance()->shadeTable.Construct(*LandscapeColourRamps::Instance());
    __asm__ volatile("fldcw %0" : : "m"(saved));
    _mm_setcsr(savedMxcsr);
}

} /* namespace engine::gfxengine */
