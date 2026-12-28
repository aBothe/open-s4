/*
 * MapGenContourGrid.cpp - MapGenContourGrid::Trace (0x1A801DC0, thiscall, ret 0, 2564 bytes).
 *
 * The listing has six parts, in order (Phase 1, 2, A, B, C, D, E, F), each marked below. Every random draw is CellField::NextDraw,
 * in the order of the listing. Two sizes are in use, and the listing decides which one each access takes:
 *  - n = the field's side (CellField::Grid.Side(), 0x1A802B30): the loop bounds of Phase 1 and the bounds of the all-set test;
 *  - side = this grid's own side (MapGenGrid::side, [this+4]): every index into the planes, the modulus of every random
 *    draw from Phase A on, and every range check and index of Phases A to F.
 * The cells of this grid are read two ways: plane bytes at (y*side+x)*2 (+0 and +1) and single bytes at
 * (y*side+x) and (2y+1)*side+2x (+1). The point list (0x1A809068) and the field (0x1A80906C) are the DLL's globals.
 * Written by reading the listing only; nothing was built or run.
 *
 * Fixes of this revision (against the listing): indexes and random moduli use `side` (this grid's side) instead of the field side;
 * the ring walk of Phase B that is not accepted calls 0x1A806A90, which is SetThird (not SetFirst).
 */
#include "engine/mapgenerator/MapGenContourGrid.hpp"
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/MapGenPointTriple.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"

namespace engine {
namespace mapgenerator {

namespace {

/* |v| for the coordinate differences of the listing */
inline int32_t Abs32(int32_t v)
{
    return v < 0 ? -v : v;
}

} /* namespace */

void MapGenContourGrid::Trace()
{
    CellField *field = RebuiltMapGenerator::FieldObject();   /* 0x1A80906C */
    const int32_t n = field->Grid.Side();                    /* the field's side (the getter 0x1A802B30) */
    const int32_t side = Side();                             /* this grid's side ([this+4]) */
    uint8_t *buf = cells;
    const uint8_t mode = static_cast<uint8_t>(CellField::PickMode());
    const int32_t pointCount = static_cast<int32_t>(CellField::PointCount());
    MapGenPointTriple **list = CellField::PointList();

    /* ---- Phase 1: the field's cells with value 1 mark the planes; the total counts the marks (0x1A801DC0..0x1A801FBE) */
    int32_t total = 0;
    for (int32_t y = 0; y < n; ++y) {
        for (int32_t x = 0; x < n; ++x) {
            const int32_t base = (y * side + x) * 2;     /* plane 0 at base, plane 1 at base + 1 */
            const int32_t odd = (2 * y + 1) * side + 2 * x; /* the other planes at odd and odd + 1 */

            if (field->Grid.CellAt(x, y) == 1) {
                /* k: 100 when the cell is inside and all four neighbours are set (0x1A801E03..0x1A801E8A); otherwise a draw of 6 */
                bool allSet = false;
                if (x + 1 < n && x - 1 >= 0 && y + 1 < n && y - 1 >= 0) {
                    allSet = field->Grid.CellAt(x + 1, y) != 0 && field->Grid.CellAt(x - 1, y) != 0 &&
                             field->Grid.CellAt(x, y + 1) != 0 && field->Grid.CellAt(x, y - 1) != 0;
                }
                const int32_t k = allSet ? 100 : static_cast<int32_t>(CellField::NextDraw(6));
                if (k != 0) {
                    buf[base] = 1;
                    ++total;
                }
                if (k != 1) {
                    buf[base + 1] = 1;
                    ++total;
                }
                if (k != 2) {
                    buf[odd] = 1;
                    ++total;
                }
                if (k != 3) {
                    buf[odd + 1] = 1;
                    ++total;
                }
            }

            /* 0x1A801F59: a cell with value 0x65 sets all four bytes */
            if (field->Grid.CellAt(x, y) == 0x65) {
                buf[base] = 0x65;
                buf[base + 1] = 0x65;
                buf[odd] = 0x65;
                buf[odd + 1] = 0x65;
            }
        }
    }

    /* ---- Phase 2: the counts and the limits (0x1A801FBE..0x1A802054). c = total - N */
    const int32_t extraCount = total - pointCount;
    const uint8_t halfN = static_cast<uint8_t>(pointCount >> 1);
    const uint8_t quarterN = static_cast<uint8_t>(pointCount >> 2);
    int32_t bound8 = CellField::TruncScaledInt(extraCount, 0.15f);   /* ftol(c * 0.15f), float 0x1A808090 */
    int32_t bound12 = CellField::TruncScaledInt(extraCount, 0.5f);   /* ftol(c * 0.5f), float 0x1A80808C */
    int32_t bound16 = bound8;
    if ((mode & 3) != 0) {
        bound12 += halfN;
        bound16 = bound8 + halfN;
    }
    if ((mode & 2) != 0 && (mode & 1) != 0) {
        bound12 += quarterN;
        bound16 += quarterN;
    }
    Bound8 = bound8;
    Bound12 = bound12;
    Bound16 = bound16;

    /* ---- Phase A: Bound8 marks of 0x66 found by a flood from a random cell (0x1A802064..0x1A8021E5) */
    for (int32_t i = 0; i < Bound8; ++i) {
        int32_t drawX = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
        int32_t drawY = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
        bool found = FloodFindNearest(&drawX, &drawY, 1, 1);
        bool mark = found;
        if (!found) {
            int32_t tries = 0;
            for (;;) {
                if (tries >= 5) {
                    mark = false;
                    break;
                }
                drawX = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
                drawY = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
                ++tries;
                found = FloodFindNearest(&drawX, &drawY, 1, 1);
                if (!found) {
                    continue;
                }
                mark = tries < 5;
                break;
            }
        }
        if (mark) {
            buf[side * drawY + drawX] = 0x66;
            int32_t neighbourX = drawX;
            int32_t neighbourY = drawY;
            if (drawX + 1 < side && buf[side * drawY + drawX + 1] == 1) {
                neighbourX = drawX + 1;
            } else if (drawY + 1 < side && buf[(drawY + 1) * side + drawX] == 1) {
                neighbourY = drawY + 1;
            } else if (drawX - 1 > 0 && buf[side * drawY + drawX - 1] == 1) {
                neighbourX = drawX - 1;
            } else if (drawY - 1 > 0 && buf[(drawY - 1) * side + drawX] == 1) {
                neighbourY = drawY - 1;
            }
            buf[side * neighbourY + neighbourX] = 0x66;
        }
    }

    /* ---- Phase B: each point of the list, flooded from its doubled position (0x1A8021EB..0x1A8023D8) */
    for (int32_t k = 0; k < pointCount; ++k) {
        int32_t px = 0;
        int32_t py = 0;
        list[k]->GetFirst(&px, &py);
        const int32_t startX = px * 2;
        const int32_t startY = py * 2;
        int32_t foundX = startX;
        int32_t foundY = startY;
        const bool found = MapGenGrid::Current()->FloodFindNearest(&foundX, &foundY, 0x66, 1);
        if (found) {
            const int32_t distance = Abs32(foundY - startY) + Abs32(foundX - startX);
            if (distance <= 2) {
                list[k]->SetThird(foundX, foundY);
                continue;
            }
        }

        /* not accepted: a random direction (0..7) starts a ring walk from the clamped start (0x1A80229A..0x1A802315) */
        const int32_t startDirection = static_cast<int32_t>(CellField::NextDraw(8));
        bool placed = false;
        int32_t ringX = startX;
        int32_t ringY = startY;
        int32_t nextDirection = (startDirection + 1 <= 7) ? startDirection + 1 : 0;
        if (ringX == 0) {
            ringX = 1;
        }
        if (ringX == side - 1) {
            ringX = side - 2;
        }
        if (ringY == 0) {
            ringY = 1;
        }
        if (ringY == side - 1) {
            ringY = side - 2;
        }
        if (nextDirection != startDirection) {
            for (;;) {
                if (placed) {
                    break;
                }
                int32_t direction = nextDirection;
                /* 0x1A802327..0x1A80233E: with both mode bits, direction 4 becomes 5 unless kk is 5 */
                if ((mode & 1) != 0 && (mode & 2) != 0 && direction == 4 && startDirection != 5) {
                    direction = 5;
                }
                const int32_t nx = DirX[direction] + ringX;
                const int32_t ny = DirY[direction] + ringY;
                if (nx >= 0 && nx < side && ny >= 0 && ny < side) {
                    uint8_t *cell = buf + ny * side + nx;
                    if (*cell != 0x65) {
                        *cell = 0x66;
                        /* 0x1A802392..0x1A8023A1: the same function as SetThird (0x1A806A90) of the accepted branch */
                        list[k]->SetThird(nx, ny);
                        placed = true;
                    }
                }
                nextDirection = (direction + 1 == 8) ? 0 : direction + 1;
                if (nextDirection == startDirection) {
                    break;
                }
            }
        }
    }

    /* ---- Phase C: c random floods (0x1A8023D8..0x1A8024E9). Two checks per round, counted by ebx and edi */
    int32_t countB = 0;
    int32_t countC = 0;
    for (int32_t r = extraCount; r > 0; --r) {
        if (countB <= Bound12) {
            int32_t x = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
            int32_t y = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
            if (FloodFindNearest(&x, &y, 1, 0)) {
                buf[side * y + x] = 0x68;
                ++countB;
            }
        }
        if (countC <= Bound16) {
            int32_t x = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
            int32_t y = static_cast<int32_t>(CellField::NextDraw(static_cast<uint32_t>(side)));
            if (FloodFindNearest(&x, &y, 1, 0)) {
                buf[side * y + x] = 0x69;
                ++countC;
            }
        }
    }

    /* ---- Phase D: each point is walked from its doubled position with a random start of 3..5 (0x1A8024EE..0x1A8025E4) */
    for (int32_t k = 0; k < pointCount; ++k) {
        const int32_t startDirection = static_cast<int32_t>(CellField::NextDraw(3)) + 3;
        int32_t nextDirection = (startDirection + 1 <= 7) ? startDirection + 1 : 0;
        int32_t px = 0;
        int32_t py = 0;
        list[k]->GetFirst(&px, &py);
        const int32_t startX = px * 2;
        const int32_t startY = py * 2;
        bool placed = false;
        if (nextDirection != startDirection) {
            for (;;) {
                if (placed) {
                    break;
                }
                const int32_t direction = nextDirection;
                const int32_t nx = DirX[direction] + startX;
                const int32_t ny = DirY[direction] + startY;
                if (nx >= 0 && nx < side && ny >= 0 && ny < side) {
                    uint8_t *cell = buf + ny * side + nx;
                    if (*cell == 0x65) {
                        *cell = 0x68;
                        placed = true;
                    }
                }
                nextDirection = (direction + 1 == 8) ? 0 : direction + 1;
                if (nextDirection == startDirection) {
                    break;
                }
            }
        }
    }

    /* ---- Phase E: each point is flooded from its doubled position; a far or missing find is replaced by a zero search
     *      (0x1A8025EA..0x1A8026B5). The mark is 0x6A at the position that is left */
    for (int32_t k = 0; k < pointCount; ++k) {
        int32_t px = 0;
        int32_t py = 0;
        list[k]->GetFirst(&px, &py);
        const int32_t startX = px * 2;
        const int32_t startY = py * 2;
        int32_t foundX = startX;
        int32_t foundY = startY;
        const bool found = FloodFindNearest(&foundX, &foundY, 1, 1);
        bool accept = false;
        if (found) {
            accept = Abs32(foundY - startY) + Abs32(foundX - startX) <= 3;
        }
        if (!accept) {
            foundX = startX;
            foundY = startY;
            FloodFindNearest(&foundX, &foundY, 0, 0);
        }
        buf[foundY * side + foundX] = 0x6A;
    }

    /* ---- Phase F: each point's ring walk from its doubled position with a random start (0x1A8026BB..0x1A8027BC) */
    for (int32_t k = 0; k < pointCount; ++k) {
        const int32_t startDirection = static_cast<int32_t>(CellField::NextDraw(8));
        int32_t px = 0;
        int32_t py = 0;
        list[k]->GetFirst(&px, &py);
        const int32_t startX = px * 2;
        const int32_t startY = py * 2;
        bool placed = false;
        int32_t nextDirection = (startDirection + 1 <= 7) ? startDirection + 1 : 0;
        if (nextDirection != startDirection) {
            for (;;) {
                if (placed) {
                    break;
                }
                const int32_t direction = nextDirection;
                const int32_t nx = DirX[direction] + startX;
                const int32_t ny = DirY[direction] + startY;
                if (nx >= 0 && nx < side && ny >= 0 && ny < side) {
                    uint8_t *cell = buf + ny * side + nx;
                    if (*cell == 1 || *cell == 0x65) {
                        *cell = 0x69;
                        placed = true;
                    }
                }
                nextDirection = (direction + 1 == 8) ? 0 : direction + 1;
                if (nextDirection == startDirection) {
                    break;
                }
            }
        }
    }
}

} /* namespace mapgenerator */
} /* namespace engine */

namespace engine {
namespace mapgenerator {
void CC_THISCALL MapGenHook_MapGenContourGrid_Trace(MapGenContourGrid *self)
{
    self->Trace();
}
} /* namespace mapgenerator */
} /* namespace engine */
