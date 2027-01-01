/* game/GuiRefreshWorkshop.cpp - GUI refresh of the workshop panel (0x52C0B0, dialog 0x18, object type 9). The data comes from the info
   record CVehicleProductionInfo (0x794698), which CWorkshopBuildingRole::Slot22 fills. The image of a race and type, the text of a type and
   the image of a kind of answer come from game::GuiKindImages.

   Listing order (the calls are made in this order, as the original does):
     1. SetImages(0x55C, image(race, type)); SetText(0x556, text(race, type))
     2. SetText(0x557, "%u" of countFinished); the "+%u" of countUnderConstruction on 0x558 (visible above 0, hidden otherwise)
     3. SelectControl(0x555, selected == 0); SetVisibility(0x555, one); SetVisibility(0x56A, roleFlag)
     4. five answer rows (the pairs at +0x14): text, image, tooltip, visibility, font
     5. the statistic of 7 * race + roleByte17C: image, tooltip and visibility of 0x569 and 0x567 (hidden when roleByte17C <= 0)
     6. slider 0x568 at progress (visible above 0, hidden otherwise)
     7. the pending select flag (PendingSelectFlag, 0xA094F1) selects control 0x565 and is cleared; the busy flag (0xA094F4) is 1 during the refresh
   Every number is the one of the listing; the names of the flags and the tables are the ones of their use, not known from the game. */
#include "game/MaterialTooltip.hpp"
#include "msvc6.h"
#include "game/GuiRefreshWorkshop.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/info/CVehicleProductionInfo.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog of the workshop panel and its controls (the ids of the original's calls) */
constexpr engine::GuiDialog kWorkshopDialog = engine::GuiDialog::Dialog18;
constexpr int32_t kRaceImageCtrl = 0x55C;
constexpr int32_t kTypeTextCtrl = 0x556;
constexpr int32_t kFinishedCountCtrl = 0x557;
constexpr int32_t kUnderConstructionCtrl = 0x558;
constexpr int32_t kSelectCtrl = ControlWord(GuiButton::WorkshopStopProduction);
constexpr int32_t kRoleFlagCtrl = 0x56A;
constexpr int32_t kStatImageCtrl = 0x569;
constexpr int32_t kStatBarCtrl = ControlWord(GuiButton::WorkshopCrushVehicle);
constexpr int32_t kSliderCtrl = 0x568;
constexpr int32_t kPendingSelectCtrl = ControlWord(GuiButton::WorkshopSidebarMenu);

/* the info record CVehicleProductionInfo as the refresh reads it (the layout that CWorkshopBuildingRole::Slot22 writes) */
struct AnswerPair {
    int8_t kind;  /* the first byte: the kind of the answer (0: no answer; the image and tooltip of the kind) */
    int8_t count; /* the second byte: the signed count shown as text */
};

struct WorkshopInfoView {
    uint32_t    vtable;                   /* +0x00 */
    uint32_t    mode;                     /* +0x04 */
    int8_t      objectType;               /* +0x08 */
    int8_t      race;                     /* +0x09 */
    uint8_t     roleFlag;                 /* +0x0A */
    uint8_t     one;                      /* +0x0B */
    uint8_t     selected;                 /* +0x0C */
    uint8_t     zero;                     /* +0x0D */
    uint8_t     unwritten;                /* +0x0E */
    int8_t      countUnderConstruction;   /* +0x0F */
    int8_t      countFinished;            /* +0x10 */
    uint8_t     tableByte;                /* +0x11 */
    uint8_t     pad12[0x14 - 0x12];
    AnswerPair  answers[5];               /* +0x14: five pairs, two bytes each (ends at +0x1E) */
    uint8_t     pad1E[0x20 - 0x1E];
    int32_t     progress;                 /* +0x20 */
    int32_t     roleByte17C;              /* +0x24 */
};
static_assert(sizeof(WorkshopInfoView) == 0x28, "CVehicleProductionInfo is 0x28 bytes");
static_assert(offsetof(WorkshopInfoView, race) == 0x09, "race");
static_assert(offsetof(WorkshopInfoView, roleFlag) == 0x0A, "roleFlag");
static_assert(offsetof(WorkshopInfoView, one) == 0x0B, "one");
static_assert(offsetof(WorkshopInfoView, selected) == 0x0C, "selected");
static_assert(offsetof(WorkshopInfoView, countUnderConstruction) == 0x0F, "countUnderConstruction");
static_assert(offsetof(WorkshopInfoView, countFinished) == 0x10, "countFinished");
static_assert(offsetof(WorkshopInfoView, answers) == 0x14, "answers");
static_assert(offsetof(WorkshopInfoView, progress) == 0x20, "progress");
static_assert(offsetof(WorkshopInfoView, roleByte17C) == 0x24, "roleByte17C");

/* the five rows of answers: the text control and the image control of each row (RowControls, two dwords per row) */
struct AnswerRowControls {
    int32_t textCtrl;
    int32_t imageCtrl;
};
static_assert(sizeof(AnswerRowControls) == 8, "two dwords per row");
constexpr int kAnswerRowCount = 5;

/* the statistic of race * 7 + n (0x5FB2D8, 20 bytes per entry): the image, and the tooltip texts at +0x0C and +0x10 */
struct StatEntry {
    int32_t image;
    uint8_t pad04[8];
    int32_t text;
    int32_t text2;
};
static_assert(sizeof(StatEntry) == 20, "20 bytes per entry");
static_assert(offsetof(StatEntry, text) == 0x0C, "text");
static_assert(offsetof(StatEntry, text2) == 0x10, "text2");

const AnswerRowControls *RowControls()
{
    /* 0x5FB8F0 of the original */
    static constexpr AnswerRowControls rows[kAnswerRowCount] = {{1377, 1373}, {1378, 1374}, {1370, 1369}, {1379, 1375}, {1380, 1376}};
    return rows;
}
const StatEntry *StatEntries()
{
    /* 0x5FB2D8 of the original; the last entry is empty */
    static constexpr StatEntry entries[36] = {
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {611, {102, 2, 0, 0, 101, 2, 0, 0}, 2248, 2249},
        {603, {95, 2, 0, 0, 92, 2, 0, 0}, 2236, 2237}, {602, {98, 2, 0, 0, 93, 2, 0, 0}, 2246, 2247},
        {606, {100, 2, 0, 0, 96, 2, 0, 0}, 2232, 2233}, {616, {97, 2, 0, 0, 103, 2, 0, 0}, 2230, 2231},
        {617, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {966, {200, 3, 0, 0, 199, 3, 0, 0}, 2248, 2249}, {960, {194, 3, 0, 0, 193, 3, 0, 0}, 2236, 2237},
        {959, {197, 3, 0, 0, 196, 3, 0, 0}, 2246, 2247}, {969, {202, 3, 0, 0, 195, 3, 0, 0}, 2244, 2245},
        {972, {203, 3, 0, 0, 205, 3, 0, 0}, 2230, 2231}, {974, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {980, {214, 3, 0, 0, 213, 3, 0, 0}, 2248, 2249},
        {974, {208, 3, 0, 0, 207, 3, 0, 0}, 2236, 2237}, {973, {211, 3, 0, 0, 210, 3, 0, 0}, 2246, 2247},
        {983, {216, 3, 0, 0, 209, 3, 0, 0}, 2238, 2239}, {985, {219, 3, 0, 0, 218, 3, 0, 0}, 2230, 2231},
        {988, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
        {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {1016, {251, 3, 0, 0, 250, 3, 0, 0}, 2248, 2249},
        {1000, {235, 3, 0, 0, 234, 3, 0, 0}, 2236, 2237}, {1004, {239, 3, 0, 0, 238, 3, 0, 0}, 2246, 2247},
        {1012, {247, 3, 0, 0, 246, 3, 0, 0}, 298, 299}, {1008, {243, 3, 0, 0, 242, 3, 0, 0}, 2230, 2231},
        {999, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0}, {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    };
    return entries;
}

/* the busy flag of the refresh (0xA094F4): 1 while the refresh runs; the dispatcher writes it too */

/* 0x660A44 = "+%u" (read-only data): a positive count */
const char *PlusUnsignedFormat() { return "+%u"; }

} /* namespace */

/* 0x52C0B0 (cdecl, no arguments; ret 0): see GuiRefreshWorkshop.hpp. The GUI object is read once; nothing in the refresh changes it. */
int32_t CC_CDECL S4R_RefreshWorkshopPanel(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return 0;

    ::GuiRefreshWorkshop::RefreshBusyFlag() = 1;

    const WorkshopInfoView &info = *reinterpret_cast<const WorkshopInfoView *>(&game::info::CVehicleProductionInfo::Instance());
    const int32_t race = info.race;
    const int32_t objectType = info.objectType;
    char buf[0x34];

    gui->SetImages(kWorkshopDialog, kRaceImageCtrl, game::GuiKindImages::StatisticImage(race, objectType, 0), 0);
    gui->SetText(kWorkshopDialog, kTypeTextCtrl, game::GuiKindImages::TypeText(race, objectType));

    /* the finished count, as "%u" of the signed byte */
    util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(static_cast<int32_t>(info.countFinished)));
    gui->SetText(kWorkshopDialog, kFinishedCountCtrl, buf);

    /* the count under construction: "+%u" and visible above 0 (a signed compare); otherwise hidden */
    const int32_t underConstruction = info.countUnderConstruction;
    if (underConstruction > 0) {
        util::FormatText(buf, PlusUnsignedFormat(), static_cast<uint32_t>(underConstruction));
        gui->SetText(kWorkshopDialog, kUnderConstructionCtrl, buf);
        gui->SetControlVisibility(kWorkshopDialog, kUnderConstructionCtrl, true);
    } else {
        gui->SetControlVisibility(kWorkshopDialog, kUnderConstructionCtrl, false);
    }

    /* the select control is selected when the object is not working (selected == 0) */
    gui->SelectControl(kWorkshopDialog, kSelectCtrl, info.selected == 0);
    gui->SetControlVisibility(kWorkshopDialog, kSelectCtrl, info.one != 0);
    gui->SetControlVisibility(kWorkshopDialog, kRoleFlagCtrl, info.roleFlag != 0);

    /* the answer rows: a row with kind 0 hides both of its controls; otherwise the text of |count|, the image of the kind, its
       tooltip and visibility, and the font: the text control gets font 1 for count >= 0, the image control gets font 2 for a
       negative count (the original's choice, kept as it is) */
    const AnswerRowControls *const rows = RowControls();
    for (int row = 0; row < kAnswerRowCount; ++row) {
        const AnswerRowControls &ctrl = rows[row];
        const AnswerPair &answer = info.answers[row];
        if (answer.kind == 0) {
            gui->SetControlVisibility(kWorkshopDialog, ctrl.textCtrl, false);
            gui->SetControlVisibility(kWorkshopDialog, ctrl.imageCtrl, false);
            continue;
        }

        const int32_t count = answer.count;
        const int32_t magnitude = count < 0 ? -count : count;
        util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(magnitude));
        gui->SetText(kWorkshopDialog, ctrl.textCtrl, buf);

        const int32_t kind = answer.kind;
        gui->SetImages(kWorkshopDialog, ctrl.imageCtrl, game::GuiKindImages::MaterialImage(kind), 0);
        const game::MaterialTooltip &tip = game::MaterialTooltip::Of(kind);
        gui->SetTooltipID(kWorkshopDialog, ctrl.imageCtrl, tip.text, tip.text2);
        gui->SetControlVisibility(kWorkshopDialog, ctrl.textCtrl, true);
        gui->SetControlVisibility(kWorkshopDialog, ctrl.imageCtrl, true);
        if (count >= 0)
            gui->SetFontTemplate(kWorkshopDialog, ctrl.textCtrl, 1);
        else
            gui->SetFontTemplate(kWorkshopDialog, ctrl.imageCtrl, 2);
    }

    /* the statistic of race * 7 + n (n = roleByte17C); hidden when n <= 0 */
    const int32_t n = info.roleByte17C;
    if (n > 0) {
        const StatEntry &entry = StatEntries()[7 * race + n];
        gui->SetImages(kWorkshopDialog, kStatImageCtrl, entry.image, 0);
        gui->SetTooltipID(kWorkshopDialog, kStatImageCtrl, entry.text, entry.text2);
        gui->SetControlVisibility(kWorkshopDialog, kStatImageCtrl, true);
        gui->SetControlVisibility(kWorkshopDialog, kStatBarCtrl, true);
    } else {
        gui->SetControlVisibility(kWorkshopDialog, kStatImageCtrl, false);
        gui->SetControlVisibility(kWorkshopDialog, kStatBarCtrl, false);
    }

    /* the slider shows the progress when it is above 0 */
    if (info.progress > 0) {
        gui->SetSliderPosition(kWorkshopDialog, kSliderCtrl, info.progress);
        gui->SetControlVisibility(kWorkshopDialog, kSliderCtrl, true);
    } else {
        gui->SetControlVisibility(kWorkshopDialog, kSliderCtrl, false);
    }

    /* the pending select flag is read, the busy flag is cleared, and a set flag selects control 0x565 and is cleared */
    const bool selectRequested = PendingSelectFlag() != 0;
    ::GuiRefreshWorkshop::RefreshBusyFlag() = 0;
    if (!selectRequested)
        return 0; /* the original's eax is the flag's low byte here: 0 */

    /* the original's eax is the result of SelectControl here (its low byte, the bool) */
    const bool selected = gui->SelectControl(kWorkshopDialog, kPendingSelectCtrl, true);
    PendingSelectFlag() = 0;
    return selected ? 1 : 0;
}
