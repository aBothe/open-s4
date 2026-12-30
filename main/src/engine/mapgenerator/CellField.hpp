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
    MapGenGrid Grid; /* +4 */
    int       Extent; /* +0xC */

    /* 0x1A801000 (thiscall, ret 8): Grid.Allocate(size), then Extent = extent and the vtable; returns this */
    CellField *Construct(int size, int extent);

    /* 0x1A801030 (thiscall, ret 0; vtable slot 0 of 0x1A80805C): places the points of the field. Two draws give the first
     * point (x, y); the list 0x1A809068 gets SetFirst(x, y) for point 0 and the field's cells get 0x65 there. Then for each
     * further point i < count (byte 0x1A809038) the field's weights A (per column) and B (per row) are raised by the distance
     * curve, the nearest minima of A and B are taken, both are refined (X, then Y) against the earlier points, and the point
     * is stored. Finally Extent*0.01*side*side - count cells (by the float at 0x1A808060) are set to 1 from random starts. */
    virtual void PlacePoints(); /* +0 is the vtable */

    /* 0x1A806380 (thiscall, ret 0xC): draws a pair (*first, *second) inside the side. The mode byte 0x1A809054 chooses the
     * variant (bit 0 and bit 1); flag (the third argument) chooses the first draw's range. Each draw is NextDraw. */
    void PickPair(int32_t *first, int32_t *second, uint8_t flag);

    /* the generator's globals that the field reads: the pick mode (a dword, read here as its low byte), the point count
     * and the point list */
    static int32_t &PickModeWord() { static int32_t mode; return mode; }
    static uint8_t PickMode() { return static_cast<uint8_t>(PickModeWord()); }
    static uint8_t &PointCount() { static uint8_t count; return count; }
    static MapGenPointTriple **&PointList() { static MapGenPointTriple **list; return list; }
    /* the DLL's constants: 0x1A808068, 0x1A808070 and 0x1A808060 */
    static const double &ThresholdFactor() { static const double factor = 0.4; return factor; }
    static const double &DistanceExponent() { static const double exponent = 3.0; return exponent; }
    static const float &CountFactor() { static const float factor = 0.01f; return factor; }

    /* one draw of the generator state at 0x1A80907C: calls++; state = state * 0x6C078965 + 1; returns (state >> 16) % divisor */
    static uint32_t NextDraw(uint32_t divisor);
    /* ftol(double(value) * factor), the product done on the x87 stack with the float constant factor */
    static int32_t TruncScaledInt(int32_t value, float factor);

protected:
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

static_assert(offsetof(CellField, Grid) == 0x4, "CellField::Grid");
static_assert(offsetof(CellField, Extent) == 0xC, "CellField::Extent");
static_assert(sizeof(CellField) == 0x10, "CellField size");

} // namespace mapgenerator
} // namespace engine

#endif
