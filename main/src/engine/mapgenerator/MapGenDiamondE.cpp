/*
 * MapGenDiamondE.cpp - the constructor of MapGenDiamondE (0x1A8067C0).
 */
#include "engine/mapgenerator/MapGenDiamondE.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"
#include "engine/mapgenerator/MapGenLcg.hpp"
#include "engine/mapgenerator/TerrainPasses.hpp"

namespace engine {
namespace mapgenerator {

namespace {

typedef void (CC_THISCALL *MapObjectSlot6Fn)(void *self, int32_t first, int32_t second, int32_t id);

int32_t AbsOf(int32_t value)
{
    return value < 0 ? -value : value;
}

/* slot 6 (offset 0x18) of the vtable of the map object (the DLL global at 0x1A809058), called with three arguments */
void CallMapObjectSlot6(void *obj, int32_t first, int32_t second, int32_t id)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(obj);
    reinterpret_cast<MapObjectSlot6Fn>(vt[6])(obj, first, second, id);
}

} /* namespace */

/* 0x1A8067C0 (thiscall, ret 0x2C): the base constructor gets (left, top, right, bottom, paintValue, margin, side, grid); after it the vtable
 * 0x1A8080E8 and the three stored arguments firstId, idCount and rollPercent (from the stack after the call). */
MapGenDiamondE *MapGenDiamondE::Construct(int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t firstId, int32_t idCount, int32_t rollPercent,
                                          int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid)
{
    MapGenDiamond::Construct(left, top, right, bottom, paintValue, margin, side, grid);
    FirstId = firstId;
    IdCount = idCount;
    RollPercent = rollPercent;
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080E8u));
    return this;
}

/* 0x1A806820 (thiscall, ret 8). Listing: ebp = x (first argument), ebx = y (second argument); the locals tx and ty are
 * the two argument slots (the listing writes them there). Steps as in the header comment; the random divisions are unsigned
 * (div). The flag byte is set by any close point; the loop does not stop early. */
void MapGenDiamondE::Scatter(int32_t x, int32_t y)
{
    Grid->Set(x - OriginX, y - OriginY, 1);

    MapGenLcg *lcg = MapGenLcg::Current();
    const uint32_t seed = lcg->Next();
    const uint32_t divisor = static_cast<uint32_t>(100 - RollPercent);
    if ((seed >> 16) % divisor != 0)
        return;

    uint8_t tooClose = 0;
    for (uint32_t i = 0; i < TripleCount(); ++i) {
        int32_t pointX = 0;
        int32_t pointY = 0;
        TripleTable()[i]->GetSecond(&pointX, &pointY);
        if (AbsOf(x - pointX) < 7)
            tooClose = 1;
        else if (AbsOf(y - pointY) < 7)
            tooClose = 1;
    }
    if (tooClose != 0)
        return;

    MapGenCellMap::Cell *cells = MapGenCellMap::Cells();
    if ((static_cast<uint8_t>(cells[Side * y + x].Kind) & 0xF0) != PaintValue)
        return;

    const uint32_t secondSeed = lcg->Next();
    const int32_t id = FirstId + static_cast<int32_t>((secondSeed >> 16) % static_cast<uint32_t>(IdCount));

    CallMapObjectSlot6(TerrainPasses::MapObject(), x, y, id);
    if ((DrawFlags() & 1) != 0)
        CallMapObjectSlot6(TerrainPasses::MapObject(), y, x, id);
    if ((DrawFlags() & 2) != 0)
        CallMapObjectSlot6(TerrainPasses::MapObject(), Side - 1 - y, Side - 1 - x, id);
    if ((DrawFlags() & 1) != 0 && (DrawFlags() & 2) != 0)
        CallMapObjectSlot6(TerrainPasses::MapObject(), Side - 1 - x, Side - 1 - y, id);
}

} /* namespace mapgenerator */
} /* namespace engine */

void CC_THISCALL MapGenHook_MapGenDiamondE_Scatter(engine::mapgenerator::MapGenDiamondE *self, int32_t x, int32_t y)
{
    self->Scatter(x, y);
}

engine::mapgenerator::MapGenDiamondE *CC_THISCALL MapGenHook_MapGenDiamondE_Construct(engine::mapgenerator::MapGenDiamondE *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t firstId, int32_t idCount, int32_t rollPercent,
    int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid)
{
    return self->Construct(left, top, right, bottom, firstId, idCount, rollPercent, paintValue, margin, side, grid);
}
