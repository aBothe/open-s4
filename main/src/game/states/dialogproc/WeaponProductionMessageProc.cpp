/*
 * game/states/dialogproc/WeaponProductionMessageProc.cpp - the message procedure of dialog 0x2E (0x5532D0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel 0x0B of CGuiEventHandler::ReplaceSubPanel. Ported
 * from the listing. The original's exception frame only restores fs:[0] on the way out, and the CEvn records are plain or logic
 * objects built the way the listing does, so the port has no unwind guard.
 *   msg 0: busy byte 0xA18140 = 1; control 0x6F2 selected when the byte 0x794830 is 0; the four 12-byte records at 0x794834 (code
 *          byte, value dword, percent byte) are applied for the codes 3, 5, 6, 8, 0x22 and 0x26 (see ShowRecord); busy = 0; the
 *          selection word 0xA1813C = 0; the enables (S4R_RefreshDialog2EEnables); control 0x6EF selected.
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 2: when the busy byte is 0, the sliders (S4R_RefreshDialog2ESliders).
 *   msg 3: the key (low word of wParam) picks the command (see OnKey). The keys 0x6E6..0x6FC, 0xB48 and 0xB60 are the only ones.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "game/info/CWeaponSideBarInfo.hpp"
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "Win32Imports.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/GuiRefreshPanels.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog of the controls (0x2E) */
constexpr engine::GuiDialog kDialog2E = engine::GuiDialog::Dialog2E;

/* the command type of the selection events (CEvn_Logic 0x1CE, wParam = the selection word, lParam = the case's value) */
constexpr unsigned kCommandType = 0x1CE;

/* the busy byte 0xA18140: 1 while the record loop of msg 0 runs (also read by msgs 2 and 3) */

/* the selection word 0xA1813C: the wParam of the commands of the keys 0x6E6..0x6EB, set by the keys and cleared by msg 0 */
int32_t &SelectionWord() { return ::game::InGameDialogState::Instance().selectionWord; }

/* the four slider values 0xA18144 (slot 0), 0xA18148 (1), 0xA1814C (2) and 0xA18150 (3), kept by the record cases */
int32_t &SliderValue(int slot) { return ::game::InGameDialogState::Instance().dialog2ESliderValues[slot]; }

/* the flag byte 0x794830: the selection of control 0x6F2 is its inverse (the flag of the enable calls of GuiRefreshPanels) */

/* the four records of msg 0: 12-byte entries from 0x794834: the code byte at +0, the value dword at +4, the percent byte at +8 */
const int kRecordCount = 4;
uint8_t RecordCode(int k) { return ::game::info::CWeaponSideBarInfo::Instance().records[k].code; }
int32_t RecordValue(int k) { return ::game::info::CWeaponSideBarInfo::Instance().records[k].value; }
uint8_t RecordPercent(int k) { return ::game::info::CWeaponSideBarInfo::Instance().records[k].percent; }

/* the format "%u%%" of the percent texts (the string at 0x660A48) */
const char *PercentFormat() { return "%u%%"; }

/* the value of one record case: the slot keeps the value, the value text goes on valueCtrl, the slider image and position are
   set on slider, and the text textId shows the percent as "%u%%" (the order of the listing) */
void ShowRecord(engine::IGuiEngine *gui, int slot, int32_t valueCtrl, int32_t slider, int32_t textId, int32_t value, uint8_t percent)
{
    SliderValue(slot) = value;
    S4R_SetValueTextDialog2E(valueCtrl, value);
    gui->SetImages(kDialog2E, slider, 0x11F, 0x151);
    gui->SetSliderPosition(kDialog2E, slider, percent);
    char buf[0x100];
    util::FormatText(buf, PercentFormat(), static_cast<uint32_t>(percent));
    gui->SetText(kDialog2E, textId, buf);
}

/* the record loop of msg 0: the codes 3, 5, 6, 8, 0x22 and 0x26 have a case; the others do nothing */
void ApplyRecord(engine::IGuiEngine *gui, uint8_t code, int32_t value, uint8_t percent)
{
    switch (code) {
    case 3:    ShowRecord(gui, 2, 0x6EC, 0x6F9, 0x701, value, percent); break;
    case 5:    ShowRecord(gui, 3, 0xB61, 0x6FB, 0x702, value, percent); break;
    case 6:    ShowRecord(gui, 3, 0x6FD, 0x6FB, 0x702, value, percent); break;
    case 8:    ShowRecord(gui, 1, 0x6EE, 0x6F8, 0x700, value, percent); break;
    case 0x22: ShowRecord(gui, 0, 0x6ED, 0x6F7, 0x6FF, value, percent); break;
    case 0x26: ShowRecord(gui, 3, 0xB49, 0x6FB, 0x702, value, percent); break;
    default:   break;
    }
}

/* msg 0: the whole text refresh of the dialog (see the header comment) */
void RefreshTexts()
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    ::GuiRefreshPanels::Dialog2EBusyFlag() = 1;
    gui->SelectControl(kDialog2E, ControlWord(GuiButton::WeaponProductionAutoProduction), ::GuiRefreshPanels::Dialog2EFlag() == 0);
    for (int k = 0; k < kRecordCount; ++k)
        ApplyRecord(gui, RecordCode(k), RecordValue(k), RecordPercent(k));
    ::GuiRefreshPanels::Dialog2EBusyFlag() = 0;
    SelectionWord() = 0;
    S4R_RefreshDialog2EEnables();
    engine::IGuiEngine::Current()->SelectControl(kDialog2E, ControlWord(GuiButton::WeaponProductionSword), true);
}

/* the selection word is set to sel and the click sound 2 plays (the common tail of the selection keys) */
void SetSelectionAndClick(int32_t sel)
{
    SelectionWord() = sel;
    S4R_GuiSound(SOUND_CLICK);
}

/* msg 3: the key word of wParam (the low word) picks the command. bit16 is bit 16 of wParam. The keys 0x6E6..0x6EB send the
   command 0x1CE with the selection word and the lParam of the key (0x64, 0, 5, -5, 1, -1) and the click sound; the keys 0x6EF..0x6F1
   and 0x6FC set the selection word to 0x22, 8, 3 or 6 (0 without bit16) with the click sound when the busy byte is 0; the key 0x6F2
   sends 0x1D0 (lParam bit16) with the click sound and runs the enables; the keys 0x6F7, 0x6F8, 0x6F9 and 0x6FB run the sliders and
   send 0x1CF with the four slider values packed into one word, then the sound 1. The keys 0xB48 and 0xB60 set the selection word
   (0x26, 0 or 5, 0) when the busy byte is 0. The others do nothing. */
void OnKey(unsigned wParam)
{
    const unsigned word = wParam & WORD_MASK;
    const bool bit16 = Bit16(wParam) != 0;
    if (word > 0xB48u) {
        if (word == ControlWord(GuiButton::WeaponProductionBattleAxe) && ::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 5 : 0);
        return;
    }
    if (word == 0xB48u) {
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 0x26 : 0);
        return;
    }
    const unsigned index = word - ControlWord(GuiButton::WeaponProductionConstantly);
    if (index > 0x16)
        return;
    /* the case of each key: the byte table of the listing (0x553F04), the cases 0..11 */
    static const uint8_t kKeyCase[0x17] = {0, 1, 2, 3, 4, 5, 12, 12, 12, 6, 7, 8, 9, 12, 12, 12, 12, 10, 10, 10, 12, 10, 11};
    switch (kKeyCase[index]) {
    case 0:
        SendLogicThenSound(kCommandType, SelectionWord(), 0x64);
        break;
    case 1:
        SendLogicThenSound(kCommandType, SelectionWord(), 0);
        break;
    case 2:
        SendLogicThenSound(kCommandType, SelectionWord(), 5);
        break;
    case 3:
        SendLogicThenSound(kCommandType, SelectionWord(), static_cast<unsigned>(-5));
        break;
    case 4:
        SendLogicThenSound(kCommandType, SelectionWord(), 1);
        break;
    case 5:
        SendLogicThenSound(kCommandType, SelectionWord(), static_cast<unsigned>(-1));
        break;
    case 6:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 0x22 : 0);
        break;
    case 7:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 8 : 0);
        break;
    case 8:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 3 : 0);
        break;
    case 9:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() != 0)
            break;
        SendLogicThenSound(0x1D0, 0, Bit16(wParam));
        S4R_RefreshDialog2EEnables();
        break;
    case 10: {
        S4R_RefreshDialog2ESliders();
        /* the word of the four slider values as the listing packs it: (0xA1814C & 0xFF) | (0xA18150 << 8), then << 8 | (0xA18148 & 0xFF),
           then << 8 | (0xA18144 & 0xFF), all in 32 bits */
        uint32_t packed = (static_cast<uint32_t>(SliderValue(2)) & 0xFF) | (static_cast<uint32_t>(SliderValue(3)) << 8);
        packed = (packed << 8) | (static_cast<uint32_t>(SliderValue(1)) & 0xFF);
        packed = (packed << 8) | (static_cast<uint32_t>(SliderValue(0)) & 0xFF);
        SendLogic(0x1CF, packed, 0);
        S4R_GuiSound(1);
        break;
    }
    case 11:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            SetSelectionAndClick(bit16 ? 6 : 0);
        break;
    default:
        break;
    }
}

} // namespace

/* 0x5532D0 (cdecl; dialog 0x2E). See the header comment above for the messages. */
bool CC_CDECL S4R_WeaponProduction_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    switch (msg) {
    case MSG_TEXTS:
        RefreshTexts();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case 2:
        if (::GuiRefreshPanels::Dialog2EBusyFlag() == 0)
            S4R_RefreshDialog2ESliders();
        return true;
    case MSG_EVENT:
        OnKey(w);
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
