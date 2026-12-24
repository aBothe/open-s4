/* game/GuiRefresh.cpp - GUI refresh functions of the game screens (see GuiRefresh.hpp). Free functions: no class is known as their
   owner. The dialogs are guesses from the controls they change: 0x2B and 0x2F for the number labels, 0x32 for the selection list. The
   current dialog (0x7B774C) is CStateMainMenu::CurrentDialog. The GUI engine is GuiEngine2 (IGuiEngine); texts come from CTextManager. */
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

using game::states::menus::CStateMainMenu;
using game::states::addons::CStateMDRandomMapParameters;

namespace {

/* the mode of the exchange texts (0x7940E8): set to 1 by CInfoExchangeInt */
int ExchangeMode() { return static_cast<int>(game::info::CInfoExchangeInt::Instance().exchangeFlag); }

/* the selected flag of dialog 0 (0x7B874C, CGameSettings::ChosenAILevel: the name is a guess from the menus): not named, set elsewhere */
int &DialogZeroFlag() { return game::CGameSettings::ChosenAILevel(); }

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

/* the dword that the refresh of dialog 0x1D clears; its meaning is not known */
static int &Dialog1DFlag() { return GAME_VAR(int, 0x00A30CB0); }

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
    gui->SelectControl(0, DialogZeroFlag() != 0 ? 0x41 : 0x40, true);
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
    gui->SetText(2, 0x8E3, reinterpret_cast<const char *>(0x00660AA4));
    gui->SetEditProperties(2, 0x908, 0x20, 4);
    gui->SetEditProperties(2, 0x909, 0x20, 0xC);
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
            winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0062CC14), value);
        else
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentS(), reinterpret_cast<const char *>(0x00661574));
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
static int32_t SlotLabelDialog() { return GAME_VAR(int32_t, 0x007B76BC); }

/* the control of a player's slot label: the table at 0x5FDD30 has rows of 0x2C bytes (11 dwords, one row per player of the nine); the
   first dword of the row is the control id */
static int32_t SlotLabelControl(int32_t player) { return reinterpret_cast<const int32_t *>(0x005FDD30)[player * 11]; }

/* the single-number label of 0x539320 (the original's block at 0x53945A): the text "player + 1" on the player's control with font template 1 */
static void ShowPlayerNumber(engine::IGuiEngine *gui, int32_t dialog, int32_t player)
{
    char buf[0x20];
    winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0062CC14), player + 1);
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
    const int32_t dialog = SlotLabelDialog();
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
    winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0066151C), player + 1, slot + 1);
    gui->SetFontTemplate(dialog, SlotLabelControl(player), 0x12);
    gui->SetText(dialog, SlotLabelControl(player), buf);
    winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0066151C), slot + 1, player + 1);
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
    S4R_SetCountText(0xEA, GAME_VAR(int8_t, 0x00794A19));
    S4R_SetCountText(0xEB, GAME_VAR(int8_t, 0x00794A1D));
    S4R_SetCountText(0xEC, GAME_VAR(int8_t, 0x00794A18));
    S4R_SetCountText(0xED, GAME_VAR(int8_t, 0x00794A1E));
    S4R_SetCountText(0xEE, GAME_VAR(int8_t, 0x00794A1C));
    S4R_SetCountText(0xEF, GAME_VAR(int8_t, 0x00794A1A));
    S4R_SetCountText(0xF0, GAME_VAR(int8_t, 0x00794A1B));
}

/* 0x54A790 (cdecl, no arguments; ret 0): dialog 0x30 shows three rows of counts. Row i (0..2) has three signed bytes, at
   0x7940F8 + i, 0x7940FB + i and 0x7940FE + i; each goes to the control named by the first dword of the 8-byte entries at 0x5FFB54,
   0x5FFB6C and 0x5FFB84 (entry i). Row by row, the order is the first, second, third. Then the signed byte 0x794101 on control 0x9F,
   and the unsigned dword 0x794104 as text (no visibility) on control 0xA7. */
void CC_CDECL S4R_RefreshDialog30Counts(void)
{
    const int32_t *ctrlFirst = reinterpret_cast<const int32_t *>(0x005FFB54);
    const int32_t *ctrlSecond = reinterpret_cast<const int32_t *>(0x005FFB6C);
    const int32_t *ctrlThird = reinterpret_cast<const int32_t *>(0x005FFB84);
    for (int row = 0; row < 3; ++row) {
        SetCountTextOn(0x30, ctrlFirst[2 * row], GAME_VAR(int8_t, 0x007940F8 + row));
        SetCountTextOn(0x30, ctrlSecond[2 * row], GAME_VAR(int8_t, 0x007940FB + row));
        SetCountTextOn(0x30, ctrlThird[2 * row], GAME_VAR(int8_t, 0x007940FE + row));
    }
    SetCountTextOn(0x30, 0x9F, GAME_VAR(int8_t, 0x00794101));
    char buf[0x100];
    winapi::user32::wsprintfA(buf, reinterpret_cast<const char *>(0x0062CC14), GAME_VAR(uint32_t, 0x00794104));
    engine::IGuiEngine::Current()->SetText(0x30, 0xA7, buf);
}

/* 0x54B200 (cdecl, no arguments; ret 0): the busy flag 0xA17AA4 is 1 during the loop. The pairs run from 0x794080 (index, flag) while
   the flag address (0x794081 + 2k) is below 0x7940D7: 43 pairs. */
void CC_CDECL S4R_RefreshSelectionFlags(void)
{
    GAME_VAR(uint8_t, 0x00A17AA4) = 1;
    const int8_t *pairs = reinterpret_cast<const int8_t *>(0x00794080);
    for (int k = 0; k < 43; ++k) {
        const int index = pairs[2 * k];
        const bool selected = pairs[2 * k + 1] == 1;
        const int32_t control = reinterpret_cast<const int32_t *>(0x00A17AA8)[index];
        if (control >= 0)
            engine::IGuiEngine::Current()->SelectControl(0x32, control, selected);
    }
    GAME_VAR(uint8_t, 0x00A17AA4) = 0;
}

namespace {

/* the busy flag of dialog 0x1F (0xA30CBC): set while its values are refreshed (not rebuilt) */
uint8_t &Dialog1FBusyFlag() { return GAME_VAR(uint8_t, 0x00A30CBC); }

/* the byte 0x794870: when it is 0, control 0x546 of dialog 0x1F is selected (its meaning is not known) */
uint8_t &Dialog1FSelectFlag() { return GAME_VAR(uint8_t, 0x00794870); }

/* the dwords of dialog 0x1F between 0x794874 and 0x79488C (the names are guesses from the texts they fill: "%u" on 0x54B, 0x551,
   0x552, 0x54D, and "(%u/%u)" of the two dwords 0x794878 and 0x79487C on 0x54C) */
int &Dialog1FValue54B() { return GAME_VAR(int, 0x00794874); }
int &Dialog1FNumerator() { return GAME_VAR(int, 0x00794878); }
int &Dialog1FDenominator() { return GAME_VAR(int, 0x0079487C); }
int &Dialog1FValue551() { return GAME_VAR(int, 0x00794880); }
int &Dialog1FValue552() { return GAME_VAR(int, 0x00794884); }
int &Dialog1FFirstValue() { return GAME_VAR(int, 0x00794888); }
int &Dialog1FValue54D() { return GAME_VAR(int, 0x0079488C); }

/* 36 slots of 8 bytes at 0x794890: {flag, value}; the slot with a non-zero flag shows its value on the control of the same index */
struct SDialog1FSlot {
    int32_t flag;
    int32_t value;
};
static_assert(sizeof(SDialog1FSlot) == 8, "SDialog1FSlot");
const int kDialog1FSlotCount = 36; /* the loop of the original: 0x794894 .. 0x7949B0 in steps of 8 */

SDialog1FSlot *Dialog1FSlots() { return reinterpret_cast<SDialog1FSlot *>(0x00794890); }

/* the control id of each slot (dword table 0x602894, read-only data of the exe) */
const int32_t *Dialog1FControls() { return reinterpret_cast<const int32_t *>(0x00602894); }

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
    Dialog1FBusyFlag() = 1;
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
    Dialog1FBusyFlag() = 0;
}
