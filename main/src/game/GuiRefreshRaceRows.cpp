/* game/GuiRefreshRaceRows.cpp - GUI refresh of dialog 0x10 (see GuiRefreshRaceRows.hpp). Free functions: no class is known as their owner.
   The busy flag 0xA094DC, the race index 0xA094E0, the header bytes at 0x794258..0x79425F, the row pairs at 0x794264 and the control pairs at
   0x5FA3E4 are not named by other code; they are read as the original reads them. */
#include "s4.h"
#include "game/GuiRefreshRaceRows.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

/* the dialog of the controls */
constexpr int32_t kDialog = 0x10;

/* the controls of the header */
constexpr int32_t kRaceImageCtrl = 0x3D0;
constexpr int32_t kTypeTextCtrl = 0x3CD;
constexpr int32_t kCountTextCtrl = 0x3CE;
constexpr int32_t kPlusCountCtrl = 0x3CF;
constexpr int32_t kSelectCtrl = 0x3CC;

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
constexpr uintptr_t kRowPairsBase = 0x00794264;
constexpr uintptr_t kRowPairStride = 2;
constexpr uintptr_t kRowPairArgOffset = 1;
constexpr int32_t kRightColumnFirstRow = 10;
constexpr int32_t kRowsPerColumn = 10;

/* the control pairs: (control A, control B) of each row, two dwords per row at 0x5FA3E4 */
constexpr uintptr_t kRowCtrlsBase = 0x005FA3E4;
constexpr uintptr_t kRowCtrlStride = 8;
constexpr uintptr_t kRowCtrlBOffset = 4;

/* the race records: one 200-byte record per race at 0x5FA000 (index 0xA094E0), ten blocks of 0x14 bytes: two image dwords and two tooltip
   dwords (the last dword of a block is not used here) */
constexpr uintptr_t kRaceRecordsBase = 0x005FA000;
constexpr uintptr_t kRaceRecordSize = 200;
constexpr int32_t kBlockImage = 0x00;
constexpr int32_t kBlockImage2 = 0x04;
constexpr int32_t kBlockText = 0x08;
constexpr int32_t kBlockText2 = 0x0C;

/* 0x660A44 = "+%u" (read-only data) */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* the busy flag of the refresh */
uint8_t &RowsBusyFlag() { return GAME_VAR(uint8_t, 0x00A094DC); }

/* the race index: the record of the race in the race records (and the first argument of the two helpers) */
int32_t RaceIndex() { return GAME_VAR(int32_t, 0x00A094E0); }

/* the header bytes: the type (signed), the count (signed), the signed "+" count, the select flag and the visibility flag */
int32_t HeaderType() { return GAME_VAR(int8_t, 0x00794258); }
int32_t HeaderCount() { return GAME_VAR(int8_t, 0x00794260); }
int32_t HeaderPlusCount() { return GAME_VAR(int8_t, 0x0079425F); }
uint8_t HeaderSelectFlag() { return GAME_VAR(uint8_t, 0x0079425C); }
uint8_t HeaderVisibleFlag() { return GAME_VAR(uint8_t, 0x0079425B); }

/* the row pair of a row: the kind byte (unsigned, read as signed where the original uses movsx) and the signed argument byte */
uint8_t RowKind(int32_t row) { return GAME_VAR(uint8_t, kRowPairsBase + kRowPairStride * static_cast<uintptr_t>(row)); }
int32_t RowArg(int32_t row) { return GAME_VAR(int8_t, kRowPairsBase + kRowPairStride * static_cast<uintptr_t>(row) + kRowPairArgOffset); }

/* the control pair of a row */
int32_t RowCtrlA(int32_t row) { return GAME_VAR(int32_t, kRowCtrlsBase + kRowCtrlStride * static_cast<uintptr_t>(row)); }
int32_t RowCtrlB(int32_t row) { return GAME_VAR(int32_t, kRowCtrlsBase + kRowCtrlStride * static_cast<uintptr_t>(row) + kRowCtrlBOffset); }

/* a dword of a block of the race record: field is one of kBlockImage .. kBlockText2 */
int32_t RaceBlockValue(int32_t race, int32_t block, int32_t field)
{
    return GAME_VAR(int32_t, kRaceRecordsBase + kRaceRecordSize * static_cast<uintptr_t>(race) + static_cast<uintptr_t>(block + field));
}

/* 0x5706B0 (cdecl; the caller pops three): the image of the race header for the race and the type (the switch over the type); the
   original pushes a fourth zero that stays on the stack and is the image2 argument of SetImages: zero. */
int32_t RaceImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the type, or the empty text when the text manager does not exist */
const char *RaceTypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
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
    const int32_t type = HeaderType();
    gui->SetImages(kDialog, kRaceImageCtrl, RaceImage(race, type), 0);
    gui->SetText(kDialog, kTypeTextCtrl, RaceTypeText(race, type));

    char buf[0x100];
    const int32_t count = HeaderCount();
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count));
    gui->SetText(kDialog, kCountTextCtrl, buf);

    const int32_t plus = HeaderPlusCount();
    if (plus > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(plus));
        gui->SetText(kDialog, kPlusCountCtrl, buf);
        gui->SetControlVisibility(kDialog, kPlusCountCtrl, true);
    } else {
        gui->SetControlVisibility(kDialog, kPlusCountCtrl, false);
    }

    gui->SelectControl(kDialog, kSelectCtrl, HeaderSelectFlag() == 0);
    gui->SetControlVisibility(kDialog, kSelectCtrl, HeaderVisibleFlag() != 0);

    for (int32_t k = 0; k < kRowsPerColumn; ++k) {
        RefreshRow(gui, k);
        RefreshRow(gui, k + kRightColumnFirstRow);
    }

    RowsBusyFlag() = 0;
}
