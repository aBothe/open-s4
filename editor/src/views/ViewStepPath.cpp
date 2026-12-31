/* ViewStepPath.cpp - 0x4265F0 (cdecl, four stack arguments; ret). The listing's first argument is the start x, the second the
 * start y, the third the end x and the fourth the end y. The loop below runs the same steps in the same order. */
#include "views/ViewStepPath.hpp"

#include "views/ViewGlobals.hpp"

namespace editor {
namespace views {

namespace {

/* the early exit when either distance is 300 or more (0x12C) */
constexpr int32_t kMaximumDistance = 0x12C;

int32_t Absolute(int32_t value) { return value < 0 ? -value : value; }

/* the step of one axis towards the start: -1 when the delta is positive, 1 when it is negative, 0 when it is zero */
int32_t StepTowardsStart(int32_t delta)
{
    if (delta > 0)
        return -1;
    if (delta < 0)
        return 1;
    return 0;
}

/* writes one (dx, dy) pair as its low bytes and moves the cursor past it */
void AppendStep(uint8_t *&cursor, int32_t deltaX, int32_t deltaY)
{
    cursor[0] = static_cast<uint8_t>(deltaX);
    cursor[1] = static_cast<uint8_t>(deltaY);
    cursor += 2;
}

} // namespace

/* 0x4265F0 (cdecl, four stack arguments; ret; returns eax). */
uintptr_t CC_CDECL TraceStepPath(int32_t startX, int32_t startY, int32_t endX, int32_t endY)
{
    uint8_t *const buffer = StepPathBuffer();

    const int32_t distanceX = Absolute(startX - endX);
    if (distanceX >= kMaximumDistance) {
        buffer[0] = 0;
        buffer[1] = 0;
        return static_cast<uintptr_t>(distanceX);
    }
    const int32_t distanceY = Absolute(startY - endY);
    if (distanceY >= kMaximumDistance) {
        buffer[0] = 0;
        buffer[1] = 0;
        return static_cast<uintptr_t>(distanceY);
    }

    int32_t deltaX = endX - startX;
    int32_t deltaY = endY - startY;
    const int32_t stepX = StepTowardsStart(deltaX);
    const int32_t stepY = StepTowardsStart(deltaY);

    /* the first pair is the whole delta; the steps follow from the next pair on */
    buffer[0] = static_cast<uint8_t>(deltaX);
    buffer[1] = static_cast<uint8_t>(deltaY);
    uint8_t *cursor = buffer + 2;

    /* guess: the original's direction code (2 or 4 here, 1 or 3 otherwise) decides the order of the steps. With true, x moves
     * until it is 0 and then y; with false, x and y move together at each step. */
    const bool stepsXThenY = (startX < endX) ? (startY > endY) : !(startY > endY);

    while (deltaX != 0 || deltaY != 0) {
        if (stepsXThenY) {
            if (deltaX != 0) {
                deltaX += stepX;
            } else if (deltaY != 0) {
                deltaY += stepY;
            }
            AppendStep(cursor, deltaX, deltaY);
        } else {
            if (deltaY != 0)
                deltaY += stepY;
            if (deltaX != 0)
                deltaX += stepX;
            AppendStep(cursor, deltaX, deltaY);
        }
    }

    cursor[0] = 0;
    cursor[1] = 0;
    return reinterpret_cast<uintptr_t>(cursor);
}

} // namespace views
} // namespace editor
