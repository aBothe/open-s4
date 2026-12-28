/*
 * EcoSectorStorage_ScoreCodeAtPoints.cpp - EcoSectorStorage::ScoreCodeAtPoints (0x1980E350 of EconomyAI.dll; thiscall, seven
 * stack arguments, ret 0x1C, returns eax). The name is a guess: the function scores a code (the first argument, 1 to 82) at up
 * to three packed points (x in the low 16 bits, y in the high 16 bits). The body follows the listing branch by branch. The
 * case of the code comes from the byte table of the listing (index code - 1); the cases 0 to 4 are the switch of the listing.
 * The callees are called by address (aliases below) and through the evaluator's vtable slots of the listing; the slot
 * numbers are the original offsets / 4. The exception frame of the original is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x1980EAC0 (thiscall on the storage, four arguments: code, packed point, zero, mode; ret 0x10; returns eax). Name not known. */
using StorageCodePointFn = int32_t(CC_THISCALL *)(void *storage, int32_t code, int32_t packedPoint, int32_t zero, int32_t mode);

/* 0x1980EDF0 (thiscall on the storage, three arguments: code, x, y; ret 0xC; returns eax). Name not known. */
using StorageCodeCellFn = int32_t(CC_THISCALL *)(void *storage, int32_t code, int32_t x, int32_t y);

/* Evaluator slot 13 (offset 0x34): (evaluator, key, uint32 *secondOut, uint32 *firstOut), stdcall. */
using EvaluatorKeyOutputsFn = void(CC_STDCALL *)(void *evaluator, int32_t key, int32_t *secondOut, int32_t *firstOut);

/* Evaluator slot 40 (offset 0xA0): (evaluator, code, out vector of keys), stdcall. The vector is four dwords: the first one
 * is not read here, then begin (the second dword), end (the third) and the capacity. */
using EvaluatorCodeKeysFn = void(CC_STDCALL *)(void *evaluator, int32_t code, int32_t *keyVector);

/* Evaluator slots 57 and 58 (offsets 0xE4 and 0xE8): (evaluator, x, y), stdcall, bool in al. */
using EvaluatorCellBoolFn = bool(CC_STDCALL *)(void *evaluator, int32_t x, int32_t y);

/* Evaluator slot 65 (offset 0x104): (evaluator, x, y), stdcall, returns the packed point in eax. */
using EvaluatorCellPointFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t x, int32_t y);

/* PackedPointDistance (the same as EcoSectorStorage.cpp and EcoSectorAgent.cpp keep their copies). */
int32_t PackedPointDistance(int32_t dx, int32_t dy)
{
    const int32_t absoluteX = dx < 0 ? -dx : dx;
    const int32_t absoluteY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absoluteX + absoluteY;
    return absoluteX > absoluteY ? absoluteX : absoluteY;
}

/* The case of each code 1 to 82 (index code - 1; the byte table at 0x1980E854). Values 0 to 4 select a case of the switch,
 * 5 is the exit with no change of the result. */
const uint8_t kCaseForCode[82] = {
    0, 1, 1, 0, 2, 0, 0, 1, 1, 1,
    0, 1, 5, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 5, 3, 1, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 0, 0, 1, 0, 1, 3,
    3, 3, 1, 3, 5, 4, 4, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    1, 0,
};

} /* namespace */

/* 0x1980E350 (thiscall, seven arguments; ret 0x1C; returns eax). The arguments: code (1 to 82; other values return 0), mode
 * (1 scales the first point's x and y by 1/16 for the cell search of the cases 0 and 2; the case 4 divides 20 by it), the
 * three packed points, the flag (its low byte is compared with 1 by the cases 1 and 2), and the value (the case 3 and 4 use it). */
int32_t EcoSectorStorage::ScoreCodeAtPoints(int32_t code, int32_t mode, int32_t pointA, int32_t pointB, int32_t pointC,
                                            int32_t flagWord, int32_t value)
{
    int32_t result = 0;
    /* the key vector of the case 4: [0] not read, [1] begin, [2] end, [3] capacity (the listing's L18, L1C, L20, L24) */
    int32_t keyVector[4] = {0, 0, 0, 0};

    if (static_cast<uint32_t>(code - 1) > 0x51u) {
        /* the listing's exit with the buffer of the keys (still null): the result stays 0 */
        EconomyDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(keyVector[1]))));
        return result;
    }

    void *evaluator = parent->evaluatorObject;
    const uint8_t caseNumber = kCaseForCode[code - 1];

    switch (caseNumber) {
    case 0: {
        /* the cell of the first point (scaled by 1/16 when mode is 1) through the storage's 0x1980EDF0 */
        const int32_t pointX = pointA & 0xFFFF;
        const int32_t pointY = pointA >> 16;
        int32_t cellX = pointX;
        int32_t cellY = pointY;
        if (mode == 1) {
            cellX = pointX / 16;
            cellY = pointY / 16;
        }
        const int32_t first = reinterpret_cast<StorageCodePointFn>(static_cast<uintptr_t>(0x1980EAC0u))(
            static_cast<void *>(this), code, pointA, 0, mode);
        const int32_t second = reinterpret_cast<StorageCodeCellFn>(static_cast<uintptr_t>(0x1980EDF0u))(
            static_cast<void *>(this), code, cellX, cellY);
        result = 10 * (first - second);
        break;
    }
    case 1: {
        const int32_t pointX = pointA & 0xFFFF;
        const int32_t pointY = pointA >> 16;
        const int32_t rate = reinterpret_cast<StorageCodeCellFn>(static_cast<uintptr_t>(0x1980EDF0u))(
            static_cast<void *>(this), code, pointX, pointY);
        result = 10 * (200 - 3 * rate - value);

        const int32_t pointXB = pointB & 0xFFFF;
        const int32_t pointYB = pointB >> 16;
        const int32_t distanceB = PackedPointDistance(pointXB - pointX, pointYB - pointY);
        result += 10 * (100 - distanceB);
        if (pointC <= 0)
            break;

        const int32_t pointXC = pointC & 0xFFFF;
        const int32_t pointYC = pointC >> 16;
        const int32_t distanceC = PackedPointDistance(pointXC - pointX, pointYC - pointY);
        const int32_t distanceCB = PackedPointDistance(pointXC - pointXB, pointYC - pointYB);
        if (distanceCB < distanceC)
            result += 200 * (distanceCB - distanceC);
        if (static_cast<uint8_t>(flagWord) == 1)
            result += 10 * (100 - distanceC);
        break;
    }
    case 2: {
        const int32_t pointX = pointA & 0xFFFF;
        const int32_t pointY = pointA >> 16;
        const int32_t pointXB = pointB & 0xFFFF;
        const int32_t pointYB = pointB >> 16;
        const int32_t scaledX = pointX / 16;
        const int32_t scaledY = pointY / 16;

        /* the distance of the evaluator's cell (slot 65) of the scaled point from the first point; 25 when slot 57 says no */
        int32_t distanceA = 25;
        if (reinterpret_cast<EvaluatorCellBoolFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 57)))(evaluator, scaledX, scaledY)) {
            const int32_t cell = reinterpret_cast<EvaluatorCellPointFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 65)))(
                evaluator, scaledX, scaledY);
            const int32_t cellX = cell & 0xFFFF;
            const int32_t cellY = cell >> 16;
            distanceA = PackedPointDistance(cellX - pointX, cellY - pointY);
        }
        const int32_t distanceB = PackedPointDistance(pointXB - pointX, pointYB - pointY);

        int32_t cellX = pointX;
        int32_t cellY = pointY;
        if (mode == 1) {
            cellX = scaledX;
            cellY = scaledY;
        }
        if (reinterpret_cast<EvaluatorCellBoolFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 58)))(evaluator, cellX, cellY))
            result = 25 * (60 - distanceA) - distanceB;
        if (reinterpret_cast<EvaluatorCellBoolFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 57)))(evaluator, cellX, cellY))
            result = 25 * (80 - distanceA) - distanceB;
        break;
    }
    case 3: {
        result = 1000 - 80 * value;
        break;
    }
    case 4: {
        result = 1000 - 3 * value;
        const int32_t pointX = pointA & 0xFFFF;
        const int32_t pointY = pointA >> 16;

        /* the evaluator fills the key vector for the code (slot 40) */
        reinterpret_cast<EvaluatorCodeKeysFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 40)))(evaluator, code, keyVector);

        /* each key: its cell (slot 13 gives the second and first outputs) within 20 / mode of the first point costs 1000 */
        for (uint32_t index = 0;; ++index) {
            const int32_t begin = keyVector[1];
            if (begin == 0)
                break;
            const int32_t count = (keyVector[2] - begin) >> 2;
            if (index >= static_cast<uint32_t>(count))
                break;
            const int32_t key = reinterpret_cast<int32_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(begin)))[index];
            int32_t secondOut = 0;
            int32_t firstOut = 0;
            reinterpret_cast<EvaluatorKeyOutputsFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(evaluator, key, &secondOut,
                                                                                                    &firstOut);
            const int32_t distance = PackedPointDistance(pointX - secondOut, pointY - firstOut);
            if (distance < 20 / mode)
                result -= 1000;
        }

        const int32_t pointXC = pointC & 0xFFFF;
        const int32_t pointYC = pointC >> 16;
        const int32_t distanceC = PackedPointDistance(pointXC - pointX, pointYC - pointY);
        result -= 5 * distanceC;
        break;
    }
    default: /* case 5: no change */
        break;
    }

    EconomyDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(keyVector[1]))));
    return result;
}

/* ---- thunk: original calling convention and ret 0x1C ---- */

int32_t CC_THISCALL S4R_EcoSectorStorage_ScoreCodeAtPoints(EcoSectorStorage *self, int32_t code, int32_t mode, int32_t pointA,
                                                           int32_t pointB, int32_t pointC, int32_t flagWord, int32_t value)
{
    const int32_t result = self->ScoreCodeAtPoints(code, mode, pointA, pointB, pointC, flagWord, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
