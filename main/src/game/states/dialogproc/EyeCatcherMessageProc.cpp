/*
 * game/states/dialogproc/EyeCatcherMessageProc.cpp - the message procedure of dialog 0x34 (0x54E250; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). Ported from the listing. The original's exception frame only restores fs:[0]
 * on the way out, and the CEvn_Logic records are plain stack objects with no unwinding, so the port has no unwind guard.
 *   msg 0: the eye catcher texts (S4R_RefreshEyeCatcherTexts), then the flag text (-1, true).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1).
 *   msg 3: the controls 0x2A0 .. 0x2C3 (CaseOfControl) send the logic event 0x1B5 with the case's lParam when bit 16 of wParam is
 *          set, else the logic event 0x191 with lParam 0. Cases 0 .. 6 are built by the imported constructor, cases 7 .. 11 by hand.
 *          Other controls send nothing.
 *   msg 5: the same controls set the flag text (FLAG_INDEX[case], false); other controls set (-1, true).
 *   msg 6: the flag text (-1, true).
 *   msg 7: the same controls send the logic event 0x1B6 with wParam 0 and the case's lParam (imported constructor); others nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

constexpr int MSG_FLAG = 5;                        /* the flag text of a control */
constexpr int MSG_FLAG_RESET = 6;                  /* the flag text (-1, true) */
constexpr int MSG_LIST = 7;                        /* the logic event 0x1B6 of a control */
constexpr unsigned EVENT_CASE_ON = 0x1B5;          /* msg 3 with bit 16 of wParam set */
constexpr unsigned EVENT_CASE_OFF = 0x191;         /* msg 3 without bit 16 */
constexpr unsigned EVENT_CASE_LIST = 0x1B6;        /* msg 7 */
constexpr int CASE_COUNT = 12;

/* the case of a control 0x2A0 .. 0x2C3 (the controls of msg 3, 5 and 7), -1 for any other control */
int CaseOfControl(unsigned control)
{
    switch (control) {
    case ControlWord(GuiButton::EyeCatcherCoatOfArms): return 0;
    case ControlWord(GuiButton::EyeCatcherSmallGarden): return 1;
    case ControlWord(GuiButton::EyeCatcherRoundBench): return 2;
    case ControlWord(GuiButton::EyeCatcherTwoBouquets): return 3;
    case ControlWord(GuiButton::EyeCatcherHolyCarving): return 4;
    case ControlWord(GuiButton::EyeCatcherHolyTrunk): return 5;
    case ControlWord(GuiButton::EyeCatcherGreatWarrior): return 6;
    case ControlWord(GuiButton::EyeCatcherFlowerBasket): return 7;
    case ControlWord(GuiButton::EyeCatcherGreatFarmer): return 8;
    case ControlWord(GuiButton::EyeCatcherParkOfPeace): return 9;
    case ControlWord(GuiButton::EyeCatcherBurialChamber): return 10;
    case ControlWord(GuiButton::EyeCatcherFountain): return 11;
    default: return -1;
    }
}

/* the eye catcher index that msg 5 sets for each case (the second argument is false) */
constexpr int FLAG_INDEX[CASE_COUNT] = { 1, 4, 0, 2, 5, 6, 7, 3, 8, 9, 10, 11 };
/* the lParam of the logic event of each case */
constexpr unsigned CASE_LPARAM[CASE_COUNT] = { 0x41, 0x44, 0x40, 0x42, 0x45, 0x46, 0x47, 0x43, 0x48, 0x49, 0x4A, 0x4B };

/* msg 3 for the case: the cases 0 .. 6 use the imported constructor, the cases 7 .. 11 the inline one (see the header comment) */
void SendCaseEvent(int caseIndex, bool bit16)
{
    const unsigned type = bit16 ? EVENT_CASE_ON : EVENT_CASE_OFF;
    const unsigned lParam = bit16 ? CASE_LPARAM[caseIndex] : 0;
    if (caseIndex < 7)
        SendLogicImported(type, 0, lParam);
    else
        SendLogic(type, 0, lParam);
}

} // namespace

/* 0x54E250 (cdecl; dialog 0x34; see the header comment above for the messages). */
bool CC_CDECL S4R_EyeCatcher_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    const int caseIndex = CaseOfControl(control);
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshEyeCatcherTexts();
        S4R_SetEyeCatcherFlagTexts(-1, true);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:
        if (caseIndex >= 0)
            SendCaseEvent(caseIndex, Bit16((unsigned)wParam) != 0);
        return true;
    case MSG_FLAG:
        if (caseIndex >= 0)
            S4R_SetEyeCatcherFlagTexts(FLAG_INDEX[caseIndex], false);
        else
            S4R_SetEyeCatcherFlagTexts(-1, true);
        return true;
    case MSG_FLAG_RESET:
        S4R_SetEyeCatcherFlagTexts(-1, true);
        return true;
    case MSG_LIST:
        if (caseIndex >= 0)
            SendLogicImported(EVENT_CASE_LIST, 0, CASE_LPARAM[caseIndex]);
        return true;
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}
