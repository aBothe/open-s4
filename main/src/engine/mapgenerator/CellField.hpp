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
#include "engine/mapgenerator/MapGenPointTriple.hpp"

namespace engine {
namespace mapgenerator {

class CellField {
public:
    void     *vtable; /* +0: 0x1A80805C */
    MapGenGrid Grid; /* +4 */
    int       Extent; /* +0xC */

    /* 0x1A801000 (thiscall, ret 8): Grid.Allocate(size), then Extent = extent and the vtable; returns this */
    CellField *Construct(int size, int extent);

    /* 0x1A801030 (thiscall, ret 0; vtable slot 0 of 0x1A80805C): places the points of the field. Two draws give the first
     * point (x, y); the list 0x1A809068 gets SetFirst(x, y) for point 0 and the field's cells get 0x65 there. Then for each
     * further point i < count (byte 0x1A809038) the field's weights A (per column) and B (per row) are raised by the distance
     * curve, the nearest minima of A and B are taken, both are refined (X, then Y) against the earlier points, and the point
     * is stored. Finally Extent*0.01*side*side - count cells (by the float at 0x1A808060) are set to 1 from random starts. */
    void PlacePoints();

    /* 0x1A806380 (thiscall, ret 0xC): draws a pair (*first, *second) inside the side. The mode byte 0x1A809054 chooses the
     * variant (bit 0 and bit 1); flag (the third argument) chooses the first draw's range. Each draw is NextDraw. */
    void PickPair(int32_t *first, int32_t *second, uint8_t flag);

    /* the DLL globals the generator reads (references or values, read at every use, as the original does) */
    static uint8_t PickMode() { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x1A809054u)); }
    static uint8_t PointCount() { return *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(0x1A809038u)); }
    static MapGenPointTriple **PointList() { return *reinterpret_cast<MapGenPointTriple ***>(static_cast<uintptr_t>(0x1A809068u)); }
    static double &ThresholdFactor() { return *reinterpret_cast<double *>(static_cast<uintptr_t>(0x1A808068u)); }
    static double &DistanceExponent() { return *reinterpret_cast<double *>(static_cast<uintptr_t>(0x1A808070u)); }
    static float &CountFactor() { return *reinterpret_cast<float *>(static_cast<uintptr_t>(0x1A808060u)); }

    /* one draw of the generator state at 0x1A80907C: calls++; state = state * 0x6C078965 + 1; returns (state >> 16) % divisor */
    static uint32_t NextDraw(uint32_t divisor);
    /* ftol(double(value) * factor), the product done on the x87 stack with the float constant factor */
    static int32_t TruncScaledInt(int32_t value, float factor);

protected:
    /* the DLL's import slots that the float steps call through: _ftol (0x1A808004) and _CIpow (0x1A808008) */
    static void *&FtolSlot();
    static void *&PowSlot();

    /* ftol(double(value) + addend), the sum done on the x87 stack as the original does */
    static int32_t TruncSum(int32_t value, double addend);
    /* ftol(double(value) * ThresholdFactor()) */
    static int32_t TruncScaled(int32_t value);
    /* ftol(pow(double(n), DistanceExponent())) */
    static int32_t TruncPow(int32_t n);
    /* pow(double(n), DistanceExponent()) kept as a double */
    static double PowDouble(int32_t n);
    /* ftol(double(extent) * CountFactor() * double(sq) - double(n)) */
    static int32_t TruncCount(int32_t extent, int32_t sq, int32_t n);
    /* ftol((double(extent) * CountFactor() * double(sq) - double(n)) * scale), scale a float constant of the DLL */
    static int32_t TruncCountScaled(int32_t extent, int32_t sq, int32_t n, float scale);
};

static_assert(offsetof(CellField, vtable) == 0x0, "CellField::vtable");
static_assert(offsetof(CellField, Grid) == 0x4, "CellField::Grid");
static_assert(offsetof(CellField, Extent) == 0xC, "CellField::Extent");
static_assert(sizeof(CellField) == 0x10, "CellField size");

} // namespace mapgenerator
} // namespace engine

/* hook thunk (the replacement installed at 0x1A801000) */
engine::mapgenerator::CellField *CC_THISCALL MapGenHook_CellField_Construct(engine::mapgenerator::CellField *self, int size, int extent);
/* hook thunk (the replacement installed at 0x1A801030, vtable slot 0 of CellField) */
void CC_THISCALL MapGenHook_CellField_PlacePoints(engine::mapgenerator::CellField *self);
/* hook thunk (the replacement installed at 0x1A806380, thiscall, ret 0xC) */
void CC_THISCALL MapGenHook_CellField_PickPair(engine::mapgenerator::CellField *self, int32_t *first, int32_t *second, uint8_t flag);

#endif
