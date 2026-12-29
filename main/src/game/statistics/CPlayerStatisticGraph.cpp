/* game/statistics/CPlayerStatisticGraph.cpp - 0x569E20 (dialog 0x4B) and 0x56B600 (dialog 0x1C). The axis marks (0x569D50, 0x56B530),
   the LineDDA callbacks (0x56A960, 0x56C140) and the rescale redraws (0x56AE30, 0x56C4F0) are members (DrawAxisMarks, PlotPoint,
   RedrawRescaled), each with its panel's constants. */
#include "s4.h"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatisticCurve.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"

namespace game::statistics {

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x5C71E0: the float 1.0 */
const float kOneFloat = 0x1.0000000000000p+0f;
/* 0x602A08: the factor 1/15 of the x scale (the same float as the local graph) */
const float kLabelColumnScale = 0x1.1111120000000p-4f;
/* 0x602AE8: the image width of dialog 0x4B (299.0) */
const float kPanel4BWidth = 0x1.2b00000000000p+8f;
/* 0x602AEC: the image height of dialog 0x4B (179.0) */
const float kPanel4BHeight = 0x1.6600000000000p+7f;
/* 0x602BC4: the image width of dialog 0x1C */
const float kPanel1CWidth = 0x1.2b00000000000p+8f;
/* 0x602BC8: the image height of dialog 0x1C */
const float kPanel1CHeight = 0x1.6600000000000p+7f;
/* 0x6617BC and 0x66185C: the label controls of the curves, three per curve */
constexpr int32_t kLabels4B[22] = {
    1539, 1532, 1524, 1540, 1533, 1525, 1541, 1534,
    1526, 1542, 1535, 1527, 1543, 1536, 1528, 1544,
    1537, 1529, 1545, 1538, 1530, 1546,
};
constexpr int32_t kLabels1C[22] = {
    1583, 1576, 1568, 1584, 1577, 1569, 1585, 1578,
    1570, 1586, 1579, 1571, 1587, 1580, 1572, 1588,
    1581, 1573, 1589, 1582, 1574, 1590,
};
// END GENERATED FROM S4_Main.exe

const float &LabelColumnScale() { return kLabelColumnScale; }

/* the panel of dialog 0x4B (0x56A960 is its LineDDA callback, 0x569D50 its axis marks, 0x56AE30 its rescale): the label controls
 * 0x60D..0x60F with the value in 0x60B, the image 0x5EF, the floats 0x602AEC (height) and 0x602AE8 (width) */
const CPlayerStatisticGraph::Panel &Layout4B()
{
    static const CPlayerStatisticGraph::Panel panel = {0x4B, 0x5EF, kLabels4B, &kPanel4BHeight, &kPanel4BWidth, 0x60B,
                                                       reinterpret_cast<const void *>(&S4R_CPlayerStatisticGraph_PlotPoint4B)};
    return panel;
}

/* the panel of dialog 0x1C (0x56C140, 0x56B530, 0x56C4F0): the labels 0x639..0x63B, the value in 0x637, the image 0x61B, the floats
 * 0x602BC8 (height) and 0x602BC4 (width) */
const CPlayerStatisticGraph::Panel &Layout1C()
{
    static const CPlayerStatisticGraph::Panel panel = {0x1C, 0x61B, kLabels1C, &kPanel1CHeight, &kPanel1CWidth, 0x637,
                                                       reinterpret_cast<const void *>(&S4R_CPlayerStatisticGraph_PlotPoint1C)};
    return panel;
}

} /* namespace */

/* 0x56AE90 (dialog 0x4B, label controls 0x60D..0x60F, scale 0x602AE8) and 0x56C550 (dialog 0x1C, controls 0x639..0x63B, scale 0x602BC4).
 * The mode 0, 1 or 2 picks the texts of the three controls: the format 0x661570, then for mode 0 the literal 0x62CC10 and the text 0x39D;
 * for mode 1 the text 0x3A0 and 0x39F; for mode 2 the text 0x3A1 and 0x39E. Then labelColumn = 15 and xScale = scale * (1/15). Nothing else
 * happens when the mode is not 0, 1 or 2. */
void CPlayerStatisticGraph::SetModeTexts(int dialog, int firstLabel, const float *scale)
{
    const char *const zeroText = game::GuiStrings::Zero();
    const char *const literal = game::GuiStrings::Space();
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    resources::CTextManager *const texts = resources::CTextManager::Current();
    switch (mode) {
    case 0:
        gui->SetText(dialog, firstLabel, zeroText);
        gui->SetText(dialog, firstLabel + 1, literal);
        gui->SetText(dialog, firstLabel + 2, texts->GetText(0x39D));
        break;
    case 1:
        gui->SetText(dialog, firstLabel, zeroText);
        gui->SetText(dialog, firstLabel + 1, texts->GetText(0x3A0));
        gui->SetText(dialog, firstLabel + 2, texts->GetText(0x39F));
        break;
    case 2:
        gui->SetText(dialog, firstLabel, zeroText);
        gui->SetText(dialog, firstLabel + 1, texts->GetText(0x3A1));
        gui->SetText(dialog, firstLabel + 2, texts->GetText(0x39E));
        break;
    default:
        return;
    }
    labelColumn = 15;
    xScale = static_cast<float>(*scale * LabelColumnScale());
}

void CPlayerStatisticGraph::Draw(const Panel &panel)
{
    engine::IGuiEngine::Current()->EraseOwnerImage(panel.dialog, panel.image);
    int32_t rect[4];
    engine::IGuiEngine::Current()->LockOwnerImage(panel.dialog, panel.image, rect, &pixels, &pitch);
    int32_t seen = 0;
    if (pixels != nullptr) {
        pitch >>= 1;
        DrawAxisMarks(panel);
        const uint32_t white = engine::IGfxEngine::ConvertRgbToHicol(0xFF, 0xFF, 0xFF);

        CStatisticArchive &archive = CStatisticArchive::Instance();
        const int32_t shown = mode; /* the mode is read once, before the loop over the players */
        const uint8_t *table = nullptr;
        const int32_t *newest = nullptr;
        const int32_t *samples = nullptr;
        switch (shown) {
        case 0: table = archive.tableA; newest = &archive.head0C; samples = &archive.head10; break;
        case 1: table = archive.tableB; newest = &archive.head20; samples = &archive.head24; break;
        case 2: table = archive.tableC; newest = &archive.head34; samples = &archive.head38; break;
        }
        if (table != nullptr && *newest >= 0) {
            for (int32_t i = 0; i < playerCount; ++i) {
                const int32_t player = players[i];
                if (visible[i] == 0)
                    continue;
                uint32_t rgb[4];
                engine::IGfxEngine::Current()->GetPlayerColor(static_cast<int>(::game::CPlayerManager::Info(player).colour), rgb);
                CStatisticCurve curve;
                curve.color = engine::IGfxEngine::ConvertRgbToHicol(rgb[0], rgb[1], rgb[2]);
                curve.white = white;
                curve.table = reinterpret_cast<const int32_t *>(table);
                curve.newest = newest;
                curve.samples = samples;
                curve.series = &series;
                curve.row = player * 49;
                curve.labelColumn = &labelColumn;
                curve.xScale = &xScale;
                curve.yScale = &yScale;
                curve.height = panel.height;
                curve.plotProc = panel.plot;
                curve.dialog = panel.dialog;
                curve.labelCtrl = panel.labels + 3 * i;
                curve.largest = &seen;
                curve.Draw(shown == 1, shown == 0 ? &largest : nullptr);
            }
        }
    }
    engine::IGuiEngine::Current()->UnlockOwnerImage(panel.dialog, panel.image);
    if (rescale != 0) {
        rescale = 0;
        largest = static_cast<float>(seen);
        if (seen < 10)
            largest = 10.0f;
        RedrawRescaled(panel);
    }
}

/* 0x569E20 */
void CPlayerStatisticGraph::Draw4B()
{
    Draw(Layout4B());
}

/* 0x56B600 */
void CPlayerStatisticGraph::Draw1C()
{
    Draw(Layout1C());
}

/* 0x56A960 and 0x56C140 (stdcall, three arguments, ret 0xC): the LineDDA callback. The pixel gets the colour when y > 0. */
void CPlayerStatisticGraph::PlotPoint(int32_t x, int32_t y, uint16_t colour)
{
    if (y <= 0)
        return;
    pixels[static_cast<int32_t>(pitch) * y + x] = colour;
}

/* 0x569D50 and 0x56B530 (cdecl, no arguments; ret 0): the axis marks of the panel */
void CPlayerStatisticGraph::DrawAxisMarks(const Panel &panel)
{
    CStatisticCurve::DrawAxisMarks(*panel.width, *panel.height, panel.plot);
}

/* 0x56AE30 and 0x56C4F0 (cdecl, no arguments; ret 0): the rescale redraw. The quotient (height - 1) / largest is computed on the x87
 * stack and stored as a float; the value (int)largest goes to the panel's value control through the format 0x65D96C; then the panel
 * is drawn again (the original calls the panel's Draw4B or Draw1C through 0x56A950 and 0x56C130). */
void CPlayerStatisticGraph::RedrawRescaled(const Panel &panel)
{
    const float height = *panel.height;
    const float one = kOneFloat;
    __asm__ __volatile__("flds %1\n\t"
                         "fsubs %2\n\t"
                         "fdivs %3\n\t"
                         "fstps %0"
                         : "=m"(yScale)
                         : "m"(height), "m"(one), "m"(largest)
                         : "cc", "memory");
    char buf[0x40];
    /* ftol (truncation toward zero) of the largest value */
    const int32_t value = static_cast<int32_t>(largest);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), value);
    engine::IGuiEngine::Current()->SetText(panel.dialog, panel.valueCtrl, buf);
    Draw(panel);
}

} /* namespace game::statistics */

void CC_CDECL S4R_CPlayerStatisticGraph_Draw4B()
{
    game::statistics::CPlayerStatisticGraph::Panel4B().Draw4B();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CPlayerStatisticGraph_Draw1C()
{
    game::statistics::CPlayerStatisticGraph::Panel1C().Draw1C();
    S4R_NO_TAIL_JUMP();
}

/* 0x56AE90: dialog 0x4B, the labels 0x60D..0x60F, the scale at 0x602AE8 */
void CC_CDECL S4R_CPlayerStatisticGraph_SetModeTexts4B()
{
    game::statistics::CPlayerStatisticGraph::Panel4B().SetModeTexts(0x4B, 0x60D, &game::statistics::kPanel4BWidth);
    S4R_NO_TAIL_JUMP();
}

/* 0x56C550: dialog 0x1C, the labels 0x639..0x63B, the scale at 0x602BC4 */
void CC_CDECL S4R_CPlayerStatisticGraph_SetModeTexts1C()
{
    game::statistics::CPlayerStatisticGraph::Panel1C().SetModeTexts(0x1C, 0x639, &game::statistics::kPanel1CWidth);
    S4R_NO_TAIL_JUMP();
}

/* 0x56A960 (stdcall, three arguments, ret 0xC): the LineDDA callback of dialog 0x4B */
void CC_STDCALL S4R_CPlayerStatisticGraph_PlotPoint4B(int32_t x, int32_t y, uint16_t colour)
{
    game::statistics::CPlayerStatisticGraph::Panel4B().PlotPoint(x, y, colour);
    S4R_NO_TAIL_JUMP();
}

/* 0x56C140 (stdcall, three arguments, ret 0xC): the LineDDA callback of dialog 0x1C */
void CC_STDCALL S4R_CPlayerStatisticGraph_PlotPoint1C(int32_t x, int32_t y, uint16_t colour)
{
    game::statistics::CPlayerStatisticGraph::Panel1C().PlotPoint(x, y, colour);
    S4R_NO_TAIL_JUMP();
}

/* 0x569D50 (cdecl, no arguments; ret 0): the axis marks of dialog 0x4B */
void CC_CDECL S4R_CPlayerStatisticGraph_DrawAxisMarks4B()
{
    game::statistics::CPlayerStatisticGraph::DrawAxisMarks(game::statistics::Layout4B());
    S4R_NO_TAIL_JUMP();
}

/* 0x56B530 (cdecl, no arguments; ret 0): the axis marks of dialog 0x1C */
void CC_CDECL S4R_CPlayerStatisticGraph_DrawAxisMarks1C()
{
    game::statistics::CPlayerStatisticGraph::DrawAxisMarks(game::statistics::Layout1C());
    S4R_NO_TAIL_JUMP();
}

/* 0x56AE30 (cdecl, no arguments; ret 0): the rescale redraw of dialog 0x4B */
void CC_CDECL S4R_CPlayerStatisticGraph_RedrawRescaled4B()
{
    game::statistics::CPlayerStatisticGraph::Panel4B().RedrawRescaled(game::statistics::Layout4B());
    S4R_NO_TAIL_JUMP();
}

/* 0x56C4F0 (cdecl, no arguments; ret 0): the rescale redraw of dialog 0x1C */
void CC_CDECL S4R_CPlayerStatisticGraph_RedrawRescaled1C()
{
    game::statistics::CPlayerStatisticGraph::Panel1C().RedrawRescaled(game::statistics::Layout1C());
    S4R_NO_TAIL_JUMP();
}
