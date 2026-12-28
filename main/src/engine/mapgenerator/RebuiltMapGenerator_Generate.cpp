/*
 * RebuiltMapGenerator_Generate.cpp - GenerateRandomMap (0x1A8042B0, stdcall, ret 4) of MapGenerator.dll.
 *
 * Frame offsets in the comments are relative to F, the esp after the prologue's push ebx (frame size 0xFCF4).
 *
 * Floating point: the function sets the control word to 24-bit precision, round to nearest, before its first float
 * operation. Every x87 operation of the listing then rounds as a single-precision operation does, and all integer operands are
 * small enough to be exact, so plain float arithmetic in the listing's operand order gives the same bits. _ftol truncates,
 * as the conversion to int does.
 *
 * SEH (handler 0x1A807F74, FuncInfo 0x1A8081B8, 3 states, no catch): state 0 frees the block of the work grid while it is
 * constructed; states 1 and 2 release the arrays of the point list on the stack while its segments are walked.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "engine/CellKind.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"
#include "engine/mapgenerator/GenerateState.hpp"
#include "engine/mapgenerator/MapGenAllocator.hpp"
#include "engine/mapgenerator/MapGenDiamondC.hpp"
#include "engine/mapgenerator/MapGenDiamondE.hpp"
#include "engine/mapgenerator/MapGenDiamondF.hpp"
#include "engine/mapgenerator/MapGenGrid.hpp"
#include "engine/mapgenerator/MapGenPath.hpp"
#include "engine/mapgenerator/MapGenPointList.hpp"
#include "engine/mapgenerator/MapGenPointTriple.hpp"
#include "engine/mapgenerator/MapGenRandomSource.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

namespace {

/* the codes of the scan grid (MapGenGrid) that the shapes are chosen by; the names follow from what is drawn for them
 * (guesses) */
const int32_t kFieldEmpty = 0;
const int32_t kFieldOpen = 1;
const int32_t kFieldForest = 0x65;
const int32_t kFieldMountain = 0x66;
const int32_t kFieldStones = 0x68;
const int32_t kFieldFish = 0x69;
const int32_t kFieldSwamp = 0x6A;

/* the temporary kinds of the border passes (no CellKind of their own) */
const unsigned kMarkFirst = 0xFF;
const unsigned kMarkSecond = 0xFE;

/* the margin argument of the diamond shapes (the sixth of MapGenDiamond::Construct, or the ninth of the E and F shapes) */
const int32_t kShapeHeight = 0x32;

/* the bits of the pick mode (0x1A809054) */
const uint8_t kMirrorDiagonal = 1;
const uint8_t kMirrorAntiDiagonal = 2;

unsigned KindArg(engine::CellKind kind) { return static_cast<unsigned>(kind); }

float Scale() { return MapGenPointList::Scale(); }

/* _ftol: truncation */
int32_t Truncate(float value) { return static_cast<int32_t>(value); }

/* fild v; fmul Scale; fadd 50.0f; _ftol: the map coordinate of a scan coordinate */
int32_t MapCoordinate(int32_t v) { return Truncate(static_cast<float>(v) * Scale() + 50.0f); }

/* one draw of the generator state at 0x1A80907C: calls++, state = state * 0x6C078965 + 1; returns state >> 16 */
uint32_t Draw()
{
    TerrainPasses::RandomState *random = TerrainPasses::Random();
    random->Calls += 1;
    random->State = random->State * 0x6C078965u + 1u;
    return random->State >> 16;
}

/* the common cell test of the point clouds: 0 <= x, y < map side (the side is read at every test) */
bool InsideMap(int32_t x, int32_t y)
{
    return x >= 0 && x < TerrainPasses::MapSide() && y >= 0 && y < TerrainPasses::MapSide();
}

/* a MapGenDiamondF on the stack, constructed (0x1A802F60) and drawn (0x1A8017E0) */
void DrawShaded(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t shade, engine::CellKind kind)
{
    MapGenDiamondF shape;
    shape.Construct(x0, y0, x1, y1, shade, static_cast<int32_t>(kind), kShapeHeight, TerrainPasses::MapSide(),
                    RebuiltMapGenerator::WorkGrid());
    shape.DrawEdges();
}

/* a MapGenDiamondE on the stack (0x1A8067C0): the square from (px, py) with the side Scale; firstId, idCount and chanceSub
 * are its arguments 5..7, kind its argument 8 (the kind group the objects are put on) */
void DrawObjects(int32_t px, int32_t py, int32_t firstId, int32_t idCount, int32_t chanceSub, engine::CellKind kind)
{
    const int32_t y1 = Truncate(static_cast<float>(py) + Scale());
    const int32_t x1 = Truncate(static_cast<float>(px) + Scale());
    MapGenDiamondE shape;
    shape.Construct(px, py, x1, y1, firstId, idCount, chanceSub, static_cast<int32_t>(kind), kShapeHeight,
                    TerrainPasses::MapSide(), RebuiltMapGenerator::WorkGrid());
    shape.DrawEdges();
}

/* WalkSegments under the SEH state of the listing: the arrays are released after the walk, also on a throw */
void WalkAndRelease(MapGenPointList &points)
{
    msvc6::UnwindGuard release([&] { points.ReleaseArrays(); });
    points.WalkSegments();
}

typedef unsigned (CC_CDECL *ControlFpFn)(unsigned newValue, unsigned mask);

/* the DLL's _controlfp, through its import slot */
unsigned ControlFp(unsigned newValue, unsigned mask)
{
    return reinterpret_cast<ControlFpFn>(IAT_PTR(0x1A808010))(newValue, mask);
}

const unsigned kControlMask = 0x30F031F;

} /* namespace */

/* 0x1A8042B0 (stdcall, ret 4) */
int32_t RebuiltMapGenerator::GenerateRandomMap(IMapGeneratorHost *host)
{
    if (TerrainPasses::PrimaryGrid() == nullptr)
        return 0;

    const unsigned saved = ControlFp(0xA031F, kControlMask);

    GenerateState state;
    GenerateSetup(host, state);
    DrawLandShapes(state);
    DrawMountainShapes(state);
    DrawDesertAndMeadowShapes(state);
    ConvertBorderKinds();
    CarveRivers(state);
    PlaceMineralSpots();
    FinishTerrain();
    ClearStartAreas();

    static_cast<IMapGeneratorHost *>(TerrainPasses::MapObject())->MarkCellsByKindTable(); /* slot 2 */

    if (Flags44() == 0)
        PlaceObjects(state);

    ReleaseGenerator();

    /* 1A80597A: the globals are cleared before the control word is restored; mov al,1 over the result */
    const unsigned restored = ControlFp(saved, kControlMask);
    return static_cast<int32_t>((restored & 0xFFFFFF00u) | 1u);
}

/* listing 1A8042F2..1A8043B9: the random state is reset to the seed and the host is stored before the work grid is allocated
 * (12 bytes, operator new) and built with 0x100. Then side W, cell count W*W, scale = float(MapSide - 100) / W, budget =
 * MapSide / (150 - FieldExtent) (idiv) - PointCount, radius = (int)(scale * 0.5f). */
void RebuiltMapGenerator::GenerateSetup(IMapGeneratorHost *host, GenerateState &state)
{
    TerrainPasses::RandomState *random = TerrainPasses::Random();
    random->State = Seed();
    random->Calls = 0;

    TerrainPasses::MapObject() = host;

    void *block = MapGenAllocator::Allocate(12);
    WordGrid *grid = nullptr;
    if (block != nullptr) {
        msvc6::UnwindGuard onThrow([&] { MapGenAllocator::Free(block); });
        grid = static_cast<WordGrid *>(block)->Construct(0x100);
        onThrow.Dismiss();
    }
    WorkGrid() = grid;

    const int32_t side = MapGenGrid::Current()->Side();
    const int32_t mapSide = TerrainPasses::MapSide();
    const int32_t divisor = 0x96 - FieldExtent();
    const float scale = static_cast<float>(mapSide - 100) / static_cast<float>(side);
    MapGenPointList::Scale() = scale;
    Budget() = mapSide / divisor - static_cast<int32_t>(PointCount());

    state.Side = side;
    state.CellCount = side * side;
    state.Radius = Truncate(scale * 0.5f);
}

/* listing 1A8043BD..1A80474F: for every set cell of the scan grid six shaded shapes of grass (the first one only when the
 * cells to the right, below and below right are set too). The draws are taken modulo the radius (unsigned). */
void RebuiltMapGenerator::DrawLandShapes(const GenerateState &state)
{
    const int32_t side = state.Side;
    const int32_t radius = state.Radius;
    const uint32_t range = static_cast<uint32_t>(radius);

    for (int32_t i = 0; i < state.CellCount; ++i) {
        const int32_t cx = i % side;
        const int32_t px = MapCoordinate(cx);
        const int32_t py = MapCoordinate(i / side);
        MapGenGrid *field = MapGenGrid::Current();
        if (field->RawAt(i) == kFieldEmpty)
            continue;

        if (i < (side - 1) * side && cx != side - 1 && MapGenGrid::Current()->RawAt(i + 1) != 0
            && MapGenGrid::Current()->RawAt(i + side) != 0 && MapGenGrid::Current()->RawAt(i + side + 1) != 0) {
            const int32_t y1 = Truncate(static_cast<float>(py + radius) + Scale());
            const int32_t x1 = Truncate(static_cast<float>(px + radius) + Scale());
            DrawShaded(px + radius, py + radius, x1, y1, 1, engine::CellKind::Grass); /* F+0x7C */
        }

        { /* 1A8044FC */
            const int32_t jitter = static_cast<int32_t>(Draw() % range);
            DrawShaded(px + jitter - radius, py + jitter - radius, px + jitter + radius, py + jitter + radius, 1, engine::CellKind::Grass);
        }

        const float pyf = static_cast<float>(py); /* F+0x18 */
        { /* 1A804557 */
            const int32_t jitter = static_cast<int32_t>(Draw() % range);
            const int32_t y1 = Truncate((Scale() * 1.5f + pyf) - static_cast<float>(jitter));
            DrawShaded(px + jitter - radius, py - jitter + radius, px + jitter + radius, y1, 1, engine::CellKind::Grass);
        }

        const float pxf = static_cast<float>(px); /* F+0xC */
        { /* 1A8045DC */
            const int32_t jitter = static_cast<int32_t>(Draw() % range);
            const int32_t x1 = Truncate((Scale() * 1.5f + pxf) - static_cast<float>(jitter));
            DrawShaded(px - jitter + radius, py + jitter - radius, x1, py + jitter + radius, 1, engine::CellKind::Grass);
        }

        { /* 1A804664 */
            const int32_t jitter = static_cast<int32_t>(Draw() % range);
            const float step = Scale() * 1.5f;
            const float jitterFloat = static_cast<float>(jitter);
            const int32_t y1 = Truncate((step + pyf) - jitterFloat);
            const int32_t x1 = Truncate((step + pxf) - jitterFloat);
            DrawShaded(px - jitter + radius, py - jitter + radius, x1, y1, 1, engine::CellKind::Grass);
        }

        { /* 1A8046F2 */
            const int32_t y1 = Truncate(pyf + Scale());
            const int32_t x1 = Truncate(pxf + Scale());
            DrawShaded(px, py, x1, y1, 1, engine::CellKind::Grass);
        }
    }
}

/* listing 1A804755..1A8049E8: for every mountain cell (0x66) a MapGenDiamondC. Each of the four neighbours that continues the
 * range widens one side by (int)(Scale * 0.5f) instead of 1; left and above count when the neighbour is 1 or 0x66, right and
 * below only when it is 0x66. The calls of 0x1A802B20 (a bare ret 8) on neighbours of code 1 do nothing and are left out.
 * Two draws are taken; both remainders use the state after the second. */
void RebuiltMapGenerator::DrawMountainShapes(const GenerateState &state)
{
    const int32_t side = state.Side;
    const int32_t cellCount = state.CellCount;

    for (int32_t i = 0; i < cellCount; ++i) {
        if (MapGenGrid::Current()->RawAt(i) != kFieldMountain)
            continue;

        const int32_t px = MapCoordinate(i % side);
        const int32_t py = MapCoordinate(i / side);
        int32_t left = 1;  /* F+0x10 */
        int32_t up = 1;    /* F+0xC */
        int32_t right = 1; /* F+0x18 */
        int32_t down = 1;  /* F+8 */

        int32_t neighbourIndex = i - 1;
        if (neighbourIndex > 0 && (MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldOpen || MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldMountain))
            left = Truncate(Scale() * 0.5f);
        neighbourIndex = i - side;
        if (neighbourIndex > 0 && (MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldOpen || MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldMountain))
            up = Truncate(Scale() * 0.5f);
        neighbourIndex = i + 1;
        if (neighbourIndex < cellCount && MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldMountain)
            right = Truncate(Scale() * 0.5f);
        neighbourIndex = i + side;
        if (neighbourIndex < cellCount && MapGenGrid::Current()->RawAt(neighbourIndex) == kFieldMountain)
            down = Truncate(Scale() * 0.5f);

        Draw();
        const uint32_t high = Draw();
        const int32_t y1 = Truncate(static_cast<float>(down + py) + Scale());
        const int32_t x1 = Truncate(static_cast<float>(right + px) + Scale());
        const int32_t y0 = py - static_cast<int32_t>(high % static_cast<uint32_t>(up));
        const int32_t x0 = px - static_cast<int32_t>(high % static_cast<uint32_t>(left));

        MapGenDiamondC shape; /* F+0x7C */
        shape.Construct(x0, y0, x1, y1, kShapeHeight, TerrainPasses::MapSide(), WorkGrid());
        shape.DrawEdges();
    }
}

/* listing 1A8049EE..1A804BA5: swamps (0x6A) get one shape of kind 0x40; cells of code 1 or 0x68 get, on one draw in six, a
 * shape of kind 0x18 */
void RebuiltMapGenerator::DrawDesertAndMeadowShapes(const GenerateState &state)
{
    const int32_t side = state.Side;

    for (int32_t i = 0; i < state.CellCount; ++i) {
        const int32_t px = MapCoordinate(i % side);
        const int32_t py = MapCoordinate(i / side);
        const float pxf = static_cast<float>(px);
        const float pyf = static_cast<float>(py);

        if (MapGenGrid::Current()->RawAt(i) == kFieldSwamp) {
            const float inset = Scale() * 0.25f;
            const int32_t y1 = Truncate(pyf + Scale());
            const int32_t x1 = Truncate(pxf + Scale());
            const int32_t y0 = Truncate(inset + pyf);
            const int32_t x0 = Truncate(inset + pxf);
            DrawShaded(x0, y0, x1, y1, 0, engine::CellKind::Desert); /* F+0x7C */
        } else if (MapGenGrid::Current()->RawAt(i) == kFieldOpen || MapGenGrid::Current()->RawAt(i) == kFieldStones) {
            if (Draw() % 6u > 4u) {
                const float inset = Scale() * 0.5f;
                const int32_t y1 = Truncate(pyf + Scale());
                const int32_t x1 = Truncate(pxf + Scale());
                const int32_t y0 = Truncate(pyf + inset);
                const int32_t x0 = Truncate(pxf + inset);
                DrawShaded(x0, y0, x1, y1, 0, engine::CellKind::GrassPatchy); /* F+0x3C */
            }
        }
    }
}

/* listing 1A804BAB..1A804CB6: the border passes over the primary grid (cdecl calls, the listing pushes the last argument
 * first). The host's slot 8 chooses Shore or Beach. */
void RebuiltMapGenerator::ConvertBorderKinds()
{
    using engine::CellKind;

    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Desert), KindArg(CellKind::Water7), KindArg(CellKind::Grass));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Desert), KindArg(CellKind::Rock), KindArg(CellKind::Grass));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::GrassPatchy), KindArg(CellKind::Water7), KindArg(CellKind::Grass));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::GrassPatchy), KindArg(CellKind::Rock), KindArg(CellKind::Grass));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Water7), KindArg(CellKind::Grass), kMarkFirst);
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Water7), kMarkFirst, kMarkSecond);
    TerrainPasses::ReplaceKindInside(kMarkFirst, KindArg(CellKind::Beach));

    /* test al,al: only the low byte of the slot's result */
    const bool shore = static_cast<uint8_t>(static_cast<IMapGeneratorHost *>(TerrainPasses::MapObject())->ReturnFalse()) != 0;
    TerrainPasses::ReplaceKindInside(kMarkSecond, KindArg(shore ? CellKind::Shore : CellKind::Beach));

    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Rock), KindArg(CellKind::Grass), KindArg(CellKind::GrassStony));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Rock), KindArg(CellKind::GrassStony), KindArg(CellKind::RockDark));

    const bool shore2 = static_cast<uint8_t>(static_cast<IMapGeneratorHost *>(TerrainPasses::MapObject())->ReturnFalse()) != 0;
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Water7), KindArg(shore2 ? CellKind::Shore : CellKind::Beach), kMarkFirst);

    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), kMarkFirst, KindArg(CellKind::Water1));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), KindArg(CellKind::Water1), KindArg(CellKind::Water2));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), KindArg(CellKind::Water2), KindArg(CellKind::Water3));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), KindArg(CellKind::Water3), KindArg(CellKind::Water4));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), KindArg(CellKind::Water4), KindArg(CellKind::Water5));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Water7), KindArg(CellKind::Water5), KindArg(CellKind::Water6));
    TerrainPasses::ReplaceKindInside(kMarkFirst, KindArg(CellKind::Water0));
}

/* listing 1A804CBB..1A804E30: a two-point path from the first point of every start point (half as many, rounded up, when a
 * mirror bit is set), then Budget paths of two points from random cells of the scan grid that are neither 0 nor 0x66.
 * (The 1/2 computed at 1A804CE3 for both mirror bits is overwritten at 1A804CF5.) */
void RebuiltMapGenerator::CarveRivers(const GenerateState &state)
{
    const int32_t pointCount = static_cast<int32_t>(PointCount());
    const int32_t mode = PickMode();
    int32_t rivers = pointCount;
    if ((mode & (kMirrorDiagonal | kMirrorAntiDiagonal)) != 0)
        rivers = Truncate((static_cast<float>(pointCount) + 1.0f) * 0.5f);

    MapGenPointList path; /* F+0x20 */
    for (int32_t i = 0; i < rivers; ++i) {
        int32_t x = 0;
        int32_t y = 0;
        PointList()[i]->GetFirst(&x, &y);
        path.InitPair(x * 2, y * 2);
        WalkAndRelease(path); /* state 1 */
    }

    for (int32_t i = 0; i < Budget(); ++i) {
        int32_t x;
        int32_t y;
        for (;;) {
            /* div by the side: the draws are unsigned */
            x = static_cast<int32_t>(Draw() % static_cast<uint32_t>(state.Side));
            y = static_cast<int32_t>(Draw() % static_cast<uint32_t>(state.Side));
            if (MapGenGrid::Current()->CellAt(x, y) == kFieldEmpty)
                continue;
            if (MapGenGrid::Current()->CellAt(x, y) == kFieldMountain)
                continue;
            break;
        }
        path.InitPath(x, y, 2);
        WalkAndRelease(path); /* state 2 */
    }
}

/* listing 1A804E36..1A805083: for every start point and each of three minerals, up to 50 tries for a rock cell without a
 * mineral near the point's third pair, then 16 cells of the random source around it get that mineral in byte 3 of the
 * secondary cell: (draw % (16 - divisor) + divisor) | mineral */
void RebuiltMapGenerator::PlaceMineralSpots()
{
    MapGenRandomSource source; /* F+0x2B8 */
    source.Build();

    if (PointCount() != 0) {
        int32_t point = 0;
        do {
            for (int32_t round = 0; round < 3; ++round) {
                int32_t tries = 0;
                int32_t x = 0;
                int32_t y = 0;
                for (;;) {
                    PointList()[point]->GetThird(&x, &y);
                    {
                        const uint32_t high = Draw();
                        const uint32_t remainder = high % static_cast<uint32_t>(Truncate(Scale()));
                        x = Truncate((static_cast<float>(x) * Scale() + static_cast<float>(remainder)) + 50.0f);
                    }
                    {
                        const uint32_t high = Draw();
                        const uint32_t remainder = high % static_cast<uint32_t>(Truncate(Scale()));
                        y = Truncate((static_cast<float>(y) * Scale() + static_cast<float>(remainder)) + 50.0f);
                    }
                    const int32_t index = y * TerrainPasses::MapSide() + x;
                    ++tries;
                    if (TerrainPasses::PrimaryGrid()[index].Kind == engine::CellKind::Rock
                        && TerrainPasses::SecondaryGrid()[index].Unk3 == 0)
                        break;
                    if (tries >= 50)
                        break;
                }

                uint8_t mineral = 0; /* F+7 */
                if (round == 0)
                    mineral = 0x10;
                else if (round == 1)
                    mineral = 0x20;
                else if (round == 2)
                    mineral = 0x50;

                source.Reset();
                for (int32_t k = 0; k < 0x10; ++k) {
                    const int32_t sampleX = source.NextValue() + x;
                    const int32_t sampleY = source.NextValue() + y;
                    if (!InsideMap(sampleX, sampleY))
                        continue;
                    if (TerrainPasses::PrimaryGrid()[sampleY * TerrainPasses::MapSide() + sampleX].Kind != engine::CellKind::Rock)
                        continue;
                    const uint32_t high = Draw();
                    const uint8_t divisor = MapGenPath::Divisor();
                    const uint32_t remainder = high % (0x10u - divisor);
                    TerrainPasses::SecondaryGrid()[sampleY * TerrainPasses::MapSide() + sampleX].Unk3 =
                        static_cast<uint8_t>(static_cast<uint8_t>(remainder + divisor) | mineral);
                }
            }
            ++point;
        } while (point < static_cast<int32_t>(PointCount()));
    }

    ScatterMinerals(source);
}

/* listing 1A80508A..1A8052EB: every rock cell may start a vein (one draw in 250 - 10 * divisor) of one of five minerals on
 * the cells of the source of PlaceMineralSpots around it; every cell of the water kinds 0..6 gets a random value */
void RebuiltMapGenerator::ScatterMinerals(MapGenRandomSource &source)
{
    const int32_t total = TerrainPasses::MapSide() * TerrainPasses::MapSide();
    for (int32_t i = 0; i < total; ++i) {
        if (TerrainPasses::PrimaryGrid()[i].Kind == engine::CellKind::Rock) {
            const uint32_t high = Draw();
            const uint32_t chance = 0xFAu - static_cast<uint32_t>(MapGenPath::Divisor()) * 10u;
            if (high % chance == 0) {
                const uint8_t roll = static_cast<uint8_t>(Draw() % 0x14u);
                uint8_t mineral = 1;
                uint8_t cells = 0;
                if (roll < 7) {
                    mineral = 0x10;
                    cells = 0x30;
                } else if (roll < 0xC) {
                    mineral = 0x20;
                    cells = 0x18;
                } else if (roll < 0xF) {
                    mineral = 0x30;
                    cells = 0x12;
                } else if (roll < 0x11) {
                    mineral = 0x40;
                    cells = 0x18;
                } else if (roll < 0x14) {
                    mineral = 0x50;
                    cells = 0x18;
                }

                const int32_t x = i % TerrainPasses::MapSide();
                const int32_t y = i / TerrainPasses::MapSide();
                source.Reset();
                for (int32_t k = cells; k > 0; --k) {
                    const int32_t sampleX = source.NextValue() + x;
                    const int32_t sampleY = source.NextValue() + y;
                    if (!InsideMap(sampleX, sampleY))
                        continue;
                    const int32_t index = sampleY * TerrainPasses::MapSide() + sampleX;
                    if (TerrainPasses::PrimaryGrid()[index].Kind != engine::CellKind::Rock
                        || TerrainPasses::SecondaryGrid()[index].Unk3 != 0)
                        continue;
                    const uint32_t draw = Draw();
                    const uint8_t divisor = MapGenPath::Divisor();
                    const uint32_t remainder = draw % (0x10u - divisor);
                    TerrainPasses::SecondaryGrid()[sampleY * TerrainPasses::MapSide() + sampleX].Unk3 =
                        static_cast<uint8_t>(static_cast<uint8_t>(remainder + divisor) | mineral);
                }
            }
        }

        /* 1A80527D: the water kinds 0..6 get a random value without a mineral */
        if (static_cast<uint8_t>(TerrainPasses::PrimaryGrid()[i].Kind) <= static_cast<uint8_t>(engine::CellKind::Water6)) {
            const uint32_t high = Draw();
            const uint8_t divisor = MapGenPath::Divisor();
            const uint32_t remainder = high % (0x10u - divisor);
            TerrainPasses::SecondaryGrid()[i].Unk3 = static_cast<uint8_t>(remainder + divisor);
        }
    }
}

/* listing 1A8052F1..1A80534D: the mirrors of the pick mode, the height smoothing and the last kind passes */
void RebuiltMapGenerator::FinishTerrain()
{
    using engine::CellKind;

    if ((static_cast<uint8_t>(PickMode()) & kMirrorDiagonal) != 0)
        TerrainPasses::TransposeGridsAboveDiagonal();
    if ((static_cast<uint8_t>(PickMode()) & kMirrorAntiDiagonal) != 0)
        TerrainPasses::MirrorGridsAntiDiagonal();
    TerrainPasses::SmoothHeights();
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Snow), KindArg(CellKind::Rock), KindArg(CellKind::RockLight));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Snow), KindArg(CellKind::RockLight), KindArg(CellKind::SnowRocky));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::GrassPatchy), KindArg(CellKind::Grass), KindArg(CellKind::GrassPlain));
    TerrainPasses::ConvertEdgeKind(KindArg(CellKind::Desert), KindArg(CellKind::Grass), KindArg(CellKind::GrassDry));
    TerrainPasses::ExpandKindRandomly(KindArg(CellKind::Desert), KindArg(CellKind::GrassDry), KindArg(CellKind::DesertGrassy));
}

/* listing 1A805352..1A805412: 96 cells of a fresh random source around the second pair of every start point become plain
 * grass without a mineral */
void RebuiltMapGenerator::ClearStartAreas()
{
    for (int32_t point = 0; point < static_cast<int32_t>(PointCount()); ++point) {
        int32_t x = 0; /* F+0x10 */
        int32_t y = 0; /* F+8 */
        PointList()[point]->GetSecond(&x, &y);

        MapGenRandomSource source; /* F+0x7FD8 */
        source.Build();
        source.Reset();
        for (int32_t k = 0; k < 0x60; ++k) {
            const int32_t sampleX = source.NextValue() + x;
            const int32_t sampleY = source.NextValue() + y;
            if (!InsideMap(sampleX, sampleY))
                continue;
            TerrainPasses::PrimaryGrid()[sampleY * TerrainPasses::MapSide() + sampleX].Kind = engine::CellKind::Grass;
            TerrainPasses::SecondaryGrid()[sampleY * TerrainPasses::MapSide() + sampleX].Unk3 = 0;
        }
    }
}

/* listing 1A805430..1A8058C6: the object shapes of every cell of the scan grid, by its code (the low byte of RawAt) */
void RebuiltMapGenerator::PlaceObjects(const GenerateState &state)
{
    using engine::CellKind;

    const int32_t side = state.Side;

    for (int32_t i = 0; i < state.CellCount; ++i) {
        const int32_t px = MapCoordinate(i % side);
        const int32_t py = MapCoordinate(i / side);
        const uint8_t code = static_cast<uint8_t>(MapGenGrid::Current()->RawAt(i));

        if (code == kFieldStones) {
            const int32_t chance = static_cast<int32_t>(Draw() % 0x19u) + 0x3C;
            DrawObjects(px, py, 1, 0xA, chance, CellKind::Grass);    /* F+0x1D8 */
            DrawObjects(px, py, 0xAE, 4, 0x28, CellKind::Grass);     /* F+0x248 */
            DrawObjects(px, py, 0xB5, 3, 5, CellKind::Grass);        /* F+0x198 */
        } else if (code == kFieldFish) {
            DrawObjects(px, py, 0x7C, 0xB, 0x5A, CellKind::Grass);   /* F+0xD8 */
        }

        if (code == kFieldStones || code == kFieldFish || code == kFieldOpen || code == kFieldForest) {
            DrawObjects(px, py, 0x4C, 0xA, 0x50, CellKind::Grass);   /* F+0x158 */
            DrawObjects(px, py, 0x2B, 7, 5, CellKind::Grass);        /* F+0x118 */
        }

        if (code == kFieldOpen) {
            if (Draw() % 0xAu == 0)
                DrawObjects(px, py, 0xB8, 5, 0x50, CellKind::Grass); /* F+0x3C */
        }
        if (code == kFieldOpen || code == kFieldStones || code == kFieldFish) {
            if (Draw() % 0x14u == 0)
                DrawObjects(px, py, 0x38, 0x14, 2, CellKind::Grass); /* F+0x7C */
        }

        if (code == kFieldSwamp) {
            DrawObjects(px, py, 0x34, 2, -300, CellKind::Desert);    /* F+0x280 */
            DrawObjects(px, py, 0x78, 3, 0, CellKind::Desert);       /* F+0x210 */
        }
    }
}

/* listing 1A8058CC..1A8059A8: frees the work grid, the field object, the scan grid, the point list and the random state, then
 * clears the globals. Only the random state's pointer is cleared at once. */
void RebuiltMapGenerator::ReleaseGenerator()
{
    WordGrid *work = WorkGrid();
    if (work != nullptr) {
        work->Free();
        MapGenAllocator::Free(work);
    }
    CellField *field = FieldObject();
    if (field != nullptr) {
        field->Grid.Release();
        MapGenAllocator::Free(field);
    }
    MapGenGrid *scan = MapGenGrid::Current();
    if (scan != nullptr) {
        scan->Release();
        MapGenAllocator::Free(scan);
    }
    if (PointList() != nullptr) {
        for (int32_t i = 0; i < static_cast<int32_t>(PointCount()); ++i) {
            MapGenPointTriple *point = PointList()[i];
            if (point != nullptr)
                MapGenAllocator::Free(point);
        }
        MapGenAllocator::Free(PointList());
    }
    if (TerrainPasses::Random() != nullptr) {
        MapGenAllocator::Free(TerrainPasses::Random());
        TerrainPasses::Random() = nullptr;
    }

    PointList() = nullptr;
    WorkGrid() = nullptr;
    MapGenGrid::Current() = nullptr;
    FieldObject() = nullptr;
    TerrainPasses::PrimaryGrid() = nullptr;
    TerrainPasses::SecondaryGrid() = nullptr;
    TerrainPasses::MapObject() = nullptr;
}

} /* namespace mapgenerator */
} /* namespace engine */

int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_GenerateRandomMap(engine::mapgenerator::IMapGeneratorHost *host)
{
    return engine::mapgenerator::RebuiltMapGenerator::GenerateRandomMap(host);
}
