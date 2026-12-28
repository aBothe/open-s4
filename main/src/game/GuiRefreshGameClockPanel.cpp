/* game/GuiRefreshGameClockPanel.cpp - 0x5420B0: the game clock and the player table of the end statistic on dialog 0x16.
   Cdecl, no arguments, ret 0. Called by S4R_RefreshGameClock (GuiRefreshGameClock.cpp).

   Written from the listing (the original's SEH frame is not reproduced; no exception can leave the body here).
   The text manager (0xA32A3C) must exist, else nothing happens. The flag 0xA161B4 selects the layout:
     flag == 0: team view. For teams 1 and 2 the first player with that team gets its row (name = "Team n", colours
                and races hidden); the stat grid shows the team values of the kind table; rows 3..8 are then hidden.
     flag != 0: player view. Each player 1..8 gets its row (hidden when above NumPlayers) and the statistic grid,
                font template 1 when the player's count equals the highest count of the others, else 2. */
#include "game/statistics/CStatistic.hpp"
#include "game/states/campaigns/CStateMD2Briefing.hpp"
#include "s4.h"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "engine/IGuiEngine.hpp"
#include "game/CEndStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "game/GuiRefreshGameClock.hpp"
#include "engine/ForBuild.hpp"
#include "resources/CTextManager.hpp"

namespace {

const int kDialog = 0x16;   /* the dialog of the clock and the player table */
const int kRows = 8;        /* rows of the table: players 1..8, row = player - 1 */
const int kColumns = 7;     /* statistic columns: the kinds of the kind table; the grid is int[8][7] */
const int kIcons = 8;       /* icon controls, one per kind of the kind table */

/* the per-row control ids: tables of 8 ints (0x20 bytes apart) */
int NameCtrl(int row) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE38) + 4u * row); }
int ColorCtrl(int row) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE58) + 4u * row); }
int TeamCtrl(int row) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE78) + 4u * row); }
int RaceCtrl(int row) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE98) + 4u * row); }
int StatusCtrl(int row) { return GAME_VAR(int, EXE_ADDRESS(0x005FEEB8) + 4u * row); }
int IconCtrl(int i) { return GAME_VAR(int, EXE_ADDRESS(0x005FEED8) + 4u * i); }
/* the statistic grid: int[8][7] (rows of 28 bytes) */
int GridCell(int row, int col) { return GAME_VAR(int, EXE_ADDRESS(0x005FED04) + 4u * (row * kColumns + col)); }
/* the images of the colour, team and race values */
int ColorImage(int value) { return GAME_VAR(int, EXE_ADDRESS(0x005FEDE4) + 4u * value); }
int TeamImage(int value) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE00) + 4u * value); }
int RaceImage(int value) { return GAME_VAR(int, EXE_ADDRESS(0x005FEE24) + 4u * value); }
/* the kind table: entries of 12 bytes { kind, value of team 1 (+4), value of team 2 (+8) } */
int KindOf(int entry) { return GAME_VAR(int, EXE_ADDRESS(0x007949B8) + 12u * entry); }
int TeamValue1(int entry) { return GAME_VAR(int, EXE_ADDRESS(0x007949BC) + 12u * entry); }
int TeamValue2(int entry) { return GAME_VAR(int, EXE_ADDRESS(0x007949C0) + 12u * entry); }
/* the tooltips of a kind: records of 20 bytes, the two texts at -4 and 0 from 0x5FE9B8 */
int KindTipA(int kind) { return GAME_VAR(int, EXE_ADDRESS(0x005FE9B4) + 20u * static_cast<uint32_t>(kind)); }
int KindTipB(int kind) { return GAME_VAR(int, EXE_ADDRESS(0x005FE9B8) + 20u * static_cast<uint32_t>(kind)); }

game::CEndStatistic &Stat() { return game::CEndStatistic::Instance(); }

/* 0x5FDC58: the float that scales the game time in seconds to the clock (name is a guess from its use) */
const float &ClockScaleFactor() { static const float value = 0x1.0624de0000000p-10f; /* 0.001000000047 */ return value; }

/* 0x5FECE8: the int the original also hides with each row 3..8 (32-byte stride; a quirk kept as it is) */
int &GridOverlapWord(int player) { return GAME_VAR(int, EXE_ADDRESS(0x005FECE8) + 32u * static_cast<uint32_t>(player)); }

/* 0x542FB0 (cdecl, one argument: the kind; returns the image id of the icon) */
int32_t IconImage(int32_t kind) { return S4R_CStateMD2Briefing_TextIdOf(kind); }

/* 0x4B8F00 (thiscall on the end statistic, ret 8): the count of a kind for a player */
int32_t KindCount(int player, int kind) {
    return static_cast<int32_t>(S4R_CStatistic_KindCount(reinterpret_cast<game::statistics::CStatistic *>(&Stat()), static_cast<uint32_t>(player),
                                                     static_cast<uint32_t>(kind)));
}

/* the clock: the game time in seconds, scaled by 71 / 1000 (float at 0x5FDC58), as h:m:s */
void SetClockText(::engine::IGuiEngine *gui) {
    const uint32_t scaled = 71u * static_cast<uint32_t>(Stat().GameTime());
    const long double ms = static_cast<long double>(scaled) * static_cast<long double>(ClockScaleFactor());
    const uint32_t t = static_cast<uint32_t>(static_cast<int64_t>(ms));
    char buf[0x32];
    crt_snprintf(buf, sizeof(buf), "%02u:%02u:%02u", t / 3600u, (t / 60u) % 60u, t % 60u);
    gui->SetText(kDialog, engine::ForBuild(0x0ACF, 0x0ACE), buf);
}

/* the map name without its path and extension (after the last backslash, up to the first dot after it) */
void SetMapNameText(::engine::IGuiEngine *gui) {
    char mapName[0x400];
    const char *source = Stat().MapName();
    if (source == nullptr) {
        mapName[0] = 0;
    } else {
        size_t n = 0;
        while (source[n] != 0 && n < sizeof(mapName) - 1)
            ++n;
        crt_memmove(mapName, source, n);
        mapName[n] = 0;
        char *base = crt_strrchr(mapName, '\\');
        if (base != nullptr) {
            base += 1;
            char *dot = crt_strchr(base, '.');
            size_t len = 0;
            if (dot != nullptr) {
                len = static_cast<size_t>(dot - base);
            } else {
                while (base[len] != 0)
                    ++len;
            }
            crt_memmove(mapName, base, len);
            mapName[len] = 0;
        }
    }
    gui->SetText(kDialog, engine::ForBuild(0x0ACE, 0x0ACD), mapName);
    /* CRandomMaps::ParseMapName (slot 9, static): true when the name is wrapped in angle brackets (false hides 0xAEB) */
    const bool known = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallParseMapName(mapName, nullptr);
    if (!known)
        gui->SetControlVisibility(kDialog, engine::ForBuild(0x0AEB, 0x0AEA), false);
}

/* the player name as text on the row's name control (the wide string is released at once) */
void SetPlayerNameText(::engine::IGuiEngine *gui, int row, int player) {
    msvc6::MsvcWString name{};
    Stat().PlayerName(&name, player);
    const size_t len = name.len;
    char *text = static_cast<char *>(msvc6::OperatorNew(len + 1));
    crt_wcstombs(text, name.CStr(), len);
    text[len] = 0;
    gui->SetText(kDialog, NameCtrl(row), text);
    msvc6::OperatorDelete(text);
    name.ReleaseShared();
}

/* the status icon of a player's row: no game info, the game's own team, or another team */
void SetStatusIcon(::engine::IGuiEngine *gui, int row, int player) {
    const int ctrl = StatusCtrl(row);
    if (!Stat().HasGameInfo()) {
        gui->SetImages(kDialog, ctrl, 0x0FB, 0);
        gui->SetTooltipID(kDialog, ctrl, 0x35E, 0);
    } else if (Stat().Team(player) == Stat().GameInfo()) {
        gui->SetImages(kDialog, ctrl, 0x0FD, 0);
        gui->SetTooltipID(kDialog, ctrl, 0x36C, 0);
    } else {
        gui->SetImages(kDialog, ctrl, 0x0FC, 0);
        gui->SetTooltipID(kDialog, ctrl, 0x35F, 0);
    }
}

/* the five controls of a row */
void HideRow(::engine::IGuiEngine *gui, int row) {
    gui->SetControlVisibility(kDialog, NameCtrl(row), false);
    gui->SetControlVisibility(kDialog, ColorCtrl(row), false);
    gui->SetControlVisibility(kDialog, RaceCtrl(row), false);
    gui->SetControlVisibility(kDialog, TeamCtrl(row), false);
    gui->SetControlVisibility(kDialog, StatusCtrl(row), false);
}

void HideCells(::engine::IGuiEngine *gui, int row) {
    for (int col = 0; col < kColumns; ++col)
        gui->SetControlVisibility(kDialog, GridCell(row, col), false);
}

/* one statistic cell: visible, font template, the count as text */
void ShowCell(::engine::IGuiEngine *gui, int cell, int font, int32_t value) {
    gui->SetControlVisibility(kDialog, cell, true);
    gui->SetFontTemplate(kDialog, cell, font);
    char text[0x20];
    crt_sprintf(text, "%u", static_cast<unsigned>(value));
    gui->SetText(kDialog, cell, text);
}

/* the team view (flag 0): teams 1 and 2 */
void RefreshTeamView(::engine::IGuiEngine *gui) {
    for (int team = 1; team <= 2; ++team) {
        int player = 0;
        for (int q = 1; q <= kRows; ++q) {
            if (Stat().Team(q) == team) {
                player = q;
                break;
            }
        }
        if (player == 0)
            continue;
        const int row = player - 1;
        gui->SetControlVisibility(kDialog, NameCtrl(row), true);
        gui->SetControlVisibility(kDialog, ColorCtrl(row), false);
        gui->SetControlVisibility(kDialog, RaceCtrl(row), false);
        gui->SetControlVisibility(kDialog, TeamCtrl(row), true);
        gui->SetControlVisibility(kDialog, StatusCtrl(row), true);
        char label[0x64];
        crt_sprintf(label, "Team %d", team);
        gui->SetText(kDialog, NameCtrl(row), label);
        gui->SetImages(kDialog, ColorCtrl(row), ColorImage(Stat().Color(player)), 0);
        gui->SetImages(kDialog, TeamCtrl(row), TeamImage(Stat().Team(player)), 0);
        SetStatusIcon(gui, row, player);
        for (int col = 0; col < kColumns; ++col) {
            const int32_t own = (team == 1) ? TeamValue1(col) : TeamValue2(col);
            const int32_t other = (team == 1) ? TeamValue2(col) : TeamValue1(col);
            const int font = (own >= other) ? 1 : 2;
            ShowCell(gui, GridCell(row, col), font, own);
        }
    }
    /* rows 3..8 are hidden. The original also hides the int at 0x5FECE8 + 32 * player (a 32-byte stride that lands inside
       the grid: a quirk kept as it is) */
    for (int p = 3; p <= kRows; ++p) {
        const int row = p - 1;
        HideRow(gui, row);
        gui->SetControlVisibility(kDialog, GridOverlapWord(p), false);
        HideCells(gui, row);
    }
}

/* the player view (flag set): players 1..8 */
void RefreshPlayerView(::engine::IGuiEngine *gui) {
    const int players = Stat().NumPlayers();
    for (int p = 1; p <= kRows; ++p) {
        const int row = p - 1;
        if (p > players) {
            HideRow(gui, row);
            HideCells(gui, row);
            continue;
        }
        gui->SetControlVisibility(kDialog, NameCtrl(row), true);
        gui->SetControlVisibility(kDialog, ColorCtrl(row), true);
        gui->SetControlVisibility(kDialog, RaceCtrl(row), true);
        gui->SetControlVisibility(kDialog, TeamCtrl(row), true);
        gui->SetControlVisibility(kDialog, StatusCtrl(row), true);
        gui->SetTooltipID(kDialog, NameCtrl(row), 0x368, 0);
        gui->SetTooltipID(kDialog, ColorCtrl(row), 0x355, 0);
        gui->SetTooltipID(kDialog, RaceCtrl(row), 0x369, 0);
        gui->SetTooltipID(kDialog, TeamCtrl(row), 0x36A, 0);
        SetPlayerNameText(gui, row, p);
        gui->SetImages(kDialog, ColorCtrl(row), ColorImage(Stat().Color(p)), 0);
        gui->SetImages(kDialog, RaceCtrl(row), RaceImage(Stat().Race(p)), 0);
        gui->SetImages(kDialog, TeamCtrl(row), TeamImage(Stat().Team(p)), 0);
        SetStatusIcon(gui, row, p);
        for (int col = 0; col < kColumns; ++col) {
            const int kind = KindOf(col);
            const int32_t own = KindCount(p, kind);
            int32_t highestOther = -1;
            for (int q = 1; q <= players; ++q) {
                if (q == p)
                    continue;
                const int32_t v = KindCount(q, kind);
                if (v > highestOther)
                    highestOther = v;
            }
            const int font = (highestOther == own) ? 1 : 2;
            ShowCell(gui, GridCell(row, col), font, own);
        }
    }
}

} /* namespace */

/* 0x5420B0 (cdecl, no arguments; ret 0): see the top of this file. The clock and its icons, the map name and the player
   table. The icon row of eight kinds comes first, then the team or player view by the flag 0xA161B4. */
void CC_CDECL S4R_RefreshGameClockPanel(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    resources::CTextManager *text = resources::CTextManager::Current();

    gui->EnableControl(kDialog, engine::ForBuild(0x0A82, 0x0A81), false);
    gui->SetControlVisibility(kDialog, engine::ForBuild(0x0A82, 0x0A81), false);
    gui->SetTooltipID(kDialog, engine::ForBuild(0x0A78, 0x0A77), 0x353, 0);
    gui->SetTooltipID(kDialog, engine::ForBuild(0x0ACF, 0x0ACE), 0x35D, 0);
    gui->SetTooltipID(kDialog, engine::ForBuild(0x0ACB, 0x0ACA), 0x36B, 0);
    SetClockText(gui);
    gui->SetText(kDialog, engine::ForBuild(0x0ACB, 0x0ACA), text->GetText(0x36B));
    gui->SetText(kDialog, engine::ForBuild(0x0ACC, 0x0ACB), text->GetText(0x360));
    gui->SetText(kDialog, engine::ForBuild(0x0ACD, 0x0ACC), text->GetText(0x35D));
    gui->SetTooltipID(kDialog, engine::ForBuild(0x0ACE, 0x0ACD), 0x360, 0);
    SetMapNameText(gui);

    /* the eight icons: visible, image of the kind, tooltip texts of the kind */
    for (int i = 0; i < kIcons; ++i) {
        const int kind = KindOf(i);
        const int ctrl = IconCtrl(i);
        gui->SetControlVisibility(kDialog, ctrl, true);
        gui->SetImages(kDialog, ctrl, IconImage(kind), 0);
        gui->SetTooltipID(kDialog, ctrl, KindTipA(kind), KindTipB(kind));
    }

    if (::GuiRefreshGameClock::ClockFlag() == 0)
        RefreshTeamView(gui);
    else
        RefreshPlayerView(gui);
}
