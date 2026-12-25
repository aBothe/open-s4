/* GfxStaticInit.cpp - the static initializers of GfxEngine.dll in C++. The one at 0x18C03250 is empty. */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxGlobalSetters.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"
#include "engine/gfxengine/MiniMapRenderer.hpp"
#include "engine/gfxengine/TerrainColourTable.hpp"
#include "engine/gfxengine/TileTransitionTable.hpp"

namespace engine::gfxengine {

void GfxStaticInit::Run()
{
    /* the initializers ran under the process's default x87 control word (53 bits, round to nearest); the fistp of the
     * colour ramps depends on it */
    uint16_t saved;
    const uint16_t atLoad = 0x027F;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    __asm__ volatile("fldcw %0" : : "m"(atLoad));
    InitMoved();
    GfxSurfaceDescPair::Static407A8().Construct();
    DdBltFx::StaticFill().Construct();
    MapViewGeometry::UpdateCellScreenScale();
    MiniMapPlacement::UpdateScreenRect();
    GfxGlobalSetters::Scaled40B80();
    GfxSurfaceDescPair::StaticPair().Construct();
    GfxGlobalSetters::Scaled40EA4();
    GfxTable40ED8::Instance()->Clear();
    GfxGlobalSetters::Scaled65EC4();
    DdBltFx::PresentFill().Construct();
    GfxGlobalSetters::Scaled6D14C();
    TerrainColourTable::Instance().Construct();
    GfxGlobalSetters::Scaled7545C();
    MiniMapRenderer::CopyOwnerColours();
    GfxGlobalSetters::ScaledCA07F4();
    LandscapeColourRamps::Instance()->Fill();
    TileTransitionTable::Instance().Construct();
    __asm__ volatile("fldcw %0" : : "m"(saved));
}

void GfxStaticInit::InitMoved()
{
    uint16_t saved;
    const uint16_t atLoad = 0x027F;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    __asm__ volatile("fldcw %0" : : "m"(atLoad));
    GfxGlobalSetters::Scaled3AF40();
    GfxCacheManager::UpdateTextureScale();
    DdBltFx::FillA().Construct();
    DdBltFx::FillB().Construct();
    __asm__ volatile("fldcw %0" : : "m"(saved));
}

void GfxStaticInit::RebuildFromZero()
{
    /* address and size of what Run() writes (the ramps and the table are two parts of one object) */
    static const struct { uint32_t address, size; } kRanges[] = {
        {0x18C407A8, 0xE8},    {0x18C40890, 0x64}, 
        {0x18C40938, 4},    {0x18C40940, 0x10},    {0x18C40B80, 4},    {0x18C40C68, 0xE8},
        {0x18C40EA4, 4},     {0x18C40ED8, 0x20004}, {0x18C65EC4, 4},    {0x18C66490, 0x64}, {0x18C6D14C, 4},
        {0x18C665C8, 0x500}, {0x18C7545C, 4},    {0x18C739EC, 0x6C},    {0x18CA07F4, 4},    {0x18C76B98, 0x80},
        {0x18C76C18, 0x5F1 * 4},
    };
    for (const auto &range : kRanges)
        memset(reinterpret_cast<void *>(static_cast<uintptr_t>(range.address)), 0, range.size);
    Run();
}

} /* namespace engine::gfxengine */
