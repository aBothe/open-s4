/* game/statistics/CStatisticCurve.cpp - the curve code of the statistic graph bodies 0x5687D0, 0x569E20 and 0x56B600. The float steps
   round as the original's x87 chains do (util/Ftol.hpp). */
#include "msvc6.h"
#include "game/statistics/CStatisticCurve.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/Ftol.hpp"
#include "game/GuiStrings.hpp"
#include "Win32Imports.h"
#include "util/BoundedText.hpp"

namespace game::statistics {


namespace {

const float &One() { static const float value = 0x1p+0f; /* 1 */ return value; }        /* 1.0f */
const float &FirstColumn() { static const float value = 0x1.e000000000000p+3f; /* 15 */ return value; } /* 15.0f */
const float &AxisMarkStep() { static const float value = 0x1.4000000000000p+4f; /* 20 */ return value; } /* 20.0f */

// Origin (inferred): compiler-generated from ordinary C++: fld and _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
/* fld dword [value]; call _ftol */
int32_t Truncate(const float &value)
{
    return util::TruncateToInt(value);
}

} /* namespace */

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fild/fmul chains with _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
/* (height - 1) - value * yScale: fld [height]; fsub [1.0]; fild [value]; fmul [yScale]; fsubp st(1), st; call _ftol */
int32_t CStatisticCurve::ValueY(int32_t value) const
{
    const float bottom = *height - One();
    const float rise   = static_cast<float>(static_cast<double>(value) * *yScale);
    return util::TruncateToInt(bottom - rise);
}

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fild/fmul chains with _ftol in the graph bodies (0x5687D0, 0x569E20, 0x56B600)
// Float to int: _ftol truncation
/* column * xScale: fild [column]; fmul [xScale]; call _ftol */
int32_t CStatisticCurve::ColumnX(int32_t column) const
{
    return util::TruncateToInt(static_cast<float>(static_cast<double>(column) * *xScale));
}

void CStatisticCurve::WriteLabel(int32_t value) const
{
    char text[0x50];
    /* USER32 wsprintfA with "%d" */
    util::FormatText(text, game::GuiStrings::PercentD(), value);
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
        /* fld [height]; fsub [1.0]; fdiv [fit]; fstp [yScale] */
        *yScale = (*height - One()) / *fit;
    }
    const int32_t value = Value(first);
    if (labelFirst)
        WriteLabel(value);
    int32_t prevY = ValueY(value);
    /* fld [xScale]; fmul [15.0]; call _ftol */
    int32_t prevX = util::TruncateToInt(*xScale * FirstColumn());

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
