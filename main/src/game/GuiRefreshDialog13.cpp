/* game/GuiRefreshDialog13.cpp - GUI refresh of dialog 0x13 (0x52B670, cdecl, no arguments; ret 0). Called through the dispatch table
   of CGuiEventHandler_Panels (kTypeRefresh). The listing was read to its last ret (0x52BA91). The helpers 0x5706B0 (image of the state,
   a switch over the second argument), 0x571A90 (text of the state) and 0x572190 (image of a row kind, a switch over 0x2A values) are not
   rebuilt yet and are called at their original addresses. The state bytes 0x794AC0..0x794AC8 and the rows are written by other code;
   their names are not known, so they keep their addresses. */
#include "s4.h"
#include "game/GuiRefreshDialog13.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

/* the dialog and its controls (ids of the original's calls) */
constexpr int32_t kDialog = 0x13;
constexpr int32_t kCtrlImage = 0x452;
constexpr int32_t kCtrlTypeText = 0x44C;
constexpr int32_t kCtrlValueText = 0x44D;
constexpr int32_t kCtrlPlusText = 0x44E;
constexpr int32_t kCtrlFlag2 = 0x453;
constexpr int32_t kCtrlSelect = 0x44B;
constexpr int32_t kCtrlSlider = 0x471;
constexpr int32_t kCtrlSelectB = 0x472;

/* the slider is hidden when its state byte holds this value (unsigned compare) */
constexpr uint8_t kSliderHidden = 0xFF;

/* the state bytes (names not known; written by the game's state code) */
int8_t &StateFirst() { return GAME_VAR(int8_t, 0x00794AC1); }  /* the first argument of the image and the text (the race) */
int8_t &StateSecond() { return GAME_VAR(int8_t, 0x00794AC0); } /* the second argument (the type); also tested against 0x15 and 0x16 */
int8_t &Flag2() { return GAME_VAR(int8_t, 0x00794AC2); }
int8_t &Flag3() { return GAME_VAR(int8_t, 0x00794AC3); }
int8_t &Checked4() { return GAME_VAR(int8_t, 0x00794AC4); }
int8_t &Slider6() { return GAME_VAR(int8_t, 0x00794AC6); }
int8_t &Plus7() { return GAME_VAR(int8_t, 0x00794AC7); }
int8_t &Count8() { return GAME_VAR(int8_t, 0x00794AC8); }

/* the busy flag of this refresh (0xA094F0): 1 while the function runs, 0 when it ends */
uint8_t &BusyFlag() { return GAME_VAR(uint8_t, 0x00A094F0); }
/* the flag that selects control 0x472 (0xA094F1): set elsewhere, cleared here after the select */
uint8_t &SelectFlagB() { return GAME_VAR(uint8_t, 0x00A094F1); }

/* the value rows: 2 bytes each, the kind (signed; above 0 shows the row) at +0 and the value (signed) at +1. Five rows at 0x794ACC and
   ten rows at 0x794AD6 (contiguous: the second table follows the first). */
constexpr uintptr_t kRowsFirst = 0x00794ACC;
constexpr uintptr_t kRowsSecond = 0x00794AD6;
constexpr int kRowsFirstCount = 5;
constexpr int kRowsSecondCount = 10;
constexpr uintptr_t kRowStride = 2;
constexpr uintptr_t kRowValueOffset = 1;

/* the control pairs of the rows: 8 bytes each, the text control at +0 and the image control at +4. Five pairs at 0x5FB18C and ten pairs
   at 0x5FB1B4. */
constexpr uintptr_t kPairsFirst = 0x005FB18C;
constexpr uintptr_t kPairsSecond = 0x005FB1B4;
constexpr uintptr_t kPairStride = 8;
constexpr uintptr_t kPairImageOffset = 4;

/* the tooltip ids of a row kind: 20 bytes per kind (table 0x5FAE3C), the two ids at +0 and +4 */
constexpr uintptr_t kTooltipTable = 0x005FAE3C;
constexpr uintptr_t kTooltipStride = 20;
constexpr uintptr_t kTooltipSecondOffset = 4;

int8_t RowKind(uintptr_t row) { return GAME_VAR(int8_t, row); }
int8_t RowValue(uintptr_t row) { return GAME_VAR(int8_t, row + kRowValueOffset); }
int32_t PairText(uintptr_t pair) { return GAME_VAR(int32_t, pair); }
int32_t PairImage(uintptr_t pair) { return GAME_VAR(int32_t, pair + kPairImageOffset); }
int32_t TooltipFirst(int32_t kind) { return GAME_VAR(int32_t, kTooltipTable + kTooltipStride * static_cast<uintptr_t>(kind)); }
int32_t TooltipSecond(int32_t kind)
{
    return GAME_VAR(int32_t, kTooltipTable + kTooltipStride * static_cast<uintptr_t>(kind) + kTooltipSecondOffset);
}

/* 0x660A44 = "+%u" (read-only data): the count 0x794AC7 when it is above 0 */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* 0x5706B0 (cdecl; the caller pops three): the image of the state for the race (first argument) and the type (second argument).
   The original pushes a fourth zero that stays on the stack and is the image2 argument of SetImages: zero. */
int32_t StateImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the state, the same arguments as StateImage. */
const char *StateText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
}

/* 0x572190 (cdecl; the caller pops one; the original's zero stays on the stack as the image2 argument): the image of a row kind. */
int32_t KindImage(int32_t kind)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t)>(0x00572190u)(kind);
}

/* one row (the two addresses are the row and its control pair): the text of the value (its absolute value as "%u"), the image of the
   kind and its tooltip, then both controls shown and the font 2 for a negative value, 1 otherwise. A row whose kind is not above 0
   hides both controls. */
void ShowRow(engine::IGuiEngine *gui, uintptr_t row, uintptr_t pair, char *buf)
{
    const int32_t kind = RowKind(row);
    const int32_t value = RowValue(row);
    const int32_t text = PairText(pair);
    const int32_t image = PairImage(pair);

    if (kind > 0) {
        const int32_t magnitude = value < 0 ? -value : value;
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(magnitude));
        gui->SetText(kDialog, text, buf);

        gui->SetImages(kDialog, image, KindImage(kind), 0);

        gui->SetTooltipID(kDialog, image, TooltipFirst(kind), TooltipSecond(kind));

        gui->SetControlVisibility(kDialog, text, true);
        gui->SetControlVisibility(kDialog, image, true);
        gui->SetFontTemplate(kDialog, text, value < 0 ? 2 : 1);
    } else {
        gui->SetControlVisibility(kDialog, text, false);
        gui->SetControlVisibility(kDialog, image, false);
    }
}

} /* namespace */

/* 0x52B670 (cdecl, no arguments; ret 0): see GuiRefreshDialog13.hpp. The GUI object is read once (the original reads it before each
   call; nothing in between changes it). The state bytes are read where the original reads them (the image and text calls use the same
   two bytes, read again before each). */
void CC_CDECL S4R_RefreshDialog13Panel(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    BusyFlag() = 1;

    /* the image and the type text: both from the two state bytes (signed, as movsx in the original) */
    gui->SetImages(kDialog, kCtrlImage, StateImage(StateFirst(), StateSecond()), 0);
    gui->SetText(kDialog, kCtrlTypeText, StateText(StateFirst(), StateSecond()));

    char buf[0x100];

    /* the count 0x794AC8 as "%u" (a signed byte shown as its unsigned 32-bit form, as the original) */
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(static_cast<int32_t>(Count8())));
    gui->SetText(kDialog, kCtrlValueText, buf);

    /* the count 0x794AC7: "+%u" and visible above 0; otherwise hidden (no text change) */
    const int32_t plus = Plus7();
    if (plus > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(plus));
        gui->SetText(kDialog, kCtrlPlusText, buf);
        gui->SetControlVisibility(kDialog, kCtrlPlusText, true);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlPlusText, false);
    }

    /* the flag control follows the byte 0x794AC2 (a bool: nonzero shows it) */
    gui->SetControlVisibility(kDialog, kCtrlFlag2, Flag2() != 0);

    /* the slider: the byte is unsigned for the 0xFF test, signed for the position */
    const uint8_t slider = static_cast<uint8_t>(Slider6());
    if (slider != kSliderHidden) {
        gui->SetSliderPosition(kDialog, kCtrlSlider, static_cast<int8_t>(slider));
        gui->SetControlVisibility(kDialog, kCtrlSlider, true);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlSlider, false);
    }

    /* the selection is the inverse of the byte 0x794AC4 (sete); the visibility follows 0x794AC3 */
    gui->SelectControl(kDialog, kCtrlSelect, Checked4() == 0);
    gui->SetControlVisibility(kDialog, kCtrlSelect, Flag3() != 0);

    /* the value rows: five at 0x794ACC with the pairs of 0x5FB18C, then ten at 0x794AD6 with the pairs of 0x5FB1B4 */
    for (int i = 0; i < kRowsFirstCount; ++i)
        ShowRow(gui, kRowsFirst + kRowStride * i, kPairsFirst + kPairStride * i, buf);
    for (int i = 0; i < kRowsSecondCount; ++i)
        ShowRow(gui, kRowsSecond + kRowStride * i, kPairsSecond + kPairStride * i, buf);

    /* control 0x472 is shown for the state byte 0x794AC0 equal to 0x15 or 0x16 (read again, as the original) */
    const uint8_t stateSecond = static_cast<uint8_t>(StateSecond());
    gui->SetControlVisibility(kDialog, kCtrlSelectB, stateSecond == 0x15 || stateSecond == 0x16);

    /* the busy flag is cleared; when the select flag 0xA094F1 is set, control 0x472 is selected and the flag cleared */
    const bool selectB = SelectFlagB() != 0;
    BusyFlag() = 0;
    if (selectB) {
        gui->SelectControl(kDialog, kCtrlSelectB, true);
        SelectFlagB() = 0;
    }
}
