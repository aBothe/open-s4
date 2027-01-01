/* game/GuiRefreshDialogs.cpp - GUI refresh functions of the sidebar bars, the eye catcher bar, the goods statistic and the dialogs
   0x35, 0x36, 0x37 and 0x2E (see GuiRefreshDialogs.hpp). The record owners are game::info::CAddVehicleBarInfo (entries at +8, four bytes
   each: kind, count, byte02, byte03), CEyeCatcherBarInfo (entries of 16 bytes at +8: id, finishedCount, underConstructionCount, flags) and CGoodsStatisticInfo
   (+8 flag, pairs at +0xC). The dialog rows and art records are global tables of the original; their names are guesses from the use.
   The GUI engine is GuiEngine2 (IGuiEngine); the texts come from CTextManager (null: nothing for 0x554030). */
#include "game/BuildMenuDialog.hpp"
#include "game/InGameDialogState.hpp"
#include "game/info/SBuildingMenu.hpp"
#include "game/info/CPortGoodsOutBarInfo.hpp"
#include "game/info/CGroupSideBarInfo.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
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
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace BuildMenuDialog = game::BuildMenuDialog;

using game::info::CAddVehicleBarInfo;
using game::info::CEyeCatcherBarInfo;
using game::info::CGoodsStatisticInfo;

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x661578: the controls dialog 0x35 hides first, set A (i = 0..8 of the loop of nine) */
const int32_t kDialog35HiddenControlsA[9] = {
    0x032B, 0x032C, 0x032D, 0x032E, 0x032F, 0x0330, 0x0331, 0x0336,
    0x0337,
};
/* 0x66159C: the controls dialog 0x35 hides first, set B (i = 0..8) */
const int32_t kDialog35HiddenControlsB[9] = {
    0x033D, 0x033E, 0x033F, 0x0340, 0x0341, 0x0342, 0x0343, 0x0344,
    0x0345,
};
/* 0x661620: the controls dialog 0x36 hides first, set A (i = 0..8) */
const int32_t kDialog36HiddenControlsA[9] = {
    0x0356, 0x0357, 0x0358, 0x0359, 0x035A, 0x035B, 0x035C, 0x035D,
    0x035E,
};
/* 0x661644: the controls dialog 0x36 hides first, set B (i = 0..8) */
const int32_t kDialog36HiddenControlsB[9] = {
    0x0360, 0x0361, 0x0362, 0x0363, 0x0364, 0x0365, 0x0366, 0x0367,
    0x0368,
};
/* 0x601D98: the row controls of the in-game save dialog 0x21 (i = 0..9) */
const int32_t kInGameSaveRowControlIds[10] = {
    0x0393, 0x0394, 0x0395, 0x0396, 0x0397, 0x0398, 0x0399, 0x039A,
    0x039B, 0x039C,
};
/* 0x600BB0: the controls of dialog 0x37 (i = 0..8) */
const int32_t kDialog37ControlIds[9] = {
    0x0372, 0x0373, 0x0374, 0x0375, 0x0376, 0x0377, 0x0378, 0x0379,
    0x037A,
};
/* 0x600368: the art of dialog 0x35: five dwords per row (image, image2, tooltip, tooltip2, spare), 42 rows */
const int32_t kDialog35ArtRecords[210] = {
    0x01F0, 0x01F1, 0x064A, 0x064B, 0x019A, 0x01EE, 0x01EF, 0x064C,
    0x064D, 0x0199, 0x01EC, 0x01ED, 0x064E, 0x064F, 0x01B4, 0x0197,
    0x018A, 0x0650, 0x0651, 0x01B3, 0x01EA, 0x01EB, 0x0652, 0x0653,
    0x01B1, 0x01E8, 0x01E9, 0x0654, 0x0655, 0x01BD, 0x0192, 0x0184,
    0x067E, 0x067F, 0x01B0, 0x01E6, 0x01E7, 0x0656, 0x0657, 0x01AE,
    0x01E4, 0x01E5, 0x0658, 0x0659, 0x01A4, 0x01E0, 0x01E1, 0x065A,
    0x065B, 0x01AC, 0x01DE, 0x01DF, 0x0660, 0x0661, 0x01AB, 0x01DC,
    0x01DD, 0x0662, 0x0663, 0x01AA, 0x01DA, 0x01DB, 0x0664, 0x0665,
    0x01BC, 0x0182, 0x0183, 0x0668, 0x0669, 0x01A9, 0x01D8, 0x01D9,
    0x0666, 0x0667, 0x01A8, 0x01D6, 0x01D7, 0x066A, 0x066B, 0x01A7,
    0x01D4, 0x01D5, 0x0680, 0x0681, 0x01BB, 0x0190, 0x018D, 0x066C,
    0x066D, 0x01A6, 0x01D2, 0x01D3, 0x066E, 0x066F, 0x01B2, 0x01F2,
    0x01F3, 0x0672, 0x0673, 0x0198, 0x01D0, 0x01D1, 0x0670, 0x0671,
    0x01BA, 0x0193, 0x0189, 0x0674, 0x0675, 0x019D, 0x01CE, 0x01CF,
    0x0676, 0x0677, 0x01A5, 0x01CC, 0x01CD, 0x0678, 0x0679, 0x01B9,
    0x0191, 0x0185, 0x067A, 0x067B, 0x01A3, 0x01CA, 0x01CB, 0x067C,
    0x067D, 0x01B8, 0x018F, 0x018C, 0x065E, 0x065F, 0x01B7, 0x0195,
    0x0187, 0x0682, 0x0683, 0x01B6, 0x018E, 0x0186, 0x0684, 0x0685,
    0x01A2, 0x01C8, 0x01C9, 0x0686, 0x0687, 0x01B5, 0x0196, 0x0188,
    0x0688, 0x0689, 0x01AF, 0x0194, 0x018B, 0x068A, 0x068B, 0x01A1,
    0x01C6, 0x01C7, 0x068C, 0x068D, 0x019E, 0x01C4, 0x01C5, 0x068E,
    0x068F, 0x01A0, 0x01C2, 0x01C3, 0x0690, 0x0691, 0x019F, 0x01C0,
    0x01C1, 0x0692, 0x0693, 0x019C, 0x01BE, 0x01BF, 0x0694, 0x0695,
    0x0215, 0x0217, 0x0216, 0x010F, 0x0110, 0x021B, 0x021D, 0x021C,
    0x0112, 0x0113, 0x0218, 0x021A, 0x0219, 0x010D, 0x010E, 0x021E,
    0x0220, 0x021F, 0x0114, 0x0115, 0x0221, 0x0223, 0x0222, 0x0116,
    0x0117, 0x0001,
};
/* 0x600784: the art of dialog 0x36: five dwords per row, 43 rows */
const int32_t kDialog36ArtRecords[215] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x019B, 0x01F0, 0x01F1, 0x064A,
    0x064B, 0x019A, 0x01EE, 0x01EF, 0x064C, 0x064D, 0x0199, 0x01EC,
    0x01ED, 0x064E, 0x064F, 0x01B4, 0x0197, 0x018A, 0x0650, 0x0651,
    0x01B3, 0x01EA, 0x01EB, 0x0652, 0x0653, 0x01B1, 0x01E8, 0x01E9,
    0x0654, 0x0655, 0x01BD, 0x0192, 0x0184, 0x067E, 0x067F, 0x01B0,
    0x01E6, 0x01E7, 0x0656, 0x0657, 0x01AE, 0x01E4, 0x01E5, 0x0658,
    0x0659, 0x01A4, 0x01E0, 0x01E1, 0x065A, 0x065B, 0x01AC, 0x01DE,
    0x01DF, 0x0660, 0x0661, 0x01AB, 0x01DC, 0x01DD, 0x0662, 0x0663,
    0x01AA, 0x01DA, 0x01DB, 0x0664, 0x0665, 0x01BC, 0x0182, 0x0183,
    0x0668, 0x0669, 0x01A9, 0x01D8, 0x01D9, 0x0666, 0x0667, 0x01A8,
    0x01D6, 0x01D7, 0x066A, 0x066B, 0x01A7, 0x01D4, 0x01D5, 0x0680,
    0x0681, 0x01BB, 0x0190, 0x018D, 0x066C, 0x066D, 0x01A6, 0x01D2,
    0x01D3, 0x066E, 0x066F, 0x01B2, 0x01F2, 0x01F3, 0x0672, 0x0673,
    0x0198, 0x01D0, 0x01D1, 0x0670, 0x0671, 0x01BA, 0x0193, 0x0189,
    0x0674, 0x0675, 0x019D, 0x01CE, 0x01CF, 0x0676, 0x0677, 0x01A5,
    0x01CC, 0x01CD, 0x0678, 0x0679, 0x01B9, 0x0191, 0x0185, 0x067A,
    0x067B, 0x01A3, 0x01CA, 0x01CB, 0x067C, 0x067D, 0x01B8, 0x018F,
    0x018C, 0x065E, 0x065F, 0x01B7, 0x0195, 0x0187, 0x0682, 0x0683,
    0x01B6, 0x018E, 0x0186, 0x0684, 0x0685, 0x01A2, 0x01C8, 0x01C9,
    0x0686, 0x0687, 0x01B5, 0x0196, 0x0188, 0x0688, 0x0689, 0x01AF,
    0x0194, 0x018B, 0x068A, 0x068B, 0x01A1, 0x01C6, 0x01C7, 0x068C,
    0x068D, 0x019E, 0x01C4, 0x01C5, 0x068E, 0x068F, 0x01A0, 0x01C2,
    0x01C3, 0x0690, 0x0691, 0x019F, 0x01C0, 0x01C1, 0x0692, 0x0693,
    0x019C, 0x01BE, 0x01BF, 0x0694, 0x0695, 0x0215, 0x0217, 0x0216,
    0x010F, 0x0110, 0x021B, 0x021D, 0x021C, 0x0112, 0x0113, 0x0218,
    0x021A, 0x0219, 0x010D, 0x010E, 0x021E, 0x0220, 0x021F, 0x0114,
    0x0115, 0x0221, 0x0223, 0x0222, 0x0116, 0x0117, 0x0001,
};
// END GENERATED FROM S4_Main.exe

/* the slot table of the vehicle bar (0xA17B5C): slot[0] is the entry of kind 1 (or 3 in the other mode), slot[1] of kind 4 (or 3),
   slot[2] of kind 5 (or 2). The names are guesses; the three slots are written by S4R_RefreshVehicleBarLabels. */
int32_t *VehicleBarSlots() { return ::game::InGameDialogState::Instance().vehicleBarSlots; }

/* the mode byte of the vehicle bar (0xA17B70): zero selects the kinds 4 and 5, nonzero the kinds 1, 2 and 3 */

/* the dialog rows of 0x35 (0xA17B88, four dwords: key, ctrlA, ctrlB, spare) and the art of them (0x600368, five dwords: image, image2,
   tooltip, tooltip2, spare); 42 rows */
constexpr int kDialog35Rows = 42;
/* dialog 0x35: the current key, the flag byte of a key and the count byte of a row (read at 0x54F510) */
uint8_t &Dialog35KeyFlag(int32_t key) { return ::game::InGameDialogState::Instance().dialog35Categories[key].hidden; }
int8_t Dialog35Count(int32_t row) { return ::game::info::CPortGoodsOutBarInfo::Instance().counts[row]; }

/* the rows of dialog 0x35 from row 1 on */
::game::DialogGoodsRow *Dialog35Rows() { return &::game::InGameDialogState::Instance().dialog35Rows[1]; }
const int32_t *Dialog35Art() { return kDialog35ArtRecords; }

/* the dialog rows of 0x36 (0xA17E78, the same four dwords): 43 rows, and their art (0x600784) */
constexpr int kDialog36Rows = 43;
::game::DialogGoodsRow *Dialog36Rows() { return ::game::InGameDialogState::Instance().dialog36Rows; }
const int32_t *Dialog36Art() { return kDialog36ArtRecords; }

/* the goods control table (0xA18158): the control id of each goods key (dword per key, key 0 unused) */
int32_t *GoodsControlOfKey() { return ::game::InGameDialogState::Instance().goodsControlOfKey; }

/* 0x62CC14 = "%u", 0x660A44 = "+%u", 0x660A48 = "%u%%", 0x6829C4 = "" (the empty text), 0x661574 = "E" (100 and more), 0x661570 = "0" */
void FormatUnsigned(char *buf, uint32_t value) { winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), value); }

/* the value text of a control (the rule of 0x54D600 and 0x552FF0): 1..99 as a number, 100 and more as "E", 0 and less as "0"; the
   control is visible for values above 0 */
void SetValueTextOn(engine::GuiDialog dialog, int32_t ctrl, int32_t value)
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
/* the controls that S4R_RefreshDialog35Rows and S4R_RefreshDialog36Rows hide first: nine dwords each, read-only data */
const int32_t *Dialog35HiddenA() { return kDialog35HiddenControlsA; }
const int32_t *Dialog35HiddenB() { return kDialog35HiddenControlsB; }
const int32_t *Dialog36HiddenA() { return kDialog36HiddenControlsA; }
const int32_t *Dialog36HiddenB() { return kDialog36HiddenControlsB; }

/* the ten control ids of the rows of the in-game save dialog 0x21 (read-only data at 0x601D98) */
const int32_t *InGameSaveRowControls() { return kInGameSaveRowControlIds; }

/* the nine controls of dialog 0x37 (read-only data at 0x600BB0) and the state of each (nine dwords at 0x794B60; 0 hidden, 1 to 4 an image) */
const int32_t *Dialog37Controls() { return kDialog37ControlIds; }
const int32_t *Dialog37States() { return ::game::info::CGroupSideBarInfo::Instance().states; }

/* the four slider values of dialog 0x2E, kept by S4R_RefreshDialog2ESliders (dwords at 0xA18144) */
int32_t *Dialog2ESliderValues() { return ::game::InGameDialogState::Instance().dialog2ESliderValues; }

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
    gui->SetText(engine::GuiDialog::Dialog33, 0x102, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(ironbars));
    gui->SetText(engine::GuiDialog::Dialog33, 0x103, buf);
}

/* 0x54D600 (cdecl, control and value; ret 0): dialog 0x33 */
void CC_CDECL S4R_SetBarCountText(int32_t ctrl, int32_t value)
{
    SetValueTextOn(engine::GuiDialog::Dialog33, ctrl, value);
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
static void SetRowValueTextsOn(engine::GuiDialog dialog, int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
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
    SetRowValueTextsOn(engine::GuiDialog::Dialog34, value1, value2, ctrl1, ctrl2);
}

/* 0x554890 (cdecl, four arguments as S4R_SetRowValueTexts; ret 0): dialog 9 */
void CC_CDECL S4R_SetRowValueTextsDialog9(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(BuildMenuDialog::Basic, value1, value2, ctrl1, ctrl2);
}

/* 0x557BD0 (cdecl, four arguments; ret 0): dialog 0xA */
void CC_CDECL S4R_SetRowValueTextsDialog10(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(BuildMenuDialog::Metal, value1, value2, ctrl1, ctrl2);
}

/* 0x555C10 (cdecl, four arguments; ret 0): dialog 0xB */
void CC_CDECL S4R_SetRowValueTextsDialog11(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(BuildMenuDialog::Food, value1, value2, ctrl1, ctrl2);
}

/* 0x55A420 (cdecl, four arguments; ret 0): dialog 0xC */
void CC_CDECL S4R_SetRowValueTextsDialog12(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(BuildMenuDialog::Transport, value1, value2, ctrl1, ctrl2);
}

/* 0x5590C0 (cdecl, four arguments; ret 0): dialog 0xD */
void CC_CDECL S4R_SetRowValueTextsDialog13(int32_t value1, int32_t value2, int32_t ctrl1, int32_t ctrl2)
{
    SetRowValueTextsOn(BuildMenuDialog::Military, value1, value2, ctrl1, ctrl2);
}

namespace {

/* the ten records of 16 bytes at 0x793FB4 read by the row refreshes below: key, finished count, under-construction count and one unused dword */
constexpr uint32_t kRowRecordCount = 10;

/* the row refresh of a dialog. Its select flag is the byte 0x793FB1 being 0. Each record whose key is in the table (key, control 1,
   control 2) is shown by setRow with the record's two counts; other keys are skipped. The busy flag is set
   while the refresh runs and cleared after it. */
template <size_t N>
void RefreshRowRecords(engine::GuiDialog dialog, int32_t selectCtrl, uint8_t &busyFlag, const int32_t (&table)[N][3],
                       void (CC_CDECL *setRow)(int32_t, int32_t, int32_t, int32_t))
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    busyFlag = 1;
    gui->SelectControl(dialog, selectCtrl, ::GuiRefreshDialog11::Byte793FB1() == 0);
    for (uint32_t i = 0; i < kRowRecordCount; ++i) {
        const ::game::info::SBuildingMenu::Row &record = ::game::info::SBuildingMenu::Instance().rows[i];
        const int32_t key = static_cast<int32_t>(record.key);
        for (size_t k = 0; k < N; ++k) {
            if (table[k][0] == key) {
                setRow(static_cast<int32_t>(record.finishedCount), static_cast<int32_t>(record.underConstructionCount), table[k][1], table[k][2]);
                break;
            }
        }
    }
    busyFlag = 0;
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
    RefreshRowRecords(BuildMenuDialog::Basic, ControlWord(GuiButton::BuildBasicEcoSector), ::game::InGameDialogState::Instance().dialog9Busy, kDialog9Rows, S4R_SetRowValueTextsDialog9);
}

/* 0x557C60 (cdecl, no arguments; ret 0): the row records of dialog 0xA (select control 0x1EF, busy flag 0xA18214) go to
   S4R_SetRowValueTextsDialog10. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog10Rows(void)
{
    /* dialog 0xA: keys 0xF..0x16 and 0x19 (0x17 and 0x18 are skipped). */
    const int32_t rows[9][3] = {
        {0x0F, 0x1DD, 0x1E7}, {0x10, 0x1DB, 0x1E6}, {0x11, 0x1DF, 0x1E8}, {0x12, 0x1F0, 0x1F1}, {0x13, 0x1E3, 0x1E9},
        {0x14, 0x1E5, 0x1EB}, {0x15, 0x1E4, 0x1EA}, {0x16, 0x1ED, 0x1EE},
        {0x19, 0xB56, 0xB57},
    };
    RefreshRowRecords(BuildMenuDialog::Metal, ControlWord(GuiButton::BuildMetalEcoSector), ::game::InGameDialogState::Instance().dialog10Busy, rows, S4R_SetRowValueTextsDialog10);
}

/* 0x559150 (cdecl, no arguments; ret 0): the row records of dialog 0xD (select control 0x211, busy flag 0xA18218) go to
   S4R_SetRowValueTextsDialog13. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog13Rows(void)
{
    RefreshRowRecords(BuildMenuDialog::Military, ControlWord(GuiButton::BuildMilitaryEcoSector), ::game::InGameDialogState::Instance().dialog13Busy, kDialog13Rows, S4R_SetRowValueTextsDialog13);
}

/* 0x55A4B0 (cdecl, no arguments; ret 0): the row records of dialog 0xC (select control 0x233, busy flag 0xA1821C) go to
   S4R_SetRowValueTextsDialog12. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog12Rows(void)
{
    RefreshRowRecords(BuildMenuDialog::Transport, ControlWord(GuiButton::BuildTransportEcoSector), ::game::InGameDialogState::Instance().dialog12Busy, kDialog12Rows, S4R_SetRowValueTextsDialog12);
}

/* 0x5546D0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the text 0x370 goes to
   control 0x171 of dialog 0x23, and the text pointer at 0x7B4400 (or the empty string when it is NULL) to control 0x172. */
void CC_CDECL S4R_RefreshDialog23Texts(void)
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(engine::GuiDialog::Dialog23, 0x171, texts->GetText(0x370));
    const char *const extra = ::game::savegame::SaveGameWriter::Dialog23ExtraText();
    gui->SetText(engine::GuiDialog::Dialog23, 0x172, extra != nullptr ? extra : msvc6::MsvcString::Nullstr());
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
        gui->SetText(engine::GuiDialog::Dialog01, ctrl, zero);
    gui->SetText(engine::GuiDialog::Dialog01, 0x27D, zeroPercent);
    gui->SetText(engine::GuiDialog::Dialog01, 0x27E, zeroPercent);
    gui->SetText(engine::GuiDialog::Dialog01, 0x27F, zero);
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
    gui->EnableControl(engine::GuiDialog::Dialog21, 0x39D, count > 10);
    gui->EnableControl(engine::GuiDialog::Dialog21, 0x39E, count > 10);
    const int32_t *const rowControls = InGameSaveRowControls();
    for (int32_t i = 0; i < 10; ++i) {
        const int32_t ctrl = rowControls[i];
        if (i < game::states::menus::SaveListGlobals::Instance().count) {
            const game::states::menus::SaveEntry *const entry =
                game::states::menus::SaveListGlobals::Instance().list[game::savegame::LoadMenuGlobals::DialogScroll() + i];
            const char *const name = entry->name.CStr();
            gui->SetText(engine::GuiDialog::Dialog21, ctrl, name);
            gui->SetControlVisibility(engine::GuiDialog::Dialog21, ctrl, true);
        } else {
            gui->SetControlVisibility(engine::GuiDialog::Dialog21, ctrl, false);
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
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog24, label.ctrl, text);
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
    gui->SetText(engine::GuiDialog::Dialog34, 0x2BE, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(secondDisplayedValue));
    gui->SetText(engine::GuiDialog::Dialog34, 0x2BF, buf);
    FormatUnsigned(buf, static_cast<uint32_t>(thirdDisplayedValue));
    gui->SetText(engine::GuiDialog::Dialog34, 0x2C0, buf);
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
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, hiddenA[i], false);
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, hiddenB[i], false);
    }
    const int32_t key = ::GuiRefreshDialogs::Dialog35Key();
    ::game::DialogGoodsRow *const rows = Dialog35Rows();
    const int32_t *const art = Dialog35Art();
    for (int32_t i = 0; i < kDialog35Rows; ++i) {
        ::game::DialogGoodsRow &row = rows[i];
        const int32_t *const a = art + 5 * i;
        if (row.category != key)
            continue;
        gui->SetText(engine::GuiDialog::Dialog35, row.control, engine::IGuiEngine::EmptyText());
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, row.control, true);
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, row.secondControl, true);
        gui->SetImages(engine::GuiDialog::Dialog35, row.secondControl, a[0], a[1]);
        gui->SetTooltipID(engine::GuiDialog::Dialog35, row.secondControl, a[2], a[3]);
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
    ::game::DialogGoodsRow *const rows = Dialog35Rows();
    for (int32_t r = 0; r < kDialog35Rows; ++r) {
        ::game::DialogGoodsRow &row = rows[r];
        const int8_t count = Dialog35Count(r);
        const bool nonZero = count != 0;
        if (nonZero) {
            Dialog35KeyFlag(row.category) = 0;
            row.value = count;
        }
        if (row.category != ::GuiRefreshDialogs::Dialog35Key())
            continue;
        if (!nonZero) {
            gui->SetControlVisibility(engine::GuiDialog::Dialog35, row.control, false);
            continue;
        }
        char buf[0x100];
        const char *text;
        if (row.value <= 0) {
            text = game::GuiStrings::Zero();
        } else if (row.value >= 100) {
            text = game::GuiStrings::CountOverflow();
        } else {
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), row.value);
            text = buf;
        }
        gui->SetText(engine::GuiDialog::Dialog35, row.control, text);
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, row.control, true);
    }
    for (int32_t k = 0; k < 4; ++k)
        gui->SetControlVisibility(engine::GuiDialog::Dialog35, 0x332 + k, Dialog35KeyFlag(k) == 0);
}

/* 0x54FBB0 (cdecl, the ctrlB value; ret 0): the 1-based row of the current key with that ctrlB, 0 when none */
void CC_CDECL S4R_SelectDialog35Row(int32_t value)
{
    const int32_t key = ::GuiRefreshDialogs::Dialog35Key();
    const ::game::DialogGoodsRow *const rows = Dialog35Rows();
    int32_t selected = 0;
    for (int32_t i = 0; i < kDialog35Rows; ++i) {
        const ::game::DialogGoodsRow &row = rows[i];
        if (row.category == key && row.secondControl == value) {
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
        gui->SetControlVisibility(engine::GuiDialog::Dialog36, hiddenA[i], false);
        gui->SetControlVisibility(engine::GuiDialog::Dialog36, hiddenB[i], false);
    }
    const int32_t key = ::GuiRefreshDialog36Flags::Dialog36Key();
    ::game::DialogGoodsRow *const rows = Dialog36Rows();
    const int32_t *const art = Dialog36Art();
    for (int32_t i = 0; i < kDialog36Rows; ++i) {
        ::game::DialogGoodsRow &row = rows[i];
        const int32_t *const a = art + 5 * i;
        if (row.category != key || row.secondControl == -1)
            continue;
        gui->SetControlVisibility(engine::GuiDialog::Dialog36, row.control, true);
        gui->SetControlVisibility(engine::GuiDialog::Dialog36, row.secondControl, true);
        gui->SetImages(engine::GuiDialog::Dialog36, row.secondControl, a[0], a[1]);
        gui->SetTooltipID(engine::GuiDialog::Dialog36, row.secondControl, a[2], a[3]);
    }
}

/* 0x550A60 (cdecl, one argument: the ctrlB value; plain ret): scans the 16-byte records from 0xA17E88 up to 0xA18130 (counter 1 at
   0xA17E88): the record whose first dword is the current key (0xA18130) and whose dword at +8 is the argument is found. Then a
   CEvn_Logic 0x1D3 with wParam = the counter (the 1-based record index, the row of dialog 0x36) and lParam 0 goes to the event engine,
   and the GUI sound 2 plays. Nothing when no record matches. The record layout is a guess from the scan (see the 0x36 rows at 0xA17E78). */
void CC_CDECL S4R_PostDialog36RowEvent(int32_t value)
{
    const int32_t key = ::GuiRefreshDialog36Flags::Dialog36Key();
    /* the rows from row 1 on; the event carries the row's number */
    const ::game::DialogGoodsRow *const rows = Dialog36Rows();
    for (unsigned index = 1; index < kDialog36Rows; ++index) {
        if (rows[index].category != key || rows[index].secondControl != value)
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
            gui->SetControlVisibility(engine::GuiDialog::Dialog37, ctrls[i], false);
            break;
        case 1:
            gui->SetControlVisibility(engine::GuiDialog::Dialog37, ctrls[i], true);
            gui->SetImages(engine::GuiDialog::Dialog37, ctrls[i], 0x163, 0);
            break;
        case 2:
            gui->SetControlVisibility(engine::GuiDialog::Dialog37, ctrls[i], true);
            gui->SetImages(engine::GuiDialog::Dialog37, ctrls[i], 0x162, 0);
            break;
        case 3:
        case 4:
            gui->SetControlVisibility(engine::GuiDialog::Dialog37, ctrls[i], true);
            gui->SetImages(engine::GuiDialog::Dialog37, ctrls[i], 0x164, 0);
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
        int32_t value = gui->GetSliderPosition(engine::GuiDialog::Dialog2E, kSliders[k]);
        if (value < 0)
            value = 0;
        stored[k] = value;
        winapi::user32::wsprintfA(buf, UnsignedPercentFormat(), static_cast<uint32_t>(value));
        gui->SetText(engine::GuiDialog::Dialog2E, kTexts[k], buf);
    }
}

/* 0x552FF0 (cdecl, control and value; ret 0): dialog 0x2E */
void CC_CDECL S4R_SetValueTextDialog2E(int32_t ctrl, int32_t value)
{
    SetValueTextOn(engine::GuiDialog::Dialog2E, ctrl, value);
}

/* 0x553FA0 (cdecl, no arguments; ret 0): the goods selection of dialog 0x1B; the busy flag 0xA18154 is set while it runs */
void CC_CDECL S4R_RefreshGoodsSelection(void)
{
    ::GuiRefreshDialogs::GoodsBusyFlag() = 1;
    CGoodsStatisticInfo &info = CGoodsStatisticInfo::Instance();
    const uint8_t flag = info.flag08;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SelectControl(engine::GuiDialog::Dialog1B, ControlWord(GuiButton::GoodsMenuEcoSector), flag == 0);
    const int32_t *const controlOfKey = GoodsControlOfKey();
    char buf[0x100];
    for (int32_t k = 0; k < 43; ++k) {
        const int32_t key = info.pairs[k].key;
        const int32_t value = info.pairs[k].value;
        FormatUnsigned(buf, static_cast<uint32_t>(value));
        gui->SetText(engine::GuiDialog::Dialog1B, controlOfKey[key], buf);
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
    table[5] = 0xB4D; /* 0x00A1816C */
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
    table[19] = 0xB4E; /* 0x00A181A4 */
    table[23] = 0xB4F; /* 0x00A181B4 */
    table[24] = 0x140; /* 0x00A181B8 */
    table[35] = 0x141; /* 0x00A181E4 */
    table[36] = 0x142; /* 0x00A181E8 */
    table[37] = 0x7EC; /* 0x00A181EC */
    table[13] = 0x145; /* 0x00A1818C */
    table[26] = 0x147; /* 0x00A181C0 */
    table[30] = 0x7EE; /* 0x00A181D0 */
    table[39] = 0x7F0; /* 0x00A181F4 */
    table[40] = 0xB33; /* 0x00A181F8 */
    table[38] = 0xB37; /* 0x00A181F0 */
    table[41] = 0xB38; /* 0x00A181FC */
    table[42] = 0xB39; /* 0x00A18200 */
}
