/*
 * MiniMapRenderer.cpp - see MiniMapRenderer.hpp. The original sets the x87 rounding to "toward zero" around the drawing
 * (_controlfp(0x300, 0x300)), so the fistp conversions below truncate. The float chains are inline asm with the
 * original's order; the running cell position stays in extended precision, as in st(0) of the original.
 */
#include "s4.h"
#include "engine/gfxengine/MiniMapRenderer.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/FpuControl.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/HicolColour.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include <string.h>

namespace engine::gfxengine {

int32_t MiniMapRenderer::s_scanX;
int32_t MiniMapRenderer::s_scanY;
uint8_t MiniMapRenderer::s_countdown[MiniMapRenderer::kGridStride * MiniMapRenderer::kGridStride];

namespace {

constexpr int kRowBytesOrigin = 0xA0;   /* byte offset of pixel 0 in the surface (x = 80) */
constexpr int kScanBlock = 8;
constexpr uint8_t kCellGrey = 0x40;     /* cell byte 2: drawn grey */
constexpr uint8_t kCellOwned = 0x80;    /* cell byte 3: the owner callback gives its colour */
constexpr uint8_t kCellFogMask = 0x38;  /* cell byte 3: 0 clear .. 7 dark */
constexpr uint8_t kCellFogHidden = 0x18; /* from this value on no object is drawn */

/* an 80-bit x87 value (long double is 64-bit with this ABI) */
struct Extended {
    uint8_t bytes[10];
};

/* fild v; fmul scale; fadd 0.5; fistp qword (the low dword is used) */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Helper of the terrain and object passes: 0x18C10920 (TerrainPixel), 0x18C10C90 (RefreshObjectsStep) and 0x18C10EC0
// (Redraw); their ranges are given at those functions.
inline int32_t ScaleToInt(int32_t v, const float &scale)
{
    const float &half = HalfConstant();
    int64_t result;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fadds  %[h]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(result)
                     : [v] "m"(v), [k] "m"(scale), [h] "m"(half)
                     : "st", "memory");
    return static_cast<int32_t>(result);
}

/* position = (float)rowBase + x * scale */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Helper of the terrain and object passes: 0x18C10920 (TerrainPixel), 0x18C10C90 (RefreshObjectsStep) and 0x18C10EC0
// (Redraw); their ranges are given at those functions.
inline void StartPosition(Extended &position, int32_t rowBase, const int32_t &x, const float &scale)
{
    __asm__ volatile("fildl  %[b]\n\t"
                     "fildl  %[x]\n\t"
                     "fmuls  %[k]\n\t"
                     "faddp  %%st, %%st(1)\n\t"
                     "fstpt  %[p]\n\t"
                     : [p] "=m"(position)
                     : [b] "m"(rowBase), [x] "m"(x), [k] "m"(scale)
                     : "st", "st(1)", "memory");
}

/* fistp(position + 0.5) */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Helper of the terrain and object passes: 0x18C10920 (TerrainPixel), 0x18C10C90 (RefreshObjectsStep) and 0x18C10EC0
// (Redraw); their ranges are given at those functions.
inline int32_t PositionToInt(const Extended &position)
{
    const float &half = HalfConstant();
    int64_t result;
    __asm__ volatile("fldt   %[p]\n\t"
                     "fadds  %[h]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(result)
                     : [p] "m"(position), [h] "m"(half)
                     : "st", "memory");
    return static_cast<int32_t>(result);
}

// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Helper of the terrain and object passes: 0x18C10920 (TerrainPixel), 0x18C10C90 (RefreshObjectsStep) and 0x18C10EC0
// (Redraw); their ranges are given at those functions.
inline void AdvancePosition(Extended &position, const float &step)
{
    __asm__ volatile("fldt   %[p]\n\t"
                     "fadds  %[s]\n\t"
                     "fstpt  %[p]\n\t"
                     : [p] "+m"(position)
                     : [s] "m"(step)
                     : "st", "memory");
}

/* fild v; fmul k; fistp: the low word */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under chop. The function sets _controlfp(0x300, 0x300) on entry and restores the old word
// before each return, so the conversion truncates. The DLL imports no _ftol (checked).
// Helper of the terrain and object passes: 0x18C10920 (TerrainPixel), 0x18C10C90 (RefreshObjectsStep) and 0x18C10EC0
// (Redraw); their ranges are given at those functions.
inline uint32_t ChannelWord(int32_t v, const float &k)
{
    int64_t result;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(result)
                     : [v] "m"(v), [k] "m"(k)
                     : "st", "memory");
    return static_cast<uint16_t>(static_cast<uint64_t>(result));
}

/* wrapper slots 7 (+0x1C) and 8 (+0x20), thiscall: lock (pitch in bytes, pixels, 1) and unlock */
typedef uint32_t(CC_THISCALL *SurfaceLockFn)(GfxSurface *, uint32_t *, uint8_t **, uint32_t);
typedef uint32_t(CC_THISCALL *SurfaceUnlockFn)(GfxSurface *);

inline uint32_t LockMiniMap(uint32_t &pitch, uint8_t *&bits)
{
    GfxSurface *surface = GfxDevice::Current()->minimapSurface;
    return reinterpret_cast<SurfaceLockFn>((*reinterpret_cast<void *const *const *>(surface))[7])(surface, &pitch, &bits, 1);
}

inline uint32_t UnlockMiniMap()
{
    GfxSurface *surface = GfxDevice::Current()->minimapSurface;
    return reinterpret_cast<SurfaceUnlockFn>((*reinterpret_cast<void *const *const *>(surface))[8])(surface);
}

/* 0x18C06B60 (rebuilt: RebuiltGfxEngine::ConvertRgbToHicol, static stdcall, ret 0xC) */
inline uint16_t ToPixel(const MiniMapRenderer::Colour &c)
{ return RebuiltGfxEngine::ConvertRgbToHicol(c.red, c.green, c.blue); }

inline const uint8_t *CellAt(int32_t index)
{ return reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(LayerCells() + static_cast<uint32_t>(index) * 4u)); }

/* the pixel of row y relative to the surface: y * halfPitch - y / 2 (32-bit wrap as in the original) */
inline int32_t SlantedRowOffset(int32_t y, uint32_t halfPitch)
{ return static_cast<int32_t>(static_cast<uint32_t>(y) * halfPitch - static_cast<uint32_t>(y / 2)); }

inline int Clamp(int v) { return v < 9 ? 9 : (v > 0xFF ? 0xFF : v); }

} /* namespace */

/* the terrain colour of a map cell as a pixel (the same code inline in 0x18C10920 and 0x18C10EC0) */
uint16_t MiniMapRenderer::TerrainPixel(const uint8_t *cell)
{
    const TerrainColour &base = TerrainColours()[cell[1]];
    const int shade = (cell[2] & 0xF) * 8 - 0x40;
    int red = base.red + shade;
    int green = base.green + shade;
    int blue = base.blue + shade;
    if (cell[2] & kCellGrey)
        red = green = blue = (green + blue * 2 + red) / 4;
    const int fog = (cell[3] >> 3) & 7;
    if (fog == 7) {
        red = green = blue = 9;
    } else {
        if (fog != 0) {
            red /= 2;
            green /= 2;
            blue /= 2;
        }
        red = Clamp(red);
        green = Clamp(green);
        blue = Clamp(blue);
    }
    /* red and green use the negative constants and are subtracted from blue */
    const float &negThirtyOne = NegativeThirtyOneOver255(); /* -31/255 */
    const float &negSixtyThree = NegativeSixtyThreeOver255(); /* -63/255 */
    const float fiveBitScale = HicolColour::FiveBitScale();  /* 31/255 */
    const bool is555 = DeviceQueries::ColourClass() == 1;
    const uint32_t r = ChannelWord(red, negThirtyOne);
    const uint32_t g = ChannelWord(green, is555 ? negThirtyOne : negSixtyThree);
    const uint32_t b = ChannelWord(blue, fiveBitScale);
    return static_cast<uint16_t>(b - (((r << (is555 ? 5 : 6)) + g) << 5));
}

/* 0x18C10920: redraws the terrain of this frame's pixel of every 8x8 block whose countdown is 0 */
bool MiniMapRenderer::RefreshTerrainStep()
{
    if (LayerCells() == 0)
        return false;
    uint32_t pitch;
    uint8_t *bits;
    const uint32_t hr = LockMiniMap(pitch, bits);
    if (hr != 0) {
        ReportError(hr, "LockMiniMapSurface");
        return false;
    }
    const unsigned oldControl = FpuControl::ControlFp(FpuControl::kRoundingChop, FpuControl::kRoundingMask);

    int32_t y = ScanY();
    const int32_t first = static_cast<int32_t>((static_cast<uint32_t>(y) * pitch) >> 1) - (y % 8) / 2 + ScanX();
    uint8_t *pixel = bits + kRowBytesOrigin + first * 2;
    const int32_t rowAdvance = static_cast<int32_t>((pitch >> 1) * kScanBlock) - kSize;

    for (; y < kSize; y += kScanBlock) {
        const int32_t rowBase = static_cast<int32_t>(static_cast<uint32_t>(ScaleToInt(y, MiniMap::CellsPerPixel()))
                                                     * static_cast<uint32_t>(LayerMapSize()));
        const int32_t x = ScanX();
        Extended position;
        StartPosition(position, rowBase, ScanX(), MiniMap::CellsPerPixel());
        if (x < kSize) {
            uint8_t *countdown = Countdown() + x * kGridStride + y;
            uint32_t left = static_cast<uint32_t>(0xA7 - x) >> 3;
            do {
                if (*countdown == 0)
                    *reinterpret_cast<uint16_t *>(pixel) = TerrainPixel(CellAt(PositionToInt(position)));
                countdown += kScanBlock * kGridStride;
                pixel += kScanBlock * 2;
                AdvancePosition(position, MiniMap::Scale39FA0());
            } while (--left != 0);
        }
        pixel += rowAdvance * 2 - kScanBlock;
    }

    FpuControl::ControlFp(oldControl, FpuControl::kRoundingMask);
    const uint32_t unlock = UnlockMiniMap();
    if (unlock != 0) {
        ReportError(unlock, "UnlockMiniMapSurface");
        return false;
    }
    return true;
}

/* 0x18C10C90: draws the objects and owned land of this frame's cell of every 8x8 cell block */
bool MiniMapRenderer::RefreshObjectsStep()
{
    if (EngineCallbacks::MiniMapColor() == NULL || EngineCallbacks::OwnerId() == NULL || LayerCells() == 0)
        return false;
    uint32_t pitch;
    uint8_t *bits;
    const uint32_t hr = LockMiniMap(pitch, bits);
    if (hr != 0) {
        ReportError(hr, "LockMiniMapSurface");
        return false;
    }
    const unsigned oldControl = FpuControl::ControlFp(FpuControl::kRoundingChop, FpuControl::kRoundingMask);

    uint8_t *origin = bits + kRowBytesOrigin;
    const uint32_t halfPitch = pitch >> 1;
    for (int32_t row = ScanY(); row < LayerMapSize(); row += kScanBlock) {
        const int32_t y = ScaleToInt(row, MiniMap::PixelsPerCell());
        int32_t column = ScanX();
        uint8_t *line = origin + SlantedRowOffset(y, halfPitch) * 2;
        int32_t cellIndex = static_cast<int32_t>(static_cast<uint32_t>(LayerMapSize()) * static_cast<uint32_t>(row)
                                                 + static_cast<uint32_t>(column));
        for (; column < LayerMapSize(); column += kScanBlock, cellIndex += kScanBlock) {
            const int32_t x = ScaleToInt(column, MiniMap::PixelsPerCell());
            const int32_t grid = y + x * kGridStride;
            uint8_t countdown = Countdown()[grid];
            if (countdown > 0)
                Countdown()[grid] = --countdown;
            if (countdown != 0 && countdown != 0xFE)
                continue;
            const Colour *own = reinterpret_cast<const Colour *>(EngineCallbacks::MiniMapColor()(cellIndex));
            Colour colour;
            if (own != NULL) {
                if ((CellAt(cellIndex)[3] & kCellFogMask) >= kCellFogHidden)
                    continue;
                Countdown()[grid] = (&MiniMap::Counts()[0][0])[grid];
                colour = *own;
            } else {
                const uint8_t flags = CellAt(cellIndex)[3];
                if (!(flags & kCellOwned) || (flags & kCellFogMask) >= kCellFogHidden)
                    continue;
                const int owner = EngineCallbacks::OwnerId()(cellIndex);
                Countdown()[grid] = (&MiniMap::Counts()[0][0])[grid];
                colour = OwnerColours()[owner];
            }
            *reinterpret_cast<uint16_t *>(line + x * 2) = ToPixel(colour);
        }
    }

    FpuControl::ControlFp(oldControl, FpuControl::kRoundingMask);
    const uint32_t unlock = UnlockMiniMap();
    if (unlock != 0) {
        ReportError(unlock, "UnlockMiniMapSurface");
        return false;
    }
    return true;
}

/* 0x18C10EC0: draws the whole minimap. Bug of the original kept: a failed lock is reported as "UnlockMiniMapSurface". */
bool MiniMapRenderer::Redraw()
{
    if (LayerCells() == 0 || EngineCallbacks::OwnerId() == NULL)
        return false;
    uint32_t pitch;
    uint8_t *bits;
    const uint32_t hr = LockMiniMap(pitch, bits);
    if (hr != 0) {
        ReportError(hr, "UnlockMiniMapSurface");
        return false;
    }
    const unsigned oldControl = FpuControl::ControlFp(FpuControl::kRoundingChop, FpuControl::kRoundingMask);

    /* the terrain */
    uint8_t *pixel = bits + kRowBytesOrigin;
    const int32_t rowAdvance = static_cast<int32_t>(pitch >> 1) - kSize;
    for (int32_t y = 0; y < kSize; ++y) {
        const int32_t rowBase = static_cast<int32_t>(static_cast<uint32_t>(ScaleToInt(y, MiniMap::CellsPerPixel()))
                                                     * static_cast<uint32_t>(LayerMapSize()));
        const int32_t zero = 0;
        Extended position;
        StartPosition(position, rowBase, zero, MiniMap::CellsPerPixel()); /* (float)rowBase */
        for (int x = 0; x < kSize; ++x) {
            *reinterpret_cast<uint16_t *>(pixel) = TerrainPixel(CellAt(PositionToInt(position)));
            pixel += 2;
            AdvancePosition(position, MiniMap::CellsPerPixel());
        }
        pixel += (rowAdvance - (y & 1)) * 2;
    }

    /* the objects (the original clears the grid a second time when there is a colour callback; no effect) */
    memset(Countdown(), 0, kGridStride * kGridStride);
    if (EngineCallbacks::MiniMapColor() != NULL) {
        uint8_t *origin = bits + kRowBytesOrigin;
        const uint32_t halfPitch = pitch >> 1;
        for (int32_t row = 0; row < LayerMapSize(); ++row) {
            const int32_t y = ScaleToInt(row, MiniMap::PixelsPerCell());
            uint8_t *line = origin + SlantedRowOffset(y, halfPitch) * 2;
            int32_t cellIndex = static_cast<int32_t>(static_cast<uint32_t>(LayerMapSize()) * static_cast<uint32_t>(row));
            for (int32_t column = 0; column < LayerMapSize(); ++column, ++cellIndex) {
                const Colour *own = reinterpret_cast<const Colour *>(EngineCallbacks::MiniMapColor()(cellIndex));
                const int32_t x = ScaleToInt(column, MiniMap::PixelsPerCell());
                const int32_t grid = y + x * kGridStride;
                Colour colour;
                if (own != NULL) {
                    if ((CellAt(cellIndex)[3] & kCellFogMask) >= kCellFogHidden)
                        continue;
                    Countdown()[grid] = 0xFF;
                    colour = *own;
                } else {
                    const uint8_t flags = CellAt(cellIndex)[3];
                    if (!(flags & kCellOwned) || (flags & kCellFogMask) >= kCellFogHidden)
                        continue;
                    const int owner = EngineCallbacks::OwnerId()(cellIndex);
                    Countdown()[grid] = (&MiniMap::Counts()[0][0])[grid];
                    colour = OwnerColours()[owner];
                }
                *reinterpret_cast<uint16_t *>(line + x * 2) = ToPixel(colour);
            }
        }
    }

    FpuControl::ControlFp(oldControl, FpuControl::kRoundingMask);
    const uint32_t unlock = UnlockMiniMap();
    if (unlock != 0) {
        ReportError(unlock, "UnlockMiniMapSurface");
        return false;
    }
    return true;
}

/* 0x18C11B90: rep movsd of 0x1B dwords (9 owner colours, 12 bytes each) from 0x18C337C0 to 0x18C739EC, the entry after
 * OwnerColours()[0] (the owner id 0 entry is not copied) */
void MiniMapRenderer::CopyOwnerColours()
{
    constexpr int kCopiedEntries = 0x1B * 4 / sizeof(Colour);
    Colour *destination = const_cast<Colour *>(OwnerColours()) + 1;
    /* the colours at 0x18C337C0; the last one is what lies behind the eight players' colours there */
    static const Colour kOwnerColours[kCopiedEntries] = {
    {240, 21, 21},
    {69, 62, 210},
    {0, 200, 54},
    {250, 238, 0},
    {190, 75, 255},
    {253, 160, 36},
    {33, 197, 181},
    {230, 255, 255},
    {2031647, 2031647, 132122592},
    };
    memcpy(destination, kOwnerColours, sizeof kOwnerColours);
}

void CC_CDECL S4R_MiniMapRenderer_CopyOwnerColours()
{
    MiniMapRenderer::CopyOwnerColours();
}

/* 0x18C11B10: x += 11; every full 8 carried out of x advances y by one (modulo 8) */
void MiniMapRenderer::AdvanceScanPhase()
{
    const int32_t x = static_cast<int32_t>(static_cast<uint32_t>(ScanX()) + 11u);
    ScanX() = x;
    if (x < kScanBlock)
        return;
    uint32_t carries = static_cast<uint32_t>(x) >> 3;
    ScanX() = static_cast<int32_t>(static_cast<uint32_t>(x) - carries * kScanBlock);
    int32_t y = ScanY();
    do {
        if (++y >= kScanBlock)
            y = 0;
    } while (--carries != 0);
    ScanY() = y;
}

} /* namespace engine::gfxengine */
