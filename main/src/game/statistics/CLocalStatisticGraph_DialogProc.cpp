/* game/statistics/CLocalStatisticGraph_DialogProc.cpp - 0x5693F0 (cdecl; event, control, parameter; ret 0; returns al: bool): the message
 * procedure of the statistic panel dialog 0x4C. game/states/InGameDialog06MessageProc.cpp passes it to the panel swap. It returns false only
 * when the event engine (0xA32A10) does not exist, otherwise true. The events are the GUI engine's (GUI_EVENT_*); event 1 (hover) reads the
 * third argument (parameter), the wheel (event 10) the signed high word of control. Listing comments are kept above the x87 steps.
 */
#include "s4.h"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/GuiTooltips.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"

namespace game::statistics {

namespace {

/* the panel dialog and its control ids (the numbers of the original) */
constexpr int32_t kPanelDialog = 0x4C;
constexpr int32_t kModeControlFirst = 0x5C0;       /* 0x5C0, 0x5C1, 0x5C2: the modes 0, 1, 2 */
constexpr int32_t kModeControlLast = 0x5C2;
constexpr int32_t kLabelUpControl = 0x5CA;         /* labelColumn + 1, at most 15 */
constexpr int32_t kLabelDownControl = 0x5CB;       /* labelColumn - 1, at least 0 */
constexpr int32_t kSeriesNoRescaleControl = 0x5CC; /* series 0x1C without rescale; also selected when the panel opens */
constexpr int32_t kZoomOutControl = 0x5D6;         /* largest * 0.9, at least 10 */
constexpr int32_t kZoomInControl = 0x5D7;          /* largest * 1.1, at most 9999 */
constexpr int32_t kNoSeries = -1;

/* GUI sounds (S4R_GuiSound): 0 hover off, 1 hover on, 2 click */
constexpr int32_t kSoundOff = 0;
constexpr int32_t kSoundOn = 1;
constexpr int32_t kSoundClick = 2;

/* the clamps of largest; the listing stores these as the immediates 0x41200000 (10.0) and 0x461C3C00 (9999.0) */
constexpr float kMinimumLargest = 10.0f;
constexpr float kMaximumLargest = 9999.0f;
/* the value of the panel at its opening (immediate 0x42C80000) */
constexpr float kOpeningLargest = 100.0f;

/* the float constants of the listing, read from the game's data */
const float &PlotWidth() { return CLocalStatisticGraph::kPlotWidth; }    /* 299.0 */
/* 0x602A08: 1/15 as a float */
const float kXScaleFactor = 0x1.1111120000000p-4f;
const float &XScaleFactor() { return kXScaleFactor; }
/* 0x602A10: 0.1, the zoom step (exe value, generated) */
const float kZoomStepFactor = 0x1.99999ap-4f;
const float &ZoomStepFactor() { return kZoomStepFactor; }

/* 0x56941A: xScale = 299.0 * (1/15) with one rounding to single precision (listing: fld [0x6029F8]; fmul [0x602A08]; fstp [0xA30CD8]) */
float ProductOfFloats(float factor, float otherFactor)
{
    float product;
    __asm__ __volatile__("flds %[factor]\n\t"
                         "fmuls %[otherFactor]\n\t"
                         "fstps %[product]\n\t"
                         : [product] "=m"(product)
                         : [factor] "m"(factor), [otherFactor] "m"(otherFactor)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return product;
}

/* 0x56983B and 0x56954A (zoom out, control 0x5D6 and the wheel above 10). Listing: fld largest; fmul 0.1; fsubr largest (AT&T fsubrs m32
 * is the Intel fsubr m32fp: memory minus st0, so largest - largest * 0.1); fst largest; fcomp 10.0; fnstsw ax; test ah,1 (C0: below 10).
 * The stored value and the status word are the outputs; the clamp is done in C++ with the same condition. */
void ZoomOutLargest(float &largest)
{
    float reducedLargest;
    uint16_t statusWord;
    __asm__ __volatile__("flds %[largest]\n\t"
                         "fmuls %[zoomStep]\n\t"
                         "fsubrs %[largest]\n\t"
                         "fsts %[reducedLargest]\n\t"
                         "fcomps %[minimum]\n\t"
                         "fnstsw %%ax\n\t"
                         "movw %%ax, %[statusWord]\n\t"
                         : [reducedLargest] "=m"(reducedLargest), [statusWord] "=m"(statusWord)
                         : [largest] "m"(largest), [zoomStep] "m"(ZoomStepFactor()), [minimum] "m"(kMinimumLargest)
                         : "ax", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    largest = reducedLargest;
    if ((statusWord & 0x0100u) != 0) /* C0: below 10 */
        largest = kMinimumLargest;
}

/* 0x569874 and 0x569589 (zoom in, control 0x5D7 and the wheel below 10). Listing: fld largest; fmul 0.1; fadd largest; fst largest;
 * fcomp 9999.0; fnstsw ax; test ah,0x41 (C0 or C3: not above 9999). */
void ZoomInLargest(float &largest)
{
    float enlargedLargest;
    uint16_t statusWord;
    __asm__ __volatile__("flds %[largest]\n\t"
                         "fmuls %[zoomStep]\n\t"
                         "fadds %[largest]\n\t"
                         "fsts %[enlargedLargest]\n\t"
                         "fcomps %[maximum]\n\t"
                         "fnstsw %%ax\n\t"
                         "movw %%ax, %[statusWord]\n\t"
                         : [enlargedLargest] "=m"(enlargedLargest), [statusWord] "=m"(statusWord)
                         : [largest] "m"(largest), [zoomStep] "m"(ZoomStepFactor()), [maximum] "m"(kMaximumLargest)
                         : "ax", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    largest = enlargedLargest;
    if ((statusWord & 0x4100u) == 0) /* C0 or C3 clear: above 9999 */
        largest = kMaximumLargest;
}

/* the series of a click that sets rescale = 1, series = N and draws (the blocks of the listing's table 0x569BAC, 0x569C28 and 0x569C64);
 * kNoSeries for the controls that do nothing. The controls 0x5C0..0x5C2, 0x5CA, 0x5CB, 0x5CC, 0x5D6 and 0x5D7 are handled in Click. */
int32_t RescaledSeriesOfControl(int32_t control)
{
    switch (control) {
    case 0x5CD: return 0x26;
    case 0x5CE: return 0x0D;
    case 0x5CF: return 0x1A;
    case 0x5D0: return 0x14;
    case 0x5D1: return 0x0F;
    case 0x5D2: return 0x28;
    case 0x5D3: return 0x18;
    case 0x5D4: return 0x0C;
    case 0x5D5: return 0x10;
    case 0x5D8: return 0x15;
    case 0x5D9: return 0x1B;
    case 0x5DA: return 0x0E;
    case 0x5DB: return 0x09;
    case 0x5DC: return 0x27;
    case 0x5DD: return 0x13;
    case 0x5DE: return 0x11;
    case 0x5DF: return 0x1E;
    case 0x5E0: return 0x16;
    case 0x5E1: return 0x12;
    case 0x5E2: return 0x07;
    case 0x5E3: return 0x29;
    case 0x5E4: return 0x25;
    case 0x5E5: return 0x22;
    case 0x5E6: return 0x23;
    case 0x5E7: return 0x1F;
    case 0x5E8: return 0x21;
    case 0x5E9: return 0x0A;
    case 0x5ED: return 0x17;
    case 0x5EE: return 0x2A;
    case 0xB2F: return 0x08;
    case 0xB30: return 0x24;
    case 0xB31: return 0x2B;
    case 0xB43: return 0x2E;
    case 0xB44: return 0x2C;
    case 0xB45: return 0x2D;
    case 0xB46: return 0x30;
    case 0xB47: return 0x2F;
    case 0xB5C: return 0x0B;
    case 0xB5D: return 0x20;
    case 0xB5E: return 0x1D;
    case 0xB5F: return 0x19;
    default: return kNoSeries;
    }
}

/* 0x56941A (event 0): the panel starts at largest 100, the header texts, xScale = 299 / 15, the first two controls selected. */
void OpenPanel(CLocalStatisticGraph &graph)
{
    graph.openInProgress = 1;
    graph.pixels = nullptr;
    graph.largest = kOpeningLargest;
    CLocalStatisticGraph::RedrawRescaled();
    CLocalStatisticGraph::SetHeaderTexts();
    graph.xScale = ProductOfFloats(PlotWidth(), XScaleFactor());
    graph.mode = 0;
    graph.series = 0;
    engine::IGuiEngine *const guiEngine = engine::IGuiEngine::Current();
    guiEngine->SelectControl(kPanelDialog, kModeControlFirst, true);
    guiEngine->SelectControl(kPanelDialog, kSeriesNoRescaleControl, true);
    graph.openInProgress = 0;
    graph.SetModeTexts();
    graph.Draw();
}

/* 0x569516 (event 1, hover): the sound 1 when bit 16 of the third argument is set, else 0 */
void Hover(int32_t parameter)
{
    S4R_GuiSound(((static_cast<uint32_t>(parameter) >> 16) & 1u) != 0 ? kSoundOn : kSoundOff);
}

/* 0x5695C2 (event 3, click): the click sound, then the control in the low word of the second argument */
void Click(CLocalStatisticGraph &graph, int32_t control)
{
    S4R_GuiSound(kSoundClick);
    const int32_t controlId = control & 0xFFFF;
    switch (controlId) {
    case kModeControlFirst:
    case 0x5C1:
    case kModeControlLast: /* mode 0, 1 or 2 */
        graph.mode = controlId - kModeControlFirst;
        if (graph.openInProgress != 0)
            return;
        graph.SetModeTexts();
        graph.Draw();
        return;
    case kLabelUpControl:
        graph.labelColumn = graph.labelColumn + 1;
        if (graph.labelColumn > 15)
            graph.labelColumn = 15;
        graph.Draw();
        return;
    case kLabelDownControl:
        graph.labelColumn = graph.labelColumn - 1;
        if (graph.labelColumn < 0)
            graph.labelColumn = 0;
        graph.Draw();
        return;
    case kSeriesNoRescaleControl: /* series 0x1C; drawn only when the open event is not running */
        graph.series = 0x1C;
        if (graph.openInProgress == 0)
            graph.Draw();
        return;
    case kZoomOutControl:
        ZoomOutLargest(graph.largest);
        CLocalStatisticGraph::RedrawRescaled();
        return;
    case kZoomInControl:
        ZoomInLargest(graph.largest);
        CLocalStatisticGraph::RedrawRescaled();
        return;
    default:
        break;
    }
    const int32_t series = RescaledSeriesOfControl(controlId);
    if (series != kNoSeries) {
        graph.rescale = 1;
        graph.series = series;
        graph.Draw();
    }
}

} /* namespace */

/* 0x5693F0 (cdecl; event, control, parameter; ret 0; returns al). See the file header. */
bool CLocalStatisticGraph::DialogProc(int32_t event, int32_t control, int32_t parameter)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    CLocalStatisticGraph &graph = Instance();
    switch (event) {
    case GUI_EVENT_OPEN:
        OpenPanel(graph);
        break;
    case GUI_EVENT_HOVER:
        Hover(parameter);
        break;
    case GUI_EVENT_CLICK:
        Click(graph, control);
        break;
    case GUI_EVENT_TOOLTIP: /* 0x569495: the graph is drawn first, then the plain tooltip of parameter (the empty text for -1) */
        graph.Draw();
        SetTooltipText(parameter, false);
        break;
    case GUI_EVENT_TOOLTIP_EXT: /* 0x5694D8: the extended tooltip, no draw */
        SetTooltipText(parameter, true);
        break;
    case GUI_EVENT_WHEEL: { /* 0x56953D: the signed high word of control; above 10 zooms out, below 10 zooms in, 10 does nothing */
        const int16_t wheelDelta = static_cast<int16_t>(static_cast<uint32_t>(control) >> 16);
        if (wheelDelta > 10) {
            ZoomOutLargest(graph.largest);
            CLocalStatisticGraph::RedrawRescaled();
        } else if (wheelDelta < 10) {
            ZoomInLargest(graph.largest);
            CLocalStatisticGraph::RedrawRescaled();
        }
        break;
    }
    case GUI_EVENT_CLOSE: /* 0x569B70: draws only */
        graph.Draw();
        break;
    default: /* events 2, 4..7 and everything above 11: nothing */
        break;
    }
    return true;
}

} /* namespace game::statistics */

/* 0x5693F0 */
bool CC_CDECL S4R_CLocalStatisticGraph_DialogProc(int32_t event, int32_t control, int32_t parameter)
{
    return game::statistics::CLocalStatisticGraph::DialogProc(event, control, parameter);
}
