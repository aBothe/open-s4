/*
 * MiniMap.cpp - see MiniMap.hpp. The x87 chains are inline asm: the callers set the rounding mode (chop), which fistp
 * and the float stores follow.
 */
#include "s4.h"
#include <string.h>
#include "engine/gfxengine/MiniMap.hpp"
#include "engine/gfxengine/FpuControl.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

int32_t MiniMap::ScaleToPixels(int32_t value, float scale)
{
    int64_t result;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[s]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(result)
                     : [v] "m"(value), [s] "m"(scale)
                     : "st", "memory");
    return static_cast<int32_t>(static_cast<uint32_t>(result));
}

int32_t MiniMap::ScaleToPixels(int32_t value, float scale, float bias)
{
    int64_t result;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[s]\n\t"
                     "fadds  %[b]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(result)
                     : [v] "m"(value), [s] "m"(scale), [b] "m"(bias)
                     : "st", "memory");
    return static_cast<int32_t>(static_cast<uint32_t>(result));
}

/* 0x18C11990 */
void MiniMap::UpdateScale()
{
    const int32_t mapSize = LayerMapSize();
    /* fild size; fld st(0); fmul 1/160; fst 39F9C; fmul 8; fstp 39FA0 (the product is not reloaded between) */
    __asm__ volatile("fildl  %[n]\n\t"
                     "fmuls  %[k]\n\t"
                     "fsts   %[cells]\n\t"
                     "fmuls  %[eight]\n\t"
                     "fstps  %[block]\n\t"
                     : [cells] "=m"(CellsPerPixel()), [block] "=m"(Scale39FA0())
                     : [n] "m"(mapSize), [k] "m"(GAME_VAR(float, 0x18C337B0)), [eight] "m"(GAME_VAR(float, 0x18C337AC))
                     : "st", "memory");
    /* fld 160; fdiv st(1) (= 160 / size; the size is exact in st(1)); fstp 39F98 */
    __asm__ volatile("flds   %[width]\n\t"
                     "fidivl %[n]\n\t"
                     "fstps  %[scale]\n\t"
                     : [scale] "=m"(PixelsPerCell())
                     : [width] "m"(GAME_VAR(float, 0x18C337A8)), [n] "m"(mapSize)
                     : "st", "memory");
}

/* 0x18C119D0 */
void MiniMap::UpdateViewFrameSize()
{
    /* the triangle size is 16.16 (0x18C38FF8 / 0x18C38FFC); the divisions are signed (cdq, idiv) */
    const int32_t triangleWidth = MapViewGeometry::ViewWidth() >> 16;
    const int32_t triangleHeight = GAME_VAR(int32_t, 0x18C38FFC) >> 16;
    const int32_t rows = static_cast<int32_t>(RenderConfig().height) / triangleHeight;
    const int32_t columns = static_cast<int32_t>(RenderConfig().width) / triangleWidth;
    ViewFrameHeight() = ScaleToPixels(rows, PixelsPerCell());
    ViewFrameWidth() = ScaleToPixels(columns, PixelsPerCell());
}

/* 0x18C11A40: 8 by 8 interleaved passes over the map, as the original orders them */
void MiniMap::CountCells()
{
    memset(Counts(), 0, sizeof(CellCounts));
    if (LayerCells() == 0)
        return;
    const int32_t mapSize = LayerMapSize();
    for (int32_t passY = 0; passY < 8; ++passY) {
        for (int32_t passX = 0; passX < 8; ++passX) {
            for (int32_t y = passY; y < mapSize; y += 8) {
                const int32_t pixelY = ScaleToPixels(y, PixelsPerCell(), HalfConstant());
                for (int32_t x = passX; x < mapSize; x += 8) {
                    const int32_t pixelX = ScaleToPixels(x, PixelsPerCell(), HalfConstant());
                    ++(&Counts()[0][0])[pixelX * kGridSide + pixelY];
                }
            }
        }
    }
}

/* 0x18C11720 */
bool MiniMap::DrawViewFrame()
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev == nullptr || (dev->initFlag6F5 == 0 && dev->initFlag6F4 == 0))
        return false;

    GfxSurface *surface = dev->minimapAreaSurface;
    uint32_t hr = surface->vtable->Slot10(surface, 0);
    if (hr != 0) {
        ReportError(hr, "Clear mini map surface");
        return false;
    }

    uint32_t pitchBytes;
    uint16_t *pixels;
    surface = GfxDevice::Current()->minimapAreaSurface;
    hr = reinterpret_cast<const LockFn *>(surface->vtable)[kLockSlot](surface, &pitchBytes, &pixels, 1);
    if (hr != 0) {
        ReportError(hr, "LockMiniMapAreaSurface");
        return false;
    }

    const unsigned oldControlWord = FpuControl::ControlFp(FpuControl::kRoundingChop, FpuControl::kRoundingMask);

    /* addresses as integers: the original compares them unsigned */
    const uint32_t pitch = pitchBytes >> 1; /* in pixels */
    const uint32_t rowBytes = pitch * 2u;
    const int32_t scrollY = ScaleToPixels(GAME_VAR(int32_t, 0x18C39018), PixelsPerCell());
    const uint32_t start = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pixels));
    const uint32_t end = start + pitch * 159u * 2u + 0x140u;
    const int32_t halfY = scrollY / 2; /* cdq; sub; sar: toward zero */
    const int32_t scrollX = ScaleToPixels(GAME_VAR(int32_t, 0x18C39014), PixelsPerCell());

    /* the frame is skewed: the column limits (left, right] move by one every second row */
    int32_t column = scrollX;
    int32_t left = -halfY;
    int32_t right = 0xA0 - halfY;
    uint32_t p = start + (static_cast<uint32_t>(scrollY) * pitch + static_cast<uint32_t>(scrollX)) * 2u + 0xA0u;

    const auto plot = [&]() {
        if (column <= right && column > left)
            *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(p)) = 0xFFFF;
    };

    /* top edge: only its first pixel is checked against the surface */
    if (p > start && p < end) {
        for (int32_t i = 0; i < ViewFrameWidth(); ++i, p += 2, ++column)
            plot();
    } else {
        column += ViewFrameWidth();
        p += static_cast<uint32_t>(ViewFrameWidth()) * 2u;
    }
    p -= 2;
    --column;

    /* right edge */
    for (int32_t i = 0; i < ViewFrameHeight(); ++i) {
        if (p > start && p < end)
            plot();
        p += rowBytes;
        if (i & 1) {
            --right;
            --left;
        }
    }
    p -= rowBytes;

    /* bottom edge: again only the first pixel is checked */
    if (p > start && p < end) {
        for (int32_t i = 0; i < ViewFrameWidth(); ++i, p -= 2, --column)
            plot();
    } else {
        column -= ViewFrameWidth();
        p -= static_cast<uint32_t>(ViewFrameWidth()) * 2u;
    }
    p += 2;
    ++column;

    /* left edge */
    for (int32_t i = 0; i < ViewFrameHeight(); ++i) {
        if (p > start && p < end)
            plot();
        p -= rowBytes;
        if (i & 1) {
            ++right;
            ++left;
        }
    }

    FpuControl::ControlFp(oldControlWord, FpuControl::kRoundingMask);
    surface = GfxDevice::Current()->minimapAreaSurface;
    hr = reinterpret_cast<const UnlockFn *>(surface->vtable)[kUnlockSlot](surface);
    if (hr != 0) {
        ReportError(hr, "UnlockMiniMapAreaSurface");
        return false;
    }
    return true;
}

} /* namespace engine::gfxengine */
