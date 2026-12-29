/*
 * game/states/Dialog0CMessageProc.cpp - the message procedure of dialog 0x0C (0x55A680; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel 0x0C of the table kSubPanels in
 * CGuiEventHandler_Panels.cpp (sub type 3 of statistic type 28). Ported from the listing; it cannot be built or run here, so it
 * is for review. The original's exception frame only restores fs:[0] on the way out, and the CEvn records are plain or logic
 * objects built the way the listing does (a CEvn_Event built with the constructor, then copied into a CEvn_Logic with zero logic
 * fields), so the port has no unwind guard. The SendAMessage calls go through the event engine (0xA32A10) that the prologue checks.
 *
 * The keys are the low word of wParam, from 0x21D to 0x233; the index is key - 0x21D.
 *   msg 0: S4R_RefreshDialog12Rows (0x55A4B0), then the info row S4R_CInfoPanel_RowDialog12(-1, 1) (0x55A5C0).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 2, 4, 5 (no key), 7 (no key): nothing.
 *   msg 3: the command of the key (see OnCommandKey). The bit 16 of wParam picks one of two sends.
 *   msg 5: the info row of the key: S4R_CInfoPanel_RowDialog12(row, 0) for the seven keys of kKeysRows, else (-1, 1).
 *   msg 6: the default info row (-1, 1).
 *   msg 7: lParam 0x10001 picks the logic 0x1E6 with the key's lParam (see OnKeyWithLParam10001); any other lParam picks the
 *          logic 0x1B6 with the key's lParam (see OnKeyCommand1B6).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "game/info/CEyeCatcherBarInfo.hpp"
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/info/CInfoPanel.hpp"
#include "game/states/DialogProcHelpers.hpp"

using namespace game::states::dialogproc;

namespace {

/* the first key of the switches (index = key - 0x21D) */
constexpr unsigned KEY_FIRST = 0x21D;

/* the busy byte 0xA1821C: set while S4R_RefreshDialog12Rows runs; the key 0x233 does nothing while it is set */
uint8_t &BusyByteA1821C()
{
    return ::game::InGameDialogState::Instance().dialog12Busy;
}

/* the case of each key of msg 3 (index 0..0x16): 0 to 8 are the cases of OnCommandKey, 9 is no case */
const uint8_t kKeysMsg3[0x17] = {0, 9, 1, 9, 2, 9, 3, 4, 9, 9, 9, 9, 9, 9, 9, 5, 6, 7, 9, 9, 9, 9, 8};

/* the case of each key of msg 5 and msg 7 (index 0..0x11): 0 to 6 are the seven keys, 7 is no case */
const uint8_t kKeysRows[0x12] = {0, 7, 1, 7, 2, 7, 3, 7, 7, 7, 7, 7, 7, 7, 7, 4, 5, 6};

/* msg 5: the row index of each case of kKeysRows (the blank flag is 0) */
const int32_t kRowOfCase[7] = {1, 4, 0, 2, 3, 6, 7};

/* msg 7 with lParam 0x10001 and msg 7 otherwise: the lParam of the command of each case of kKeysRows */
const unsigned kLParamOfCase[7] = {0x21, 0x1F, 0x22, 0x0D, 0x20, 0x2B, 0x2C};

/* a dword of the command block (the globals at 0x7943E4 and up, named by their address in the listing) */
uint32_t &CommandBlockDword(uintptr_t address)
{
    return GAME_VAR(uint32_t, address);
}

/* the block at 0x7943E0 that the command 0x1CA takes as its lParam: the listing writes these thirteen dwords before the send */
void WriteCommandBlock()
{
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x4u)) = 0x1B;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x8u)) = 0x40;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x18u)) = 0x41;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x28u)) = 0x42;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x38u)) = 0x43;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x48u)) = 0x44;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x58u)) = 0x45;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x68u)) = 0x46;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x78u)) = 0x47;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x88u)) = 0x48;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0x98u)) = 0x49;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0xA8u)) = 0x4A;
    CommandBlockDword((reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance) + 0xB8u)) = 0x4B;
}

/* the send of a command with a plain 0x260 event after the first logic: with bit 16 the logic 0x1CC, the plain event 0x260 and the
   logic 0x1B5 with lParam; without bit 16 only the logic 0x191 (lParam 0) */
void CommandWithPlain(bool bit16, unsigned lParamOfB5)
{
    if (!bit16) {
        SendLogic(0x191, 0, 0);
        return;
    }
    SendLogic(0x1CC, 0, 0);
    SendPlainEvent(0x260);
    SendLogic(0x1B5, 0, lParamOfB5);
}

/* the key 0x224 of msg 3: with bit 16 the command block is written and the logic 0x1CA (lParam 0x7943E0) is sent; without bit 16 the
   logic 0x1CC, the plain event 0x260 and the logic 0x191 (lParam 0) */
void CommandBlockKey(bool bit16)
{
    if (bit16) {
        WriteCommandBlock();
        SendLogic(0x1CA, 0, reinterpret_cast<uintptr_t>(&::game::info::CEyeCatcherBarInfo::s_instance));
        return;
    }
    SendLogic(0x1CC, 0, 0);
    SendPlainEvent(0x260);
    SendLogic(0x191, 0, 0);
}

/* msg 3: the key picks the command (the case of kKeysMsg3, see the header comment). The busy byte 0xA1821C stops the key 0x233. */
void OnCommandKey(unsigned wParam)
{
    const unsigned key = wParam & WORD_MASK;
    const bool bit16 = Bit16(wParam) != 0;
    const unsigned index = key - KEY_FIRST;
    if (index > 0x16)
        return;
    switch (kKeysMsg3[index]) {
    case 0: CommandWithPlain(bit16, 0x21); break;
    case 1: CommandWithPlain(bit16, 0x1F); break;
    case 2: CommandWithPlain(bit16, 0x22); break;
    case 3: CommandWithPlain(bit16, 0x0D); break;
    case 4: CommandBlockKey(bit16); break;
    case 5: CommandWithPlain(bit16, 0x20); break;
    case 6: CommandWithPlain(bit16, 0x2B); break;
    case 7: CommandWithPlain(bit16, 0x2C); break;
    case 8:
        if (BusyByteA1821C() == 0)
            SendLogic(0x1B8, 0, bit16 ? 1u : 0u);
        break;
    default:
        break;
    }
}

/* msg 5 and msg 6: the info row of the key; the keys of kKeysRows give their row, the others the default row (-1, 1) */
void RowOfKey(unsigned wParam)
{
    const unsigned index = (wParam & WORD_MASK) - KEY_FIRST;
    if (index > 0x11) {
        S4R_CInfoPanel_RowDialog12(-1, 1);
        return;
    }
    const uint8_t c = kKeysRows[index];
    if (c == 7)
        S4R_CInfoPanel_RowDialog12(-1, 1);
    else
        S4R_CInfoPanel_RowDialog12(kRowOfCase[c], 0);
}

/* msg 7 with lParam 0x10001: the logic 0x1E6 with the key's lParam; the keys with case 1 and 2 send a second logic (0x1CB and 0x1C9)
   after it, with lParam 0 */
void OnKeyWithLParam10001(unsigned wParam)
{
    const unsigned index = (wParam & WORD_MASK) - KEY_FIRST;
    if (index > 0x11)
        return;
    const uint8_t c = kKeysRows[index];
    if (c == 7)
        return;
    SendLogic(0x1E6, 0, kLParamOfCase[c]);
    if (c == 1)
        SendLogic(0x1CB, 0, 0);
    else if (c == 2)
        SendLogic(0x1C9, 0, 0);
}

/* msg 7 with any other lParam: the logic 0x1B6 with the key's lParam */
void OnKeyCommand1B6(unsigned wParam)
{
    const unsigned index = (wParam & WORD_MASK) - KEY_FIRST;
    if (index > 0x11)
        return;
    const uint8_t c = kKeysRows[index];
    if (c == 7)
        return;
    SendLogic(0x1B6, 0, kLParamOfCase[c]);
}

} // namespace

/* 0x55A680 (cdecl; dialog 0x0C). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog0C_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog12Rows();
        S4R_CInfoPanel_RowDialog12(-1, 1);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case MSG_EVENT:
        OnCommandKey(w);
        return true;
    case 5:
        RowOfKey(w);
        return true;
    case 6:
        S4R_CInfoPanel_RowDialog12(-1, 1);
        return true;
    case 7:
        if ((unsigned)lParam == 0x10001)
            OnKeyWithLParam10001(w);
        else
            OnKeyCommand1B6(w);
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
