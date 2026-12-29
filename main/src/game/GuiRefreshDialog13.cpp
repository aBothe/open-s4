/* game/GuiRefreshDialog13.cpp - GUI refresh of dialog 0x13 (0x52B670, cdecl, no arguments; ret 0). Called through the dispatch table
   of CGuiEventHandler_Panels (kTypeRefresh). The listing was read to its last ret (0x52BA91). The image of the state and its text come
   from game::GuiKindImages (the race and the type), and the image of a row kind from game::GuiKindImages::MaterialImage. The state bytes
   0x794AC0..0x794AC8 and the rows are written by other code; their owner is not known, so they keep their addresses. */
#include "game/info/CResourceUpgradeInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog13.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"
#include "game/roles/buildings/CMineRole.hpp"

namespace {

/* the dialog and its controls (ids of the original's calls) */
constexpr int32_t kDialog = 0x13;
constexpr int32_t kCtrlImage = 0x452;
constexpr int32_t kCtrlTypeText = 0x44C;
constexpr int32_t kCtrlValueText = 0x44D;
constexpr int32_t kCtrlPlusText = 0x44E;
constexpr int32_t kCtrlFlagShown = 0x453;
constexpr int32_t kCtrlSelect = 0x44B;
constexpr int32_t kCtrlSlider = 0x471;
constexpr int32_t kCtrlPendingSelect = 0x472;

/* the slider is hidden when its state byte holds this value (unsigned compare) */
constexpr uint8_t kSliderHidden = 0xFF;

/* the state bytes (written by the game's state code) */

/* the busy flag of this refresh (0xA094F0): 1 while the function runs, 0 when it ends */

/* the value rows: 2 bytes each, the kind (signed; above 0 shows the row) at +0 and the value (signed) at +1. Five rows at 0x794ACC and
   ten rows at 0x794AD6 (contiguous: the second table follows the first). */
const uintptr_t kRowsFirst = (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::s_instance) + 0x14u);
const uintptr_t kRowsSecond = (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::s_instance) + 0x1Eu);
constexpr int kRowsFirstCount = 5;
constexpr int kRowsSecondCount = 10;
constexpr uintptr_t kRowStride = 2;
constexpr uintptr_t kRowValueOffset = 1;

/* 0x5FB18C: the control pairs (text, image) of the rows: five pairs (0x5FB18C) then ten (0x5FB1B4, contiguous), generated */
const int32_t kRowControlPairs[30] = {
    0x0468, 0x045D, 0x0469, 0x045E, 0x046E, 0x046B, 0x046F, 0x046C,
    0x0470, 0x046D, 0x045F, 0x0454, 0x0460, 0x0455, 0x0450, 0x044F,
    0x0461, 0x0456, 0x0462, 0x0457, 0x0463, 0x0458, 0x0464, 0x0459,
    0x0465, 0x045A, 0x0466, 0x045B, 0x0467, 0x045C,
};

/* the tooltip ids of a row kind: 20 bytes per kind (table 0x5FAE3C), the two ids at +0 and +4 */
const uintptr_t kTooltipTable = 0x005FAE3Cu;
constexpr uintptr_t kTooltipStride = 20;
constexpr uintptr_t kTooltipSecondOffset = 4;

int8_t RowKind(uintptr_t row) { return GAME_VAR(int8_t, row); }
int8_t RowValue(uintptr_t row) { return GAME_VAR(int8_t, row + kRowValueOffset); }
int32_t PairText(int32_t pair) { return kRowControlPairs[2 * pair]; }
int32_t PairImage(int32_t pair) { return kRowControlPairs[2 * pair + 1]; }
int32_t TooltipFirst(int32_t kind) { return GAME_VAR(int32_t, kTooltipTable + kTooltipStride * static_cast<uintptr_t>(kind)); }
int32_t TooltipSecond(int32_t kind)
{
    return GAME_VAR(int32_t, kTooltipTable + kTooltipStride * static_cast<uintptr_t>(kind) + kTooltipSecondOffset);
}

/* 0x660A44 = "+%u" (read-only data): the count 0x794AC7 when it is above 0 */
const char *PlusUnsignedFormat() { return "+%u"; }

/* one row (the two addresses are the row and its control pair): the text of the value (its absolute value as "%u"), the image of the
   kind and its tooltip, then both controls shown and the font 2 for a negative value, 1 otherwise. A row whose kind is not above 0
   hides both controls. */
void ShowRow(engine::IGuiEngine *gui, uintptr_t row, int32_t pair, char *buf)
{
    const int32_t kind = RowKind(row);
    const int32_t value = RowValue(row);
    const int32_t text = PairText(pair);
    const int32_t image = PairImage(pair);

    if (kind > 0) {
        const int32_t magnitude = value < 0 ? -value : value;
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(magnitude));
        gui->SetText(kDialog, text, buf);

        gui->SetImages(kDialog, image, game::GuiKindImages::MaterialImage(kind), 0);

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

    ::GuiRefreshDialog13::Dialog13BusyFlag() = 1;

    /* the image and the type text: both from the two state bytes (signed, as movsx in the original); the image is the statistic with flag 0 */
    gui->SetImages(kDialog, kCtrlImage, game::GuiKindImages::StatisticImage(static_cast<int8_t>(::game::roles::buildings::CMineRole::StatRace()), static_cast<int8_t>(::game::roles::buildings::CMineRole::StatTypeLow()), 0), 0);
    gui->SetText(kDialog, kCtrlTypeText, game::GuiKindImages::TypeText(static_cast<int8_t>(::game::roles::buildings::CMineRole::StatRace()), static_cast<int8_t>(::game::roles::buildings::CMineRole::StatTypeLow())));

    char buf[0x100];

    /* the count 0x794AC8 as "%u" (a signed byte shown as its unsigned 32-bit form, as the original) */
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(::game::roles::buildings::CMineRole::StatCount1()))));
    gui->SetText(kDialog, kCtrlValueText, buf);

    /* the count 0x794AC7: "+%u" and visible above 0; otherwise hidden (no text change) */
    const int32_t plus = static_cast<int8_t>(::game::roles::buildings::CMineRole::StatCount0());
    if (plus > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(plus));
        gui->SetText(kDialog, kCtrlPlusText, buf);
        gui->SetControlVisibility(kDialog, kCtrlPlusText, true);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlPlusText, false);
    }

    /* the flag control follows the byte 0x794AC2 (a bool: nonzero shows it) */
    gui->SetControlVisibility(kDialog, kCtrlFlagShown, static_cast<int8_t>(::game::roles::buildings::CMineRole::StatByteA()) != 0);

    /* the slider: the byte is unsigned for the 0xFF test, signed for the position */
    const uint8_t slider = static_cast<uint8_t>(static_cast<int8_t>(::game::roles::buildings::CMineRole::StatByteE()));
    if (slider != kSliderHidden) {
        gui->SetSliderPosition(kDialog, kCtrlSlider, static_cast<int8_t>(slider));
        gui->SetControlVisibility(kDialog, kCtrlSlider, true);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlSlider, false);
    }

    /* the selection is the inverse of the byte 0x794AC4 (sete); the visibility follows 0x794AC3 */
    gui->SelectControl(kDialog, kCtrlSelect, static_cast<int8_t>(::game::roles::buildings::CMineRole::StatWorking()) == 0);
    gui->SetControlVisibility(kDialog, kCtrlSelect, static_cast<int8_t>(::game::roles::buildings::CMineRole::StatByteB()) != 0);

    /* the value rows: five at 0x794ACC with the pairs of 0x5FB18C, then ten at 0x794AD6 with the pairs of 0x5FB1B4 */
    for (int i = 0; i < kRowsFirstCount; ++i)
        ShowRow(gui, kRowsFirst + kRowStride * i, i, buf);
    for (int i = 0; i < kRowsSecondCount; ++i)
        ShowRow(gui, kRowsSecond + kRowStride * i, kRowsFirstCount + i, buf);

    /* control 0x472 is shown for the state byte 0x794AC0 equal to 0x15 or 0x16 (read again, as the original) */
    const uint8_t stateType = static_cast<uint8_t>(static_cast<int8_t>(::game::roles::buildings::CMineRole::StatTypeLow()));
    gui->SetControlVisibility(kDialog, kCtrlPendingSelect, stateType == 0x15 || stateType == 0x16);

    /* the busy flag is cleared; when the pending select flag is set, control 0x472 is selected and the flag cleared */
    const bool pending = PendingSelectFlag() != 0;
    ::GuiRefreshDialog13::Dialog13BusyFlag() = 0;
    if (pending) {
        gui->SelectControl(kDialog, kCtrlPendingSelect, true);
        PendingSelectFlag() = 0;
    }
}
