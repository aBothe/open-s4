/* game/statistics/CPlayerStatisticLegend.cpp - 0x56A990 (dialog 0x4B) and 0x56C170 (dialog 0x1C): the player legend of the statistic graph
   panels. Both bodies are the same code with other controls, tables and title texts (see the two panel functions below).

   Globals (guessed names; addresses in the comments):
     0x7D2080  the current player (index 1..count)
     0x7D207C  the number of players
     0x8076DC  the team of each player, index 1..count (4 bytes each)
     0x7D19E0  the player records, 0x30 bytes each, record 0 is player 1; the player index is at +0x14, the name is copied by 0x56ACF0
     0x79F3A4  a count set by a script command (0x485190); in a single player game the last (count - this) players get no row
     0x6617B4 / 0x661854  the control table of the rows, 12 bytes each: label, image, third control
     0x661814 / 0x6618B4  the image pair of each player, 8 bytes each (the values at +0 and +4) */
#include "game/PlayerTeams.hpp"
#include "game/CPlayerManager.hpp"
#include "game/statistics/CStatistic.hpp"
#include "s4.h"
#include "game/statistics/CPlayerStatisticLegend.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/CGameType.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "game/info/CPlayerInfo.hpp"

namespace game::statistics {

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x661570: the title text of both panels */
const char kTitleText[] = "0";
/* 0x66149C: the second title text of dialog 0x1C */
const char kSecondTitleText[] = "%";
/* 0x6617B4: the label rows of dialog 0x4B, 8 rows of three dwords (12 bytes) */
const int32_t kLabelRows4B[24] = {
    0x05FB, 0x05F3, 0x0603, 0x05FC, 0x05F4, 0x0604, 0x05FD, 0x05F5,
    0x0605, 0x05FE, 0x05F6, 0x0606, 0x05FF, 0x05F7, 0x0607, 0x0600,
    0x05F8, 0x0608, 0x0601, 0x05F9, 0x0609, 0x0602, 0x05FA, 0x060A,
};
/* 0x661854: the label rows of dialog 0x1C, 8 rows of three dwords (12 bytes) */
const int32_t kLabelRows1C[24] = {
    0x0627, 0x061F, 0x062F, 0x0628, 0x0620, 0x0630, 0x0629, 0x0621,
    0x0631, 0x062A, 0x0622, 0x0632, 0x062B, 0x0623, 0x0633, 0x062C,
    0x0624, 0x0634, 0x062D, 0x0625, 0x0635, 0x062E, 0x0626, 0x0636,
};
/* 0x661814 and 0x6618B4: the image pair of each player colour */
constexpr int32_t kImagePairs4B[16] = {
    154, 153, 152, 151, 150, 149, 148, 147,
    146, 145, 144, 143, 142, 141, 140, 136,
};
constexpr int32_t kImagePairs1C[16] = {
    154, 153, 152, 151, 150, 149, 148, 147,
    146, 145, 144, 143, 142, 141, 140, 136,
};
// END GENERATED FROM S4_Main.exe

const auto kNameCopy = &S4R_CPlayerInfo_CopyNameTo; /* 0x56ACF0 */

constexpr uintptr_t kRecordPlayer = 0x14;
constexpr int kRowCount = 8;
constexpr int kTextSize = 0x100;

/* 0x56ACF0 (thiscall: the record in ecx, the out pointer on the stack, ret 4; returns the out pointer): copies the record's name, a
 * std::wstring at +0x18 of the record, into the wstring at the out pointer */
typedef uint8_t *(CC_THISCALL *CopyRecordNameFn)(const void *record, uint8_t *out);

int32_t ReadInt(uintptr_t address)
{
    return *reinterpret_cast<const int32_t *>(address);
}

/* the name of a record as the text of its row: the copy of the name, converted with wcstombs (256 bytes), then the copy is released
 * (the buffer's count byte: operator delete at 0 or 0xFF, else decremented) */
void ConvertName(uintptr_t record, char (&text)[kTextSize])
{
    alignas(4) uint8_t copy[sizeof(msvc6::MsvcWString)];
    reinterpret_cast<CopyRecordNameFn>(kNameCopy)(reinterpret_cast<const void *>(record), copy);
    msvc6::MsvcWString &name = *reinterpret_cast<msvc6::MsvcWString *>(copy);
    crt_wcstombs(text, name.CStr(), kTextSize);
    name.ReleaseShared();
}

/* the rows of the legend; the title texts are already set. labelRows is the generated control table of the panel (three ids per
   row), pairs its image pairs */
void RefreshRows(CPlayerStatisticGraph &graph, int dialog, const int32_t *labelRows, const int32_t *pairs)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();

    /* reset: no players, the first eight entries of the player list are -1, the eight visibility flags are 0 */
    graph.playerCount = 0;
    for (int k = 0; k < kRowCount; ++k)
        graph.players[k] = -1;
    for (int k = 0; k < kRowCount; ++k)
        graph.visible[k] = 0;

    const int32_t current = ::game::CPlayerManager::LocalPlayer();
    const int32_t currentTeam = ::game::PlayerTeams::State().team[current];
    const int32_t count = ::game::CPlayerManager::NumPlayers();

    for (int32_t i = 1; i <= count; ++i) {
        const uintptr_t recordAddr = reinterpret_cast<uintptr_t>(&::game::CPlayerManager::Info(i));
        char text[kTextSize];
        if (CGameType::Current()->notSinglePlayer != 0) {
            /* only the players of the current player's team get a row */
            if (::game::PlayerTeams::State().team[i] != currentTeam)
                continue;
            const uintptr_t player = static_cast<uintptr_t>(ReadInt(recordAddr + kRecordPlayer));
            ConvertName(recordAddr, text);
            const int32_t row = graph.playerCount;
            graph.players[row] = i;
            const int32_t *const rowAddr = labelRows + 3 * row;
            gui->SetText(dialog, rowAddr[0], text);
            gui->SetImages(dialog, rowAddr[1], pairs[2 * player + 1], pairs[2 * player]);
            gui->SetControlVisibility(dialog, rowAddr[0], true);
            gui->SetControlVisibility(dialog, rowAddr[1], true);
            gui->SetControlVisibility(dialog, rowAddr[2], true);
            ++graph.playerCount;
        } else {
            /* single player: the last (count - hidden) players are skipped; the row is the player's own index i - 1 */
            if (i - 1 >= count - game::statistics::CStatistic::Instance().tail)
                continue;
            graph.players[graph.playerCount] = i;
            ++graph.playerCount;
            const uintptr_t player = static_cast<uintptr_t>(ReadInt(recordAddr + kRecordPlayer));
            ConvertName(recordAddr, text);
            const int32_t *const rowAddr = labelRows + 3 * (i - 1);
            gui->SetText(dialog, rowAddr[0], text);
            gui->SetImages(dialog, rowAddr[1], pairs[2 * player + 1], pairs[2 * player]);
            gui->SetControlVisibility(dialog, rowAddr[0], true);
            gui->SetControlVisibility(dialog, rowAddr[1], true);
            gui->SetControlVisibility(dialog, rowAddr[2], true);
        }
    }

    /* the rows that have a player are selected, the others hidden */
    for (int k = 0; k < kRowCount; ++k) {
        const int32_t *const rowAddr = labelRows + 3 * k;
        if (k < graph.playerCount) {
            gui->SelectControl(dialog, rowAddr[1], true);
        } else {
            gui->SetControlVisibility(dialog, rowAddr[0], false);
            gui->SetControlVisibility(dialog, rowAddr[1], false);
            gui->SetControlVisibility(dialog, rowAddr[2], false);
        }
    }
}

/* 0x56A990: dialog 0x4B, the title on control 0x60C */
void RefreshLegend4B()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(0x4B, 0x60C, kTitleText);
    RefreshRows(CPlayerStatisticGraph::Panel4B(), 0x4B, kLabelRows4B, kImagePairs4B);
}

/* 0x56C170: dialog 0x1C, the titles on controls 0x638 and 0x63C */
void RefreshLegend1C()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x1C, 0x638, kTitleText);
    gui->SetText(0x1C, 0x63C, kSecondTitleText);
    RefreshRows(CPlayerStatisticGraph::Panel1C(), 0x1C, kLabelRows1C, kImagePairs1C);
}

} /* namespace */

/* the two bodies, for the hook thunks below */
void RefreshLegendPanel4B() { RefreshLegend4B(); }
void RefreshLegendPanel1C() { RefreshLegend1C(); }

} /* namespace game::statistics */

/* 0x56A990 (cdecl, no arguments; ret 0): the legend of dialog 0x4B */
void CC_CDECL S4R_CPlayerStatisticGraph_RefreshLegend4B()
{
    game::statistics::RefreshLegendPanel4B();
    S4R_NO_TAIL_JUMP();
}

/* 0x56C170 (cdecl, no arguments; ret 0): the legend of dialog 0x1C */
void CC_CDECL S4R_CPlayerStatisticGraph_RefreshLegend1C()
{
    game::statistics::RefreshLegendPanel1C();
    S4R_NO_TAIL_JUMP();
}
