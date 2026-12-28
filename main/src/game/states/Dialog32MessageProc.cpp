/*
 * game/states/Dialog32MessageProc.cpp - the message procedure of dialog 0x32 (0x54B4E0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the selection list of the sub panel (opened by
 * CGuiEventHandler's case 0x0F). Ported from the listing. The original's exception frame only restores fs:[0] on the way out.
 * The CEvn_Logic records are plain stack objects without destructor work, so the port has no unwind guard.
 *   msg 0: the busy flag 0xA17AA4 is cleared, the mode 0xA17AA0 is taken from the local player's table record (0x7D19B4 +
 *          0x30 * local: the dword at +0), then the refresh 0x54B260 (cdecl, no arguments; rebuilt here) and the refresh
 *          S4R_RefreshSelectionFlags (0x54B200) run.
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1).
 *   msg 3: the low word of wParam is the control 0xBD to 0xDC. The busy flag, when set, sends nothing. Each control sends the
 *          logic event 0x1D4 with wParam = its command and lParam = bit 16 of the message's wParam, then the GUI sound 2.
 *          Controls 0xD0, 0xDA, 0xDB and 0xDC pick the command by the mode (see ModeCommand); when the mode gives none, only
 *          the sound plays. Controls 0xD7 to 0xD9 do nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/DialogProcHelpers.hpp"

using namespace game::states::dialogproc;

namespace {

/* the event type of every command of the dialog (the original's CEvn_Logic type 0x1D4) */
constexpr unsigned EVENT_COMMAND = 0x1D4;

/* the busy flag of the list (0xA17AA4): set while S4R_RefreshSelectionFlags runs; the controls send nothing then */

/* the mode of the list (0xA17AA0): read by the refresh 0x54B260 and by the controls 0xD0, 0xDA, 0xDB and 0xDC */
int32_t &Dialog32Mode() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00A17AA0)); }

/* the first dword of the local player's record of the table at 0x7D19B4 (stride 0x30: the record's +4 in CPlayerInfo, the race) */
int32_t LocalPlayerRecordWord()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

/* one dword of the list that the refresh writes: its address and its value (kNoControl: the original's -1 in eax) */
struct ListSlotStore {
    uintptr_t address;
    int32_t value;
};
constexpr int32_t kNoControl = -1;

/* the stores every mode makes, first; each address is written once in a table, so their order does not matter */
const ListSlotStore kCommonSlots[] = {
    {EXE_ADDRESS(0x00A17B00), 0xBD}, {EXE_ADDRESS(0x00A17AC4), 0xBE}, {EXE_ADDRESS(0x00A17B28), 0xBF}, {EXE_ADDRESS(0x00A17AFC), 0xC0}, {EXE_ADDRESS(0x00A17AF8), 0xC1},
    {EXE_ADDRESS(0x00A17AE4), 0xC2}, {EXE_ADDRESS(0x00A17AE0), 0xC3}, {EXE_ADDRESS(0x00A17AD0), 0xC4}, {EXE_ADDRESS(0x00A17AB8), 0xC5}, {EXE_ADDRESS(0x00A17AF0), 0xC6},
    {EXE_ADDRESS(0x00A17B0C), 0xC7}, {EXE_ADDRESS(0x00A17B14), 0xC8}, {EXE_ADDRESS(0x00A17B1C), 0xC9}, {EXE_ADDRESS(0x00A17B24), 0xCA}, {EXE_ADDRESS(0x00A17B18), 0xCB},
    {EXE_ADDRESS(0x00A17B30), 0xCC}, {EXE_ADDRESS(0x00A17AC8), 0xCD}, {EXE_ADDRESS(0x00A17AB4), 0xCE}, {EXE_ADDRESS(0x00A17B2C), 0xCF}, {EXE_ADDRESS(0x00A17ACC), 0xD1},
    {EXE_ADDRESS(0x00A17AD4), 0xD2}, {EXE_ADDRESS(0x00A17B08), 0xD3}, {EXE_ADDRESS(0x00A17AD8), 0xD4}, {EXE_ADDRESS(0x00A17AE8), 0xD5}, {EXE_ADDRESS(0x00A17B38), 0xD6},
    {EXE_ADDRESS(0x00A17B20), kNoControl}, {EXE_ADDRESS(0x00A17B10), kNoControl}, {EXE_ADDRESS(0x00A17ADC), kNoControl}, {EXE_ADDRESS(0x00A17B44), kNoControl},
};

/* mode 1: the commands of controls 0xDA, 0xDC and 0xDB go to their slots */
const ListSlotStore kModeOneSlots[] = {
    {EXE_ADDRESS(0x00A17B04), 0xDA}, {EXE_ADDRESS(0x00A17AF4), 0xDC}, {EXE_ADDRESS(0x00A17ABC), 0xDB},
    {EXE_ADDRESS(0x00A17B40), kNoControl}, {EXE_ADDRESS(0x00A17B48), kNoControl}, {EXE_ADDRESS(0x00A17B4C), kNoControl}, {EXE_ADDRESS(0x00A17B50), kNoControl},
    {EXE_ADDRESS(0x00A17AB0), kNoControl}, {EXE_ADDRESS(0x00A17B3C), kNoControl}, {EXE_ADDRESS(0x00A17AEC), kNoControl}, {EXE_ADDRESS(0x00A17AC0), kNoControl},
    {EXE_ADDRESS(0x00A17B34), kNoControl}, {EXE_ADDRESS(0x00A17AAC), kNoControl},
};

/* mode 2 */
const ListSlotStore kModeTwoSlots[] = {
    {EXE_ADDRESS(0x00A17AC0), 0xDB}, {EXE_ADDRESS(0x00A17AEC), 0xD0}, {EXE_ADDRESS(0x00A17B34), 0xDA}, {EXE_ADDRESS(0x00A17AAC), 0xDC},
    {EXE_ADDRESS(0x00A17B40), kNoControl}, {EXE_ADDRESS(0x00A17B48), kNoControl}, {EXE_ADDRESS(0x00A17B4C), kNoControl}, {EXE_ADDRESS(0x00A17B50), kNoControl},
    {EXE_ADDRESS(0x00A17AB0), kNoControl}, {EXE_ADDRESS(0x00A17B3C), kNoControl}, {EXE_ADDRESS(0x00A17B04), kNoControl}, {EXE_ADDRESS(0x00A17AF4), kNoControl},
    {EXE_ADDRESS(0x00A17ABC), kNoControl},
};

/* mode 4 */
const ListSlotStore kModeFourSlots[] = {
    {EXE_ADDRESS(0x00A17B40), 0xDB}, {EXE_ADDRESS(0x00A17B48), 0xD0}, {EXE_ADDRESS(0x00A17B4C), 0xDA}, {EXE_ADDRESS(0x00A17B50), 0xDC},
    {EXE_ADDRESS(0x00A17AAC), kNoControl}, {EXE_ADDRESS(0x00A17B34), kNoControl}, {EXE_ADDRESS(0x00A17AC0), kNoControl}, {EXE_ADDRESS(0x00A17AB0), kNoControl},
    {EXE_ADDRESS(0x00A17B3C), kNoControl}, {EXE_ADDRESS(0x00A17B04), kNoControl}, {EXE_ADDRESS(0x00A17AF4), kNoControl}, {EXE_ADDRESS(0x00A17ABC), kNoControl},
    {EXE_ADDRESS(0x00A17AEC), kNoControl},
};

/* every other mode (0, 3, 5 and up) */
const ListSlotStore kOtherModeSlots[] = {
    {EXE_ADDRESS(0x00A17AB0), 0xD0}, {EXE_ADDRESS(0x00A17B3C), 0xDA},
    {EXE_ADDRESS(0x00A17B40), kNoControl}, {EXE_ADDRESS(0x00A17B48), kNoControl}, {EXE_ADDRESS(0x00A17B4C), kNoControl}, {EXE_ADDRESS(0x00A17B50), kNoControl},
    {EXE_ADDRESS(0x00A17AEC), kNoControl}, {EXE_ADDRESS(0x00A17AC0), kNoControl}, {EXE_ADDRESS(0x00A17B34), kNoControl}, {EXE_ADDRESS(0x00A17AAC), kNoControl},
    {EXE_ADDRESS(0x00A17B04), kNoControl}, {EXE_ADDRESS(0x00A17AF4), kNoControl}, {EXE_ADDRESS(0x00A17ABC), kNoControl},
};

void StoreSlots(const ListSlotStore *slots, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        *reinterpret_cast<int32_t *>(slots[i].address) = slots[i].value;
}

/* 0x54B260 (cdecl, no arguments; ret 0): nothing when the text manager does not exist; otherwise the common slots, then the slots of the mode */
void Dialog32Refresh()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    StoreSlots(kCommonSlots, sizeof(kCommonSlots) / sizeof(kCommonSlots[0]));
    switch (Dialog32Mode()) {
    case 1: StoreSlots(kModeOneSlots, sizeof(kModeOneSlots) / sizeof(kModeOneSlots[0])); break;
    case 2: StoreSlots(kModeTwoSlots, sizeof(kModeTwoSlots) / sizeof(kModeTwoSlots[0])); break;
    case 4: StoreSlots(kModeFourSlots, sizeof(kModeFourSlots) / sizeof(kModeFourSlots[0])); break;
    default: StoreSlots(kOtherModeSlots, sizeof(kOtherModeSlots) / sizeof(kOtherModeSlots[0])); break;
    }
}

/* the command of a mode control: 0 when the mode gives none. Controls 0xD0 and 0xDB give none for the other modes. */
unsigned ModeCommand(unsigned ctl, int32_t mode)
{
    switch (ctl) {
    case 0xD0:
        switch (mode) {
        case 0: return 2;
        case 2: return 0x11;
        case 4: return 0x28;
        default: return 0;
        }
    case 0xDA:
        switch (mode) {
        case 1: return 0x17;
        case 2: return 0x23;
        case 4: return 0x29;
        default: return 0x25;
        }
    case 0xDB:
        switch (mode) {
        case 1: return 5;
        case 2: return 6;
        case 4: return 0x26;
        default: return 0;
        }
    case 0xDC:
        switch (mode) {
        case 1: return 0x13;
        case 2: return 1;
        case 4: return 0x2A;
        default: return 0;
        }
    default:
        return 0;
    }
}

/* a control with a fixed command: nothing while the busy flag is set; else the command with lParam = bit 16 of wParam, then the sound */
void SendCommand(unsigned command, unsigned wParam)
{
    if (::GuiRefresh::SelectionBusyFlag() != 0)
        return;
    SendLogicThenSound(EVENT_COMMAND, command, Bit16(wParam));
}

/* a control whose command depends on the mode: nothing while the busy flag is set; the sound plays even when the mode gives no command */
void SendModeCommand(unsigned ctl, unsigned wParam)
{
    if (::GuiRefresh::SelectionBusyFlag() != 0)
        return;
    const unsigned command = ModeCommand(ctl, Dialog32Mode());
    if (command != 0)
        SendLogic(EVENT_COMMAND, command, Bit16(wParam));
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x54B4E0 (cdecl; dialog 0x32, the selection list of the sub panel). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog32_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefresh::SelectionBusyFlag() = 0;
        Dialog32Mode() = LocalPlayerRecordWord();
        Dialog32Refresh();
        S4R_RefreshSelectionFlags();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT: {
        const unsigned ctl = (unsigned)wParam & WORD_MASK;
        switch (ctl) {
        case 0xBD: SendCommand(0x16, (unsigned)wParam); break;
        case 0xBE: SendCommand(0x07, (unsigned)wParam); break;
        case 0xBF: SendCommand(0x20, (unsigned)wParam); break;
        case 0xC0: SendCommand(0x15, (unsigned)wParam); break;
        case 0xC1: SendCommand(0x14, (unsigned)wParam); break;
        case 0xC2: SendCommand(0x0F, (unsigned)wParam); break;
        case 0xC3: SendCommand(0x0E, (unsigned)wParam); break;
        case 0xC4: SendCommand(0x0A, (unsigned)wParam); break;
        case 0xC5: SendCommand(0x04, (unsigned)wParam); break;
        case 0xC6: SendCommand(0x12, (unsigned)wParam); break;
        case 0xC7: SendCommand(0x19, (unsigned)wParam); break;
        case 0xC8: SendCommand(0x1B, (unsigned)wParam); break;
        case 0xC9: SendCommand(0x1D, (unsigned)wParam); break;
        case 0xCA: SendCommand(0x1F, (unsigned)wParam); break;
        case 0xCB: SendCommand(0x1C, (unsigned)wParam); break;
        case 0xCC: SendCommand(0x22, (unsigned)wParam); break;
        case 0xCD: SendCommand(0x08, (unsigned)wParam); break;
        case 0xCE: SendCommand(0x03, (unsigned)wParam); break;
        case 0xCF: SendCommand(0x21, (unsigned)wParam); break;
        case 0xD0: SendModeCommand(ctl, (unsigned)wParam); break;
        case 0xD1: SendCommand(0x09, (unsigned)wParam); break;
        case 0xD2: SendCommand(0x0B, (unsigned)wParam); break;
        case 0xD3: SendCommand(0x18, (unsigned)wParam); break;
        case 0xD4: SendCommand(0x0C, (unsigned)wParam); break;
        case 0xD5: SendCommand(0x10, (unsigned)wParam); break;
        case 0xD6: SendCommand(0x24, (unsigned)wParam); break;
        case 0xDA: SendModeCommand(ctl, (unsigned)wParam); break;
        case 0xDB: SendModeCommand(ctl, (unsigned)wParam); break;
        case 0xDC: SendModeCommand(ctl, (unsigned)wParam); break;
        default: break;
        }
        return true;
    }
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

/* 0x54B260 (cdecl, no arguments; ret 0): the refresh of the list's controls by the mode (see Dialog32Refresh) */
void CC_CDECL S4R_Dialog32_Refresh(void)
{
    Dialog32Refresh();
    S4R_NO_TAIL_JUMP();
}
