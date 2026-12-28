/*
 * CStateEcoStatistic_DialogProc.cpp - CStateEcoStatistic::DialogProc, the message procedure of dialog 0x16 of the economy
 * statistic (0x542C60, cdecl: event, ctrl, param; returns false without the event engine, true otherwise).
 *   event 0 (open): the game clock refresh S4R_RefreshGameClock (0x542C40).
 *   event 1 (hover): GUI sound 1 when bit 16 of ctrl is set, else sound 0.
 *   event 3 (click), the low word of ctrl:
 *     0xA78: GUI sound 2, then the plain event 0x77 (CMD_ECO_CLOSE of CStateEcoStatistic.cpp).
 *     0xA81 / 0xA82: the clock flag 0xA161B4 becomes 0 / 1, then the clock panel S4R_RefreshGameClockPanel (0x5420B0).
 *     0xAEB: GUI sound 2; the text 0xACE of dialog 0x16 goes to the file manager (vtable slot 9 of 0x65D6D0) into a string,
 *            which the object at 0x653FA8 takes (slot 0); then the string's buffer is released in place (ReleaseShared).
 *            The string's allocator byte takes the low byte of param, as the original writes it (no reader of it is known).
 *   event 8 / 9: the tooltip of param (the empty text for -1), plain or extended.
 * All other events return true. The exception frame of the original destroys the string (its unwind state 1) and the event
 * object (state 0); the event is a plain object, so only the string has a guard.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ForBuild.hpp"
#include "game/GuiRefreshGameClock.hpp"
#include "game/states/CStateEcoStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "CClipboard.hpp"
#include "game/states/DialogProcHelpers.hpp"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"

using namespace ::game::states::dialogproc;

namespace game::states::menus {

namespace {

constexpr int      kEcoStatisticDialog = 0x16;
constexpr unsigned kEventEcoClose      = 0x77;  /* CMD_ECO_CLOSE of CStateEcoStatistic.cpp */
/* the control and text IDs of 2.50.1508 are one lower than those of the 2.50.1516 reference build */
unsigned ControlClose()     { return engine::ForBuild(0xA78u, 0xA77u); }
unsigned ControlClockOff()  { return engine::ForBuild(0xA81u, 0xA80u); }
unsigned ControlClockOn()   { return engine::ForBuild(0xA82u, 0xA81u); }
unsigned ControlStatistic() { return engine::ForBuild(0xAEBu, 0xAEAu); }
/* the text that the file manager gets for control 0xAEB */
int TextStatistic()         { return engine::ForBuild(0xACE, 0xACD); }

/* 0x542E5D (control 0xAEB): the click sound, then the text through the file manager into a string and the object 0x653FA8 */
void SendStatisticText(int param)
{
    S4R_GuiSound(SOUND_CLICK);
    const char *text = engine::IGuiEngine::Current()->GetText(kEcoStatisticDialog, TextStatistic());
    msvc6::MsvcString copy;
    copy.allocator = static_cast<uint8_t>(param);
    copy.ptr = nullptr;
    copy.len = 0;
    copy.res = 0;
    msvc6::UnwindGuard freeCopy([&copy] { copy.Free(); }); /* unwind state 1: ~basic_string of the original */
    static_cast<CRandomMaps *>(CStateEndStatistic::Obj65D6D0())->CallParseMapName(text, &copy);
    static_cast<CClipboard *>(CStateEndStatistic::Obj653FA8())->CallSetFromString(&copy);
    freeCopy.Dismiss();
    copy.ReleaseShared(); /* the original releases the buffer inline: count 0 or 0xFF frees it, else the count goes down */
}

} /* namespace */

/* 0x542C60 (cdecl; dialog 0x16; ret; returns al). See the file header. */
bool CC_CDECL CStateEcoStatistic::DialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        S4R_RefreshGameClock();
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(Bit16((unsigned)ctrl));
        return true;
    case GUI_EVENT_CLICK: {
        /* if chain: the control IDs are runtime values (engine::ForBuild), so they cannot be case labels */
        const unsigned control = (unsigned)ctrl & WORD_MASK;
        if (control == ControlClose()) {
            S4R_GuiSound(SOUND_CLICK);
            SendPlainEvent(kEventEcoClose);
        } else if (control == ControlClockOff()) {
            ::GuiRefreshGameClock::ClockFlag() = 0;
            S4R_RefreshGameClockPanel();
        } else if (control == ControlClockOn()) {
            ::GuiRefreshGameClock::ClockFlag() = 1;
            S4R_RefreshGameClockPanel();
        } else if (control == ControlStatistic()) {
            SendStatisticText(param);
        }
        return true;
    }
    case GUI_EVENT_TOOLTIP:
        SetTooltipOf(param, false);
        return true;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipOf(param, true);
        return true;
    default:
        return true;
    }
}

} /* namespace game::states::menus */
