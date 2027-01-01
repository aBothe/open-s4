/* game/GuiRefreshBuildingSite.cpp - GUI refresh of the building site statistic (0x527850, dialog 0xE; the refresh of type 1 in
   CGuiEventHandler_Panels.cpp). The statistics block at 0x794AF0 is written by CBuildingSiteRole slot 22 (0x42D4F0); the bytes read here
   are the accessors of CBuildingSiteRole.hpp. The images and the type text come from game::GuiKindImages. */
#include "msvc6.h"
#include "game/MaterialTooltip.hpp"
#include "game/GuiRefreshBuildingSite.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using game::roles::buildings::CBuildingSiteRole;

namespace {

/* the dialog and its controls (the ids of the original's calls) */
constexpr engine::GuiDialog kSiteDialog = engine::GuiDialog::Dialog0E;
constexpr int32_t kSiteImageCtrl = 0x1A4;
constexpr int32_t kSiteTypeTextCtrl = 0x198;
constexpr int32_t kSiteCount1Ctrl = 0x199;
constexpr int32_t kSiteCount0Ctrl = 0x19A;
constexpr int32_t kSiteFlagCtrl = ControlWord(GuiButton::BuildingSiteSetWorkingArea);
constexpr int32_t kSiteSliderCtrl = 0x1A2;
constexpr int32_t kSiteSelectCtrl = ControlWord(GuiButton::BuildingSiteStopProduction);
constexpr int32_t kSiteFlag1B8Ctrl = ControlWord(GuiButton::BuildingSiteHighPriority);

/* 0x660A44 = "+%u" (read-only data): the count 0x794AFF when it is above 0 */
const char *PlusUnsignedFormat() { return "+%u"; }

/* the busy flag 0xA094D0: 1 while this refresh runs (the dialog procedure of the panel tests it); its name is not known */

/* the six rows at 0x794B04, two bytes each. Rows 0..2 are the material gaps: the kind (StatMat7Kind, StatMat32Kind, StatMat14Kind) and
   the signed gap (StatMat7Gap, StatMat32Gap, StatMat14Gap). Rows 3..5 are the piles: the pile's slot 15 (StatPile7Slot15, ...) and the
   signed amount (StatPile7Amount, ...). The kind is signed (movsx in the original) and is also the index of the tables below. */
struct SiteRow {
    int8_t kind;
    int8_t value;
};
static_assert(sizeof(SiteRow) == 2, "SiteRow: two bytes per row");
const SiteRow *SiteRows() { return reinterpret_cast<const SiteRow *>(&CBuildingSiteRole::StatMat7Kind()); }

/* the controls of the six rows at 0x5F9CF0, eight bytes each: the text control and the image control. Rows 0..2 use the first
   pair of each index, rows 3..5 the pair three further on (the original's esi + 0x18 pairs). */
struct RowControls {
    int32_t text;
    int32_t image;
};
static_assert(sizeof(RowControls) == 8, "RowControls: two dwords per row");
constexpr RowControls kRowControls[6] = {
    {416, 413},
    {415, 412},
    {414, 411},
    {425, 422},
    {426, 423},
    {427, 424},
};
const RowControls *RowControlTable() { return kRowControls; }

/* a row whose kind is not zero: the text of the signed value as its absolute value ("%u"), the image of the kind on the image control,
   the tooltip of the kind on the tooltip control, both controls shown, and the font 2 for a negative value (1 otherwise). The tooltip
   control is the first image control for every row, also for the piles (the original reads that control at esi + 0x5F9CF4 both times). */
void ShowRow(engine::IGuiEngine *gui, const SiteRow &row, const RowControls &ctrl, int32_t tipCtrl)
{
    const int32_t value = row.value;
    const uint32_t magnitude = static_cast<uint32_t>(value < 0 ? -value : value);
    char buf[0x34];
    util::FormatText(buf, game::GuiStrings::PercentU(), magnitude);
    gui->SetText(kSiteDialog, ctrl.text, buf);
    gui->SetImages(kSiteDialog, ctrl.image, game::GuiKindImages::MaterialImage(row.kind), 0);
    const game::MaterialTooltip &tip = game::MaterialTooltip::Of(row.kind);
    gui->SetTooltipID(kSiteDialog, tipCtrl, tip.text, tip.text2);
    gui->SetControlVisibility(kSiteDialog, ctrl.text, true);
    gui->SetControlVisibility(kSiteDialog, ctrl.image, true);
    gui->SetFontTemplate(kSiteDialog, ctrl.text, value < 0 ? 2 : 1);
}

/* a row whose kind is zero: both controls hidden (the text is not changed) */
void HideRow(engine::IGuiEngine *gui, const RowControls &ctrl)
{
    gui->SetControlVisibility(kSiteDialog, ctrl.text, false);
    gui->SetControlVisibility(kSiteDialog, ctrl.image, false);
}

} /* namespace */

/* 0x527850 (cdecl, no arguments; ret 0): see GuiRefreshBuildingSite.hpp. The GUI object is read once, before the busy flag is set. */
void CC_CDECL S4R_RefreshBuildingSitePanel(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the type and the race are read as signed bytes (movsx in the original) */
    const int32_t type = static_cast<int8_t>(CBuildingSiteRole::StatType());
    const int32_t race = static_cast<int8_t>(CBuildingSiteRole::StatRace());
    ::GuiRefreshBuildingSite::RefreshBusyFlag() = 1;
    /* the site's image is the statistic with flag 1 (the step of the cell is added) */
    gui->SetImages(kSiteDialog, kSiteImageCtrl, game::GuiKindImages::StatisticImage(race, type, 1), 0);
    gui->SetText(kSiteDialog, kSiteTypeTextCtrl, game::GuiKindImages::TypeText(race, type));

    char buf[0x34];

    /* count 1: a signed byte shown as "%u" (a negative value shows as its unsigned 32-bit form, as the original) */
    const int32_t statValue = static_cast<int8_t>(CBuildingSiteRole::StatCount1());
    util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(statValue));
    gui->SetText(kSiteDialog, kSiteCount1Ctrl, buf);

    /* count 0: "+%u" and visible above 0; otherwise only hidden (no text change) */
    const int32_t statIncrease = static_cast<int8_t>(CBuildingSiteRole::StatCount0());
    if (statIncrease > 0) {
        util::FormatText(buf, PlusUnsignedFormat(), static_cast<uint32_t>(statIncrease));
        gui->SetText(kSiteDialog, kSiteCount0Ctrl, buf);
        gui->SetControlVisibility(kSiteDialog, kSiteCount0Ctrl, true);
    } else {
        gui->SetControlVisibility(kSiteDialog, kSiteCount0Ctrl, false);
    }

    /* the rows: row i is the material gap i, row i + 3 the pile i; both use the controls of index i (the tooltip control of the pair) */
    const SiteRow *const rows = SiteRows();
    const RowControls *const controls = RowControlTable();
    for (int i = 0; i < 3; ++i) {
        const RowControls &gapCtrl = controls[i];
        const RowControls &pileCtrl = controls[i + 3];
        if (rows[i].kind != 0)
            ShowRow(gui, rows[i], gapCtrl, gapCtrl.image);
        else
            HideRow(gui, gapCtrl);

        if (rows[i + 3].kind != 0)
            ShowRow(gui, rows[i + 3], pileCtrl, gapCtrl.image);
        else
            HideRow(gui, pileCtrl);
    }

    /* the slider and the flags of the site */
    gui->SetSliderPosition(kSiteDialog, kSiteSliderCtrl, static_cast<int8_t>(CBuildingSiteRole::StatCellFlag()));
    gui->SetControlVisibility(kSiteDialog, kSiteFlagCtrl, CBuildingSiteRole::StatEntryPos() != 0);
    gui->SelectControl(kSiteDialog, kSiteSelectCtrl, CBuildingSiteRole::StatOwnerBit12() == 0);
    gui->SelectControl(kSiteDialog, kSiteFlag1B8Ctrl, CBuildingSiteRole::StatFlag1B8() != 0);

    ::GuiRefreshBuildingSite::RefreshBusyFlag() = 0;
}
