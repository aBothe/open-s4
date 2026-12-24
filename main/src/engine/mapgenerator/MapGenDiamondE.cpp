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

typedef void (CC_THISCALL *MapObjectSlot6Fn)(void *self, int32_t a, int32_t b, int32_t c);

int32_t AbsOf(int32_t v)
{
    return v < 0 ? -v : v;
}

/* slot 6 (offset 0x18) of the vtable of the map object (the DLL global at 0x1A809058), called with three arguments */
void CallMapObjectSlot6(void *obj, int32_t a, int32_t b, int32_t c)
{
    void *const *vt = *reinterpret_cast<void *const *const *>(obj);
    reinterpret_cast<MapObjectSlot6Fn>(vt[6])(obj, a, b, c);
}

} /* namespace */

/* 0x1A8067C0 (thiscall, ret 0x2C): the base constructor gets (a1, a2, a3, a4, a8, a9, a10, a11); after it the vtable
 * 0x1A8080E8 and the three stored arguments a5, a6 and a7 (from the stack after the call). */
MapGenDiamondE *MapGenDiamondE::Construct(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
                                          int32_t a8, int32_t a9, int32_t a10, WordGrid *a11)
{
    MapGenDiamond::Construct(a1, a2, a3, a4, a8, a9, a10, a11);
    Value2C = a5;
    Value30 = a6;
    Value34 = a7;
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
    const uint32_t divisor = static_cast<uint32_t>(100 - Value34);
    if ((seed >> 16) % divisor != 0)
        return;

    uint8_t tooClose = 0;
    for (uint32_t i = 0; i < TripleCount(); ++i) {
        int32_t tx = 0;
        int32_t ty = 0;
        TripleTable()[i]->GetSecond(&tx, &ty);
        if (AbsOf(x - tx) < 7)
            tooClose = 1;
        else if (AbsOf(y - ty) < 7)
            tooClose = 1;
    }
    if (tooClose != 0)
        return;

    MapGenCellMap::Cell *cells = MapGenCellMap::Cells();
    if ((static_cast<uint8_t>(cells[Side * y + x].Kind) & 0xF0) != PaintValue)
        return;

    const uint32_t seed2 = lcg->Next();
    const int32_t id = Value2C + static_cast<int32_t>((seed2 >> 16) % static_cast<uint32_t>(Value30));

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
    int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7,
    int32_t a8, int32_t a9, int32_t a10, engine::mapgenerator::WordGrid *a11)
{
    return self->Construct(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
}
