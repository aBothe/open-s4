/* BuildingShape.hpp - the record of 199 dwords that 0x425850 (views::ViewRecordTable::CopyRecord) copies for a building
 * variant and slot type, as ObjectRecordList::SetPendingBuilding and PlaceBuilding read it. A layer holds one bit per
 * cell (bit 31 is column 0), one dword per row. The layer names are the kind that their pending cells get. */
#ifndef EDITOR_OBJECTS_BUILDINGSHAPE_HPP
#define EDITOR_OBJECTS_BUILDINGSHAPE_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace objects {

struct BuildingShape {
    int32_t hotColumn;            /* +0: the column of the shape that lies on the building's position */
    int32_t hotRow;               /* +4 */
    int32_t rows;                 /* +8: rows of the layers in use */
    uint32_t layerKind3[32];      /* +0xC */
    uint32_t layerKind5[32];      /* +0x8C */
    uint32_t layerKind1[32];      /* +0x10C */
    uint32_t layerKind11[32];     /* +0x18C (mines only) */
    uint32_t layerKind10[32];     /* +0x20C (mines only) */
    uint32_t layerKind12[32];     /* +0x28C (mines only) */
    int8_t followerOffsetX[8];    /* +0x30C: read for variant 0x22 (guess: things placed around the building) */
    int8_t followerOffsetY[8];    /* +0x314 */
};

static_assert(sizeof(BuildingShape) == 0x31C, "199 dwords");
static_assert(offsetof(BuildingShape, layerKind3) == 0xC, "BuildingShape::layerKind3");
static_assert(offsetof(BuildingShape, layerKind10) == 0x20C, "BuildingShape::layerKind10");
static_assert(offsetof(BuildingShape, followerOffsetX) == 0x30C, "BuildingShape::followerOffsetX");

} // namespace objects
} // namespace editor

#endif
