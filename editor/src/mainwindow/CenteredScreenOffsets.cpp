/* CenteredScreenOffsets.cpp - CenteredScreenOffsets (0x4056F0), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"

#include "mainwindow/MainWindowGlobals.hpp"

namespace editor::mainwindow {

namespace {

using GetOutputSizeFunction = int32_t(CC_STDCALL *)(void *engine);

/* IGfxEngine::GetOutputWidth and GetOutputHeight: stdcall, this only (import slots 0x4450F8 and 0x4450F4) */
int32_t OutputWidth(void *engine)
{
    return reinterpret_cast<GetOutputSizeFunction>(OriginalGlobal<uintptr_t>(0x4450F8))(engine);
}

int32_t OutputHeight(void *engine)
{
    return reinterpret_cast<GetOutputSizeFunction>(OriginalGlobal<uintptr_t>(0x4450F4))(engine);
}

} // namespace

/* 0x4056F0 (cdecl, six arguments; ret). The listing's signed divisions by two are C's `/ 2` (truncation toward zero), and
 * its `test bl, 1` on the second quotient is `& 1` (the low bit of a negative value is set when it is odd). The
 * original's steps, with the quotients first, then the engine calls, then the two outputs:
 *   secondCount = second / divisor; firstCount = first / divisor (the stack slots of the arguments are reused by the
 *   original; only the values matter here).
 *   rowTotal = (GetOutputHeight / 2) / divisor + secondCount; parity = rowTotal & 1.
 *   secondOffset = (rowTotal - (GetOutputHeight / scale) / 2) * scale.
 *   offset: ((GetOutputWidth / divisor) / 2) * divisor, plus 1 when secondCount is odd, else divisor / 2 (minus 1 when
 *   secondCount is negative); plus divisor / 2 more when secondCount is negative (on every path).
 *   column = (((parity * divisor) / 2) + offset) / divisor.
 *   firstOffset = ((column - (GetOutputWidth / scale) / 2 - parity) + firstCount) * scale. */
void CenteredScreenOffsets(int32_t first, int32_t second, int32_t divisor, int32_t scale, int32_t *firstOffset, int32_t *secondOffset)
{
    void *engine = GfxEngineObject();
    if (engine == nullptr)
        return;

    const int32_t firstCount = first / divisor;
    const int32_t secondCount = second / divisor;
    const int32_t rowTotal = (OutputHeight(engine) / 2) / divisor + secondCount;
    const int32_t parity = rowTotal & 1;
    *secondOffset = (rowTotal - (OutputHeight(engine) / scale) / 2) * scale;

    const bool secondNegative = secondCount < 0;
    int32_t offset = ((OutputWidth(engine) / divisor) / 2) * divisor;
    if ((secondCount & 1) != 0)
        offset += 1;
    else
        offset += secondNegative ? divisor / 2 - 1 : divisor / 2;
    if (secondNegative)
        offset += divisor / 2;

    const int32_t column = ((parity * divisor) / 2 + offset) / divisor;
    const int32_t halfWidthUnits = (OutputWidth(engine) / scale) / 2;
    *firstOffset = ((column - halfWidthUnits - parity) + firstCount) * scale;
}

} // namespace editor::mainwindow
