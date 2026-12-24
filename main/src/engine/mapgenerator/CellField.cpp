/*
 * CellField.cpp - engine::mapgenerator::CellField constructor (0x1A801000).
 */
#include "engine/mapgenerator/CellField.hpp"

#define MAPGEN_VT_CELLFIELD 0x1A80805Cu /* CellField vtable in .rdata */

namespace engine {
namespace mapgenerator {

/* 0x1A801000: mov eax,[esp+4]; push esi; mov esi,ecx; push eax; lea ecx,[esi+4]; call 0x1A802A40 (MapGenGrid::Allocate);
 * mov ecx,[esp+0xC]; mov [esi],0x1A80805C; mov [esi+0xC],ecx; mov eax,esi; pop esi; ret 8 */
CellField *CellField::Construct(int size, int extent)
{
    Grid.Allocate(size);
    Extent  = extent;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(MAPGEN_VT_CELLFIELD));
    return this;
}

} // namespace mapgenerator
} // namespace engine

engine::mapgenerator::CellField *CC_THISCALL MapGenHook_CellField_Construct(engine::mapgenerator::CellField *self, int size, int extent)
{
    return self->Construct(size, extent);
}
