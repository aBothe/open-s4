/* game/GuiRefreshRaceRows.cpp - GUI refresh of dialog 0x10 (see GuiRefreshRaceRows.hpp). Free functions: no class is known as their owner.
   The busy flag 0xA094DC, the race index 0xA094E0, the header bytes at 0x794258..0x79425F, the row pairs at 0x794264 and the control pairs at
   0x5FA3E4 are not named by other code; they are read as the original reads them. */
#include "game/info/CMilitaryBuildingInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshRaceRows.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using game::racerows::RaceIndex;
using game::racerows::RowsBusyFlag;

namespace {

/* the dialog of the controls */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog10;

/* the controls of the header */
constexpr int32_t kRaceImageCtrl = 0x3D0;
constexpr int32_t kTypeTextCtrl = 0x3CD;
constexpr int32_t kCountTextCtrl = 0x3CE;
constexpr int32_t kPlusCountCtrl = 0x3CF;
constexpr int32_t kSelectCtrl = ControlWord(GuiButton::StorageStopProduction);

/* the images of the two special row kinds (0xFE and 0xFF) */
constexpr int32_t kImageSpecialFE = 0x9E;
constexpr int32_t kImageSpecialFF = 0x9F;

/* the row kinds: 0xFE and 0xFF are special; a kind above 0 with the value kKindFirstBlock + j (j = 0..15) picks a block of the race
   record (kBlockOfKind); the other kinds (signed 0 or below, and 1..0x1C, 0x2D and above) hide or show the controls as the original does */
constexpr uint8_t kKindSpecialFE = 0xFE;
constexpr uint8_t kKindSpecialFF = 0xFF;
constexpr int32_t kKindFirstBlock = 0x1D;
constexpr int32_t kKindBlockCount = 16;

/* the blocks of a race record for the kinds 0x1D..0x2C; kNoBlock: the kind only sets the slider and shows both controls */
constexpr int32_t kNoBlock = -1;
const int32_t kBlockOfKind[kKindBlockCount] = {
    0x00, 0x14, 0x28, 0x3C, 0x50, 0x64, kNoBlock, kNoBlock, kNoBlock, 0x78, 0x8C, 0xA0, 0x78, 0x8C, 0xA0, 0xB4,
};

/* the row pairs: 20 pairs of (kind byte, signed argument byte) at 0x794264; rows 0..9 are the left column and rows 10..19 the right one */
/* row 0..9 is garrisonB, row 10..19 is garrisonA */
const ::game::info::TypeValuePair &RowPair(int32_t row)
{
    ::game::info::CMilitaryBuildingInfo &info = ::game::info::CMilitaryBuildingInfo::Instance();
    return row < 10 ? info.garrisonB[row] : info.garrisonA[row - 10];
}
constexpr int32_t kRightColumnFirstRow = 10;
constexpr int32_t kRowsPerColumn = 10;

/* 0x5FA3E4: the control pairs (A, B) of the rows 0..19, generated; rows 0..9 and 10..19 are the loops of S4R_RefreshRaceRows */
const int32_t kRowControlPairs[40] = {
    0x03E9, 0x03D3, 0x03EA, 0x03D4, 0x03EB, 0x03D5, 0x03EC, 0x03D6,
    0x03ED, 0x03D7, 0x03EE, 0x03D8, 0x03EF, 0x03D9, 0x03F0, 0x03DA,
    0x03F1, 0x03DB, 0x03F2, 0x03DC, 0x03F3, 0x03DD, 0x03F4, 0x03DE,
    0x03F5, 0x03DF, 0x03F6, 0x03E0, 0x03F7, 0x03E1, 0x03F8, 0x03E2,
    0x03F9, 0x03E3, 0x03FA, 0x03E4, 0x03FB, 0x03E5, 0x03FC, 0x03E6,
};

/* the race records: one 200-byte record per race at 0x5FA000 (index 0xA094E0), ten blocks of 0x14 bytes: two image dwords and two tooltip
   dwords (the last dword of a block is not used here) */
constexpr int32_t kRaceRecords[250] = {
    640, 639, 1351, 1352, 631, 637, 652, 1353, 1354, 632,
    635, 636, 1355, 1356, 627, 644, 645, 1333, 1334, 628,
    643, 642, 1335, 1336, 629, 647, 641, 1337, 1338, 625,
    634, 648, 1341, 1342, 624, 653, 638, 1343, 1344, 618,
    651, 650, 1345, 1346, 626, 649, 646, 1349, 1350, 646,
    653, 654, 1351, 1352, 645, 651, 652, 1353, 1354, 648,
    668, 650, 1355, 1356, 644, 667, 649, 1333, 1334, 643,
    665, 666, 1335, 1336, 642, 663, 664, 1337, 1338, 640,
    659, 660, 1321, 1322, 633, 657, 658, 1323, 1324, 647,
    655, 656, 1325, 1326, 641, 661, 662, 1349, 1350, 647,
    653, 654, 1351, 1352, 646, 651, 652, 1353, 1354, 648,
    668, 650, 1355, 1356, 641, 667, 649, 1333, 1334, 640,
    665, 666, 1335, 1336, 645, 663, 664, 1337, 1338, 643,
    659, 660, 1327, 1328, 642, 657, 658, 1329, 1330, 633,
    655, 656, 1331, 1332, 644, 661, 662, 1349, 1350, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 737,
    739, 738, 1351, 1352, 740, 742, 741, 1353, 1354, 743,
    745, 744, 1355, 1356, 643, 645, 644, 1333, 1334, 646,
    648, 647, 1335, 1336, 649, 651, 650, 1337, 1338, 724,
    726, 725, 244, 245, 727, 729, 728, 246, 247, 730,
    732, 731, 248, 249, 688, 690, 689, 1349, 1350, 1001,
};
constexpr uintptr_t kRaceRecordSize = 200;
constexpr int32_t kBlockImage = 0x00;
constexpr int32_t kBlockImage2 = 0x04;
constexpr int32_t kBlockText = 0x08;
constexpr int32_t kBlockText2 = 0x0C;

/* 0x660A44 = "+%u" (read-only data) */
const char *PlusUnsignedFormat() { return "+%u"; }

/* the header bytes: the type (signed), the count (signed), the signed "+" count, the select flag and the visibility flag */

/* the row pair of a row: the kind byte (unsigned, read as signed where the original uses movsx) and the signed argument byte */
uint8_t RowKind(int32_t row) { return RowPair(row).type; }
int32_t RowArg(int32_t row) { return static_cast<int8_t>(RowPair(row).value); }

/* the control pair of a row */
int32_t RowCtrlA(int32_t row) { return kRowControlPairs[2 * row]; }
int32_t RowCtrlB(int32_t row) { return kRowControlPairs[2 * row + 1]; }

/* a dword of a block of the race record: field is one of kBlockImage .. kBlockText2 */
int32_t RaceBlockValue(int32_t race, int32_t block, int32_t field)
{
    return kRaceRecords[(kRaceRecordSize * static_cast<uintptr_t>(race) + static_cast<uintptr_t>(block + field)) / 4];
}

/* one row of the original's loop (rows 0..9 left, 10..19 right). A special kind (0xFE, 0xFF) sets the image of control A to its special
   image, the slider of control B to the argument, shows A and hides B. Other kinds of 0 or below hide both controls. Kinds 0x1D..0x2C
   with a block also set the images and the tooltip of control A from the race record. Every other positive kind sets the slider and
   shows both controls. */
void RefreshRow(engine::IGuiEngine *gui, int32_t row)
{
    const int32_t ctrlA = RowCtrlA(row);
    const int32_t ctrlB = RowCtrlB(row);
    const uint8_t kind = RowKind(row);
    const int32_t arg = RowArg(row);

    if (kind == kKindSpecialFE || kind == kKindSpecialFF) {
        gui->SetImages(kDialog, ctrlA, kind == kKindSpecialFE ? kImageSpecialFE : kImageSpecialFF, 0);
        gui->SetSliderPosition(kDialog, ctrlB, arg);
        gui->SetControlVisibility(kDialog, ctrlA, true);
        gui->SetControlVisibility(kDialog, ctrlB, false);
        return;
    }

    const int32_t signedKind = static_cast<int8_t>(kind);
    if (signedKind <= 0) {
        gui->SetControlVisibility(kDialog, ctrlA, false);
        gui->SetControlVisibility(kDialog, ctrlB, false);
        return;
    }

    const int32_t j = signedKind - kKindFirstBlock;
    if (j >= 0 && j < kKindBlockCount && kBlockOfKind[j] != kNoBlock) {
        const int32_t race = RaceIndex();
        const int32_t block = kBlockOfKind[j];
        gui->SetImages(kDialog, ctrlA, RaceBlockValue(race, block, kBlockImage), RaceBlockValue(race, block, kBlockImage2));
        gui->SetTooltipID(kDialog, ctrlA, RaceBlockValue(race, block, kBlockText), RaceBlockValue(race, block, kBlockText2));
    }
    gui->SetSliderPosition(kDialog, ctrlB, arg);
    gui->SetControlVisibility(kDialog, ctrlA, true);
    gui->SetControlVisibility(kDialog, ctrlB, true);
}

} /* namespace */

/* 0x528AC0 (cdecl, no arguments; ret 0): see GuiRefreshRaceRows.hpp. The GUI object is read once; the original reads it before each call,
   and nothing in between changes it. The original's eax at the return is not read by the caller (CallRefresh of the panel dispatcher). */
void CC_CDECL S4R_RefreshRaceRows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    RowsBusyFlag() = 1;

    const int32_t race = RaceIndex();
    const int32_t type = static_cast<int8_t>(::game::roles::buildings::CMilitaryBuildingRole::StatTypeLow());
    gui->SetImages(kDialog, kRaceImageCtrl, game::GuiKindImages::StatisticImage(race, type, 0), 0);
    gui->SetText(kDialog, kTypeTextCtrl, game::GuiKindImages::TypeText(race, type));

    char buf[0x100];
    const int32_t count = static_cast<int8_t>(::game::roles::buildings::CMilitaryBuildingRole::StatCount1());
    util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count));
    gui->SetText(kDialog, kCountTextCtrl, buf);

    const int32_t plus = static_cast<int8_t>(::game::roles::buildings::CMilitaryBuildingRole::StatCount0());
    if (plus > 0) {
        util::FormatText(buf, PlusUnsignedFormat(), static_cast<uint32_t>(plus));
        gui->SetText(kDialog, kPlusCountCtrl, buf);
        gui->SetControlVisibility(kDialog, kPlusCountCtrl, true);
    } else {
        gui->SetControlVisibility(kDialog, kPlusCountCtrl, false);
    }

    gui->SelectControl(kDialog, kSelectCtrl, ::game::roles::buildings::CMilitaryBuildingRole::StatWorking() == 0);
    gui->SetControlVisibility(kDialog, kSelectCtrl, ::game::roles::buildings::CMilitaryBuildingRole::StatByteB() != 0);

    for (int32_t k = 0; k < kRowsPerColumn; ++k) {
        RefreshRow(gui, k);
        RefreshRow(gui, k + kRightColumnFirstRow);
    }

    RowsBusyFlag() = 0;
}
