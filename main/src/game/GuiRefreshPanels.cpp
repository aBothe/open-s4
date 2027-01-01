/* game/GuiRefreshPanels.cpp - GUI refresh function of dialog 0x2E (see GuiRefreshPanels.hpp). Free functions: no class is known as their
   owner. The flag 0x794830, the records at 0x794834 and the busy flag 0xA18140 are not named: they are read as the original reads them. */
#include "game/info/CWeaponSideBarInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshPanels.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog of the controls (0x2E) */
const engine::GuiDialog kDialog2E = engine::GuiDialog::Dialog2E;

/* the byte 0x794830: the flag of the enable calls; the selection of control 0x6F2 is its inverse. The name is not known. */

/* the busy flag 0xA18140 is 1 while S4R_RefreshDialog2EEnables runs; its meaning is not known */

/* the four records of the loop: 12-byte entries from 0x794834. The code byte is at +0 and the value dword at +4 of each entry. The loop
   ends at 0x794868, where CSettlerStatisticInfo starts, so the records are not part of that object. */
const int kRecordCount = 4;
uint8_t RecordCode(int k) { return ::game::info::CWeaponSideBarInfo::Instance().records[k].code; }
int32_t RecordValue(int k) { return ::game::info::CWeaponSideBarInfo::Instance().records[k].value; }

/* the body of the case blocks of the original: EnableControl on the controls a and b with the flag, then the value text on the control
   valueCtrl (S4R_SetValueTextDialog2E, the same order as the listing) */
void EnablePairAndShowValue(engine::IGuiEngine *gui, int32_t a, int32_t b, int32_t valueCtrl, int32_t value)
{
    const bool flag = ::GuiRefreshPanels::Dialog2EFlag() != 0;
    gui->EnableControl(kDialog2E, a, flag);
    gui->EnableControl(kDialog2E, b, flag);
    S4R_SetValueTextDialog2E(valueCtrl, value);
}

/* the switch of 0x5530C0 on the code of a record: the jump table has one target per case code (3, 5, 6, 8, 0x22 and 0x26 here); the
   other codes (also 4, 7 and 9..0x21, 0x23..0x25) fall through to the end of the loop body with nothing done */
void ApplyRecord(engine::IGuiEngine *gui, uint8_t code, int32_t value)
{
    switch (code) {
    case 3:
        EnablePairAndShowValue(gui, 0x6F9, 0x6F6, 0x6EC, value);
        break;
    case 5:
        EnablePairAndShowValue(gui, 0x6FB, 0x6FA, 0xB61, value);
        break;
    case 6:
        EnablePairAndShowValue(gui, 0x6FB, 0x6FA, 0x6FD, value);
        break;
    case 8:
        EnablePairAndShowValue(gui, 0x6F8, 0x6F5, 0x6EE, value);
        break;
    case 0x22:
        EnablePairAndShowValue(gui, 0x6F7, 0x6F4, 0x6ED, value);
        break;
    case 0x26:
        EnablePairAndShowValue(gui, 0x6FB, 0x6FA, 0xB49, value);
        break;
    default:
        break;
    }
}

} /* namespace */

/* 0x5530C0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA18140 is set,
   control 0x6F2 is selected with the inverse of the flag 0x794830, then the four records are applied (see ApplyRecord); the busy flag is
   cleared. The enable flag is passed as a bool (the original pushes the byte; the byte is 0 or 1 in practice, not verified). */
void CC_CDECL S4R_RefreshDialog2EEnables(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshPanels::Dialog2EBusyFlag() = 1;
    gui->SelectControl(kDialog2E, ControlWord(GuiButton::WeaponProductionAutoProduction), ::GuiRefreshPanels::Dialog2EFlag() == 0);
    for (int k = 0; k < kRecordCount; ++k)
        ApplyRecord(gui, RecordCode(k), RecordValue(k));
    ::GuiRefreshPanels::Dialog2EBusyFlag() = 0;
}
