/* game/GuiRefreshDialogs.cpp - GUI refresh functions of the sidebar bars, the eye catcher bar, the goods statistic and the dialogs
   0x35, 0x36, 0x37 and 0x2E (see GuiRefreshDialogs.hpp). The record owners are game::info::CAddVehicleBarInfo (entries at +8, four bytes
   each: kind, count, byte02, byte03), CEyeCatcherBarInfo (entries of 16 bytes at +8: id, finishedCount, underConstructionCount, flags) and CGoodsStatisticInfo
   (+8 flag, pairs at +0xC). The dialog rows and art records are global tables of the original; their names are guesses from the use.
   The GUI engine is GuiEngine2 (IGuiEngine); the texts come from CTextManager (null: nothing for 0x554030). */
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "game/GuiRefreshDialogs.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/info/CAddVehicleBarInfo.hpp"
#include "game/info/CEyeCatcherBarInfo.hpp"
#include "game/info/CGoodsStatisticInfo.hpp"
#include "resources/CTextManager.hpp"
#include "game/CGameClock.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/savegame/LoadMenuGlobals.hpp"
#include "game/savegame/SaveEntry.hpp"
#include "Win32Imports.h"
#include "game/GuiRefreshDialog11.hpp"
#include "game/GuiRefreshDialog36Flags.hpp"
#include "game/savegame/SaveGameWriter.hpp"

using game::info::CAddVehicleBarInfo;
using game::info::CEyeCatcherBarInfo;
using game::info::CGoodsStatisticInfo;

namespace {

/* the slot table of the vehicle bar (0xA17B5C): slot[0] is the entry of kind 1 (or 3 in the other mode), slot[1] of kind 4 (or 3),
   slot[2] of kind 5 (or 2). The names are guesses; the three slots are written by S4R_RefreshVehicleBarLabels. */
int32_t *VehicleBarSlots() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00A17B5C)); }

/* the mode byte of the vehicle bar (0xA17B70): zero selects the kinds 4 and 5, nonzero the kinds 1, 2 and 3 */

/* the dialog rows of 0x35 (0xA17B88, four dwords: key, ctrlA, ctrlB, spare) and the art of them (0x600368, five dwords: image, image2,
   tooltip, tooltip2, spare); 42 rows */
constexpr int kDialog35Rows = 42;
/* dialog 0x35: the current key, the flag byte of a key and the count byte of a row (read at 0x54F510) */
uint8_t &Dialog35KeyFlag(int32_t key) { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A17E28) + 8 * key); }
int8_t Dialog35Count(int32_t row) { return GAME_VAR(int8_t, EXE_ADDRESS(0x00793F41) + row); }

int32_t *Dialog35Rows() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00A17B88)); }
int32_t *Dialog35Art() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00600368)); }

/* the dialog rows of 0x36 (0xA17E78, the same four dwords): 43 rows, and their art (0x600784) */
constexpr int kDialog36Rows = 43;
int32_t *Dialog36Rows() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00A17E78)); }
int32_t *Dialog36Art() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00600784)); }

/* the goods control table (0xA18158): the control id of each goods key (dword per key, key 0 unused) */
int32_t *GoodsControlOfKey() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00A18158)); }

/* 0x62CC14 = "%u", 0x660A44 = "+%u", 0x660A48 = "%u%%", 0x6829C4 = "" (the empty text), 0x661574 = "E" (100 and more), 0x661570 = "0" */
void FormatUnsigned(char *buf, uint32_t value) { winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), value); }

/* the value text of a control (the rule of 0x54D600 and 0x552FF0): 1..99 as a number, 100 and more as "E", 0 and less as "0"; the
   control is visible for values above 0 */
void SetValueTextOn(int32_t dialog, int32_t ctrl, int32_t value)
{
    char buf[0x100];
    bool visible;
    if (value > 0) {
        if (value < 100)
            FormatUnsigned(buf, static_cast<uint32_t>(value));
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

/* the eye catcher ids 0x40..0x4B (index id - 0x40) and the pair of controls of each (the third and fourth argument of the original's
   call of 0x54DFF0, in the order of the jump table 0x54E21C) */
constexpr int32_t kEyeCatcherControls[12][2] = {
    {0x2A5, 0x2AE}, {0x2A3, 0x2AD}, {0x2A1, 0x2AC}, {0x2B5, 0x2B6},
    {0x2AB, 0x2B1}, {0x2A9, 0x2AF}, {0x2AA, 0x2B0}, {0x2B3, 0x2B4},
    {0x2B8, 0x2B9}, {0x2C4, 0x2C5}, {0x2C6, 0x2C7}, {0x2C8, 0x2C9},
};

/* the format texts of the read-only data, named by their use (the text itself is in the comment) */
/* 0x660A44 = "+%u": the second value of a row */
const char *PlusUnsignedFormat() { return "+%u"; }
/* 0x660A48 = "%u%%": the value of a slider of dialog 0x2E */
const char *UnsignedPercentFormat() { return "%u%%"; }
/* 0x661778 = "0%": the reset text of two labels of dialog 1 */
const char *ZeroPercentText() { return "0%"; }

/* the extra text of dialog 0x23 (the pointer at 0x7B4400, NULL when there is none); the name is by use only */

/* the 1-based row of dialog 0x35 that S4R_SelectDialog35Row selects (0 when none); the name is by use */

/* the current key of dialog 0x36 (0xA18130); the end of the record scan of S4R_PostDialog36RowEvent is its address */
/* the first address of the record scan of S4R_PostDialog36RowEvent (0xA17E90). The scan reads the key of a step at address - 8 and the
   value at the address itself; the steps are 16 bytes, and the first key is at 0xA17E88 (the counter 1 of the records) */
uintptr_t Dialog36ScanStart() { return EXE_ADDRESS(0x00A17E90); }

/* the controls that S4R_RefreshDialog35Rows and S4R_RefreshDialog36Rows hide first: nine dwords each, read-only data */
const int32_t *Dialog35HiddenA() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00661578)); }
const int32_t *Dialog35HiddenB() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x0066159C)); }
const int32_t *Dialog36HiddenA() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00661620)); }
const int32_t *Dialog36HiddenB() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00661644)); }

/* the ten control ids of the rows of the in-game save dialog 0x21 (read-only data at 0x601D98) */
const int32_t *InGameSaveRowControls() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00601D98)); }

/* the nine controls of dialog 0x37 (read-only data at 0x600BB0) and the state of each (nine dwords at 0x794B60; 0 hidden, 1 to 4 an image) */
const int32_t *Dialog37Controls() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00600BB0)); }
const int32_t *Dialog37States() { return reinterpret_cast<const int32_t *>(EXE_ADDRESS(0x00794B60)); }

/* the four slider values of dialog 0x2E, kept by S4R_RefreshDialog2ESliders (dwords at 0xA18144) */
int32_t *Dialog2ESliderValues() { return reinterpret_cast<int32_t *>(EXE_ADDRESS(0x00A18144)); }

/* the busy flag of the goods selection of dialog 0x1B (0xA18154): set while S4R_RefreshGoodsSelection runs */

} /* namespace */

/* 0x54D570 (cdecl, slot index and blank flag byte; ret 0): the signed byte02 and byte03 of the vehicle entry VehicleBarSlots()[index] */
void CC_CDECL S4R_SetBarEntryLabels(int32_t index, bool blank)
{
    int32_t boards = 0;
    int32_t ironbars = 0;
    if (!blank) {
        const CAddVehicleBarInfo::Entry &entry = CAddVehicleBarInfo::Instance().entries[VehicleBarSlots()[index]];
        boards = static_cast<int8_t>(entry.boards);
        ironbars = static_cast<int8_t>(entry.ironbars);
    }
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    FormatUnsigned(buf, static_cast<uint32_t>(boards));
    gui->SetText(0x33, 0x102, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(ironbars));
    gui->SetText(0x33, 0x103, buf);
}

/* 0x54D600 (cdecl, control and value; ret 0): dialog 0x33 */
void CC_CDECL S4R_SetBarCountText(int32_t ctrl, int32_t value)
{
    SetValueTextOn(0x33, ctrl, value);
}

/* 0x54D6A0 (cdecl, no arguments; ret 0): the vehicle bar labels. Mode 0 (kinds 4 and 5, with 0 for the others); mode 1 (kinds 1, 2 and 3) */
void CC_CDECL S4R_RefreshVehicleBarLabels(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;
    CAddVehicleBarInfo &bar = CAddVehicleBarInfo::Instance();
    int32_t *const slots = VehicleBarSlots();
    if (::GuiRefreshDialogs::VehicleBarMode() == 0) {
        slots[1] = 0;
        for (int32_t i = 0; i < 3; ++i) {
            const int32_t kind = static_cast<int8_t>(bar.entries[i].kind);
            const int32_t count = static_cast<int8_t>(bar.entries[i].count);
            if (kind == 4) {
                S4R_SetBarCountText(0xF3, count);
                slots[1] = i;
            } else if (kind == 5) {
                S4R_SetBarCountText(0xFB, count);
                slots[2] = i;
            } else {
                S4R_SetBarCountText(0xFC, 0);
            }
        }
    } else {
        for (int32_t i = 0; i < 3; ++i) {
            const int32_t kind = static_cast<int8_t>(bar.entries[i].kind);
            const int32_t count = static_cast<int8_t>(bar.entries[i].count);
            if (kind == 1) {
                S4R_SetBarCountText(0xF3, count);
                slots[0] = i;
            } else if (kind == 2) {
                S4R_SetBarCountText(0xFC, count);
                slots[2] = i;
            } else if (kind == 3) {
                S4R_SetBarCountText(0xFB, count);
                slots[1] = i;
            }
        }
    }
}

/* a row of two values on one dialog: value1 as "%u" on ctrl1; value2 as "+%u" on ctrl2, and ctrl2 is visible when value2 is above 0.
   The bodies of 0x54DFF0 (dialog 0x34), 0x554890 (9), 0x557BD0 (0xA), 0x555C10 (0xB), 0x55A420 (0xC) and 0x5590C0 (0xD) are this one. */
static void SetRowValueTextsOn(int32_t dialog, int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    FormatUnsigned(buf, static_cast<uint32_t>(value1));
    gui->SetText(dialog, ctrl1, buf);
    winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(value2));
    gui->SetText(dialog, ctrl2, buf);
    gui->SetControlVisibility(dialog, ctrl2, value2 > 0);
}

/* 0x54DFF0 (cdecl, value1, value2, ctrl1, ctrl2; ret 0): dialog 0x34 */
void CC_CDECL S4R_SetRowValueTexts(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(0x34, value1, value2, ctrl1, ctrl2);
}

/* 0x554890 (cdecl, four arguments as S4R_SetRowValueTexts; ret 0): dialog 9 */
void CC_CDECL S4R_SetRowValueTextsDialog9(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(9, value1, value2, ctrl1, ctrl2);
}

/* 0x557BD0 (cdecl, four arguments; ret 0): dialog 0xA */
void CC_CDECL S4R_SetRowValueTextsDialog10(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(0xA, value1, value2, ctrl1, ctrl2);
}

/* 0x555C10 (cdecl, four arguments; ret 0): dialog 0xB */
void CC_CDECL S4R_SetRowValueTextsDialog11(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(0xB, value1, value2, ctrl1, ctrl2);
}

/* 0x55A420 (cdecl, four arguments; ret 0): dialog 0xC */
void CC_CDECL S4R_SetRowValueTextsDialog12(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(0xC, value1, value2, ctrl1, ctrl2);
}

/* 0x5590C0 (cdecl, four arguments; ret 0): dialog 0xD */
void CC_CDECL S4R_SetRowValueTextsDialog13(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(0xD, value1, value2, ctrl1, ctrl2);
}

namespace {

/* the ten records of 16 bytes at 0x793FB4 read by the row refreshes below: key, value1, value2 and one unused dword */
const uint32_t kRowRecordBase = EXE_ADDRESS(0x00793FB4);
constexpr uint32_t kRowRecordStride = 0x10;
constexpr uint32_t kRowRecordCount = 10;

/* the byte at an address of the original's data (the busy flags of the row refreshes, 0xA1820C and up) */
uint8_t &ByteAt(uintptr_t address)
{
    return GAME_VAR(uint8_t, address);
}

/* the dword at an address of the original's data (the row records at 0x793FB4 and up) */
int32_t &Int32At(uintptr_t address)
{
    return GAME_VAR(int32_t, address);
}

/* the row refresh of a dialog. Its select flag is the byte 0x793FB1 being 0. Each record whose key is in the table (key, control 1,
   control 2) is shown by setRow with the record's value1 and value2; other keys are skipped. The busy flag at busyFlagAddress is set
   while the refresh runs and cleared after it. */
template <size_t N>
void RefreshRowRecords(int32_t dialog, int32_t selectCtrl, uintptr_t busyFlagAddress, const int32_t (&table)[N][3],
                       void (CC_CDECL *setRow)(int32_t, int32_t, int32_t, int32_t))
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ByteAt(busyFlagAddress) = 1;
    gui->SelectControl(dialog, selectCtrl, ::GuiRefreshDialog11::Byte793FB1() == 0);
    for (uint32_t i = 0; i < kRowRecordCount; ++i) {
        const uint32_t record = kRowRecordBase + i * kRowRecordStride;
        const int32_t key = Int32At(record);
        for (size_t k = 0; k < N; ++k) {
            if (table[k][0] == key) {
                setRow(Int32At(record + 4), Int32At(record + 8), table[k][1], table[k][2]);
                break;
            }
        }
    }
    ByteAt(busyFlagAddress) = 0;
}

/* dialog 9: keys 1..4, 0xE and 0x28..0x2A (the others of 1..0x2A are skipped) */
const int32_t kDialog9Rows[8][3] = {
    {1, 0x17C, 0x185}, {2, 0x178, 0x184}, {3, 0x176, 0x183}, {4, 0x17A, 0x186},
    {0x0E, 0x192, 0x193}, {0x28, 0x182, 0x189}, {0x29, 0x180, 0x187}, {0x2A, 0x181, 0x188},
};

/* dialog 0xD: keys 0x17, 0x18, 0x1B, 0x1C and 0x2D..0x30 (the others of 0x17..0x30 are skipped) */
const int32_t kDialog13Rows[8][3] = {
    {0x17, 0x20F, 0x210}, {0x18, 0x1FE, 0x207}, {0x1B, 0x203, 0x209}, {0x1C, 0x202, 0x208},
    {0x2D, 0x20B, 0x20C}, {0x2E, 0x1FC, 0x206}, {0x2F, 0x1FA, 0x205}, {0x30, 0x204, 0x20A},
};

/* dialog 0xC: keys 0xD, 0x1F..0x22, 0x2B and 0x2C (the others of 0xD..0x2C are skipped) */
const int32_t kDialog12Rows[7][3] = {
    {0x0D, 0x21E, 0x226}, {0x1F, 0x225, 0x229}, {0x20, 0x22A, 0x22B}, {0x21, 0x220, 0x227},
    {0x22, 0x222, 0x228}, {0x2B, 0x22F, 0x230}, {0x2C, 0x231, 0x232},
};

} /* namespace */

/* 0x554920 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the row records of dialog 9
   (select control 0x18A, busy flag 0xA1820C) go to S4R_SetRowValueTextsDialog9. */
void CC_CDECL S4R_RefreshDialog9Rows(void)
{
    RefreshRowRecords(9, 0x18A, EXE_ADDRESS(0x00A1820C), kDialog9Rows, S4R_SetRowValueTextsDialog9);
}

/* 0x557C60 (cdecl, no arguments; ret 0): the row records of dialog 0xA (select control 0x1EF, busy flag 0xA18214) go to
   S4R_SetRowValueTextsDialog10. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog10Rows(void)
{
    /* dialog 0xA: keys 0xF..0x16 and 0x19 (0x17 and 0x18 are skipped). The key 0x19 controls are 0xB56 and 0xB57 in 2.50.1516 and
       one less in 2.50.1508. */
    const int32_t rows[9][3] = {
        {0x0F, 0x1DD, 0x1E7}, {0x10, 0x1DB, 0x1E6}, {0x11, 0x1DF, 0x1E8}, {0x12, 0x1F0, 0x1F1}, {0x13, 0x1E3, 0x1E9},
        {0x14, 0x1E5, 0x1EB}, {0x15, 0x1E4, 0x1EA}, {0x16, 0x1ED, 0x1EE},
        {0x19, engine::ForBuild(0xB56, 0xB55), engine::ForBuild(0xB57, 0xB56)},
    };
    RefreshRowRecords(0xA, 0x1EF, EXE_ADDRESS(0x00A18214), rows, S4R_SetRowValueTextsDialog10);
}

/* 0x559150 (cdecl, no arguments; ret 0): the row records of dialog 0xD (select control 0x211, busy flag 0xA18218) go to
   S4R_SetRowValueTextsDialog13. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog13Rows(void)
{
    RefreshRowRecords(0xD, 0x211, EXE_ADDRESS(0x00A18218), kDialog13Rows, S4R_SetRowValueTextsDialog13);
}

/* 0x55A4B0 (cdecl, no arguments; ret 0): the row records of dialog 0xC (select control 0x233, busy flag 0xA1821C) go to
   S4R_SetRowValueTextsDialog12. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog12Rows(void)
{
    RefreshRowRecords(0xC, 0x233, EXE_ADDRESS(0x00A1821C), kDialog12Rows, S4R_SetRowValueTextsDialog12);
}

/* 0x5546D0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the text 0x370 goes to
   control 0x171 of dialog 0x23, and the text pointer at 0x7B4400 (or the empty string when it is NULL) to control 0x172. */
void CC_CDECL S4R_RefreshDialog23Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x23, 0x171, texts->GetText(0x370));
    const char *const extra = ::game::savegame::SaveGameWriter::Dialog23ExtraText();
    gui->SetText(0x23, 0x172, extra != nullptr ? extra : MsvcString_Nullstr);
}

/* 0x55EE80 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the labels of dialog 1 are
   reset: the text "0" (0x661570) on controls 0x26E..0x271, 0x276..0x279 and 0x27F, and "0%" (0x661778) on 0x27D and 0x27E. */
void CC_CDECL S4R_RefreshDialog1Zeros(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const char *const zero = game::GuiStrings::Zero();
    const char *const zeroPercent = ZeroPercentText();
    const int32_t zeroControls[8] = {0x26E, 0x26F, 0x270, 0x271, 0x276, 0x277, 0x278, 0x279};
    for (int32_t ctrl : zeroControls)
        gui->SetText(1, ctrl, zero);
    gui->SetText(1, 0x27D, zeroPercent);
    gui->SetText(1, 0x27E, zeroPercent);
    gui->SetText(1, 0x27F, zero);
}

/* 0x55E5C0 (cdecl, no arguments; ret 0): nothing outside a game (the pointer at 0xA32A04 is NULL). Otherwise, for the ten rows of the
   in-game save dialog 0x21 (controls 0x601D98 table: 915..924): when the save count is above 10 the controls 0x39D and 0x39E are enabled;
   row i shows the name of save (scroll + i) and is visible when i is below the count, else it is hidden. */
void CC_CDECL S4R_RefreshInGameSaveRows(void)
{
    if (game::CGameClock::Current() == nullptr)
        return;
    const int32_t count = game::states::menus::SaveListGlobals::Instance().count;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->EnableControl(0x21, 0x39D, count > 10);
    gui->EnableControl(0x21, 0x39E, count > 10);
    const int32_t *const rowControls = InGameSaveRowControls();
    for (int32_t i = 0; i < 10; ++i) {
        const int32_t ctrl = rowControls[i];
        if (i < game::states::menus::SaveListGlobals::Instance().count) {
            const game::states::menus::SaveEntry *const entry =
                game::states::menus::SaveListGlobals::Instance().list[game::savegame::LoadMenuGlobals::DialogScroll() + i];
            const char *const name = entry->name.ptr != nullptr ? entry->name.ptr : MsvcString_Nullstr;
            gui->SetText(0x21, ctrl, name);
            gui->SetControlVisibility(0x21, ctrl, true);
        } else {
            gui->SetControlVisibility(0x21, ctrl, false);
        }
    }
}

/* 0x565150 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the fourteen labels of
   dialog 0x24 are set in listing order: the text of the text id (CTextManager::GetText, vfunc 1) goes to the control. */
void CC_CDECL S4R_RefreshDialog36Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    struct TextLabel {
        int32_t textId;
        int32_t ctrl;
    };
    const TextLabel labels[14] = {
        {0x7CC, 0x480}, {0x36F, 0x481}, {0x36D, 0x482}, {0x36E, 0x483}, {0x381, 0x484},
        {0x383, 0x485}, {0x387, 0x499}, {0x382, 0x489}, {0x6BC, 0x48A}, {0x84C, 0x48B},
        {0x384, 0x486}, {0x6BC, 0x487}, {0x84C, 0x488}, {0x380, 0x48C},
    };
    for (const TextLabel &label : labels) {
        const char *const text = texts->GetText(label.textId);
        engine::IGuiEngine::Current()->SetText(0x24, label.ctrl, text);
    }
}

/* 0x54E080 (cdecl, entry index and blank flag byte; ret 0): the flag bytes +0xC, +0xD and +0xE of the eye catcher entry, on dialog 0x34 */
void CC_CDECL S4R_SetEyeCatcherFlagTexts(int32_t index, bool blank)
{
    int32_t firstDisplayedValue = 0;
    int32_t secondDisplayedValue = 0;
    int32_t thirdDisplayedValue = 0;
    if (!blank) {
        const CEyeCatcherBarInfo::Entry &entry = CEyeCatcherBarInfo::Instance().entries[index];
        firstDisplayedValue = static_cast<int8_t>(entry.firstDisplayedValue);
        secondDisplayedValue = static_cast<int8_t>(entry.secondDisplayedValue);
        thirdDisplayedValue = static_cast<int8_t>(entry.thirdDisplayedValue);
    }
    char buf[0x100];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    FormatUnsigned(buf, static_cast<uint32_t>(firstDisplayedValue));
    gui->SetText(0x34, 0x2BE, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(secondDisplayedValue));
    gui->SetText(0x34, 0x2BF, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(thirdDisplayedValue));
    gui->SetText(0x34, 0x2C0, buf);
}

/* 0x54E140 (cdecl, no arguments; ret 0): the twelve eye catcher entries (value1, value2, id) go to S4R_SetRowValueTexts by id */
void CC_CDECL S4R_RefreshEyeCatcherTexts(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;
    CEyeCatcherBarInfo &bar = CEyeCatcherBarInfo::Instance();
    for (int32_t i = 0; i < 12; ++i) {
        const CEyeCatcherBarInfo::Entry &entry = bar.entries[i];
        const uint32_t k = entry.id - 0x40;
        if (k < 12)
            S4R_SetRowValueTexts(static_cast<int32_t>(entry.finishedCount), static_cast<int32_t>(entry.underConstructionCount),
                                 kEyeCatcherControls[k][0], kEyeCatcherControls[k][1]);
    }
}

/* 0x54F440 (cdecl, no arguments; ret 0): dialog 0x35, the rows of the current key (0xA17E50) */
void CC_CDECL S4R_RefreshDialog35Rows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int32_t *const hiddenA = Dialog35HiddenA();
    const int32_t *const hiddenB = Dialog35HiddenB();
    for (int32_t i = 0; i < 9; ++i) {
        gui->SetControlVisibility(0x35, hiddenA[i], false);
        gui->SetControlVisibility(0x35, hiddenB[i], false);
    }
    const int32_t key = ::GuiRefreshDialogs::Dialog35Key();
    int32_t *const rows = Dialog35Rows();
    int32_t *const art = Dialog35Art();
    for (int32_t i = 0; i < kDialog35Rows; ++i) {
        int32_t *const row = rows + 4 * i;
        int32_t *const a = art + 5 * i;
        if (row[0] != key)
            continue;
        gui->SetText(0x35, row[1], engine::IGuiEngine::EmptyText());
        gui->SetControlVisibility(0x35, row[1], true);
        gui->SetControlVisibility(0x35, row[2], true);
        gui->SetImages(0x35, row[2], a[0], a[1]);
        gui->SetTooltipID(0x35, row[2], a[2], a[3]);
    }
}

/* 0x54F510 (cdecl, no arguments; ret 0): dialog 0x35, the count of each of the 42 rows (key, ctrlA, ctrlB, value at +0xC). The
   count byte of row r is at 0x793F41 + r (the original's index runs from 1). A nonzero count stores its value in the row and clears
   the flag byte of the key (0xA17E28 + 8 * key, set to 1 first); on the current key (0xA17E50) it shows the text (0 and less "0",
   100 and more "E", else the number) on ctrlA and makes it visible, and a zero count hides ctrlA. Then the flags of keys 0..3 show
   the controls 0x332..0x335 (visible when the flag is 0). */
void CC_CDECL S4R_RefreshDialog35Counts(void)
{
    for (int32_t k = 0; k < 4; ++k)
        Dialog35KeyFlag(k) = 1;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    int32_t *const rows = Dialog35Rows();
    for (int32_t r = 0; r < kDialog35Rows; ++r) {
        int32_t *const row = rows + 4 * r;
        const int8_t count = Dialog35Count(r);
        const bool nonZero = count != 0;
        if (nonZero) {
            Dialog35KeyFlag(row[0]) = 0;
            row[3] = count;
        }
        if (row[0] != ::GuiRefreshDialogs::Dialog35Key())
            continue;
        if (!nonZero) {
            gui->SetControlVisibility(0x35, row[1], false);
            continue;
        }
        char buf[0x100];
        const char *text;
        if (row[3] <= 0) {
            text = game::GuiStrings::Zero();
        } else if (row[3] >= 100) {
            text = game::GuiStrings::CountOverflow();
        } else {
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), row[3]);
            text = buf;
        }
        gui->SetText(0x35, row[1], text);
        gui->SetControlVisibility(0x35, row[1], true);
    }
    for (int32_t k = 0; k < 4; ++k)
        gui->SetControlVisibility(0x35, 0x332 + k, Dialog35KeyFlag(k) == 0);
}

/* 0x54FBB0 (cdecl, the ctrlB value; ret 0): the 1-based row of the current key with that ctrlB, 0 when none */
void CC_CDECL S4R_SelectDialog35Row(int32_t value)
{
    const int32_t key = ::GuiRefreshDialogs::Dialog35Key();
    const int32_t *const rows = Dialog35Rows();
    int32_t selected = 0;
    for (int32_t i = 0; i < kDialog35Rows; ++i) {
        const int32_t *const row = rows + 4 * i;
        if (row[0] == key && row[2] == value) {
            selected = i + 1;
            break;
        }
    }
    ::GuiRefreshDialogs::Dialog35SelectedRow() = selected;
}

/* 0x550510 (cdecl, no arguments; ret 0): dialog 0x36, the rows of the key 0xA18130 whose ctrlB is not -1 */
void CC_CDECL S4R_RefreshDialog36Rows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    const int32_t *const hiddenA = Dialog36HiddenA();
    const int32_t *const hiddenB = Dialog36HiddenB();
    for (int32_t i = 0; i < 9; ++i) {
        gui->SetControlVisibility(0x36, hiddenA[i], false);
        gui->SetControlVisibility(0x36, hiddenB[i], false);
    }
    const int32_t key = ::GuiRefreshDialog36Flags::Dialog36Key();
    int32_t *const rows = Dialog36Rows();
    int32_t *const art = Dialog36Art();
    for (int32_t i = 0; i < kDialog36Rows; ++i) {
        int32_t *const row = rows + 4 * i;
        int32_t *const a = art + 5 * i;
        if (row[0] != key || row[2] == -1)
            continue;
        gui->SetControlVisibility(0x36, row[1], true);
        gui->SetControlVisibility(0x36, row[2], true);
        gui->SetImages(0x36, row[2], a[0], a[1]);
        gui->SetTooltipID(0x36, row[2], a[2], a[3]);
    }
}

/* 0x550A60 (cdecl, one argument: the ctrlB value; plain ret): scans the 16-byte records from 0xA17E88 up to 0xA18130 (counter 1 at
   0xA17E88): the record whose first dword is the current key (0xA18130) and whose dword at +8 is the argument is found. Then a
   CEvn_Logic 0x1D3 with wParam = the counter (the 1-based record index, the row of dialog 0x36) and lParam 0 goes to the event engine,
   and the GUI sound 2 plays. Nothing when no record matches. The record layout is a guess from the scan (see the 0x36 rows at 0xA17E78). */
void CC_CDECL S4R_PostDialog36RowEvent(int32_t value)
{
    const int32_t key = ::GuiRefreshDialog36Flags::Dialog36Key();
    const uintptr_t end = reinterpret_cast<uintptr_t>(&::GuiRefreshDialog36Flags::Dialog36Key());
    unsigned index = 1;
    for (uintptr_t at = Dialog36ScanStart(); at < end; at += 0x10, ++index) {
        const int32_t *const words = reinterpret_cast<const int32_t *>(at);
        if (words[-2] != key || words[0] != value)
            continue;
        engine::CEvn_Logic ev(0x1D3, index, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
        S4R_GuiSound(2);
        return;
    }
}

/* 0x551290 (cdecl, no arguments; ret 0): dialog 0x37, nothing when the GUI engine does not exist */
void CC_CDECL S4R_RefreshDialog37Images(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    const int32_t *const ctrls = Dialog37Controls();
    const int32_t *const state = Dialog37States();
    for (int32_t i = 0; i < 9; ++i) {
        switch (state[i]) {
        case 0:
            gui->SetControlVisibility(0x37, ctrls[i], false);
            break;
        case 1:
            gui->SetControlVisibility(0x37, ctrls[i], true);
            gui->SetImages(0x37, ctrls[i], 0x163, 0);
            break;
        case 2:
            gui->SetControlVisibility(0x37, ctrls[i], true);
            gui->SetImages(0x37, ctrls[i], 0x162, 0);
            break;
        case 3:
        case 4:
            gui->SetControlVisibility(0x37, ctrls[i], true);
            gui->SetImages(0x37, ctrls[i], 0x164, 0);
            break;
        default:
            break;
        }
    }
}

/* 0x552ED0 (cdecl, no arguments; ret 0): the four sliders of dialog 0x2E; the values are kept in 0xA18144..0xA18150 */
void CC_CDECL S4R_RefreshDialog2ESliders(void)
{
    static const int32_t kSliders[4] = {0x6F7, 0x6F8, 0x6F9, 0x6FB};
    static const int32_t kTexts[4] = {0x6FF, 0x700, 0x701, 0x702};
    int32_t *const stored = Dialog2ESliderValues();
    char buf[0x100];
    for (int32_t k = 0; k < 4; ++k) {
        engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
        int32_t value = gui->GetSliderPosition(0x2E, kSliders[k]);
        if (value < 0)
            value = 0;
        stored[k] = value;
        winapi::user32::wsprintfA(buf, UnsignedPercentFormat(), static_cast<uint32_t>(value));
        gui->SetText(0x2E, kTexts[k], buf);
    }
}

/* 0x552FF0 (cdecl, control and value; ret 0): dialog 0x2E */
void CC_CDECL S4R_SetValueTextDialog2E(int32_t ctrl, int32_t value)
{
    SetValueTextOn(0x2E, ctrl, value);
}

/* 0x553FA0 (cdecl, no arguments; ret 0): the goods selection of dialog 0x1B; the busy flag 0xA18154 is set while it runs */
void CC_CDECL S4R_RefreshGoodsSelection(void)
{
    ::GuiRefreshDialogs::GoodsBusyFlag() = 1;
    CGoodsStatisticInfo &info = CGoodsStatisticInfo::Instance();
    const uint8_t flag = info.bytes08[0];
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SelectControl(0x1B, 0x143, flag == 0);
    /* 43 pairs (key, value) from +0xC of the record: the bytes08 array starts at +8 */
    const int32_t *const pairs = reinterpret_cast<const int32_t *>(&info.bytes08[4]);
    const int32_t *const controlOfKey = GoodsControlOfKey();
    char buf[0x100];
    for (int32_t k = 0; k < 43; ++k) {
        const int32_t key = pairs[2 * k];
        const int32_t value = pairs[2 * k + 1];
        FormatUnsigned(buf, static_cast<uint32_t>(value));
        gui->SetText(0x1B, controlOfKey[key], buf);
    }
    ::GuiRefreshDialogs::GoodsBusyFlag() = 0;
}

/* 0x554030 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C); otherwise the control id table */
void CC_CDECL S4R_InitGoodsControlTable(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    int32_t *const table = GoodsControlOfKey();
    table[22] = 0x125; /* 0x00A181B0 */
    table[7] = 0x126; /* 0x00A18174 */
    table[32] = 0x127; /* 0x00A181D8 */
    table[10] = 0x128; /* 0x00A18180 */
    table[21] = 0x129; /* 0x00A181AC */
    table[20] = 0x12A; /* 0x00A181A8 */
    table[15] = 0x12B; /* 0x00A18194 */
    table[14] = 0x12C; /* 0x00A18190 */
    table[4] = 0x12D; /* 0x00A18168 */
    table[18] = 0x12E; /* 0x00A181A0 */
    table[25] = 0x12F; /* 0x00A181BC */
    table[27] = 0x130; /* 0x00A181C4 */
    table[29] = 0x131; /* 0x00A181CC */
    table[31] = 0x132; /* 0x00A181D4 */
    table[28] = 0x133; /* 0x00A181C8 */
    table[2] = 0x134; /* 0x00A18160 */
    table[3] = 0x135; /* 0x00A18164 */
    table[5] = engine::ForBuild(0xB4D, 0xB4C); /* 0x00A1816C */
    table[34] = 0x136; /* 0x00A181E0 */
    table[8] = 0x137; /* 0x00A18178 */
    table[6] = 0x138; /* 0x00A18170 */
    table[17] = 0x139; /* 0x00A1819C */
    table[33] = 0x13A; /* 0x00A181DC */
    table[1] = 0x13B; /* 0x00A1815C */
    table[9] = 0x13C; /* 0x00A1817C */
    table[11] = 0x13D; /* 0x00A18184 */
    table[12] = 0x13E; /* 0x00A18188 */
    table[16] = 0x13F; /* 0x00A18198 */
    table[19] = engine::ForBuild(0xB4E, 0xB4D); /* 0x00A181A4 */
    table[23] = engine::ForBuild(0xB4F, 0xB4E); /* 0x00A181B4 */
    table[24] = 0x140; /* 0x00A181B8 */
    table[35] = 0x141; /* 0x00A181E4 */
    table[36] = 0x142; /* 0x00A181E8 */
    table[37] = 0x7EC; /* 0x00A181EC */
    table[13] = 0x145; /* 0x00A1818C */
    table[26] = 0x147; /* 0x00A181C0 */
    table[30] = 0x7EE; /* 0x00A181D0 */
    table[39] = 0x7F0; /* 0x00A181F4 */
    table[40] = engine::ForBuild(0xB33, 0xB32); /* 0x00A181F8 */
    table[38] = engine::ForBuild(0xB37, 0xB36); /* 0x00A181F0 */
    table[41] = engine::ForBuild(0xB38, 0xB37); /* 0x00A181FC */
    table[42] = engine::ForBuild(0xB39, 0xB38); /* 0x00A18200 */
}
