/*
 * CellField.hpp - engine::mapgenerator::CellField (MapGenerator.dll, vtable 0x1A80805C): a byte grid with an extent.
 * Layout: +0 vtable (0x1A80805C), +4 Grid (MapGenGrid, 8 bytes), +0xC Extent (the second constructor argument).
 * 16 bytes. The big generator 0x1A801030 (thiscall, a port is pending) works on this object.
 */
#ifndef S4R_MAPGENERATOR_CELLFIELD_HPP
#define S4R_MAPGENERATOR_CELLFIELD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenGrid.hpp"

namespace engine {
namespace mapgenerator {

class CellField {
public:
    void     *vtable; /* +0: 0x1A80805C */
    MapGenGrid Grid; /* +4 */
    int       Extent; /* +0xC */

    /* 0x1A801000 (thiscall, ret 8): Grid.Allocate(size), then Extent = extent and the vtable; returns this */
    CellField *Construct(int size, int extent);
};

static_assert(offsetof(CellField, vtable) == 0x0, "CellField::vtable");
static_assert(offsetof(CellField, Grid) == 0x4, "CellField::Grid");
static_assert(offsetof(CellField, Extent) == 0xC, "CellField::Extent");
static_assert(sizeof(CellField) == 0x10, "CellField size");

} // namespace mapgenerator
} // namespace engine

/* hook thunk (the replacement installed at 0x1A801000) */
engine::mapgenerator::CellField *CC_THISCALL MapGenHook_CellField_Construct(engine::mapgenerator::CellField *self, int size, int extent);

#endif
