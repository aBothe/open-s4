/* game/GuiRefreshStatPanels.cpp - GUI refresh of the statistic panels of the storage (0x52E060, dialog 0x17) and of the barracks (0x526F00,
   dialog 0x16). Both are the refresh of the side bar entries after the building's slot 22 (CStorageBuildingRole::Slot22 and
   CBarrackRole::Slot22 write the statistic bytes read here). The image of the statistic, the text of the type and the material image come
   from game::GuiKindImages. The listing of both functions was checked line by line.
   The pending flags (0xA0950B for the storage, the shared PendingSelectFlag 0xA094F1 for the barracks) ask for one selection at the end. */
#include "game/info/CStorageInfo.hpp"
#include "game/info/CBarracksInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CBarrackRole;
using game::roles::buildings::CStorageBuildingRole;

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x5FC368: the text control of each storage row (i = 0..9 of kStoragePairCount = 10) */
const int32_t kStorageRowTextControlIds[10] = {
    0x0653, 0x0654, 0x064C, 0x0655, 0x0656, 0x065D, 0x065E, 0x065F,
    0x0660, 0x0661,
};
/* 0x5FC36C: the image control of each storage row (i = 0..9) */
const int32_t kStorageRowImageControlIds[10] = {
    0x064F, 0x0650, 0x064B, 0x0651, 0x0652, 0x0658, 0x0659, 0x065A,
    0x065B, 0x065C,
};
/* 0x5F9898: the text control of each barracks row (slot 0..4 of BarracksRowOfKey) */
const int32_t kBarracksRowTextControlIds[5] = {
    0x0155, 0x0156, 0x014F, 0x0157, 0x015A,
};
/* 0x5F989C: the image control of each barracks row (slot 0..4) */
const int32_t kBarracksRowImageControlIds[5] = {
    0x0152, 0x0153, 0x014E, 0x0154, 0x0159,
};
// END GENERATED FROM S4_Main.exe

/* ---- the constant strings and the flags ---- */

/* 0x660A44 = "+%u" (read-only data): the count above 0 */
const char *PlusUnsignedFormat() { return "+%u"; }

int32_t Magnitude(int32_t value) { return value < 0 ? -value : value; }

/* the busy byte of the storage refresh (0xA09508: 1 while it runs; the event handler reads it) and its pending selection (0xA0950B) */

/* the busy byte of the barracks refresh (0xA094CC); its pending selection is PendingSelectFlag() of GuiRefresh.hpp */

/* ---- the storage (0x52E060) ---- */

/* the dialog and its controls (the ids of the original's calls) */
constexpr int32_t kStorageDialog = 0x17;
constexpr int32_t kStorageImageCtrl = 0x64E;
constexpr int32_t kStorageTypeTextCtrl = 0x648;
constexpr int32_t kStorageCount1Ctrl = 0x649;
constexpr int32_t kStorageCount0Ctrl = 0x64A;
constexpr int32_t kStorageWorkingCtrl = 0x647;
constexpr int32_t kStoragePendingSelectCtrl = 0x657;

/* the ten listed pairs at 0x7945AC: byte +0 is the key (slot 15 of the listed object, written by CStorageBuildingRole::Slot22), byte +1 the
   amount (slot 10) */
constexpr int kStoragePairCount = 10;
int32_t StoragePairKey(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>((reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x14u)) + 2u * static_cast<uintptr_t>(i)); }
int32_t StoragePairAmount(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>((reinterpret_cast<uintptr_t>(&::game::info::CStorageInfo::Instance()) + 0x15u)) + 2u * static_cast<uintptr_t>(i)); }

/* the control rows of the pairs: 8 bytes each at 0x5FC368, the text control at +0 and the image control at +4 (the original reads the
   text control at esi-4 and the image control at esi, with esi = 0x5FC36C + 8 * row) */
int32_t StorageRowTextCtrl(int i) { return kStorageRowTextControlIds[i]; }
int32_t StorageRowImageCtrl(int i) { return kStorageRowImageControlIds[i]; }

/* the tooltip texts of a key: 20-byte records at 0x5FC018 (the text id at +0 and the second text id at +4; the key times 20) */
int32_t StorageTooltipText(int32_t key) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005FC018u) + 20u * static_cast<uintptr_t>(key)); }
int32_t StorageTooltipText2(int32_t key) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005FC01Cu) + 20u * static_cast<uintptr_t>(key)); }

/* one listed pair of the storage: a key of 0 hides both controls; otherwise the amount as "%u" (its magnitude) on the text control, the
   image of the key on the image control, the tooltip of the key, both controls shown, and the font: 1 on the text control when the amount is
   not negative, 2 on the image control when it is negative. The pending flag is cleared. */
void StorageRow(engine::IGuiEngine *gui, int i, char *buf)
{
    const int32_t textCtrl = StorageRowTextCtrl(i);
    const int32_t imageCtrl = StorageRowImageCtrl(i);
    const int32_t key = StoragePairKey(i);

    if (key == 0) {
        gui->SetControlVisibility(kStorageDialog, textCtrl, false);
        gui->SetControlVisibility(kStorageDialog, imageCtrl, false);
        return;
    }

    const int32_t amount = StoragePairAmount(i);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(Magnitude(amount)));
    gui->SetText(kStorageDialog, textCtrl, buf);
    gui->SetImages(kStorageDialog, imageCtrl, game::GuiKindImages::MaterialImage(key), 0);
    gui->SetTooltipID(kStorageDialog, imageCtrl, StorageTooltipText(key), StorageTooltipText2(key));
    gui->SetControlVisibility(kStorageDialog, textCtrl, true);
    gui->SetControlVisibility(kStorageDialog, imageCtrl, true);
    if (amount >= 0)
        gui->SetFontTemplate(kStorageDialog, textCtrl, 1);
    else
        gui->SetFontTemplate(kStorageDialog, imageCtrl, 2);
    ::GuiRefreshStatPanels::StoragePendingFlag() = 0;
}

/* ---- the barracks (0x526F00) ---- */

/* the dialog and its controls. The font calls of the original use the dialog 0xE, not 0x16 (kept as it is). */
constexpr int32_t kBarracksDialog = 0x16;
constexpr int32_t kBarracksFontDialog = 0x0E;
constexpr int32_t kBarracksImageCtrl = 0x151;
constexpr int32_t kBarracksTypeTextCtrl = 0x14B;
constexpr int32_t kBarracksCount1Ctrl = 0x14C;
constexpr int32_t kBarracksCount0Ctrl = 0x14D;
constexpr int32_t kBarracksWorkingCtrl = 0x14A;
constexpr int32_t kBarracksPendingSelectCtrl = 0x158;

/* the table of five rows (0x5F9898): the text control at +0 and the image control at +4 of each 8-byte row */
constexpr int kBarracksRowCount = 5;
int32_t BarracksRowTextCtrl(int i) { return kBarracksRowTextControlIds[i]; }
int32_t BarracksRowImageCtrl(int i) { return kBarracksRowImageControlIds[i]; }

/* the five listed pairs at 0x794244: byte +0 is the key (slot 15 of the listed object, written by CBarrackRole::Slot22), byte +1 the
   amount (health) */
int32_t BarracksPairKey(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>((reinterpret_cast<uintptr_t>(&::game::info::CBarracksInfo::Instance()) + 0x14u)) + 2u * static_cast<uintptr_t>(i)); }
int32_t BarracksPairAmount(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>((reinterpret_cast<uintptr_t>(&::game::info::CBarracksInfo::Instance()) + 0x15u)) + 2u * static_cast<uintptr_t>(i)); }

/* the row of the table that a key fills (the jump table and the byte map of the original, read from the listing: keys 3, 5, 6, 8, 0xE,
   0x22 and 0x26 are the only ones that do something; every other key, also 0 and the keys outside 3..0x26, is skipped) */
int BarracksRowOfKey(int32_t key)
{
    switch (key) {
    case 3:
        return 3;
    case 5:
    case 6:
    case 0x26:
        return 2;
    case 8:
        return 1;
    case 0x0E:
        return 4;
    case 0x22:
        return 0;
    default:
        return -1;
    }
}

} /* namespace */

/* 0x52E060 (cdecl, no arguments; ret 0; the result of eax is not read by any caller): see GuiRefreshStatPanels.hpp. The GUI object is read
   once (nothing in between changes it, except the re-read before the final selection, as the original does). */
void CC_CDECL S4R_RefreshStorageStats(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshStatPanels::StorageBusyFlag() = 1;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CStorageBuildingRole::StatRace());
    const int32_t type = static_cast<int8_t>(CStorageBuildingRole::StatTypeLow());

    gui->SetImages(kStorageDialog, kStorageImageCtrl, game::GuiKindImages::StatisticImage(race, type, 0), 0);
    gui->SetText(kStorageDialog, kStorageTypeTextCtrl, game::GuiKindImages::TypeText(race, type));

    char buf[0x20];

    /* count 1: a signed byte shown as "%u" */
    const int32_t statValue = static_cast<int8_t>(CStorageBuildingRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(statValue));
    gui->SetText(kStorageDialog, kStorageCount1Ctrl, buf);

    /* count 0: "+%u" and shown above 0; otherwise only hidden (no text change) */
    const int32_t statIncrease = static_cast<int8_t>(CStorageBuildingRole::StatCount0());
    if (statIncrease > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(statIncrease));
        gui->SetText(kStorageDialog, kStorageCount0Ctrl, buf);
        gui->SetControlVisibility(kStorageDialog, kStorageCount0Ctrl, true);
    } else {
        gui->SetControlVisibility(kStorageDialog, kStorageCount0Ctrl, false);
    }

    /* the working flag selects the control when it is 0; the byte B shows it */
    gui->SelectControl(kStorageDialog, kStorageWorkingCtrl, CStorageBuildingRole::StatWorking() == 0);
    gui->SetControlVisibility(kStorageDialog, kStorageWorkingCtrl, CStorageBuildingRole::StatByteB() != 0);

    for (int i = 0; i < kStoragePairCount; ++i)
        StorageRow(gui, i, buf);

    const bool pending = ::GuiRefreshStatPanels::StoragePendingFlag() != 0;
    ::GuiRefreshStatPanels::StorageBusyFlag() = 0;
    if (pending) {
        engine::IGuiEngine::Current()->SelectControl(kStorageDialog, kStoragePendingSelectCtrl, true);
        ::GuiRefreshStatPanels::StoragePendingFlag() = 0;
    }
}

/* 0x526F00 (cdecl, no arguments; ret 0; the result of eax is not read by any caller): see GuiRefreshStatPanels.hpp. */
void CC_CDECL S4R_RefreshBarracksStats(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshStatPanels::BarracksBusyFlag() = 1;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CBarrackRole::StatRace());
    const int32_t type = static_cast<int8_t>(CBarrackRole::StatTypeLow());

    gui->SetImages(kBarracksDialog, kBarracksImageCtrl, game::GuiKindImages::StatisticImage(race, type, 0), 0);
    gui->SetText(kBarracksDialog, kBarracksTypeTextCtrl, game::GuiKindImages::TypeText(race, type));

    char buf[0x20];

    /* count 1: a signed byte shown as "%u" */
    const int32_t statValue = static_cast<int8_t>(CBarrackRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(statValue));
    gui->SetText(kBarracksDialog, kBarracksCount1Ctrl, buf);

    /* count 0: "+%u" and shown above 0; otherwise only hidden */
    const int32_t statIncrease = static_cast<int8_t>(CBarrackRole::StatCount0());
    if (statIncrease > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(statIncrease));
        gui->SetText(kBarracksDialog, kBarracksCount0Ctrl, buf);
        gui->SetControlVisibility(kBarracksDialog, kBarracksCount0Ctrl, true);
    } else {
        gui->SetControlVisibility(kBarracksDialog, kBarracksCount0Ctrl, false);
    }

    /* the working flag selects the control when it is 0; the byte B shows it */
    gui->SelectControl(kBarracksDialog, kBarracksWorkingCtrl, CBarrackRole::StatWorking() == 0);
    gui->SetControlVisibility(kBarracksDialog, kBarracksWorkingCtrl, CBarrackRole::StatByteB() != 0);

    /* the controls 0x14F and 0x14E (row 2 of the table) are hidden before the rows are filled */
    gui->SetControlVisibility(kBarracksDialog, BarracksRowTextCtrl(2), false);
    gui->SetControlVisibility(kBarracksDialog, BarracksRowImageCtrl(2), false);

    for (int r = 0; r < kBarracksRowCount; ++r) {
        const int32_t key = BarracksPairKey(r);
        const int slot = BarracksRowOfKey(key);
        if (slot < 0)
            continue;

        const int32_t amount = BarracksPairAmount(r);
        const int32_t textCtrl = BarracksRowTextCtrl(slot);
        const int32_t imageCtrl = BarracksRowImageCtrl(slot);

        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(Magnitude(amount)));
        gui->SetText(kBarracksDialog, textCtrl, buf);
        gui->SetImages(kBarracksDialog, imageCtrl, game::GuiKindImages::MaterialImage(key), 0);
        gui->SetControlVisibility(kBarracksDialog, textCtrl, true);
        gui->SetControlVisibility(kBarracksDialog, imageCtrl, true);
        /* the font calls use the dialog 0xE of the original, with the text control; 1 when the amount is not negative, else 2 */
        gui->SetFontTemplate(kBarracksFontDialog, textCtrl, amount >= 0 ? 1 : 2);
    }

    const bool pending = PendingSelectFlag() != 0;
    ::GuiRefreshStatPanels::BarracksBusyFlag() = 0;
    if (pending) {
        engine::IGuiEngine::Current()->SelectControl(kBarracksDialog, kBarracksPendingSelectCtrl, true);
        PendingSelectFlag() = 0;
    }
}
