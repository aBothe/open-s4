/* SoftwareRenderInit.cpp - see SoftwareRenderInit.hpp */
#include "engine/gfxengine/objectdraw/ObjectDrawProc.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot6.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/SoftwareRenderInit.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/landscape/VertexBuffer.hpp"
#include "engine/gfxengine/landscape/VertexTemplates.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"

namespace engine::gfxengine {

namespace {

constexpr int kTexturePageCount = 44;
constexpr uint32_t kTexturePageBytes = 0x10000;

inline uint32_t &TexturePageMemory() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_landscapeState) + 0x1C)); }
inline uint32_t &TexturePageSlot(int i) { return GAME_VAR(uint32_t, GFX_ADDR(S4R_texturePages) + 4 * i); }

/* one of the 8 triples at 0x18C739EC (the player colour table) */
inline uint32_t PlayerColorWord(uint32_t player, uint32_t word) { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_playerColours) + 0x20C) + 12 * player + 4 * word); }

} // namespace

uint32_t SoftwareRenderInit::TableMode(const GfxDevice *device)
{
    if (device->initFlag6F5 != 0)
        return 2;
    return DeviceQueries::ColourClass() == 1 ? 1u : 0u;
}

/* 0x18C0DD10 */
bool SoftwareRenderInit::Run(GfxDevice *device)
{
    GFX_TRACE("GFX ENGINE: Begin software init.");
    if (device->initFlag6F5 != 0 || device->initFlag6F4 != 0) {
        GFX_TRACE("GFX ENGINE: INIT SOFTWARE: Engine is already initialized!");
        return true;
    }

    /* the colour constants of the 555 or 565 format (0x18C2E810) */
    landscape::SoftwareTriangle::SetColourConstants(DeviceQueries::ColourClass() == 1 ? 0x555u : 0x565u);
    LandscapeColourRamps::Instance()->Fill();
    landscape::VertexBuffer::Allocate(&GfxDevice::Current()->vertices, 0x100);

    const uint32_t pages = static_cast<uint32_t>(
        reinterpret_cast<uintptr_t>(GfxNew(kTexturePageCount * kTexturePageBytes)));
    TexturePageMemory() = pages;
    if (pages == 0) {
        GFX_TRACE("GFX ENGINE: Out of memory while allocating texture pages in system memory.");
        return false;
    }
    for (int i = 0; i < kTexturePageCount; i++)
        TexturePageSlot(i) = pages + kTexturePageBytes * i;

    landscape::VertexTemplates::ResetTextureSlot();
    /* 0x18C22D10 (thiscall on 0x18C737E0, ret 0x14): the colour tables of the 8 players */
    typedef void(CC_THISCALL *TableSetupFn)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
    for (uint32_t i = 0; i < 8; i++) {
        const uint32_t mode = TableMode(device);
        ((TableSetupFn)0x18C22D10)((void *)GFX_ADDR(S4R_playerColours), i, PlayerColorWord(i, 0), PlayerColorWord(i, 1),
                                   PlayerColorWord(i, 2), mode);
    }
    landscape::VertexTemplates::Build(0x100);

    /* the software drawing functions of the gui surfaces: the seven object procs (GfxHardwareState::ObjectProcs) */
    const objectdraw::ObjectDrawProc softwareProcs[GfxHardwareState::kProcCount] = {
        objectdraw::ObjectDrawSlot0::Run,
        objectdraw::ObjectDrawSlot1::Run,
        objectdraw::ObjectDrawSlot2::Run,
        objectdraw::ObjectDrawSlot3::Run,
        objectdraw::ObjectDrawSlot4::Run,
        objectdraw::ObjectDrawSlot5::Run,
        objectdraw::ObjectDrawSlot6::Run,
    };
    for (int i = 0; i < GfxHardwareState::kProcCount; i++)
        GfxHardwareState::ObjectProcs()[i] = reinterpret_cast<uint32_t>(softwareProcs[i]);
    device->initFlag6F4 = 1;
    GFX_TRACE("GFX ENGINE: Software init ok.");
    return true;
}

} // namespace engine::gfxengine
