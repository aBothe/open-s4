/*
 * MapGenWalkField.hpp - a CellField with the vtable 0x1A8080D8 (constructor 0x1A806080). Its slot 0 places the points
 * mirrored.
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
    /* 0x1A806080 (thiscall, ret 8): CellField::Construct(size, extent) (0x1A801000); returns this */
    MapGenWalkField *Construct(int32_t size, int32_t extent);

    /* 0x1A8060A0 (thiscall, ret 0; vtable slot 0 of 0x1A8080D8): the field's first rounds of PickPair (flag 1) mark free cells with
     * 1 (count rounds), then N points are picked (flag 0, up to 40 tries each, mirrored by mode bits) and set on the point list
     * 0x1A809068 in the order of four index lists. See MapGenWalkFieldPoints.cpp. */
    void PlaceMirroredPoints();
    void PlacePoints() override { PlaceMirroredPoints(); }

    /* the float constants of the count: 0.25f (0x1A8080D0, both mode bits) and 0.5f (0x1A80808C, one bit) */
    static const float &CountScaleBoth() { static const float scale = 0.25f; return scale; }
    static const float &CountScaleSingle() { static const float scale = 0.5f; return scale; }

};

static_assert(sizeof(MapGenWalkField) == 0x10, "MapGenWalkField size");

} /* namespace mapgenerator */
} /* namespace engine */

#endif
