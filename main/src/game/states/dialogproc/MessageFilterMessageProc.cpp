/*
 * game/states/dialogproc/MessageFilterMessageProc.cpp - the message procedure of the in-game options dialog 0x27, the message level checkboxes
 * (0x566010; cdecl: event, ctrl, param; returns false without the event engine, true otherwise). Ported from the listing.
 * The original's exception frame only restores fs:[0] on the way out, and nothing in the body owns an object that needs
 * unwinding, so the port has no unwind guard.
 *   event 0: the busy flag 0xA30CA4 is cleared, then the texts (0x565E30) and the checkboxes (0x565B60) are refreshed.
 *   event 1: the GUI sound of bit 16 of ctrl (0 or 1).
 *   event 3: while the busy flag is clear, the low word of ctrl picks one of the thirteen checkboxes 0x4AA .. 0x4B6. Bit 16 of
 *            ctrl sets its bits of the message level mask (the msgLevelMask of the running game), otherwise they are cleared;
 *            then the GUI sound 1 and the plain event 0x22 follow. Other controls return true.
 *   event 8 / 9: the tooltip of param (the empty text for -1), the plain or the extended one.
 * All other events return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshOptions.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "CGuiEventHandler.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

constexpr unsigned FIRST_CHECKBOX = ControlWord(GuiButton::MessageFilterBuildingSite);          /* the checkbox of the lowest message level bits */
constexpr unsigned CHECKBOX_COUNT = 13;             /* 0x4AA .. 0x4B6 */
constexpr unsigned EVENT_CHECKBOX = 0x22;           /* the plain event each checkbox sends */
constexpr int SOUND_ON = 1;                         /* the GUI sound of the checkboxes */

/* the busy flag of dialog 0x27 (0xA30CA4): set while the checkboxes are refreshed (GuiRefreshOptions.cpp reads it too) */

/* the message level mask of the running game (the same dword the checkbox refresh reads) */
int32_t &MsgLevelMask() { return game::states::game::CStateGame::Current()->Options()->msgLevelMask; }

/* the mask bits of each checkbox, in control order (0x4AA first); the checked state is the same bits tested by the refresh */
struct CheckboxBits {
    uint32_t mask;
};
constexpr CheckboxBits kCheckboxBits[CHECKBOX_COUNT] = {
    {0x9000000}, /* 0x4AA */
    {0x5000000}, /* 0x4AB */
    {0x90000},   /* 0x4AC */
    {0x50000},   /* 0x4AD */
    {0x30000},   /* 0x4AE */
    {0x4100},    /* 0x4AF */
    {0x3000000}, /* 0x4B0 */
    {0x3100},    /* 0x4B1 */
    {0x900},     /* 0x4B2 */
    {0x500},     /* 0x4B3 */
    {0x300},     /* 0x4B4 */
    {0x5},       /* 0x4B5 */
    {0x3},       /* 0x4B6 */
};

/* event 3 for the control: the bits of the checkbox are set (bit 16 of ctrl) or cleared, then the sound and the event. Other
   controls change nothing and return false. */
bool OnCheckbox(unsigned control, unsigned ctrl)
{
    if (control < FIRST_CHECKBOX || control >= FIRST_CHECKBOX + CHECKBOX_COUNT)
        return false;
    const uint32_t mask = kCheckboxBits[control - FIRST_CHECKBOX].mask;
    if (Bit16(ctrl) != 0)
        MsgLevelMask() |= static_cast<int32_t>(mask);
    else
        MsgLevelMask() &= ~static_cast<int32_t>(mask);
    S4R_GuiSound(SOUND_ON);
    SendPlainEvent(EVENT_CHECKBOX);
    return true;
}

} // namespace

/* 0x566010 (cdecl; the options dialog 0x27; see the file comment above for the events). */
bool CC_CDECL S4R_MessageFilter_MessageProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case MSG_TEXTS:
        ::GuiRefreshOptions::MsgLevelBusyFlag() = 0;
        S4R_RefreshOptionsDialog27Texts();
        S4R_RefreshOptionsDialog27Checks();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)ctrl));
        return true;
    case MSG_EVENT:
        if (::GuiRefreshOptions::MsgLevelBusyFlag() != 0)
            return true;
        OnCheckbox((unsigned)ctrl & WORD_MASK, (unsigned)ctrl);
        return true;
    case MSG_TOOLTIP:
        SetTooltipOf(param, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(param, true);
        return true;
    default:
        return true;
    }
}
