/*
 * MapGenWalkField.cpp - the constructor (0x1A806080) and the slot-2 routine (0x1A806610) of MapGenWalkField.
 */
#include "engine/mapgenerator/MapGenWalkField.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A806080 (thiscall, ret 8): push eax(arg2); push ecx(arg1); call 0x1A801000 with (size = arg1, extent = arg2);
 * mov [esi],0x1A8080D8; mov eax,esi; ret 8 */
MapGenWalkField *MapGenWalkField::Construct(int32_t size, int32_t extent)
{
    CellField::Construct(size, extent);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x1A8080D8u));
    return this;
}

/* 0x1A806610 (thiscall, ret 8):
 *   edx = y * [+0xC] + x (the cell index); cell = cells[idx] (4 bytes);
 *   if (kind == 0x10 || kind == 7) { kind = 0x10; value += 5 (byte add) }
 *   then Set (0x1A801D10) on the grid at [+0x20] with x - [+0x24], y - [+0x28], v = 1. */
void MapGenWalkField::Bump(int32_t x, int32_t y)
{
    MapGenCellMap::Cell *cell = &MapGenCellMap::Cells()[y * Extent + x];
    if (cell->Kind == engine::CellKind::Grass || cell->Kind == engine::CellKind::Water7) {
        cell->Kind = engine::CellKind::Grass;
        cell->Value = static_cast<uint8_t>(cell->Value + 5);
    }
    Target->Set(x - OriginX, y - OriginY, 1);
}

} /* namespace mapgenerator */
} /* namespace engine */

engine::mapgenerator::MapGenWalkField *CC_THISCALL MapGenHook_MapGenWalkField_Construct(engine::mapgenerator::MapGenWalkField *self, int32_t size, int32_t extent)
{
    return self->Construct(size, extent);
}

void CC_THISCALL MapGenHook_MapGenWalkField_Bump(engine::mapgenerator::MapGenWalkField *self, int32_t x, int32_t y)
{
    self->Bump(x, y);
}
