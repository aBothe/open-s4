/* game/GuiRefreshBuildingSite.cpp - GUI refresh of the building site statistic (0x527850, dialog 0xE; the refresh of type 1 in
   CGuiEventHandler_Panels.cpp). The statistics block at 0x794AF0 is written by CBuildingSiteRole slot 22 (0x42D4F0); the bytes read here
   are the accessors of CBuildingSiteRole.hpp. The helpers 0x5706B0 (image of the site for the race and the type), 0x571A90 (text of the
   type) and 0x572190 (image of a material kind) are not rebuilt yet and are called at their original addresses. */
#include "s4.h"
#include "game/GuiRefreshBuildingSite.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CBuildingSiteRole;

namespace {

/* the dialog and its controls (the ids of the original's calls) */
constexpr int32_t kSiteDialog = 0x0E;
constexpr int32_t kSiteImageCtrl = 0x1A4;
constexpr int32_t kSiteTypeTextCtrl = 0x198;
constexpr int32_t kSiteCount1Ctrl = 0x199;
constexpr int32_t kSiteCount0Ctrl = 0x19A;
constexpr int32_t kSiteFlagCtrl = 0x195;
constexpr int32_t kSiteSliderCtrl = 0x1A2;
constexpr int32_t kSiteSelectCtrl = 0x197;
constexpr int32_t kSiteFlag1B8Ctrl = 0x1A1;

/* 0x660A44 = "+%u" (read-only data): the count 0x794AFF when it is above 0 */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* the busy flag 0xA094D0: 1 while this refresh runs (the dialog procedure of the panel tests it); its name is not known */
uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, 0x00A094D0); }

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
const RowControls *RowControlTable() { return reinterpret_cast<const RowControls *>(0x005F9CF0); }

/* the tooltip ids of a material kind: 20 bytes per kind at 0x5F99A0, the first two dwords are the ids (the rest is not read here) */
struct MaterialTip {
    int32_t first;
    int32_t second;
    int32_t unused[3];
};
static_assert(sizeof(MaterialTip) == 20, "MaterialTip: 20 bytes per kind");
const MaterialTip &TipOf(int32_t kind)
{
    const uint32_t address = 0x005F99A0u + static_cast<uint32_t>(kind) * 20u;
    return *reinterpret_cast<const MaterialTip *>(static_cast<uintptr_t>(address));
}

/* 0x5706B0 (cdecl; four arguments, the caller pops three): the image of the site for the race and the type. The fourth argument, zero,
   stays on the stack in the original and is the image2 argument of SetImages: the caller passes zero there. */
int32_t SiteImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 1, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the type, or the empty text when the text manager does not exist */
const char *SiteTypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
}

/* 0x572190 (cdecl; the original pushes the kind and a zero, pops one): the image of a material kind. The zero is the image2 argument
   of SetImages in the original, and the caller passes zero there too. */
int32_t MaterialImage(int32_t kind)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t)>(0x00572190u)(kind, 0);
}

/* a row whose kind is not zero: the text of the signed value as its absolute value ("%u"), the image of the kind on the image control,
   the tooltip of the kind on the tooltip control, both controls shown, and the font 2 for a negative value (1 otherwise). The tooltip
   control is the first image control for every row, also for the piles (the original reads that control at esi + 0x5F9CF4 both times). */
void ShowRow(engine::IGuiEngine *gui, const SiteRow &row, const RowControls &ctrl, int32_t tipCtrl)
{
    const int32_t value = row.value;
    const uint32_t magnitude = static_cast<uint32_t>(value < 0 ? -value : value);
    char buf[0x34];
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), magnitude);
    gui->SetText(kSiteDialog, ctrl.text, buf);
    gui->SetImages(kSiteDialog, ctrl.image, MaterialImage(row.kind), 0);
    const MaterialTip &tip = TipOf(row.kind);
    gui->SetTooltipID(kSiteDialog, tipCtrl, tip.first, tip.second);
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
    RefreshBusyFlag() = 1;
    gui->SetImages(kSiteDialog, kSiteImageCtrl, SiteImage(race, type), 0);
    gui->SetText(kSiteDialog, kSiteTypeTextCtrl, SiteTypeText(race, type));

    char buf[0x34];

    /* count 1: a signed byte shown as "%u" (a negative value shows as its unsigned 32-bit form, as the original) */
    const int32_t count1 = static_cast<int8_t>(CBuildingSiteRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count1));
    gui->SetText(kSiteDialog, kSiteCount1Ctrl, buf);

    /* count 0: "+%u" and visible above 0; otherwise only hidden (no text change) */
    const int32_t count0 = static_cast<int8_t>(CBuildingSiteRole::StatCount0());
    if (count0 > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(count0));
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

    RefreshBusyFlag() = 0;
}
