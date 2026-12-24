/*
 * MapGenPointTriple.hpp - three (x, y) int pairs at +0, +8 and +0x10 (MapGenerator.dll). The DLL's functions only copy
 * the pairs in and out, so the names First/Second/Third are guesses. The owning generator is not identified yet.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENPOINTTRIPLE_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENPOINTTRIPLE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class MapGenPointTriple {
public:
    /* 0x1A806A20 (thiscall, ret 8): First = (x, y) */
    void SetFirst(int32_t x, int32_t y);
    /* 0x1A806A30 (thiscall, ret 8): *x = First.x, *y = First.y */
    void GetFirst(int32_t *x, int32_t *y) const;
    /* 0x1A806A50 (thiscall, ret 8): *x = Second.x, *y = Second.y */
    void GetSecond(int32_t *x, int32_t *y) const;
    /* 0x1A806A70 (thiscall, ret 8): Second = (x, y) */
    void SetSecond(int32_t x, int32_t y);
    /* 0x1A806A90 (thiscall, ret 8): Third = (x, y) */
    void SetThird(int32_t x, int32_t y);
    /* 0x1A806AB0 (thiscall, ret 8): *x = Third.x, *y = Third.y */
    void GetThird(int32_t *x, int32_t *y) const;

    int32_t FirstX;  /* +0x00 */
    int32_t FirstY;  /* +0x04 */
    int32_t SecondX; /* +0x08 */
    int32_t SecondY; /* +0x0C */
    int32_t ThirdX;  /* +0x10 */
    int32_t ThirdY;  /* +0x14 */
};

static_assert(offsetof(MapGenPointTriple, FirstX) == 0x00, "MapGenPointTriple::FirstX");
static_assert(offsetof(MapGenPointTriple, FirstY) == 0x04, "MapGenPointTriple::FirstY");
static_assert(offsetof(MapGenPointTriple, SecondX) == 0x08, "MapGenPointTriple::SecondX");
static_assert(offsetof(MapGenPointTriple, SecondY) == 0x0C, "MapGenPointTriple::SecondY");
static_assert(offsetof(MapGenPointTriple, ThirdX) == 0x10, "MapGenPointTriple::ThirdX");
static_assert(offsetof(MapGenPointTriple, ThirdY) == 0x14, "MapGenPointTriple::ThirdY");
static_assert(sizeof(MapGenPointTriple) == 0x18, "MapGenPointTriple size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunks (the replacements installed at the original entries) */
void CC_THISCALL MapGenHook_MapGenPointTriple_SetFirst(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenPointTriple_GetFirst(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y);
void CC_THISCALL MapGenHook_MapGenPointTriple_GetSecond(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y);
void CC_THISCALL MapGenHook_MapGenPointTriple_SetSecond(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenPointTriple_SetThird(engine::mapgenerator::MapGenPointTriple *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenPointTriple_GetThird(engine::mapgenerator::MapGenPointTriple *self, int32_t *x, int32_t *y);

#endif
