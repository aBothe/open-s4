/* game/states/lobby/CStateLobbyGameSettings_RedrawDialog.cpp - 0x5394C0 (cdecl, no arguments; ret 0): the redraw of the network
 * game settings dialog. It shows, hides, enables and fills the dialog's controls from the CGameSettings object (0x7B65C0), the
 * eight player records (the array at 0x7B765C, stride 0x838) and the summary record (0x7B7618). The slot table at 0x5FDD30 has
 * one row of eleven control ids per player (t[0] to t[10]); the value tables after it give the image and text ids.
 *
 * Called by the dialog procedure (LobbyGameSettingsDialogProc.cpp), by Update (CStateLobbyGameSettings_Update.cpp), and by the
 * map load step (CStateLobbyLoadMP.cpp), all by address; the hook of 0x5394C0 in dllmain.cpp runs this code.
 * The original's SEH frame guards only temporary strings that stay empty (their destruction changes nothing), so it is not
 * reproduced, and the erase of the empty temporary at the end is left out.
 *
 * Names of the control ids and of the flags are guesses: they are named by the rule that drives them (see RedrawDialog).
 */
#include "s4.h"
#include "msvc6_crt.h"
#include "Win32Imports.h"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/SLobbyPlayerSlot.hpp"

namespace game::states::lobby {

namespace {

using Lobby = CStateLobbyGameSettings;
using Slot = SLobbyPlayerSlot;

/* the slot table: eight rows of eleven dwords (0x2C bytes) at 0x5FDD30, one row per player */
constexpr uintptr_t kSlotRowTable = 0x005FDD30;
constexpr int       kSlotRowWords = 11;
constexpr int       kSlotRowCount = 8;
constexpr int       kSettingsSlotCount = 8; /* the entries of CGameSettings::m_21c that the local player is searched in */

/* value tables (dwords) indexed by a player's field */
constexpr uintptr_t kTeamImageTable = 0x005FDE90;      /* by team */
constexpr uintptr_t kStartSlotImageTable = 0x005FDEB0; /* by start slot */
constexpr uintptr_t kRaceImageTable = 0x005FDED4;      /* by race */
constexpr uintptr_t kState28ImageTable = 0x005FDEEC;   /* by state28 */
constexpr uintptr_t kValue2CImageTable = 0x005FDEFC;   /* by value2C */
/* rows of three dwords by player type (type * 12 bytes): the first image, the second image, the tooltip text id */
constexpr uintptr_t kPlayerTypeTable = 0x005FDF18;

/* texts of the game's data: "-" (no value), "%u" and "%u / %u" */
constexpr uintptr_t kDashText = 0x00661524;
constexpr uintptr_t kNumberText = 0x0062CC14;
constexpr uintptr_t kNumberPairText = 0x00661528;

/* the player type value that is a computer (CGameSettings: 1 human, 2 and 3 computer) */
constexpr int32_t kHumanPlayerType = 1;

/* the value that a control's enable flag is compared with in the local player's index table (m_1ac) */
constexpr int32_t kNoValue = 6;

/* the dialog's text buffer for wcstombs and wsprintfA (0x100 bytes in the original frame) */
constexpr int kTextBufferSize = 0x100;

/* the global byte of the dialog that is set while the redraw runs (0xA1585A) */
uint8_t &OpenBusy() { return GAME_VAR(uint8_t, 0x00A1585A); }

int32_t Dialog() { return ::GuiRefresh::SettingsPageDialog(); }
::engine::IGuiEngine *GuiEngine() { return ::engine::IGuiEngine::Current(); }
::game::CGameSettings *Settings() { return ::game::CGameSettings::Current(); }
Slot *Slots() { return reinterpret_cast<Slot *>(Lobby::Records()); }

/* the local player's index (0x4F1530; -1 without a session) */
int LocalPlayer() { return ::game::CGameSettings::FindLocalPlayerIndex(); }

const int32_t *SlotRow(int player) { return reinterpret_cast<const int32_t *>(kSlotRowTable) + kSlotRowWords * player; }

int32_t TableEntry(uintptr_t table, int index) { return reinterpret_cast<const int32_t *>(table)[index]; }
int32_t TypeImage(int32_t type) { return TableEntry(kPlayerTypeTable, 3 * type); }
int32_t TypeSecondImage(int32_t type) { return TableEntry(kPlayerTypeTable, 3 * type + 1); }
int32_t TypeTooltip(int32_t type) { return TableEntry(kPlayerTypeTable, 3 * type + 2); }

const char *GameText(uintptr_t address) { return reinterpret_cast<const char *>(address); }

bool IsComputerType(int32_t type) { return type == 2 || type == 3; }

/* the wide text of a player's name (or the summary's name) as a narrow text: wcstombs(text, wide, 0x100), then SetText */
void SetWideText(int32_t dialog, int32_t control, const wchar_t *wide)
{
    char text[kTextBufferSize];
    crt_wcstombs(text, wide, kTextBufferSize);
    GuiEngine()->SetText(dialog, control, text);
}

/* the apply flags of the summary record: 0x7B76C0 (ApplyOnDtor) and m_0AB (0x7B76C3) are both clear */
bool NoApplyPending()
{
    return Lobby::ApplyOnDtor() == 0 && Lobby::SummaryRecord().m_0ab == 0;
}

/* a slot is selected, no apply is pending and the selected player is not a computer (enables the two selection buttons) */
bool SelectedPlayerIsNotComputer()
{
    if (!NoApplyPending() || Lobby::SelectedSlot() < 0)
        return false;
    return !IsComputerType(Slots()[Lobby::SelectedSlot()].playerType);
}

/* the player is the local one (FindLocalPlayerIndex is called again, as the original calls it at each decision) */
bool IsLocalPlayer(int player)
{
    return player == LocalPlayer();
}

/* the enable of a player's toggle when a settings slot holds the local player (the found slot is not -1) */
bool ToggleEnabledWhenMatched(int player, int found)
{
    if (Settings()->m_1ac[LocalPlayer()] == kNoValue)
        return false;
    return IsLocalPlayer(player) || player == found;
}

/* the enable of a player's toggle when no settings slot holds the local player (found is -1) */
bool ToggleEnabledWhenUnmatched(int player)
{
    ::game::CGameSettings *settings = Settings();
    if (settings->m_isSavegame != 0 || settings->m_isComputerSlot[player] != 0)
        return IsLocalPlayer(player);
    if (settings->m_1ac[LocalPlayer()] == kNoValue)
        return IsLocalPlayer(player);
    if (settings->m_1ac[player] == kNoValue && !IsComputerType(settings->m_playerType[player]) && settings->m_1a0[player] == 0)
        return IsLocalPlayer(player);
    if (settings->m_usePlayerName2 == 0)
        return true;
    if (Slots()[LocalPlayer()].team == Slots()[player].team)
        return true;
    return IsLocalPlayer(player);
}

/* a player whose record is closed: the controls of the row except the toggle are hidden; the type images and the slot number */
void RedrawClosedRow(int player, const int32_t *row)
{
    for (int part = 1; part < kSlotRowWords; ++part)
        GuiEngine()->SetControlVisibility(Dialog(), row[part], false);
    const Slot &slot = Slots()[player];
    const int32_t type = slot.playerType;
    GuiEngine()->SetImages(Dialog(), row[9], TypeImage(type), TypeSecondImage(type));
    GuiEngine()->SetTooltipID(Dialog(), row[9], TypeTooltip(type), 0);
    GuiEngine()->SetControlVisibility(Dialog(), row[9], true);
    GuiEngine()->EnableControl(Dialog(), row[9], Lobby::SkipFlag7672() != 0 && slot.isFreeSlot != 0);
    S4R_RefreshSlotNumbers(player);
}

/* a player whose record is open: every control of the row is shown and filled from the record */
void RedrawOpenRow(int player, const int32_t *row)
{
    const Slot &slot = Slots()[player];

    /* the own flag: for the selected row only; a computer with the skip flag, or a human that is the local player */
    bool ownFlag = false;
    if (Lobby::SelectedSlot() >= 0) {
        if (IsComputerType(slot.playerType))
            ownFlag = Lobby::SkipFlag7672() != 0;
        else if (slot.playerType == kHumanPlayerType)
            ownFlag = IsLocalPlayer(player);
    }

    const int32_t font = player != Lobby::SelectedSlot() && ownFlag ? 9 : 7;
    GuiEngine()->SetFontTemplate(Dialog(), row[2], font);
    GuiEngine()->EnableControl(Dialog(), row[2], ownFlag);
    for (int part = 0; part < kSlotRowWords; ++part)
        GuiEngine()->SetControlVisibility(Dialog(), row[part], true);

    GuiEngine()->SetImages(Dialog(), row[1], TableEntry(kTeamImageTable, slot.team), 0);
    SetWideText(Dialog(), row[2], slot.name.CStr());
    GuiEngine()->SetImages(Dialog(), row[3], TableEntry(kRaceImageTable, slot.race), 0);
    GuiEngine()->SetImages(Dialog(), row[4], TableEntry(kStartSlotImageTable, slot.startSlot), 0);
    const int32_t logo = Lobby::SkipApply() != 0 ? Lobby::SummaryRecord().m_logos[player] : player;
    GuiEngine()->SetUserLogoImage(Dialog(), row[5], logo);

    char text[kTextBufferSize];
    if (slot.value24 != 0)
        winapi::user32::wsprintfA(text, GameText(kNumberText), slot.value24);
    else
        __builtin_memcpy(text, GameText(kDashText), 2); /* "-" with its terminator */
    GuiEngine()->SetText(Dialog(), row[6], text);

    GuiEngine()->SetImages(Dialog(), row[7], TableEntry(kState28ImageTable, slot.state28), 0);
    GuiEngine()->SetImages(Dialog(), row[8], TableEntry(kValue2CImageTable, slot.value2C), 0);
    GuiEngine()->SetImages(Dialog(), row[9], TypeImage(slot.playerType), TypeSecondImage(slot.playerType));
    GuiEngine()->SetTooltipID(Dialog(), row[9], TypeTooltip(slot.playerType), 0);
    GuiEngine()->EnableControl(Dialog(), row[9],
                               ownFlag && slot.isLocal == 0 && slot.isFreeSlot != 0 && Lobby::SkipFlag7672() != 0);
    S4R_RefreshSlotNumbers(player);
    GuiEngine()->SetControlVisibility(Dialog(), row[10],
                                      slot.playerType == kHumanPlayerType && slot.isLocal == 0 && Lobby::SkipFlag7672() != 0);
}

/* one player's row: the toggle is shown and enabled by the local-player rule, then the closed or open layout */
void RedrawPlayerRow(int player)
{
    const int32_t *row = SlotRow(player);
    GuiEngine()->SetControlVisibility(Dialog(), row[0], true);

    /* the last settings slot (m_21c) that holds the local player's index; -1 when none does */
    int found = -1;
    for (int index = 0; index < kSettingsSlotCount; ++index) {
        if (Settings()->m_21c[index] == LocalPlayer())
            found = index;
    }
    const bool toggleEnabled = found == -1 ? ToggleEnabledWhenUnmatched(player) : ToggleEnabledWhenMatched(player, found);
    GuiEngine()->EnableControl(Dialog(), row[0], toggleEnabled);

    if (Slots()[player].closed != 0)
        RedrawClosedRow(player, row);
    else
        RedrawOpenRow(player, row);
}

} /* namespace */

/* 0x5394c0 (cdecl, no arguments; ret 0) */
void CC_CDECL CStateLobbyGameSettings::RedrawDialog()
{
    OpenBusy() = 1;

    /* the local toggle of the settings screen */
    if (Lobby::SkipFlag7672() != 0 && Lobby::SkipApply() == 0)
        GuiEngine()->SetControlVisibility(Dialog(), 0x8C4, false);
    GuiEngine()->EnableControl(Dialog(), 0x8C4, Lobby::LastCode() != 0);

    /* the selected slot becomes the local player's index when the settings' type of it is 1, or without the skip flag */
    if (Settings()->m_playerType[Lobby::SelectedSlot()] == kHumanPlayerType || Lobby::SkipFlag7672() == 0)
        Lobby::SelectedSlot() = LocalPlayer();

    /* the controls of the dialog's buttons: enabled or shown by the apply and summary flags (the controls' meanings are not known) */
    Lobby::Record &summary = Lobby::SummaryRecord();
    GuiEngine()->EnableControl(Dialog(), 0x85D, Lobby::CodeFlag() != 0);
    GuiEngine()->SetControlVisibility(Dialog(), 0x8C5, summary.m_095 != 0);
    GuiEngine()->EnableControl(Dialog(), 0x887, summary.m_058 == 0 && NoApplyPending());
    GuiEngine()->EnableControl(Dialog(), 0x886, summary.m_058 == 0 && NoApplyPending());
    GuiEngine()->EnableControl(Dialog(), 0x885, summary.m_059 == 0 && NoApplyPending());
    GuiEngine()->EnableControl(Dialog(), 0x884, summary.m_059 == 0 && NoApplyPending());
    GuiEngine()->SetControlVisibility(Dialog(), 0x889, NoApplyPending());
    GuiEngine()->EnableControl(Dialog(), 0x888, NoApplyPending());
    GuiEngine()->EnableControl(Dialog(), 0x88A, SelectedPlayerIsNotComputer());
    GuiEngine()->SetControlVisibility(Dialog(), 0x88B, SelectedPlayerIsNotComputer());
    GuiEngine()->SetControlVisibility(Dialog(), 0x85E, Lobby::SkipFlag7672() != 0);
    GuiEngine()->EnableControl(Dialog(), 0x85E, Lobby::LobbyReadyFlag() != 0);
    if (Lobby::SkipFlag7672() == 0)
        GuiEngine()->SetControlVisibility(Dialog(), 0x85D, summary.m_05c != 1);

    /* the summary texts: the settings' name (wide), the text of record 14, the map size, the second text, "%u / %u" */
    SetWideText(Dialog(), 0x861, summary.m_name.CStr());
    GuiEngine()->SetText(Dialog(), 0x868, summary.m_text14.CStr());
    char text[kTextBufferSize];
    winapi::user32::wsprintfA(text, GameText(kNumberText), summary.m_054);
    GuiEngine()->SetText(Dialog(), 0x862, text);
    GuiEngine()->SetText(Dialog(), 0x860, summary.m_text24.CStr());
    winapi::user32::wsprintfA(text, GameText(kNumberPairText), summary.m_048, summary.m_04c);
    GuiEngine()->SetText(Dialog(), 0x85F, text);

    /* the selected player's images (none without a selection) and the user logo */
    const Slot *chosen = Lobby::SelectedSlot() >= 0 ? &Slots()[Lobby::SelectedSlot()] : nullptr;
    GuiEngine()->SetImages(Dialog(), 0x88D, chosen ? TableEntry(kStartSlotImageTable, chosen->startSlot) : 0, 0);
    GuiEngine()->SetImages(Dialog(), 0x883, chosen ? TableEntry(kRaceImageTable, chosen->race) : 0, 0);
    GuiEngine()->SetImages(Dialog(), 0x88C, chosen ? TableEntry(kTeamImageTable, chosen->team) : 0, 0);
    GuiEngine()->SetUserLogoImage(Dialog(), 0x8D0, chosen ? chosen->logo : 0);

    /* the eight player rows; a row past the summary's player count is hidden */
    for (int player = 0; player < kSlotRowCount; ++player) {
        if (player >= summary.m_050) {
            const int32_t *row = SlotRow(player);
            for (int part = 0; part < kSlotRowWords; ++part)
                GuiEngine()->SetControlVisibility(Dialog(), row[part], false);
            continue;
        }
        RedrawPlayerRow(player);
    }

    OpenBusy() = 0;
}

} /* namespace game::states::lobby */

/* 0x5394c0 (hook entry; cdecl, no arguments) */
void CC_CDECL S4R_CStateLobbyGameSettings_RedrawDialog()
{
    ::game::states::lobby::CStateLobbyGameSettings::RedrawDialog();
    S4R_NO_TAIL_JUMP();
}
