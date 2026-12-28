/* game/statistics/CPlayerStatisticGraph_MessageProc4B.cpp - 0x56AFC0 (cdecl; msg, wParam, lParam; ret 0; returns al): the message
 * procedure of the statistic panel dialog 0x4B, on the object Panel4B() (global 0xA30CE8). Its body is the same as the one of dialog
 * 0x1C (CPlayerStatisticGraph_MessageProc1C.cpp) with the controls and callees of this panel; the differences are listed here.
 *   msg 0: init as dialog 0x1C; SelectControl(0x4B, 0x5F0 / 0x613 / 0x5F3, true); SetModeTexts4B, DrawPanel4B.
 *   msg 3: GuiSound(2), then the control (low word of wParam):
 *          0x5F0..0x5F2: mode 0, 1, 2; SetModeTexts4B and DrawPanel4B, unless suppressRedraw is set.
 *          0x5F3..0x5FA: visible[0..7] toggled; rescale = 1; DrawPanel4B, unless suppressRedraw is set.
 *          0x611 / 0x612: labelColumn + 1 (at most 15) / - 1 (at least 0); DrawPanel4B (no suppressRedraw test).
 *          0x613: rescale = 1; the text 0x66149C ("%") on control 0x610; series = 0; DrawPanel4B unless suppressRedraw is set.
 *          0x614 / 0x615: rescale = 1; the empty text on control 0x610; series = 2 / 1; DrawPanel4B unless suppressRedraw is set.
 *          0x616 / 0x617: GrowLargest / ShrinkLargest with RedrawRescaled4B.
 *          other controls: nothing.
 *   msg 1: GuiSound(bit 16 of lParam). msg 8: Draw4B, then the tooltip; msg 9: the extended tooltip.
 *   msg 10: the wheel delta (signed high word of wParam): above 10 ShrinkLargest, below 10 GrowLargest, 10 nothing.
 *   msg 11: DrawPanel4B. Every other message: nothing.
 * Floating point: display-only, as in dialog 0x1C. The event engine is checked first; without it the procedure returns false. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/statistics/CPlayerStatisticLegend.hpp"
#include "game/states/DialogProcHelpers.hpp"

namespace game::statistics {

namespace {

/* the panel dialog and its controls (the ids of the original) */
constexpr int32_t PANEL_DIALOG = 0x4B;
constexpr int32_t CONTROL_MODE_FIRST = 0x5F0;     /* 0x5F0..0x5F2: mode 0, 1, 2 */
constexpr int32_t CONTROL_VISIBLE_FIRST = 0x5F3;  /* 0x5F3..0x5FA: visible[0..7] */
constexpr int32_t CONTROL_VISIBLE_LAST = 0x5FA;
constexpr int32_t CONTROL_LABEL_UP = 0x611;       /* labelColumn + 1 */
constexpr int32_t CONTROL_LABEL_DOWN = 0x612;     /* labelColumn - 1 */
constexpr int32_t CONTROL_SERIES_ZERO = 0x613;    /* the text "%" on the value control, series 0 */
constexpr int32_t CONTROL_SERIES_TWO = 0x614;     /* the empty text, series 2 */
constexpr int32_t CONTROL_SERIES_ONE = 0x615;     /* the empty text, series 1 */
constexpr int32_t CONTROL_LARGEST_UP = 0x616;
constexpr int32_t CONTROL_LARGEST_DOWN = 0x617;
constexpr int32_t CONTROL_TEXT = 0x610;           /* the value control that the texts of 0x613..0x615 go to */

/* the width of the image 299.0 (0x602AE8) and the factor 1/15 of the x scale (0x602A08) */
const uintptr_t kWidthAddress4B = EXE_ADDRESS(0x00602AE8);
const uintptr_t kLabelScaleAddress = EXE_ADDRESS(0x00602A08);

float FloatAt(uintptr_t address)
{
    return *reinterpret_cast<const float *>(address);
}

/* the text "%" of the data (0x66149C, the value text of dialog 0x4B) */
const char *PercentText()
{
    return reinterpret_cast<const char *>(EXE_ADDRESS(0x0066149C));
}

/* the click tails: a redraw of the panel unless suppressRedraw is set; the mode texts first when asked */
void RedrawAfterClick(CPlayerStatisticGraph &graph, bool withModeTexts)
{
    if (graph.suppressRedraw != 0)
        return;
    if (withModeTexts)
        S4R_CPlayerStatisticGraph_SetModeTexts4B();
    CGuiEventHandler::DrawPanel4B();
}

/* msg 0: the init of the panel */
void Initialise(CPlayerStatisticGraph &graph)
{
    graph.pixels = nullptr;
    graph.largest = 100.0f;
    graph.playerCount = 0;
    graph.suppressRedraw = 1;
    S4R_CPlayerStatisticGraph_RedrawRescaled4B();
    S4R_CPlayerStatisticGraph_RefreshLegend4B();
    graph.xScale = FloatAt(kWidthAddress4B) * FloatAt(kLabelScaleAddress);
    graph.mode = 0;
    graph.series = 0;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SelectControl(PANEL_DIALOG, CONTROL_MODE_FIRST, true);
    gui->SelectControl(PANEL_DIALOG, CONTROL_SERIES_ZERO, true);
    gui->SelectControl(PANEL_DIALOG, CONTROL_VISIBLE_FIRST, true);
    graph.suppressRedraw = 0;
    S4R_CPlayerStatisticGraph_SetModeTexts4B();
    CGuiEventHandler::DrawPanel4B();
}

/* the value control gets a text and the series is set; the rescale flag is set first (as the original) */
void SetValueText(CPlayerStatisticGraph &graph, const char *text, int32_t series)
{
    graph.rescale = 1;
    engine::IGuiEngine::Current()->SetText(PANEL_DIALOG, CONTROL_TEXT, text);
    graph.series = series;
}

/* msg 3 with the control (low word of wParam); the click sound was already played */
void Click(CPlayerStatisticGraph &graph, int32_t control)
{
    if (control >= CONTROL_MODE_FIRST && control <= CONTROL_MODE_FIRST + 2) {
        graph.mode = control - CONTROL_MODE_FIRST;
        RedrawAfterClick(graph, true);
        return;
    }
    if (control >= CONTROL_VISIBLE_FIRST && control <= CONTROL_VISIBLE_LAST) {
        uint8_t &visible = graph.visible[control - CONTROL_VISIBLE_FIRST];
        graph.rescale = 1;
        visible = (visible == 0) ? 1 : 0;
        RedrawAfterClick(graph, false);
        return;
    }
    switch (control) {
    case CONTROL_LABEL_UP:
        if (++graph.labelColumn > 15)
            graph.labelColumn = 15;
        CGuiEventHandler::DrawPanel4B();
        break;
    case CONTROL_LABEL_DOWN:
        if (--graph.labelColumn < 0)
            graph.labelColumn = 0;
        CGuiEventHandler::DrawPanel4B();
        break;
    case CONTROL_SERIES_ZERO:
        SetValueText(graph, PercentText(), 0);
        RedrawAfterClick(graph, false);
        break;
    case CONTROL_SERIES_TWO:
        SetValueText(graph, engine::IGuiEngine::EmptyText(), 2);
        RedrawAfterClick(graph, false);
        break;
    case CONTROL_SERIES_ONE:
        SetValueText(graph, engine::IGuiEngine::EmptyText(), 1);
        RedrawAfterClick(graph, false);
        break;
    case CONTROL_LARGEST_UP:
        graph.GrowLargest(S4R_CPlayerStatisticGraph_RedrawRescaled4B);
        break;
    case CONTROL_LARGEST_DOWN:
        graph.ShrinkLargest(S4R_CPlayerStatisticGraph_RedrawRescaled4B);
        break;
    default:
        break;
    }
}

} /* namespace */

} /* namespace game::statistics */

/* 0x56AFC0 (cdecl; msg, wParam, lParam; ret 0; returns al). See the file comment. */
bool game::statistics::CPlayerStatisticGraph::MessageProc4B(int32_t msg, int32_t wParam, int32_t lParam)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    CPlayerStatisticGraph &graph = Panel4B();
    switch (msg) {
    case 0:
        Initialise(graph);
        return true;
    case 1:
        S4R_GuiSound(game::states::dialogproc::Bit16(static_cast<unsigned>(lParam)));
        return true;
    case 3:
        S4R_GuiSound(game::states::dialogproc::SOUND_CLICK);
        Click(graph, static_cast<int32_t>(static_cast<uint32_t>(wParam) & 0xFFFF));
        return true;
    case 8:
        graph.Draw4B();
        game::states::dialogproc::SetTooltipOf(lParam, false);
        return true;
    case 9:
        game::states::dialogproc::SetTooltipOf(lParam, true);
        return true;
    case 10: {
        /* the wheel delta: the signed high word of wParam (signed compares, as the original's cmp ax / jle / jge) */
        const int16_t delta = static_cast<int16_t>(static_cast<uint32_t>(wParam) >> 16);
        if (delta > 10)
            graph.ShrinkLargest(S4R_CPlayerStatisticGraph_RedrawRescaled4B);
        else if (delta < 10)
            graph.GrowLargest(S4R_CPlayerStatisticGraph_RedrawRescaled4B);
        return true;
    }
    case 11:
        CGuiEventHandler::DrawPanel4B();
        return true;
    default:
        return true;
    }
}

/* the hook of 0x56AFC0 (the global thunk of the declaration in CPlayerStatisticGraph.hpp) */
bool CC_CDECL S4R_CPlayerStatisticGraph_MessageProc4B(int32_t msg, int32_t wParam, int32_t lParam)
{
    const bool result = game::statistics::CPlayerStatisticGraph::MessageProc4B(msg, wParam, lParam);
    S4R_NO_TAIL_JUMP();
    return result;
}
