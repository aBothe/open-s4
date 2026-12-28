/*
 * RebuiltMapGenerator.cpp - InitRandomMap (0x1A8031A0) and CreatePreview (0x1A8035C0) of MapGenerator.dll.
 *
 * Precision: both exports set the x87 control word with _controlfp(0x0A031F, 0x30F031F) (precision 0x20000 = 24 bit)
 * and restore it at the end; float operations are done in the order of the listing, with float (single) operands.
 * Integer conversions (ftol) truncate toward zero, as _ftol does.
 *
 * Stack slots: the listings address the locals as [esp + n]; they are named here by the variable that holds them.
 * InitRandomMap: the grid side n lives in the arg1 slot (entry E+4, written at 0x1A803393) from its computation until the
 * point loop overwrites it; the scan state and the walk field take n (scan: n, walk: n / 2). The slot E+8 (arg2 slot)
 * is only a temporary in the listing (side - 100, then the record / field / walk / scan pointers), never read as a size.
 */
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/MapGenGrid.hpp"
#include "engine/mapgenerator/MapGenRecord.hpp"
#include "engine/mapgenerator/MapGenScanState.hpp"
#include "engine/mapgenerator/MapGenWalkField.hpp"
#include "engine/mapgenerator/MapGenPath.hpp"
#include "engine/mapgenerator/MapGenPointList.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"
#include "engine/mapgenerator/MapGenDiamondD.hpp"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

namespace {

/* the x87 control word the exports use (precision 24 bit, the same masks as the listing) */
const unsigned kControlSet = 0x0A031F;
const unsigned kControlMask = 0x30F031F;

/* the original's ftol (truncation toward zero) */
int32_t Ftol(double value) { return static_cast<int32_t>(value); }
int32_t FtolF(float value) { return static_cast<int32_t>(value); }

/* the DLL's operator new / free (MapGenAllocator: 0x1A807CEC / 0x1A807CE0) */
void *Alloc(unsigned size) { return MapGenAllocator::Allocate(size); }
void Release(void *block) { MapGenAllocator::Free(block); }

/* typed call of the original 0x1A801DC0 (thiscall with ecx = the scan state, ret 0; not ported yet) */
typedef void (CC_THISCALL *ThisCall0)(void *self);
void CallScanOriginal(void *scan)
{
    reinterpret_cast<ThisCall0>(0x1A801DC0u)(scan);
}

/* virtual slot 0 of a CellField-family object (PlacePoints for CellField 0x1A801030, the walk field's own for 0x1A8060A0) */
void CallSlot0(void *obj)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    reinterpret_cast<ThisCall0>(vtable[0])(obj);
}

/* the palette: the three bytes of an entry, scaled by 31/255 (float 0x3DF8F8F9, read from the DLL) into 5-bit values */
float ColorScale()
{
    const uint32_t bits = 0x3DF8F8F9u;
    float scale;
    memcpy(&scale, &bits, sizeof scale);
    return scale;
}

uint16_t PaletteWord(uint8_t redByte, uint8_t greenByte, uint8_t blueByte)
{
    const float colorScale = ColorScale();
    const uint32_t red = static_cast<uint32_t>(FtolF(static_cast<float>(redByte) * colorScale));
    const uint32_t green = static_cast<uint32_t>(FtolF(static_cast<float>(greenByte) * colorScale));
    const uint32_t blue = static_cast<uint32_t>(FtolF(static_cast<float>(blueByte) * colorScale));
    return static_cast<uint16_t>((((red << 5) + green) << 5) + blue);
}

/* one draw of the generator state (0x1A80907C): calls++; state = state * 0x6C078965 + 1; (state >> 16) % divisor */
uint32_t NextRandom(uint32_t divisor)
{
    TerrainPasses::RandomState *randomState = TerrainPasses::Random();
    randomState->Calls += 1;
    randomState->State = randomState->State * 0x6C078965u + 1u;
    return (randomState->State >> 16) % divisor;
}

/* one diamond of the preview: the stack object of the listing (0x3C bytes), constructed and drawn at once */
void DrawShape(int32_t left, int32_t top, int32_t right, int32_t bottom, uint16_t color, int32_t side, WordGrid *grid)
{
    MapGenDiamondD shape;
    shape.Construct(left, top, right, bottom, static_cast<int32_t>(color), 0x14, side, grid);
    shape.DrawEdges();
}

} // namespace

/* 0x1A8031A0 (stdcall, ret 8)
 * Listing order: _controlfp; free the old field, scan state, point list and random state; host Init(0x200) (slot 1),
 * slot 4 (primary grid), slot 3 (side), slot 5 (secondary grid); params into the globals; the Mode-derived
 * height threshold; the random state; the map side scaled to n (a multiple of 4 near sqrt(side)/2); the scale and the
 * budget; the point records; the field (CellField or walk field) with its PlacePoints; the scan state; the point
 * positions in the host; _controlfp restore. */
int32_t RebuiltMapGenerator::InitRandomMap(IMapGeneratorHost *host, RandomMapParams *params)
{
    const unsigned saved = _controlfp(kControlSet, kControlMask);

    /* free the previous map */
    if (FieldObject() != nullptr) {
        FieldObject()->Grid.Release();
        Release(FieldObject());
        FieldObject() = nullptr;
    }
    if (MapGenGrid::Current() != nullptr) {
        MapGenGrid::Current()->Release();
        Release(MapGenGrid::Current());
        MapGenGrid::Current() = nullptr;
    }
    if (PointList() != nullptr) {
        for (uint32_t i = 0; i < static_cast<uint32_t>(PointCount()); ++i) {
            if (PointList()[i] != nullptr)
                Release(PointList()[i]);
        }
        Release(PointList());
        PointList() = nullptr;
    }
    if (TerrainPasses::Random() != nullptr) {
        Release(TerrainPasses::Random());
        TerrainPasses::Random() = nullptr;
    }

    /* host and terrain grids (the host calls: 1, 4, 3, 5) */
    TerrainPasses::MapObject() = host;
    host->Init(0x200);
    TerrainPasses::PrimaryGrid() = reinterpret_cast<TerrainPasses::Cell *>(host->PrimaryGrid());
    TerrainPasses::MapSide() = host->Side();
    TerrainPasses::SecondaryGrid() = reinterpret_cast<TerrainPasses::Cell *>(host->SecondaryGrid());

    /* the block */
    PointCount() = params->PointCount;
    PointList() = static_cast<MapGenPointTriple **>(Alloc(static_cast<unsigned>(PointCount()) * 4u));
    FieldExtent() = params->Extent + 9;
    MapGenPath::Divisor() = params->Divisor;
    PickMode() = params->Mode;
    Seed() = params->Seed;
    Flags44() = params->Flags;

    const int32_t side = TerrainPasses::MapSide();

    /* height threshold: (side * 0x88888889 high part, shifted by 3, plus 1 when negative) + 0x50, as a byte */
    const int64_t magic = static_cast<int64_t>(static_cast<int32_t>(0x88888889u)) * static_cast<int64_t>(side);
    int32_t thresholdBase = static_cast<int32_t>(magic >> 32) + side;
    thresholdBase >>= 3;
    thresholdBase += static_cast<uint32_t>(thresholdBase) >> 31;
    TerrainPasses::HeightThreshold() = static_cast<uint8_t>(thresholdBase + 0x50);

    /* the random state: {seed, 0} */
    TerrainPasses::RandomState *randomState = static_cast<TerrainPasses::RandomState *>(Alloc(8));
    if (randomState != nullptr) {
        randomState->State = Seed();
        randomState->Calls = 0;
    }
    TerrainPasses::Random() = randomState;

    /* n: sqrt(side) / 2 truncated, rounded to a multiple of 4 (up when side > 0x200, else down) */
    const float root = static_cast<float>(sqrt(static_cast<double>(side)));
    const int32_t rootHalfSide = Ftol(static_cast<double>(root) * 0.5);
    int32_t gridSide = rootHalfSide;
    const int32_t remainder = rootHalfSide % 4;
    if (remainder != 0)
        gridSide = (side > 0x200) ? rootHalfSide + 4 - remainder : rootHalfSide - remainder;

    MapGenPointList::Scale() = static_cast<float>(side - 100) / static_cast<float>(gridSide);
    Budget() = side / (0x96 - FieldExtent()) - static_cast<int32_t>(PointCount());

    /* the point records */
    const int32_t count = static_cast<int32_t>(PointCount());
    for (int32_t i = 0; i < count; ++i) {
        RandomMapParams::Entry *entry = &params->Entries[i];
        MapGenRecord *rec = static_cast<MapGenRecord *>(Alloc(0x20));
        if (rec != nullptr)
            rec->Construct(entry->Key, static_cast<uint8_t>(entry->Kind & 1));
        PointList()[i] = reinterpret_cast<MapGenPointTriple *>(rec);
    }

    /* the field: a CellField when Mode & 3 is 0, a walk field otherwise; both take n / 2 (listing 0x1A803455 / 0x1A80348C:
     * the value at E+4 is n, not the record or field pointer) */
    if ((PickMode() & 3) == 0) {
        CellField *field = static_cast<CellField *>(Alloc(0x10));
        FieldObject() = (field != nullptr) ? field->Construct(gridSide / 2, FieldExtent()) : nullptr;
    } else {
        MapGenWalkField *walk = static_cast<MapGenWalkField *>(Alloc(0x10));
        FieldObject() = (walk != nullptr) ? reinterpret_cast<CellField *>(walk->Construct(gridSide / 2, FieldExtent())) : nullptr;
    }
    CallSlot0(FieldObject());

    /* the scan state: its constructor 0x1A801D70 takes n (listing 0x1A8034CB reads E+4), not a pointer */
    MapGenScanState *scan = static_cast<MapGenScanState *>(Alloc(0x54));
    MapGenGrid::Current() = (scan != nullptr) ? reinterpret_cast<MapGenGrid *>(scan->Construct(gridSide)) : nullptr;
    CallScanOriginal(MapGenGrid::Current());

    /* the points: scale the field's (x, y) points into the host (SetTablePair index i + 1) */
    if (PointCount() != 0) {
        for (int32_t i = 0; i < static_cast<int32_t>(PointCount()); ++i) {
            int32_t pointX = 0;
            int32_t pointY = 0;
            PointList()[i]->GetFirst(&pointX, &pointY);
            float scaledXf = static_cast<float>(pointX);
            scaledXf = scaledXf + scaledXf;
            scaledXf = scaledXf + 1.0f;
            scaledXf = scaledXf * MapGenPointList::Scale();
            scaledXf = scaledXf + 50.0f;
            const int32_t scaledX = FtolF(scaledXf);
            float scaledYf = static_cast<float>(pointY);
            scaledYf = scaledYf + scaledYf;
            scaledYf = scaledYf + 1.0f;
            scaledYf = scaledYf * MapGenPointList::Scale();
            scaledYf = scaledYf + 50.0f;
            const int32_t scaledY = FtolF(scaledYf);
            PointList()[i]->SetSecond(scaledX, scaledY);
            host->SetTablePair(i + 1, scaledX, scaledY);
        }
    }

    return static_cast<int32_t>(_controlfp(saved, kControlMask));
}

/* 0x1A8035C0 (stdcall, ret 0xC)
 * Listing order: _controlfp; seed the random state; width W and side S = 2W; the four palette colours; the S*S buffer
 * filled with colour 7; scale s = (S - 40) / n and the draw range; the work grid; the first pass over the scan
 * cells (shapes with colours 0x10, drawn with random offsets); the second pass (colours by the cell value, with the
 * extra shapes); the 2x2 downsample into out with the optional transpose (Mode & 1) and mirror (Mode & 2); cleanup;
 * _controlfp restore. */
int32_t RebuiltMapGenerator::CreatePreview(void *unused, uint16_t *out, int32_t width)
{
    (void)unused;
    const unsigned saved = _controlfp(kControlSet, kControlMask);

    TerrainPasses::Random()->State = Seed();
    TerrainPasses::Random()->Calls = 0;
    PreviewWidth() = width;
    const int32_t bufferSide = 2 * width;

    /* palette entries 7, 0x10, 0x20, 0x40 (byte sources of the DLL's table) */
    const uint16_t colorBackground = PaletteWord(0x00, 0x16, 0x2F);
    const uint16_t colorCell = PaletteWord(0x00, 0x64, 0x00);
    const uint16_t colorRun = PaletteWord(0x28, 0x28, 0x1E);
    const uint16_t colorMark = PaletteWord(0x64, 0x46, 0x00);

    uint16_t *buffer = static_cast<uint16_t *>(Alloc(static_cast<unsigned>(2 * bufferSide * bufferSide)));
    PreviewWords() = buffer;
    for (int32_t i = 0; i < bufferSide * bufferSide; ++i)
        buffer[i] = colorBackground;

    MapGenGrid *cells = MapGenGrid::Current();
    const int32_t cellSide = cells->Side();
    const float cellScale = static_cast<float>(bufferSide - 40) / static_cast<float>(cellSide);
    const uint32_t range = static_cast<uint32_t>(FtolF(cellScale * 0.125f));

    /* the work grid, freed on a throw (funclet of state 0) and afterwards by the epilogue */
    WordGrid *grid = nullptr;
    {
        WordGrid *temp = static_cast<WordGrid *>(Alloc(0xC));
        msvc6::UnwindGuard freeTemp([&] {
            if (temp != nullptr)
                Release(temp);
        });
        grid = (temp != nullptr) ? temp->Construct(256) : nullptr;
        freeTemp.Dismiss();
    }

    const int32_t cellTotal = cellSide * cellSide;
    /* first pass: shapes of colour 0x10 at each cell with a non-zero value */
    for (int32_t i = 0; i < cellTotal; ++i) {
        const int32_t x = i % cellSide;
        const int32_t y = i / cellSide;
        const int32_t shapeX = FtolF(static_cast<float>(x) * cellScale + 20.0f);
        const int32_t shapeY = FtolF(static_cast<float>(y) * cellScale + 20.0f);
        if (cells->RawAt(i) == 0)
            continue;

        const float shapeXf = static_cast<float>(shapeX);
        const float shapeYf = static_cast<float>(shapeY);
        int32_t jitter = static_cast<int32_t>(NextRandom(range) + range);
        float jitterFloat = static_cast<float>(jitter);
        DrawShape(shapeX - jitter, shapeY - jitter, FtolF(shapeXf + jitterFloat + cellScale), FtolF(shapeYf + jitterFloat + cellScale), colorCell, bufferSide, grid);

        jitter = static_cast<int32_t>(NextRandom(range) + range);
        jitterFloat = static_cast<float>(jitter);
        DrawShape(shapeX - jitter, shapeY + jitter, FtolF(shapeXf + jitterFloat + cellScale), FtolF(shapeYf + jitterFloat + cellScale), colorCell, bufferSide, grid);

        const float cellBottomFloat = shapeYf + cellScale;
        jitter = static_cast<int32_t>(NextRandom(range) + range);
        jitterFloat = static_cast<float>(jitter);
        DrawShape(shapeX + jitter, shapeY - jitter, FtolF(shapeXf + jitterFloat + cellScale), FtolF(cellBottomFloat - jitterFloat), colorCell, bufferSide, grid);

        jitter = static_cast<int32_t>(NextRandom(range) + range);
        jitterFloat = static_cast<float>(jitter);
        DrawShape(shapeX + jitter, shapeY + jitter, FtolF(shapeXf + jitterFloat + cellScale), FtolF(shapeYf + jitterFloat + cellScale), colorCell, bufferSide, grid);

        DrawShape(shapeX, shapeY, FtolF(shapeXf + cellScale), FtolF(cellBottomFloat), colorCell, bufferSide, grid);
    }

    /* second pass: colour by the cell value, with the extra shapes for runs of 0x66 */
    for (int32_t i = 0; i < cellTotal; ++i) {
        const int32_t xi = i % cellSide;
        const int32_t yi = i / cellSide;
        const float cellXf = static_cast<float>(FtolF(static_cast<float>(xi) * cellScale + 20.0f));
        const float cellYf = static_cast<float>(FtolF(static_cast<float>(yi) * cellScale + 20.0f));
        const int32_t cellX = static_cast<int32_t>(cellXf);
        const int32_t cellY = static_cast<int32_t>(cellYf);
        const int32_t cellValue = cells->RawAt(i);
        if (cellValue == 0)
            continue;

        const uint16_t color = (cellValue == 0x66) ? colorRun : (cellValue == 0x6A) ? colorMark : colorCell;
        const int32_t cellRight = FtolF(cellXf + cellScale);
        const int32_t cellBottom = FtolF(cellYf + cellScale);
        DrawShape(cellX, cellY, cellRight, cellBottom, color, bufferSide, grid);

        if (cellValue == 0x66) {
            if (xi < cellSide - 1 && cells->RawAt(i + 1) == 0x66) {
                const int32_t leftX = FtolF(cellScale * 0.5f + cellXf);
                const int32_t rightX = Ftol(static_cast<double>(cellScale) * 1.5 + static_cast<double>(cellXf));
                DrawShape(leftX, cellY, rightX, cellBottom, color, bufferSide, grid);
            }
            if (i < (cellSide - 1) * cellSide && cells->RawAt(i + cellSide) == 0x66) {
                const int32_t topY = FtolF(cellScale * 0.5f + cellYf);
                const int32_t bottomY = Ftol(static_cast<double>(cellScale) * 1.5 + static_cast<double>(cellYf));
                DrawShape(cellX, topY, cellRight, bottomY, color, bufferSide, grid);
            }
        }
    }

    /* downsample: each output word is the average of a 2x2 block (per channel) */
    const uint16_t *src = buffer;
    for (int32_t y = 0; y < width; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            const uint32_t p00 = src[(2 * y) * bufferSide + 2 * x];
            const uint32_t p01 = src[(2 * y) * bufferSide + 2 * x + 1];
            const uint32_t p10 = src[(2 * y + 1) * bufferSide + 2 * x];
            const uint32_t p11 = src[(2 * y + 1) * bufferSide + 2 * x + 1];
            const uint32_t sumR = (p00 & 0x7C00) + (p01 & 0x7C00) + (p10 & 0x7C00) + (p11 & 0x7C00);
            const uint32_t sumG = (p00 & 0x3E0) + (p01 & 0x3E0) + (p10 & 0x3E0) + (p11 & 0x3E0);
            const uint32_t sumB = (p00 & 0x1F) + (p01 & 0x1F) + (p10 & 0x1F) + (p11 & 0x1F);
            out[y * width + x] = static_cast<uint16_t>(((sumR >> 2) & 0x7C00) + ((sumG >> 2) & 0x3E0) + ((sumB >> 2) & 0x1F));
        }
    }

    const int32_t mode = PickMode();
    if ((mode & 1) != 0) {
        for (int32_t i = 0; i < width; ++i)
            for (int32_t j = 0; j < i; ++j)
                out[j * width + i] = out[i * width + j];
    }
    if ((mode & 2) != 0) {
        for (int32_t i = 0; i < width; ++i)
            for (int32_t j = 0; j < width - i - 1; ++j)
                out[(width - j) * width - i - 1] = out[i * width + j];
    }

    /* cleanup: the work grid, then the buffer (its pointer stays in the global, as the DLL leaves it) */
    if (grid != nullptr) {
        grid->Free();
        Release(grid);
    }
    Release(buffer);

    return static_cast<int32_t>(_controlfp(saved, kControlMask));
}

/* 0x1A803180 (stdcall, ret 0xC; returns 1): the DllMain body; the module handle goes to 0x1A809040 for every reason */
int32_t RebuiltMapGenerator::StoreModuleHandle(void *module, uint32_t reason, void *reserved)
{
    (void)reason;
    (void)reserved;
    ModuleHandle() = module;
    return 1;
}

} // namespace mapgenerator
} // namespace engine

int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_StoreModuleHandle(void *module, uint32_t reason, void *reserved)
{
    int32_t result = engine::mapgenerator::RebuiltMapGenerator::StoreModuleHandle(module, reason, reserved);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_InitRandomMap(engine::mapgenerator::IMapGeneratorHost *host,
                                                                engine::mapgenerator::RandomMapParams *params)
{
    return engine::mapgenerator::RebuiltMapGenerator::InitRandomMap(host, params);
}

int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_CreatePreview(void *unused, uint16_t *out, int32_t width)
{
    return engine::mapgenerator::RebuiltMapGenerator::CreatePreview(unused, out, width);
}
