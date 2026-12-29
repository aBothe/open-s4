/* game/GuiRefresh.cpp - GUI refresh functions of the game screens (see GuiRefresh.hpp). Free functions: no class is known as their
   owner. The dialogs are guesses from the controls they change: 0x2B and 0x2F for the number labels, 0x32 for the selection list. The
   current dialog (0x7B774C) is CStateMainMenu::CurrentDialog. The GUI engine is GuiEngine2 (IGuiEngine); texts come from CTextManager. */
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/InGameDialogState.hpp"
#include "game/info/CStorageSideBarInfo.hpp"
#include "game/info/CSpecialistsInfo.hpp"
#include "game/info/CSettlerStatisticInfo.hpp"
#include "game/info/CSettlerProductionInfo.hpp"
#include "game/info/CAddToolSideBarInfo.hpp"
#include "game/info/CAddSoldierSideBarInfo.hpp"
#include "s4.h"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameType.hpp"
#include "game/CGameSettings.hpp"
#include "game/info/CInfoExchangeInt.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"
#include "engine/WinApi.hpp"
#include "game/GuiRefreshDialog2DPanel.hpp"

using game::states::menus::CStateMainMenu;
using game::states::addons::CStateMDRandomMapParameters;

namespace {

/* the mode of the exchange texts (0x7940E8): set to 1 by CInfoExchangeInt */
int ExchangeMode() { return static_cast<int>(game::info::CInfoExchangeInt::Instance().exchangeFlag); }

/* the text of control 0x8E3 of dialog 2 (the string at 0x660AA4 of the read-only data; the text itself is not decoded here) */
const char *Dialog2Control8E3Text() { return "IP"; }

/* the signed count bytes shown by 0x54CE70 on the controls 0xEA..0xF0. The names come from the control each one is shown on; the
   meaning of the counts is not known. */
int8_t CountLabelEA() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0x9u)); }
int8_t CountLabelEB() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0xDu)); }
int8_t CountLabelEC() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0x8u)); }
int8_t CountLabelED() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0xEu)); }
int8_t CountLabelEE() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0xCu)); }
int8_t CountLabelEF() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0xAu)); }
int8_t CountLabelF0() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddToolSideBarInfo::Instance()) + 0xBu)); }

/* the counts of dialog 0x30 (0x54A790): three rows of three signed bytes, then the signed flag byte of control 0x9F and the unsigned
   dword of control 0xA7. The three groups are named by their place in a row; the meaning is not known. */
int8_t Dialog30CountFirst(int row) { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddSoldierSideBarInfo::Instance()) + 0x8u) + row); }
int8_t Dialog30CountSecond(int row) { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddSoldierSideBarInfo::Instance()) + 0xBu) + row); }
int8_t Dialog30CountThird(int row) { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddSoldierSideBarInfo::Instance()) + 0xEu) + row); }
int8_t Dialog30CountFlag() { return GAME_VAR(int8_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddSoldierSideBarInfo::Instance()) + 0x11u)); }
uint32_t Dialog30Total() { return GAME_VAR(uint32_t, (reinterpret_cast<uintptr_t>(&::game::info::CAddSoldierSideBarInfo::Instance()) + 0x14u)); }

/* the control ids of the three groups of dialog 0x30: 8-byte entries of read-only data (row i at +8 i); the first dword is the control id */
/* 0x5FFB54: the first control of each row 0..2 (8-byte entries; dword 0 of entry i at [2 * i]), generated */
const int32_t kDialog30ControlsFirst[6] = {
    0x0096, 0x008C, 0x0097, 0x008D, 0x0098, 0x008E,
};
/* 0x5FFB6C: the second control of each row 0..2 (8-byte entries), generated */
const int32_t kDialog30ControlsSecond[6] = {
    0x0099, 0x008F, 0x009A, 0x0090, 0x009B, 0x0091,
};
/* 0x5FFB84: the third control of each row 0..2 (8-byte entries), generated */
const int32_t kDialog30ControlsThird[6] = {
    0x009C, 0x0092, 0x009D, 0x0093, 0x009E, 0x0094,
};
const int32_t *Dialog30ControlsFirst() { return kDialog30ControlsFirst; }
const int32_t *Dialog30ControlsSecond() { return kDialog30ControlsSecond; }
const int32_t *Dialog30ControlsThird() { return kDialog30ControlsThird; }

/* the busy flag of the selection list of dialog 0x32 (0xA17AA4): set while S4R_RefreshSelectionFlags runs */
/* the 43 (index, flag) byte pairs of the selection list, from 0x794080 (the flag of pair k is at 0x794081 + 2k) */
const int8_t *SelectionPairs() { return reinterpret_cast<const int8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CStorageSideBarInfo::Instance()) + 0x8u)); }
/* the control id of each index of the selection list (dword table at 0xA17AA8) */
const int32_t *SelectionControls() { return ::game::InGameDialogState::Instance().selectionControls; }

} /* namespace */

/* 0x52F7C0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshExchangeTexts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int textId = ExchangeMode() == 1 ? 0x9F6 : 0x7B3;
    gui->SetText(0x2B, 0x706, texts->GetText(textId));
    gui->SetText(0x2B, 0x704, texts->GetText(0x58D));
}

/* 0x52F270 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the text 0x377 goes
 * to control 0x6D9 of dialog 0x28 (IGuiEngine::SetText). The listing ends in the SetText call; its result is not kept. */
void CC_CDECL S4R_RefreshDialog28Text(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x28, 0x6D9, texts->GetText(0x377));
}

/* the dword that the refresh of dialog 0x1D clears; its meaning is not known */
static int &Dialog1DFlag() { return ::game::InGameDialogState::Instance().dialog1DValue; }

/* 0x567490 (see the header): the flag 0xA30CB0 is cleared first, as the original does before its test. */
void CC_CDECL S4R_RefreshDialog1D(void)
{
    Dialog1DFlag() = 0;
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (game::CGameType::Current()->IsType3())
        gui->SetControlVisibility(0x1D, 0x4DA, false);
    gui->SelectControl(0x1D, 0x4D8, true);
}

/* 0x530CC0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshDialog0Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0, 0x4B, texts->GetText(0x378));
    gui->SetText(0, 0x4A, texts->GetText(0x74));
    gui->SetControlVisibility(0, 0x4C, false);
    gui->ResetRadioGroup(0, 0x41);
    gui->SelectControl(0, game::CGameSettings::ChosenAILevel() != 0 ? 0x41 : 0x40, true);
}

/* 0x533530 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). */
void CC_CDECL S4R_RefreshDialog2Edits(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(2, 0x907, texts->GetText(0x7CF));
    gui->SetText(2, 0x8E4, texts->GetText(0x814));
    gui->SetText(2, 0x8E2, texts->GetText(0x836));
    gui->SetText(2, 0x8E3, Dialog2Control8E3Text());
    gui->SetEditProperties(2, 0x908, 0x20, engine::guiengine::EditFlags::Name);
    gui->SetEditProperties(2, 0x909, 0x20, engine::guiengine::EditFlags::Name | engine::guiengine::EditFlags::Punctuation);
}

/* 0x53CF10 (cdecl, no arguments; ret 0): the two values as text on the current dialog. One buffer of 0x100 bytes; the second value
   overwrites the first text after its SetText. */
void CC_CDECL S4R_RefreshPlayerTeamLabels(void)
{
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int dialog = CStateMainMenu::CurrentDialog();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Players());
    gui->SetText(dialog, 0x98B, buf);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Teams());
    gui->SetText(dialog, 0x98F, buf);
}

/* 0x5477D0 (cdecl, no arguments; ret 0): the teams are cut to the players (0x7B7700 = min(teams, players)), then the labels, the enable
   flags and control 0x7E1 (enabled when CurrentDialog == 7, as the listing compares the dialog). */
void CC_CDECL S4R_RefreshRandomMapCounts(void)
{
    if (CStateMDRandomMapParameters::Teams() > CStateMDRandomMapParameters::Players())
        CStateMDRandomMapParameters::Teams() = CStateMDRandomMapParameters::Players();
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Players());
    gui->SetText(CStateMainMenu::CurrentDialog(), 0x7C7, buf);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), CStateMDRandomMapParameters::Teams());
    gui->SetText(CStateMainMenu::CurrentDialog(), 0x7CD, buf);
    const bool cycleA = CStateMDRandomMapParameters::CycleA() != 0;
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7C8, cycleA);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7C9, cycleA);
    const bool cycleB = game::states::addons::CStateMDRandomMapParameters::CycleB() != 0;
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7CE, cycleB);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7CF, cycleB);
    gui->EnableControl(CStateMainMenu::CurrentDialog(), 0x7E1, CStateMainMenu::CurrentDialog() == 7);
}

/* the count text of one control of a dialog (shared by 0x54CDD0 on dialog 0x2F and 0x54A790 on dialog 0x30) */
static void SetCountTextOn(int dialog, int ctrl, int value)
{
    char buf[0x100];
    bool visible;
    if (value > 0) {
        if (value < 100)
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), value);
        else
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentS(), game::GuiStrings::CountOverflow());
        visible = true;
    } else {
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentS(), game::GuiStrings::Zero());
        visible = false;
    }
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(dialog, ctrl, buf);
    gui->SetControlVisibility(dialog, ctrl, visible);
}

/* the page of the slot labels (0x7B76BC): not named, set elsewhere */

/* the control of a player's slot label: the table at 0x5FDD30 (CStateLobbyGameSettings::kSlotDialogWords) has rows of 0x2C bytes (11 dwords, one row per player of the nine); the
   first dword of the row is the control id */
static int32_t SlotLabelControl(int32_t player) { return game::states::lobby::CStateLobbyGameSettings::kSlotDialogWords[player * 11]; }

/* the single-number label of 0x539320 (the original's block at 0x53945A): the text "player + 1" on the player's control with font template 1 */
static void ShowPlayerNumber(engine::IGuiEngine *gui, int32_t dialog, int32_t player)
{
    char buf[0x20];
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), player + 1);
    gui->SetFontTemplate(dialog, SlotLabelControl(player), 1);
    gui->SetText(dialog, SlotLabelControl(player), buf);
}

/* 0x539320 (cdecl, one argument: the player; ret 0): the slots (m_21c, eight entries) whose flag in m_1a0 is set become -1 first; then
   the labels of the player (see ShowPlayerNumber) and, for a valid slot, the second label of that slot. "%u-%u" is the format 0x66151C. */
void CC_CDECL S4R_RefreshSlotNumbers(int32_t player)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();
    for (int i = 0; i < 8; ++i) {
        const int32_t slot = settings->m_21c[i];
        if (settings->m_1a0[slot] != 0) /* m_1a0[-1] is read as the original reads it (the byte below m_1a0) */
            settings->m_21c[i] = -1;
    }
    bool inSlots = false;
    for (int i = 0; i < 8; ++i) {
        if (settings->m_21c[i] == player)
            inSlots = true;
    }
    const int32_t slot = settings->m_21c[player];
    const uint8_t flag = settings->m_1a0[player];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int32_t dialog = ::GuiRefresh::SettingsPageDialog();
    if (slot == -1) {
        /* the original returns here when the flag is clear, the player is in the slots and the player is not -1 */
        if (flag == 0 && inSlots && player != -1)
            return;
        ShowPlayerNumber(gui, dialog, player);
        return;
    }
    if (flag != 0) {
        ShowPlayerNumber(gui, dialog, player);
        return;
    }
    char buf[0x20];
    winapi::user32::wsprintfA(buf, game::GuiStrings::NumberPair(), player + 1, slot + 1);
    gui->SetFontTemplate(dialog, SlotLabelControl(player), 0x12);
    gui->SetText(dialog, SlotLabelControl(player), buf);
    winapi::user32::wsprintfA(buf, game::GuiStrings::NumberPair(), slot + 1, player + 1);
    gui->SetFontTemplate(dialog, SlotLabelControl(slot), 0x12);
    gui->SetText(dialog, SlotLabelControl(slot), buf);
}

/* 0x54CDD0 (cdecl, two arguments: ctrl and value; ret 0): nothing is kept between calls. The original passes the value's dword with its
   low byte replaced by the visible flag; the callee reads the bool, so only the flag is passed here. */
void CC_CDECL S4R_SetCountText(int ctrl, int value)
{
    SetCountTextOn(0x2F, ctrl, value);
}

/* 0x54CE70 (cdecl, no arguments; ret 0): seven signed bytes shown on the controls 0xEA to 0xF0 */
void CC_CDECL S4R_RefreshCountLabels(void)
{
    S4R_SetCountText(0xEA, CountLabelEA());
    S4R_SetCountText(0xEB, CountLabelEB());
    S4R_SetCountText(0xEC, CountLabelEC());
    S4R_SetCountText(0xED, CountLabelED());
    S4R_SetCountText(0xEE, CountLabelEE());
    S4R_SetCountText(0xEF, CountLabelEF());
    S4R_SetCountText(0xF0, CountLabelF0());
}

/* 0x54A790 (cdecl, no arguments; ret 0): dialog 0x30 shows three rows of counts. Row i (0..2) has three signed bytes, at
   0x7940F8 + i, 0x7940FB + i and 0x7940FE + i; each goes to the control named by the first dword of the 8-byte entries at 0x5FFB54,
   0x5FFB6C and 0x5FFB84 (entry i). Row by row, the order is the first, second, third. Then the signed byte 0x794101 on control 0x9F,
   and the unsigned dword 0x794104 as text (no visibility) on control 0xA7. */
void CC_CDECL S4R_RefreshDialog30Counts(void)
{
    const int32_t *ctrlFirst = Dialog30ControlsFirst();
    const int32_t *ctrlSecond = Dialog30ControlsSecond();
    const int32_t *ctrlThird = Dialog30ControlsThird();
    for (int row = 0; row < 3; ++row) {
        SetCountTextOn(0x30, ctrlFirst[2 * row], Dialog30CountFirst(row));
        SetCountTextOn(0x30, ctrlSecond[2 * row], Dialog30CountSecond(row));
        SetCountTextOn(0x30, ctrlThird[2 * row], Dialog30CountThird(row));
    }
    SetCountTextOn(0x30, 0x9F, Dialog30CountFlag());
    char buf[0x100];
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), Dialog30Total());
    engine::IGuiEngine::Current()->SetText(0x30, 0xA7, buf);
}

/* 0x54B200 (cdecl, no arguments; ret 0): the busy flag 0xA17AA4 is 1 during the loop. The pairs run from 0x794080 (index, flag) while
   the flag address (0x794081 + 2k) is below 0x7940D7: 43 pairs. */
void CC_CDECL S4R_RefreshSelectionFlags(void)
{
    ::GuiRefresh::SelectionBusyFlag() = 1;
    const int8_t *pairs = SelectionPairs();
    const int32_t *controls = SelectionControls();
    for (int k = 0; k < 43; ++k) {
        const int index = pairs[2 * k];
        const bool selected = pairs[2 * k + 1] == 1;
        const int32_t control = controls[index];
        if (control >= 0)
            engine::IGuiEngine::Current()->SelectControl(0x32, control, selected);
    }
    ::GuiRefresh::SelectionBusyFlag() = 0;
}

/* 0x53BFA0 (cdecl, three stack arguments; ret 0): SetFontTemplate(6, control, font). The font is chosen by kind: kind 0 gives 1 when the
   low byte of flag is set and 2 when not; kind 1 gives 0xC; any other kind gives the flag dword. The names are guesses from what the code
   does with the arguments. */
void CC_CDECL S4R_SetControlFontByKind(int32_t control, int32_t kind, int32_t flag)
{
    int32_t font = flag;
    if (kind == 0)
        font = (static_cast<uint8_t>(flag) != 0) ? 1 : 2;
    else if (kind == 1)
        font = 0xC;
    engine::IGuiEngine::Current()->SetFontTemplate(6, control, font);
}

namespace {

/* the busy flag of dialog 0x1F (0xA30CBC): set while its values are refreshed (not rebuilt) */

/* the byte 0x794870: when it is 0, control 0x546 of dialog 0x1F is selected (its meaning is not known) */
uint8_t &Dialog1FSelectFlag() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x8u)); }

/* the dwords of dialog 0x1F between 0x794874 and 0x79488C (the names are guesses from the texts they fill: "%u" on 0x54B, 0x551,
   0x552, 0x54D, and "(%u/%u)" of the two dwords 0x794878 and 0x79487C on 0x54C) */
int &Dialog1FValue54B() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0xCu)); }
int &Dialog1FNumerator() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x10u)); }
int &Dialog1FDenominator() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x14u)); }
int &Dialog1FValue551() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x18u)); }
int &Dialog1FValue552() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x1Cu)); }
int &Dialog1FFirstValue() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x20u)); }
int &Dialog1FValue54D() { return GAME_VAR(int, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x24u)); }

/* 36 slots of 8 bytes at 0x794890: {flag, value}; the slot with a non-zero flag shows its value on the control of the same index */
struct SDialog1FSlot {
    int32_t flag;
    int32_t value;
};
static_assert(sizeof(SDialog1FSlot) == 8, "SDialog1FSlot");
const int kDialog1FSlotCount = 36; /* the loop of the original: 0x794894 .. 0x7949B0 in steps of 8 */

SDialog1FSlot *Dialog1FSlots() { return reinterpret_cast<SDialog1FSlot *>((reinterpret_cast<uintptr_t>(&::game::info::CSettlerStatisticInfo::Instance()) + 0x28u)); }

/* the control id of each slot (dword table 0x602894, read-only data of the exe) */
/* 0x602894: the control of each slot k = 0..35 (kDialog1FSlotCount), generated */
const int32_t kDialog1FControlIds[36] = {
    0x0503, 0x0524, 0x0525, 0x0526, 0x0527, 0x0528, 0x0529, 0x052A, 0x052B,
    0x052C, 0x052D, 0x052E, 0x052F, 0x0530, 0x0531, 0x0532, 0x0533, 0x0534,
    0x0535, 0x0536, 0x0537, 0x0538, 0x0539, 0x053A, 0x053B, 0x053B, 0x053C,
    0x053D, 0x053E, 0x053F, 0x0540, 0x0541, 0x0542, 0x0543, 0x0544, 0x0545,
};
const int32_t *Dialog1FControls() { return kDialog1FControlIds; }

} /* namespace */

/* 0x568260 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA30CBC is set,
   control 0x546 is selected when the byte 0x794870 is 0, every slot with a non-zero flag shows its value ("%u") on the control of its
   index, then the first value (0x794888) goes to the control of table entry 0; the values 0x794880, 0x794884, 0x79488C and 0x794874
   go to the controls 0x551, 0x552, 0x54D and 0x54B, the pair of 0x794878 and 0x79487C as "(%u/%u)" to 0x54C; the flag is cleared. */
void CC_CDECL S4R_RefreshDialog1FValues(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefresh::Dialog1FBusyFlag() = 1;
    gui->SelectControl(0x1F, 0x546, Dialog1FSelectFlag() == 0);
    char buf[32];
    for (int k = 0; k < kDialog1FSlotCount; ++k) {
        const SDialog1FSlot &slot = Dialog1FSlots()[k];
        if (slot.flag != 0) {
            wsprintfA(buf, "%u", slot.value);
            gui->SetText(0x1F, Dialog1FControls()[k], buf);
        }
    }
    wsprintfA(buf, "%u", Dialog1FFirstValue());
    gui->SetText(0x1F, Dialog1FControls()[0], buf);
    wsprintfA(buf, "%u", Dialog1FValue551());
    gui->SetText(0x1F, 0x551, buf);
    wsprintfA(buf, "%u", Dialog1FValue552());
    gui->SetText(0x1F, 0x552, buf);
    wsprintfA(buf, "%u", Dialog1FValue54D());
    gui->SetText(0x1F, 0x54D, buf);
    wsprintfA(buf, "%u", Dialog1FValue54B());
    gui->SetText(0x1F, 0x54B, buf);
    wsprintfA(buf, "(%u/%u)", Dialog1FNumerator(), Dialog1FDenominator());
    gui->SetText(0x1F, 0x54C, buf);
    ::GuiRefresh::Dialog1FBusyFlag() = 0;
}

namespace {

/* one of the six records at 0x794110 (the keys of script::LuaTableValueByKey too): the row of dialog 0x1E it fills depends on the
   kind (0x2E to 0x32); the meaning of the values is not known */
struct SDialog1ERecord {
    int32_t kind;      /* +0x00 */
    int32_t value1;    /* +0x04 */
    int32_t value2;    /* +0x08 */
    uint8_t flag;      /* +0x0C: picks the image of the row's button */
    uint8_t pad0D[3];
    int32_t value3;    /* +0x10 */
    int32_t unknown14; /* +0x14 */
};
static_assert(sizeof(SDialog1ERecord) == 0x18, "SDialog1ERecord");

const int kDialog1ERecordCount = 6; /* 0x794110 .. 0x7941A0 */
SDialog1ERecord *Dialog1ERecords() { return reinterpret_cast<SDialog1ERecord *>((reinterpret_cast<uintptr_t>(&::game::info::CSettlerProductionInfo::Instance()) + 0x8u)); }
int32_t Dialog1ETotal() { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CSettlerProductionInfo::Instance()) + 0x98u)); }

} /* namespace */

void CC_CDECL S4R_SetDialog1ERow(int ctrl1, int value1, int ctrl2, int value2, int ctrl3, int value3, int ctrl4, int value4)
{
    char buf[0x34];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), value1);
    gui->SetText(0x1E, ctrl1, buf);
    if (ctrl2 > -1) {
        winapi::user32::wsprintfA(buf, value2 >= 0 ? "+%d" : "%d", value2);
        gui->SetText(0x1E, ctrl2, buf);
    }
    if (ctrl3 > -1) {
        winapi::user32::wsprintfA(buf, "%d", value3);
        gui->SetText(0x1E, ctrl3, buf);
    }
    if (ctrl4 > -1) {
        winapi::user32::wsprintfA(buf, "%d", value4);
        gui->SetText(0x1E, ctrl4, buf);
    }
}

void CC_CDECL S4R_RefreshDialog1ERows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    for (int ctrl = 0x4F4; ctrl <= 0x4F8; ++ctrl)
        gui->EnableControl(0x1E, ctrl, ::GuiRefresh::Dialog1EButtonsEnabledByte() != 0);
    S4R_SetDialog1ERow(0x4EE, Dialog1ETotal(), -1, 0, -1, 0, -1, 0);
    for (int i = 0; i < kDialog1ERecordCount; ++i) {
        const SDialog1ERecord &r = Dialog1ERecords()[i];
        switch (r.kind) {
        case 0x2E:
            S4R_SetDialog1ERow(0x4EC, r.value1, 0x4FD, r.value2, 0x502, r.value3, -1, 0);
            gui->SetImages(0x1E, 0x4F2, r.flag != 0 ? 0x1B9 : 0x1F5, 0);
            break;
        case 0x2F:
            S4R_SetDialog1ERow(0x4EB, r.value1, 0x4F9, r.value2, 0x500, r.value3, -1, 0);
            gui->SetImages(0x1E, 0x4F1, r.flag != 0 ? 0x1B5 : 0x1F4, 0);
            break;
        case 0x30:
            S4R_SetDialog1ERow(0x4EA, r.value1, 0x4FC, r.value2, -1, 0, -1, 0);
            break;
        case 0x31:
            S4R_SetDialog1ERow(0x4E9, r.value1, 0x4FA, r.value2, 0x4FF, r.value3, -1, 0);
            gui->SetImages(0x1E, 0x4EF, r.flag != 0 ? 0x1BB : 0x1F6, 0);
            break;
        case 0x32:
            S4R_SetDialog1ERow(0x4E8, r.value1, 0x4FB, r.value2, 0x4FE, r.value3, -1, 0);
            gui->SetImages(0x1E, 0x4F0, r.flag != 0 ? 0x1B5 : 0x1F4, 0);
            break;
        default:
            break;
        }
    }
}

namespace {

/* the part shared by 0x52D090 and 0x52DAF0. Returns false when the count is zero or less: then both controls are hidden. Otherwise
 * the slider gets part * 100 / (part + rest) (unsigned 32-bit, as the original's div), the text gets the count, and both controls
 * are shown. */
bool FillPercentRow(int32_t dialog, const game::GuiPercentRow *row, int32_t textCtrl, int32_t sliderCtrl)
{
    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    if (row->count <= 0) {
        gui->SetControlVisibility(dialog, textCtrl, false);
        gui->SetControlVisibility(dialog, sliderCtrl, false);
        return false;
    }

    char text[16];
    engine::winapi::user32::wsprintfA(text, "%u", row->count);

    const uint32_t part = static_cast<uint32_t>(row->part);
    const uint32_t sum = part + static_cast<uint32_t>(row->rest);
    const uint32_t value = (part * 100u) / sum; /* a divide by zero raises the same exception as the original */

    gui->SetSliderPosition(dialog, sliderCtrl, static_cast<int32_t>(value));
    gui->SetText(dialog, textCtrl, text);
    gui->SetControlVisibility(dialog, textCtrl, true);
    gui->SetControlVisibility(dialog, sliderCtrl, true);
    return true;
}

} /* namespace */

/* 0x52D090 (cdecl, three arguments; ret 0): the row on dialog 0x2D. When the row is shown and the text control is not 0x5A2, the
 * byte at 0xA09500 is cleared (its meaning is not known). Nothing is cleared when the row is hidden. */
void CC_CDECL S4R_RefreshPercentRow2D(game::GuiPercentRow *row, int32_t textCtrl, int32_t sliderCtrl)
{
    if (FillPercentRow(0x2D, row, textCtrl, sliderCtrl) && textCtrl != 0x5A2)
        ::GuiRefreshDialog2DPanel::RowSelectFlag() = 0;
}

/* 0x52DAF0 (cdecl, three arguments; ret 0): the same row on dialog 0x2C, without the flag. */
void CC_CDECL S4R_RefreshPercentRow2C(game::GuiPercentRow *row, int32_t textCtrl, int32_t sliderCtrl)
{
    FillPercentRow(0x2C, row, textCtrl, sliderCtrl);
}

namespace {

/* one of the five rows of dialog 0x2C: the 12-byte GuiPercentRow at a fixed address, its text control and its slider control */
struct Dialog2CRowBinding {
    uint32_t rowIndex;
    int32_t  textCtrl;
    int32_t  sliderCtrl;
};

/* the row at 0x794558 + 12 * index (the five rows are consecutive, 12 bytes apart: sizeof(GuiPercentRow)) */
game::GuiPercentRow &Dialog2CRow(uint32_t index) { return GAME_VAR(game::GuiPercentRow, (reinterpret_cast<uintptr_t>(&::game::info::CSpecialistsInfo::Instance()) + 0x8u) + 12u * index); }

const Dialog2CRowBinding kDialog2CRows[] = {
    {0, 0x5AF, 0x5B5}, {1, 0x5B0, 0x5B6}, {2, 0x5B1, 0x5B7},
    {3, 0x5B2, 0x5B8}, {4, 0x5BE, 0x5BD},
};

} /* namespace */

/* 0x52DBB0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the five rows at 0x794558
 * are drawn on dialog 0x2C by S4R_RefreshPercentRow2C, in table order. */
void CC_CDECL S4R_RefreshDialog2CRows(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;
    for (const Dialog2CRowBinding &binding : kDialog2CRows)
        S4R_RefreshPercentRow2C(&Dialog2CRow(binding.rowIndex), binding.textCtrl, binding.sliderCtrl);
}
