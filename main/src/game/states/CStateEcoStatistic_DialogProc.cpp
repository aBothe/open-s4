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
#include "game/GuiRefreshGameClock.hpp"
#include "game/states/CStateEcoStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/DialogProcHelpers.hpp"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"

using namespace ::game::states::dialogproc;

namespace game::states::menus {

namespace {

constexpr int      kEcoStatisticDialog = 0x16;
constexpr unsigned kEventEcoClose      = 0x77;  /* CMD_ECO_CLOSE of CStateEcoStatistic.cpp */
constexpr unsigned kControlClose       = 0xA78;
constexpr unsigned kControlClockOff    = 0xA81;
constexpr unsigned kControlClockOn     = 0xA82;
constexpr unsigned kControlStatistic   = 0xAEB;
constexpr int      kTextStatistic      = 0xACE; /* the text that the file manager gets for control 0xAEB */

/* the byte 0xA161B4: the clock flag that S4R_RefreshGameClock clears (not named in GuiRefreshGameClock.cpp either) */
uint8_t &ClockFlag() { return GAME_VAR(uint8_t, 0x00A161B4); }

/* 0x542E5D (control 0xAEB): the click sound, then the text through the file manager into a string and the object 0x653FA8 */
void SendStatisticText(int param)
{
    S4R_GuiSound(SOUND_CLICK);
    const char *text = engine::IGuiEngine::Current()->GetText(kEcoStatisticDialog, kTextStatistic);
    msvc6::MsvcString copy;
    copy.allocator = static_cast<uint8_t>(param);
    copy.ptr = nullptr;
    copy.len = 0;
    copy.res = 0;
    msvc6::UnwindGuard freeCopy([&copy] { copy.Free(); }); /* unwind state 1: ~basic_string of the original */
    ((void (CC_THISCALL *)(void *, const char *, msvc6::MsvcString *))VFUNC(CStateEndStatistic::Obj65D6D0(), 9))(CStateEndStatistic::Obj65D6D0(), text, &copy);
    ((void (CC_THISCALL *)(void *, msvc6::MsvcString *))VFUNC(CStateEndStatistic::Obj653FA8(), 0))(CStateEndStatistic::Obj653FA8(), &copy);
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
    case GUI_EVENT_CLICK:
        switch ((unsigned)ctrl & WORD_MASK) {
        case kControlClose:
            S4R_GuiSound(SOUND_CLICK);
            SendPlainEvent(kEventEcoClose);
            break;
        case kControlClockOff:
            ClockFlag() = 0;
            S4R_RefreshGameClockPanel();
            break;
        case kControlClockOn:
            ClockFlag() = 1;
            S4R_RefreshGameClockPanel();
            break;
        case kControlStatistic:
            SendStatisticText(param);
            break;
        default:
            break;
        }
        return true;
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
