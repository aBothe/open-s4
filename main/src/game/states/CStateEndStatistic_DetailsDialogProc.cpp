/*
 * CStateEndStatistic_DetailsDialogProc.cpp - CStateEndStatistic::DetailsDialogProc, the message procedure of the details
 * dialog 0x15 of the end statistic (0x538AF0, cdecl: event, ctrl, param; returns false without the event engine, true otherwise).
 *   event 0 (open): the three header texts (SetDetailHeaders, 0x535BF0). No rows are set here.
 *   event 1 (hover): acts only when bit 16 of ctrl is set (the pointer enters); no hover sound.
 *       0x858 (up): when the scroll position is above 0, it goes back by one row.
 *       0x857 (down): when scroll + 10 is below the row count (0xA0BB8C), it goes on by one row.
 *   event 3 (click): the low word 0x83A gives GUI sound 2, then the plain event 0x75 (CMD_STAT_DETAILS_CLOSE). Bit 16 is not checked.
 *   event 8 / 9: the tooltip of param (the empty text for -1), plain or extended.
 *   event 10 (wheel): the signed high word of ctrl is the delta; above 0 scrolls up (when the position is above 0), below 0
 *       scrolls down (when scroll + 10 is below the row count); 0 does nothing.
 * Each scroll stores the new position, plays GUI sound 2 and sets the ten rows (SetDetailRows, 0x535B00).
 * All other events return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"

using namespace ::game::states::dialogproc;

namespace game::states::menus {

namespace {

constexpr unsigned kControlScrollUp   = 0x858;
constexpr unsigned kControlScrollDown = 0x857;
constexpr unsigned kControlClose      = 0x83A;
constexpr unsigned kEventDetailsClose = 0x75; /* CMD_STAT_DETAILS_CLOSE of MenuStateCommon.hpp */
constexpr int      kRowsShown         = 10;  /* the rows of the dialog */

/* 0x538C94 (the tail of the scroll branches): the new position, GUI sound 2, then the ten rows */
void ScrollDetailsTo(int scroll)
{
    CStateEndStatistic::DetailScroll() = scroll;
    S4R_GuiSound(SOUND_CLICK);
    CStateEndStatistic::SetDetailRows();
}

bool CanScrollUp() { return CStateEndStatistic::DetailScroll() > 0; }

bool CanScrollDown() { return CStateEndStatistic::DetailScroll() + kRowsShown < CStateEndStatistic::DetailRowCount(); }

} /* namespace */

/* 0x538AF0 (cdecl; dialog 0x15; ret; returns al). See the file header. */
bool CC_CDECL CStateEndStatistic::DetailsDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)ctrl & WORD_MASK;
    switch (event) {
    case GUI_EVENT_OPEN:
        SetDetailHeaders();
        return true;
    case GUI_EVENT_HOVER:
        if (Bit16((unsigned)ctrl) == 0)
            return true;
        if (control == kControlScrollUp) {
            if (CanScrollUp())
                ScrollDetailsTo(DetailScroll() - 1);
        } else if (control == kControlScrollDown) {
            if (CanScrollDown())
                ScrollDetailsTo(DetailScroll() + 1);
        }
        return true;
    case GUI_EVENT_CLICK:
        if (control == kControlClose) {
            S4R_GuiSound(SOUND_CLICK);
            SendPlainEvent(kEventDetailsClose);
        }
        return true;
    case GUI_EVENT_TOOLTIP:
        SetTooltipOf(param, false);
        return true;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipOf(param, true);
        return true;
    case GUI_EVENT_WHEEL: {
        const int16_t delta = (int16_t)((unsigned)ctrl >> 16);
        if (delta > 0) {
            if (CanScrollUp())
                ScrollDetailsTo(DetailScroll() - 1);
        } else if (delta < 0) {
            if (CanScrollDown())
                ScrollDetailsTo(DetailScroll() + 1);
        }
        return true;
    }
    default:
        return true;
    }
}

} /* namespace game::states::menus */
