/*
 * MapGenWalkFieldPoints.cpp - MapGenWalkField::PlaceMirroredPoints (0x1A8060A0, vtable slot 0 of 0x1A8080D8).
 *
 * Frame of the listing (the arrays are one block of 32 dwords, as the original lays them out):
 *   frame[0..15]   the four index lists (Arr1..Arr4 at S-80, S-70, S-60, S-50), all -1 at the start
 *   frame[16..23]  PY, the second coordinate of each stored point (S-40 .. S-1C)
 *   frame[24..31]  PX, the first coordinate of each stored point (S-20 .. S-04)
 * The list of index k is written to the array of its kind: Arr1 for the picked point, Arr3 for the point mirrored by the mode
 * bit 1 (side-1-q, side-1-p), Arr2 for the transposed point (q, p) of mode bit 0, Arr4 for the point mirrored by both bits
 * (side-1-p, side-1-q). Points are set on the point list 0x1A809068 in the order of the four lists.
 *
 * Not verified by a run: the code was checked against the listing by reading (see the report).
 */
#include "engine/mapgenerator/MapGenWalkField.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A8060A0 (thiscall, ret 0, 733 bytes). The first count (0x1A8060A0 .. 0x1A806111) is the TruncCountScaled of the listing with
 * 0.25f when both mode bits are set and 0.5f otherwise. Then count rounds of PickPair (flag 1) on the field: a cell at (x, y) that is
 * 0 gets 1. Then the mirrored points: up to 40 tries of PickPair (flag 0) until a cell that is neither 0x65 nor 1 is found. */
void MapGenWalkField::PlaceMirroredPoints()
{
    const int32_t side = Grid.side;
    uint8_t *cells = Grid.cells;
    const int32_t sideSquared = side * side;
    const uint8_t mode = PickMode();
    const int32_t n = static_cast<int32_t>(PointCount());

    const bool both = (mode & 2u) != 0u && (mode & 1u) != 0u;
    const int32_t count = both ? TruncCountScaled(Extent, sideSquared, n, CountScaleBoth())
                               : TruncCountScaled(Extent, sideSquared, n, CountScaleSingle());

    /* the first rounds: a random cell that is free (0) gets 1; retries draw again without resetting x and y */
    for (int32_t round = 0; round < count; ++round) {
        int32_t x = 0;
        int32_t y = 0;
        do {
            PickPair(&x, &y, 1);
        } while (cells[y * side + x] != 0);
        cells[y * side + x] = 1;
    }

    /* the frame: the lists are -1, the points are written through the two pointers */
    int32_t frame[32];
    for (int32_t i = 0; i < 16; ++i) {
        frame[i] = -1;
    }
    int32_t *arr1 = frame + 0;
    int32_t *arr2 = frame + 4;
    int32_t *arr3 = frame + 8;
    int32_t *arr4 = frame + 12;
    int32_t *pyPtr = frame + 16; /* PY, the second coordinate */
    int32_t *pxPtr = frame + 24; /* PX, the first coordinate */
    int32_t k = 0;

    while (k < n) {
        int32_t p = 0; /* the first coordinate of the pick (x) */
        int32_t q = 0; /* the second coordinate of the pick (y) */
        bool found = false;
        int32_t tries = 0;
        for (;;) {
            if (tries >= 40) {
                break;
            }
            PickPair(&p, &q, 0);
            const uint8_t cell = cells[q * side + p];
            if (cell != 0x65 && cell != 1) {
                found = true;
            }
            ++tries;
            if (found) {
                break;
            }
        }

        /* the picked point */
        *pyPtr = q;
        *pxPtr = p;
        ++pyPtr;
        ++pxPtr;
        cells[q * side + p] = 0x65;
        *arr1 = k;
        ++arr1;
        ++k;

        /* mode bit 1: the point mirrored on the anti-diagonal (side-1-q, side-1-p) */
        if ((mode & 2u) != 0u && k < n) {
            *pxPtr = side - q - 1;
            ++pxPtr;
            *pyPtr = side - p - 1;
            *arr3 = k;
            ++arr3;
            ++k;
            ++pyPtr;
        }

        /* mode bit 0: the transposed point (q, p) */
        if ((mode & 1u) != 0u && k < n) {
            *pxPtr = q;
            *pyPtr = p;
            ++pxPtr;
            ++pyPtr;
            *arr2 = k;
            ++arr2;
            ++k;
        }

        /* both bits: the point mirrored on both (side-1-p, side-1-q) */
        if ((mode & 1u) != 0u && (mode & 2u) != 0u && k < n) {
            *pxPtr = side - p - 1;
            ++pxPtr;
            *pyPtr = side - q - 1;
            *arr4 = k;
            ++arr4;
            ++k;
            ++pyPtr;
        }
    }

    /* the lists in order: every index that is not -1 sets the next point of the list */
    int32_t listIndex = 0;
    for (int32_t i = 0; i < 16; ++i) {
        const int32_t idx = frame[i];
        if (idx != -1) {
            PointList()[listIndex]->SetFirst(frame[24 + idx], frame[16 + idx]);
            ++listIndex;
        }
    }
}

} // namespace mapgenerator
} // namespace engine

void CC_THISCALL MapGenHook_MapGenWalkField_PlaceMirroredPoints(engine::mapgenerator::MapGenWalkField *self)
{
    self->PlaceMirroredPoints();
}
