/* game/GuiRefreshDialog3A.cpp - GUI refresh function of dialog 0x3A (see GuiRefreshDialog3A.hpp).
   The original is a loop over eight rows of dialog 0x3A. The row table is four dwords per row (label, select, icon, icon2) at 0x661668;
   the state's records are the 0x1C-byte entries of CStateGame at +0x158, and the count (+0x150) and the selected index (+0x154) are
   CStateGame fields that its header does not name yet. The original reads CStateGame without a null check; so does this port. */
#include "msvc6.h"
#include "game/GuiRefreshDialog3A.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "engine/IGuiEngine.hpp"
#include "msvc6_string.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using game::states::game::CStateGame;

namespace {

/* the dialog of the rows and of the footer */
const engine::GuiDialog kDialog3A = engine::GuiDialog::Dialog3A;
const int32_t kFooterCtrl0 = ControlWord(GuiButton::ChatAllPlayers);
const int32_t kFooterCtrl1 = ControlWord(GuiButton::ChatAlliesOnly);
const int32_t kFooterCtrl2 = ControlWord(GuiButton::ChatEnemiesOnly);

/* the font templates of the label: 0xD when the record's font byte is set, else 0xB */
const int32_t kFontWhenSet = 0xD;
const int32_t kFontWhenClear = 0xB;

/* the rows: the controls of label, select, icon and icon2; eight rows (0x661668 of the original) */
const uint32_t kRowInts = 4;
const uint32_t kRowCount = 8;
constexpr int32_t kRowControls[kRowCount][kRowInts] = {
    {570, 579, 590, 598}, {571, 580, 591, 599},
    {572, 581, 592, 600}, {573, 582, 593, 601},
    {574, 583, 594, 602}, {575, 584, 595, 603},
    {576, 585, 596, 604}, {577, 586, 597, 605},
};
const uint32_t kRowLabel = 0;
const uint32_t kRowSelect = 1;
const uint32_t kRowIcon = 2;
const uint32_t kRowIcon2 = 3;

/* the image tables (dwords, read as arrays): the icon of a record is table1[+0x10], the icon2 table2[+0x14] */
/* one block at 0x6616E8: the second table starts at word 8 (0x661708) */
constexpr int32_t kImageTables[13] = {
    505, 506, 507, 508, 509, 510, 511, 512,
    319, 320, 318, 321, 322,
};

/* the highest icon2 index that does not make a row the one to disable (signed compare, as the original's jg) */
const int32_t kIcon2Limit = 2;

int32_t RowInt(uint32_t row, uint32_t field)
{
    return kRowControls[row][field];
}

/* the image of an index of the first image table (0x6616E8; four bytes per entry) */
int32_t ImageTable1Entry(int32_t index)
{
    return kImageTables[static_cast<uint32_t>(index)];
}

/* the image of an index of the second image table (0x661708; four bytes per entry) */
int32_t ImageTable2Entry(int32_t index)
{
    return kImageTables[8u + static_cast<uint32_t>(index)];
}

} /* namespace */

/* 0x55BE50 (cdecl, no arguments; plain ret): dialog 0x3A rows (see GuiRefreshDialog3A.hpp). */
void CC_CDECL S4R_RefreshDialog3ARows(void)
{
    using ::game::states::game::SGameOptions;
    using ::game::states::game::SPlayerOption;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshDialog3A::Dialog3ABusyFlag() = 1;
    CStateGame *const state = CStateGame::Current();
    /* the options' player records are the dialog's rows: the row count is f150, the selected row localPlayer0 */
    SGameOptions &options = state->options;
    if (options.localPlayer0 < 0)
        options.localPlayer0 = 0;
    bool footerEnabled = false; /* the original's byte at esp+0x14: set by a row that is not the selected one with a small icon2 index */
    for (uint32_t i = 0; i < kRowCount; ++i) {
        const int32_t label = RowInt(i, kRowLabel);
        const int32_t select = RowInt(i, kRowSelect);
        const int32_t icon = RowInt(i, kRowIcon);
        const int32_t icon2 = RowInt(i, kRowIcon2);
        if (static_cast<int32_t>(i) >= options.f150) {
            gui->SetControlVisibility(kDialog3A, label, false);
            gui->SetControlVisibility(kDialog3A, select, false);
            gui->SetControlVisibility(kDialog3A, icon, false);
            gui->SetControlVisibility(kDialog3A, icon2, false);
            continue;
        }
        gui->SetControlVisibility(kDialog3A, label, true);
        gui->SetControlVisibility(kDialog3A, select, true);
        gui->SetControlVisibility(kDialog3A, icon, true);
        gui->SetControlVisibility(kDialog3A, icon2, true);

        const SPlayerOption &record = options.players[i];
        /* the string's buffer; c_str gives the empty text when the string has none */
        const char *text = record.name.CStr();
        const int32_t imageIndex = record.color;
        gui->SetText(kDialog3A, label, text);
        gui->SetImages(kDialog3A, icon, ImageTable1Entry(imageIndex), 0);
        gui->SetFontTemplate(kDialog3A, label, record.otherTeam != 0 ? kFontWhenSet : kFontWhenClear);
        const int32_t icon2Index = record.kind;
        gui->SetImages(kDialog3A, icon2, ImageTable2Entry(icon2Index), 0);
        gui->SelectControl(kDialog3A, select, record.chatOn != 0);

        if (static_cast<int32_t>(i) != options.localPlayer0 && icon2Index <= kIcon2Limit) {
            footerEnabled = true;
        } else {
            gui->EnableControl(kDialog3A, select, false);
            gui->SetControlVisibility(kDialog3A, select, false);
        }
    }
    gui->EnableControl(kDialog3A, kFooterCtrl0, footerEnabled);
    gui->EnableControl(kDialog3A, kFooterCtrl1, footerEnabled);
    gui->EnableControl(kDialog3A, kFooterCtrl2, footerEnabled);
    ::GuiRefreshDialog3A::Dialog3ABusyFlag() = 0;
}
