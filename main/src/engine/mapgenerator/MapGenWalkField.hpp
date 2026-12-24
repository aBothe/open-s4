/*
 * MapGenWalkField.hpp - a CellField with the vtable 0x1A8080D8 (constructor 0x1A806080). The constructor only builds the
 * CellField part; the owner sets the fields from +0x20 on. Bump() is slot 2 of the table (0x1A806610).
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENWALKFIELD_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENWALKFIELD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

class MapGenWalkField : public CellField {
public:
    /* 0x1A806080 (thiscall, ret 8): CellField::Construct(size, extent) (0x1A801000), then vtable 0x1A8080D8; returns this */
    MapGenWalkField *Construct(int32_t size, int32_t extent);

    /* 0x1A806610 (thiscall, ret 8; vtable slot 2): the cell at y * Extent + x gets its kind set
     * to 0x10 and its value raised by 5 when the kind was 0x10 or 7; then Target->Set(x - OriginX, y - OriginY, 1). */
    void Bump(int32_t x, int32_t y);

    /* 0x1A8060A0 (thiscall, ret 0; vtable slot 0 of 0x1A8080D8): the field's first rounds of PickPair (flag 1) mark free cells with
     * 1 (count rounds), then N points are picked (flag 0, up to 40 tries each, mirrored by mode bits) and set on the point list
     * 0x1A809068 in the order of four index lists. See MapGenWalkFieldPoints.cpp. */
    void PlaceMirroredPoints();

    /* the float constants of the count: 0.25f (0x1A8080D0, both mode bits) and 0.5f (0x1A80808C, one bit) */
    static float &CountScaleBoth() { return *reinterpret_cast<float *>(static_cast<uintptr_t>(0x1A8080D0u)); }
    static float &CountScaleSingle() { return *reinterpret_cast<float *>(static_cast<uintptr_t>(0x1A80808Cu)); }

    uint8_t Unnamed10[0x10]; /* +0x10 .. +0x1F: not written by the constructor */
    WordGrid *Target;        /* +0x20: the WordGrid that Bump marks */
    int32_t OriginX;         /* +0x24 */
    int32_t OriginY;         /* +0x28 */
};

static_assert(offsetof(MapGenWalkField, Target) == 0x20, "MapGenWalkField::Target");
static_assert(offsetof(MapGenWalkField, OriginX) == 0x24, "MapGenWalkField::OriginX");
static_assert(offsetof(MapGenWalkField, OriginY) == 0x28, "MapGenWalkField::OriginY");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunks (the replacements installed at 0x1A806080 and 0x1A806610) */
engine::mapgenerator::MapGenWalkField *CC_THISCALL MapGenHook_MapGenWalkField_Construct(engine::mapgenerator::MapGenWalkField *self, int32_t size, int32_t extent);
void CC_THISCALL MapGenHook_MapGenWalkField_Bump(engine::mapgenerator::MapGenWalkField *self, int32_t a1, int32_t a2);
/* hook thunk (the replacement installed at 0x1A8060A0, vtable slot 0 of MapGenWalkField) */
void CC_THISCALL MapGenHook_MapGenWalkField_PlaceMirroredPoints(engine::mapgenerator::MapGenWalkField *self);

#endif
