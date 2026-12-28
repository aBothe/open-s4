/* game/statistics/CStatisticCurve.cpp - the curve code of the statistic graph bodies 0x5687D0, 0x569E20 and 0x56B600. The x87 chains
   repeat the original instructions (the truncation is the game's _ftol). */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/statistics/CStatisticCurve.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/Ftol.hpp"
#include "game/GuiStrings.hpp"
#include "Win32Imports.h"

namespace game::statistics {

#define X87_CALL_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "memory"

namespace {

const float &One() { static const float value = 0x1p+0f; /* 1 */ return value; }        /* 1.0f */
const float &FirstColumn() { static const float value = 0x1.e000000000000p+3f; /* 15 */ return value; } /* 15.0f */
const float &AxisMarkStep() { static const float value = 0x1.4000000000000p+4f; /* 20 */ return value; } /* 20.0f */

// Origin (inferred): compiler-generated from ordinary C++: fld and _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
int32_t Truncate(const float &value)
{
    int32_t result;
    __asm__ volatile("flds   %[value]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [value] "m"(value), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);
    return result;
}

} /* namespace */

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fild/fmul chains with _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
/* (height - 1) - value * yScale */
int32_t CStatisticCurve::ValueY(int32_t value) const
{
    int32_t result;
    __asm__ volatile("flds   %[height]\n\t"
                     "fsubs  %[one]\n\t"
                     "fildl  %[value]\n\t"
                     "fmuls  %[scale]\n\t"
                     ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st */
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [height] "m"(*height), [one] "m"(One()), [value] "m"(value), [scale] "m"(*yScale), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);
    return result;
}

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fild/fmul chains with _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
/* column * xScale */
int32_t CStatisticCurve::ColumnX(int32_t column) const
{
    int32_t result;
    __asm__ volatile("fildl  %[column]\n\t"
                     "fmuls  %[scale]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [column] "m"(column), [scale] "m"(*xScale), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);
    return result;
}

void CStatisticCurve::WriteLabel(int32_t value) const
{
    char text[0x50];
    /* USER32 wsprintfA with "%d" */
    winapi::user32::wsprintfA(text, game::GuiStrings::PercentD(), value);
    engine::IGuiEngine::Current()->SetText(dialog, *labelCtrl, text);
}

/* GDI32 LineDDA */
void CStatisticCurve::Line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t lineColor) const
{
    winapi::gdi32::LineDDA(x0, y0, x1, y1, plotProc, lineColor);
}

void CStatisticCurve::Point(int32_t sample, int32_t column, int32_t &prevX, int32_t &prevY)
{
    const int32_t value = Value(sample);
    if (value > *largest)
        *largest = value;
    const int32_t y = ValueY(value);
    const int32_t x = ColumnX(column);
    Line(prevX, prevY, x, y, color); /* two lines: the curve is two pixels thick */
    Line(prevX, prevY + 1, x, y + 1, color);
    prevY = y;
    prevX = x;
    if (column == *labelColumn) {
        WriteLabel(value);
        Line(x, 0, x, Truncate(*height), white);
    }
}

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fild/fmul chains with _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
void CStatisticCurve::Draw(bool labelFirst, const float *fit)
{
    const int32_t first = *newest;
    if (fit != nullptr) {
        __asm__ volatile("flds   %[height]\n\t"
                         "fsubs  %[one]\n\t"
                         "fdivs  %[fit]\n\t"
                         "fstps  %[scale]\n\t"
                         : [scale] "=m"(*yScale)
                         : [height] "m"(*height), [one] "m"(One()), [fit] "m"(*fit)
                         : "st", "memory");
    }
    const int32_t value = Value(first);
    if (labelFirst)
        WriteLabel(value);
    int32_t prevY = ValueY(value);
    int32_t prevX;
    __asm__ volatile("flds   %[scale]\n\t"
                     "fmuls  %[column]\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(prevX)
                     : [scale] "m"(*xScale), [column] "m"(FirstColumn()), [ftol] "m"(kFtol)
                     : X87_CALL_CLOBBERS);

    /* the newest sample down to 0, then the older half of the ring from the end; the column goes on from 15 */
    int32_t column = 15;
    for (int32_t sample = *newest; sample >= 0; --sample, --column)
        Point(sample, column, prevX, prevY);
    for (int32_t sample = *samples - 1; sample > *newest; --sample, --column)
        Point(sample, column, prevX, prevY);
}

/* the axis marks of a statistic graph: 0x568700 (the local graph, width 299 at 0x6029F8, height 179 at 0x6029FC), 0x569D50 (panel
 * 0x4B: the floats at 0x602AE8 and 0x602AEC) and 0x56B530 (panel 0x1C: 0x602BC4 and 0x602BC8). The same body in all three.
 * The colour is ConvertRgbToHicol (50, 100, 50). Vertical lines: x = 20, 40, ... from y = 0 to (int)height, while width + 1 > x.
 * Horizontal lines: y = 20, 40, ... from x = 0 to (int)width, while y < height. The entry tests are width + 1 > 20 and 20 < height.
 * The line callback is the graph's LineDDA plotter (plot). */
void CStatisticCurve::DrawAxisMarks(float width, float height, const void *plot)
{
    const uint32_t colour = engine::IGfxEngine::ConvertRgbToHicol(0x32, 0x64, 0x32);
    const float unit   = One();
    const float origin = AxisMarkStep();
    if (width + unit > origin) {
        int x = 20;
        do {
            winapi::gdi32::LineDDA(x, 0, x, static_cast<int32_t>(height), plot, colour);
            x += 20;
        } while (width + unit > static_cast<float>(x));
    }
    if (origin < height) {
        int y = 20;
        do {
            winapi::gdi32::LineDDA(0, y, static_cast<int32_t>(width), y, plot, colour);
            y += 20;
        } while (static_cast<float>(y) < height);
    }
}

} /* namespace game::statistics */
