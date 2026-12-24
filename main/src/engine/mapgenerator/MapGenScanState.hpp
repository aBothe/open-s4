/*
 * MapGenScanState.hpp - a 0x54-byte scan state of MapGenerator.dll with no vtable: a MapGenGrid at +0 (cells and side)
 * followed by sixteen words set to constants by the constructor 0x1A801D70. The meaning of the words is not known yet,
 * so they are named by their offsets (ValueNN); the owner is not identified yet.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENSCANSTATE_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENSCANSTATE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/MapGenGrid.hpp"

namespace engine {
namespace mapgenerator {

class MapGenScanState {
public:
    /* 0x1A801D70 (thiscall, ret 4): Grid.Allocate(side) (0x1A802A40); then the constants below; returns this */
    MapGenScanState *Construct(int32_t side);

    MapGenGrid Grid;      /* +0x00 */
    uint8_t Unnamed08[0xC]; /* +0x08 .. +0x13: not written by the constructor */
    int32_t Value14;      /* +0x14 = -1 */
    int32_t Value18;      /* +0x18 = 0 */
    int32_t Value1C;      /* +0x1C = 1 */
    int32_t Value20;      /* +0x20 = 1 */
    int32_t Value24;      /* +0x24 = 1 */
    int32_t Value28;      /* +0x28 = 0 */
    int32_t Value2C;      /* +0x2C = -1 */
    int32_t Value30;      /* +0x30 = -1 */
    int32_t Value34;      /* +0x34 = -1 */
    int32_t Value38;      /* +0x38 = -1 */
    int32_t Value3C;      /* +0x3C = -1 */
    int32_t Value40;      /* +0x40 = 0 */
    int32_t Value44;      /* +0x44 = 1 */
    int32_t Value48;      /* +0x48 = 1 */
    int32_t Value4C;      /* +0x4C = 1 */
    int32_t Value50;      /* +0x50 = 0 */
};

static_assert(offsetof(MapGenScanState, Grid) == 0x00, "MapGenScanState::Grid");
static_assert(offsetof(MapGenScanState, Value14) == 0x14, "MapGenScanState::Value14");
static_assert(offsetof(MapGenScanState, Value50) == 0x50, "MapGenScanState::Value50");
static_assert(sizeof(MapGenScanState) == 0x54, "MapGenScanState size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A801D70) */
engine::mapgenerator::MapGenScanState *CC_THISCALL MapGenHook_MapGenScanState_Construct(engine::mapgenerator::MapGenScanState *self, int32_t side);

#endif
