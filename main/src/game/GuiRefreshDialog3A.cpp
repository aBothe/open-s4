/* game/GuiRefreshDialog3A.cpp - GUI refresh function of dialog 0x3A (see GuiRefreshDialog3A.hpp).
   The original is a loop over eight rows of dialog 0x3A. The row table is four dwords per row (label, select, icon, icon2) at 0x661668;
   the state's records are the 0x1C-byte entries of CStateGame at +0x158, and the count (+0x150) and the selected index (+0x154) are
   CStateGame fields that its header does not name yet. The original reads CStateGame without a null check; so does this port. */
#include "s4.h"
#include "game/GuiRefreshDialog3A.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IGuiEngine.hpp"
#include "msvc6_string.h"

using game::states::game::CStateGame;

namespace {

/* the dialog of the rows and of the footer */
const int32_t kDialog3A = 0x3A;
const int32_t kFooterCtrl0 = 0x24B;
const int32_t kFooterCtrl1 = 0x24C;
const int32_t kFooterCtrl2 = 0x24D;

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

/* the records of CStateGame: 0x1C bytes each, from Records158 (+0x158). Layout: the string (16 bytes, its c_str), then the image index at
   +0x10, the icon2 index at +0x14, the selected byte at +0x18 and the font byte at +0x19. */
const uint32_t kRecordSize = 0x1C;
const uint32_t kRecordImage = 0x10;
const uint32_t kRecordIcon2 = 0x14;
const uint32_t kRecordSelected = 0x18;
const uint32_t kRecordFont = 0x19;

/* the highest icon2 index that does not make a row the one to disable (signed compare, as the original's jg) */
const int32_t kIcon2Limit = 2;

/* CStateGame's row count (+0x150) and selected index (+0x154); the fields are not named in the header yet */
int32_t &RowCount(CStateGame *state) { return *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(state) + 0x150); }
int32_t &SelectedRow(CStateGame *state) { return *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(state) + 0x154); }

char *RecordAt(CStateGame *state, uint32_t index)
{
    return static_cast<char *>(state->Records158()) + index * kRecordSize;
}

int32_t RecordInt(const char *record, uint32_t offset)
{
    return *reinterpret_cast<const int32_t *>(record + offset);
}

uint8_t RecordByte(const char *record, uint32_t offset)
{
    return *reinterpret_cast<const uint8_t *>(record + offset);
}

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
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshDialog3A::Dialog3ABusyFlag() = 1;
    CStateGame *const state = CStateGame::Current();
    if (SelectedRow(state) < 0)
        SelectedRow(state) = 0;
    bool footerEnabled = false; /* the original's byte at esp+0x14: set by a row that is not the selected one with a small icon2 index */
    for (uint32_t i = 0; i < kRowCount; ++i) {
        const int32_t label = RowInt(i, kRowLabel);
        const int32_t select = RowInt(i, kRowSelect);
        const int32_t icon = RowInt(i, kRowIcon);
        const int32_t icon2 = RowInt(i, kRowIcon2);
        if (static_cast<int32_t>(i) >= RowCount(state)) {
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

        const char *record = RecordAt(state, i);
        /* the string's buffer; c_str gives the empty text when the string has none */
        const char *text = reinterpret_cast<const msvc6::MsvcString *>(record)->CStr();
        const int32_t imageIndex = RecordInt(record, kRecordImage);
        gui->SetText(kDialog3A, label, text);
        gui->SetImages(kDialog3A, icon, ImageTable1Entry(imageIndex), 0);
        gui->SetFontTemplate(kDialog3A, label, RecordByte(record, kRecordFont) != 0 ? kFontWhenSet : kFontWhenClear);
        const int32_t icon2Index = RecordInt(record, kRecordIcon2);
        gui->SetImages(kDialog3A, icon2, ImageTable2Entry(icon2Index), 0);
        gui->SelectControl(kDialog3A, select, RecordByte(record, kRecordSelected) != 0);

        if (static_cast<int32_t>(i) != SelectedRow(state) && icon2Index <= kIcon2Limit) {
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
