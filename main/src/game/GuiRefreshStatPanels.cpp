/* game/GuiRefreshStatPanels.cpp - GUI refresh of the statistic panels of the storage (0x52E060, dialog 0x17) and of the barracks (0x526F00,
   dialog 0x16). Both are the refresh of the side bar entries after the building's slot 22 (CStorageBuildingRole::Slot22 and
   CBarrackRole::Slot22 write the statistic bytes read here). The two helpers 0x5706B0 (image of the statistic) and 0x571A90 (text of the
   type) and the image helper 0x572190 are called at their original addresses. The listing of both functions was checked line by line.
   Bytes named "pending" (0xA0950B, 0xA094F1) are the flags that ask for one selection at the end; they are not named by the original. */
#include "s4.h"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CBarrackRole;
using game::roles::buildings::CStorageBuildingRole;

namespace {

/* ---- helpers of the original (cdecl) ---- */

/* 0x5706B0 (cdecl, three arguments; the caller pops them): the image of the statistic for the race and the type. The original pushes a
   fourth zero before the call; it stays on the stack and is the image2 argument of SetImages, so the callers pass zero there. */
int32_t StatImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t)>(static_cast<uintptr_t>(0x005706B0u))(race, type, 0);
}

/* 0x571A90 (cdecl, two arguments): the text of the type, the race first, as the original pushes them */
const char *StatTypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(static_cast<uintptr_t>(0x00571A90u))(race, type);
}

/* 0x572190 (cdecl, one argument): the image index of a key (the kind of the listed object) */
int32_t KeyImage(int32_t key)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t)>(static_cast<uintptr_t>(0x00572190u))(key);
}

/* ---- the constant strings and the flags ---- */

/* 0x660A44 = "+%u" (read-only data): the count above 0 */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

int32_t Magnitude(int32_t value) { return value < 0 ? -value : value; }

/* the busy byte of the storage refresh (0xA09508: 1 while it runs; the event handler reads it) and its pending selection (0xA0950B) */
uint8_t &StorageBusyFlag() { return GAME_VAR(uint8_t, 0x00A09508); }
uint8_t &StoragePendingFlag() { return GAME_VAR(uint8_t, 0x00A0950B); }

/* the busy byte of the barracks refresh (0xA094CC) and its pending selection (0xA094F1) */
uint8_t &BarracksBusyFlag() { return GAME_VAR(uint8_t, 0x00A094CC); }
uint8_t &BarracksPendingFlag() { return GAME_VAR(uint8_t, 0x00A094F1); }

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
int32_t StoragePairKey(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>(0x007945ACu) + 2u * static_cast<uintptr_t>(i)); }
int32_t StoragePairAmount(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>(0x007945ADu) + 2u * static_cast<uintptr_t>(i)); }

/* the control rows of the pairs: 8 bytes each at 0x5FC368, the text control at +0 and the image control at +4 (the original reads the
   text control at esi-4 and the image control at esi, with esi = 0x5FC36C + 8 * row) */
int32_t StorageRowTextCtrl(int i) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005FC368u) + 8u * static_cast<uintptr_t>(i)); }
int32_t StorageRowImageCtrl(int i) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005FC36Cu) + 8u * static_cast<uintptr_t>(i)); }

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
    gui->SetImages(kStorageDialog, imageCtrl, KeyImage(key), 0);
    gui->SetTooltipID(kStorageDialog, imageCtrl, StorageTooltipText(key), StorageTooltipText2(key));
    gui->SetControlVisibility(kStorageDialog, textCtrl, true);
    gui->SetControlVisibility(kStorageDialog, imageCtrl, true);
    if (amount >= 0)
        gui->SetFontTemplate(kStorageDialog, textCtrl, 1);
    else
        gui->SetFontTemplate(kStorageDialog, imageCtrl, 2);
    StoragePendingFlag() = 0;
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
int32_t BarracksRowTextCtrl(int i) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005F9898u) + 8u * static_cast<uintptr_t>(i)); }
int32_t BarracksRowImageCtrl(int i) { return GAME_VAR(int32_t, static_cast<uintptr_t>(0x005F989Cu) + 8u * static_cast<uintptr_t>(i)); }

/* the five listed pairs at 0x794244: byte +0 is the key (slot 15 of the listed object, written by CBarrackRole::Slot22), byte +1 the
   amount (health) */
int32_t BarracksPairKey(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>(0x00794244u) + 2u * static_cast<uintptr_t>(i)); }
int32_t BarracksPairAmount(int i) { return GAME_VAR(int8_t, static_cast<uintptr_t>(0x00794245u) + 2u * static_cast<uintptr_t>(i)); }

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
    StorageBusyFlag() = 1;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CStorageBuildingRole::StatRace());
    const int32_t type = static_cast<int8_t>(CStorageBuildingRole::StatTypeLow());

    gui->SetImages(kStorageDialog, kStorageImageCtrl, StatImage(race, type), 0);
    gui->SetText(kStorageDialog, kStorageTypeTextCtrl, StatTypeText(race, type));

    char buf[0x20];

    /* count 1: a signed byte shown as "%u" */
    const int32_t count1 = static_cast<int8_t>(CStorageBuildingRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count1));
    gui->SetText(kStorageDialog, kStorageCount1Ctrl, buf);

    /* count 0: "+%u" and shown above 0; otherwise only hidden (no text change) */
    const int32_t count0 = static_cast<int8_t>(CStorageBuildingRole::StatCount0());
    if (count0 > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(count0));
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

    const bool pending = StoragePendingFlag() != 0;
    StorageBusyFlag() = 0;
    if (pending) {
        engine::IGuiEngine::Current()->SelectControl(kStorageDialog, kStoragePendingSelectCtrl, true);
        StoragePendingFlag() = 0;
    }
}

/* 0x526F00 (cdecl, no arguments; ret 0; the result of eax is not read by any caller): see GuiRefreshStatPanels.hpp. */
void CC_CDECL S4R_RefreshBarracksStats(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    BarracksBusyFlag() = 1;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CBarrackRole::StatRace());
    const int32_t type = static_cast<int8_t>(CBarrackRole::StatTypeLow());

    gui->SetImages(kBarracksDialog, kBarracksImageCtrl, StatImage(race, type), 0);
    gui->SetText(kBarracksDialog, kBarracksTypeTextCtrl, StatTypeText(race, type));

    char buf[0x20];

    /* count 1: a signed byte shown as "%u" */
    const int32_t count1 = static_cast<int8_t>(CBarrackRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count1));
    gui->SetText(kBarracksDialog, kBarracksCount1Ctrl, buf);

    /* count 0: "+%u" and shown above 0; otherwise only hidden */
    const int32_t count0 = static_cast<int8_t>(CBarrackRole::StatCount0());
    if (count0 > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(count0));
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
        gui->SetImages(kBarracksDialog, imageCtrl, KeyImage(key), 0);
        gui->SetControlVisibility(kBarracksDialog, textCtrl, true);
        gui->SetControlVisibility(kBarracksDialog, imageCtrl, true);
        /* the font calls use the dialog 0xE of the original, with the text control; 1 when the amount is not negative, else 2 */
        gui->SetFontTemplate(kBarracksFontDialog, textCtrl, amount >= 0 ? 1 : 2);
    }

    const bool pending = BarracksPendingFlag() != 0;
    BarracksBusyFlag() = 0;
    if (pending) {
        engine::IGuiEngine::Current()->SelectControl(kBarracksDialog, kBarracksPendingSelectCtrl, true);
        BarracksPendingFlag() = 0;
    }
}
