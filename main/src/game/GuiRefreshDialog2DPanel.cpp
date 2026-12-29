/* game/GuiRefreshDialog2DPanel.cpp - 0x52D170 (see GuiRefreshDialog2DPanel.hpp). A free function: the owner is a guess. The rows are the 12-byte
   GuiPercentRow entries; the pairs of control ids are read from the tables at 0x5FBE1C.. (eight bytes per group, three groups). */
#include "game/info/CSoldierInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog2DPanel.hpp"
#include "game/GuiPercentRow.hpp"
#include "game/GuiRefresh.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

/* the dialog and its controls */
constexpr int32_t kDialog = 0x2D;
constexpr int32_t kButtonCtrl = 0x5A4;
constexpr int32_t kTextCtrlA = 0x5A5;
constexpr int32_t kTextCtrlB = 0x58E;
constexpr int32_t kTextCtrlC = 0x5A8;

/* the fixed rows and their controls: text 0x58D and slider 0x59C; text 0x5A2 and slider 0x5A3 */
const uintptr_t kFixedRowA = (reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x74u);
const uintptr_t kFixedRowB = (reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x80u);
constexpr int32_t kFixedRowATextCtrl = 0x58D;
constexpr int32_t kFixedRowASliderCtrl = 0x59C;
constexpr int32_t kFixedRowBTextCtrl = 0x5A2;
constexpr int32_t kFixedRowBSliderCtrl = 0x5A3;

/* the three groups of rows: group k (k = 0..2) has rows at kRowBase + 12 k + the offsets below; the control pairs are eight bytes per group */
const uintptr_t kGroupRowFirst = (reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x8u); /* row of the left column: the middle row minus 0x24 */
const uintptr_t kGroupRowMid = (reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x2Cu);   /* middle row */
const uintptr_t kGroupRowLast = (reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x50u);  /* row of the right column: the middle row plus 0x24 */
constexpr uintptr_t kRowStride = 0x0C;
constexpr uintptr_t kGroupCount = 3;
/* 0x5FBE34: text and slider of the first row of each group (3 pairs; slider at +1), generated */
const int32_t kPairsFirst[6] = {
    0x0584, 0x0593, 0x0585, 0x0594, 0x0586, 0x0595,
};
/* 0x5FBE1C: text and slider of the middle row of each group (3 pairs), generated */
const int32_t kPairsMid[6] = {
    0x0587, 0x0596, 0x0588, 0x0597, 0x0589, 0x0598,
};
/* 0x5FBE4C: text and slider of the last row of each group (3 pairs), generated */
const int32_t kPairsLast[6] = {
    0x058A, 0x0599, 0x058B, 0x059A, 0x058C, 0x059B,
};

/* the events of the pending flag: a CEvn_Logic of type 0x1CC, then a CEvn_Event of type 0x260 */
constexpr unsigned kMessageLogicType = 0x1CC;
constexpr unsigned kMessageEventType = 0x260;

/* the format "%u%%" (0x660A48) and "%u" (0x62CC14) */
const char *PercentFormat() { return "%u%%"; }
const char *UnsignedFormat() { return "%u"; }

/* the pending flag (0xA094FF): sends the two messages before the button is disabled */
/* the select flag (0xA09500): set by the percent rows, selects control 0x5A4 when set */

/* a dword of the tables and of the counts */
int32_t Dword(uintptr_t address) { return GAME_VAR(int32_t, address); }

game::GuiPercentRow *Row(uintptr_t address) { return reinterpret_cast<game::GuiPercentRow *>(address); }

/* the two messages sent when the pending flag is set */
void SendPendingMessages()
{
    engine::CEvn_Logic logic(kMessageLogicType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(logic);

    engine::CEvn_Event event(kMessageEventType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

} /* namespace */

/* 0x52D170 (cdecl, no arguments; ret 0): see GuiRefreshDialog2DPanel.hpp. The GUI engine is read again before each call, as the original
   does. The caller (the panel dispatcher, and 0x561922) does not read eax. */
void CC_CDECL S4R_RefreshDialog2DPanel(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;

    for (uintptr_t k = 0; k < kGroupCount; ++k) {
        S4R_RefreshPercentRow2D(Row(kGroupRowFirst + kRowStride * k), kPairsFirst[2 * k], kPairsFirst[2 * k + 1]);
        S4R_RefreshPercentRow2D(Row(kGroupRowMid + kRowStride * k), kPairsMid[2 * k], kPairsMid[2 * k + 1]);
        S4R_RefreshPercentRow2D(Row(kGroupRowLast + kRowStride * k), kPairsLast[2 * k], kPairsLast[2 * k + 1]);
    }

    S4R_RefreshPercentRow2D(Row(kFixedRowA), kFixedRowATextCtrl, kFixedRowASliderCtrl);
    S4R_RefreshPercentRow2D(Row(kFixedRowB), kFixedRowBTextCtrl, kFixedRowBSliderCtrl);

    const game::GuiPercentRow *const rowB = Row(kFixedRowB);
    if (rowB->part == 0 && rowB->rest == 0) {
        if (::GuiRefreshDialog2DPanel::PendingMessageFlag() != 0) {
            SendPendingMessages();
            ::GuiRefreshDialog2DPanel::PendingMessageFlag() = 0;
        }
        engine::IGuiEngine::Current()->EnableControl(kDialog, kButtonCtrl, false);
        ::GuiRefreshDialog2DPanel::RowSelectFlag() = 0;
    } else {
        engine::IGuiEngine::Current()->EnableControl(kDialog, kButtonCtrl, true);
    }

    char buf[0x40];
    winapi::user32::wsprintfA(buf, PercentFormat(), static_cast<uint32_t>(Dword((reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x8Cu))));
    engine::IGuiEngine::Current()->SetText(kDialog, kTextCtrlA, buf);

    winapi::user32::wsprintfA(buf, PercentFormat(), static_cast<uint32_t>(Dword((reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x90u))));
    engine::IGuiEngine::Current()->SetText(kDialog, kTextCtrlB, buf);

    winapi::user32::wsprintfA(buf, UnsignedFormat(), static_cast<uint32_t>(Dword((reinterpret_cast<uintptr_t>(&::game::info::CSoldierInfo::s_instance) + 0x94u))));
    engine::IGuiEngine::Current()->SetText(kDialog, kTextCtrlC, buf);

    if (::GuiRefreshDialog2DPanel::RowSelectFlag() != 0) {
        engine::IGuiEngine::Current()->SelectControl(kDialog, kButtonCtrl, true);
        ::GuiRefreshDialog2DPanel::RowSelectFlag() = 0;
    }
}
