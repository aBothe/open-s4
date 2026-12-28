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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/statistics/CPlayerStatisticLegend.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/CGameType.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6_crt.h"
#include "msvc6_string.h"

namespace game::statistics {

namespace {

/* 0x661570: the title text of both panels; 0x66149C: the second title text of dialog 0x1C */
const uintptr_t kTitleText = EXE_ADDRESS(0x00661570);
const uintptr_t kSecondTitleText = EXE_ADDRESS(0x0066149C);
const uintptr_t kCurrentPlayer = EXE_ADDRESS(0x007D2080);
const uintptr_t kPlayerCount = EXE_ADDRESS(0x007D207C);
const uintptr_t kTeamTable = EXE_ADDRESS(0x008076DC);
const uintptr_t kRecords = EXE_ADDRESS(0x007D19E0);
const uintptr_t kHiddenCount = EXE_ADDRESS(0x0079F3A4);
const uintptr_t kNameCopy = EXE_ADDRESS(0x0056ACF0);

constexpr uintptr_t kRecordSize = 0x30;
constexpr uintptr_t kRecordPlayer = 0x14;
constexpr uintptr_t kRowStride = 12;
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

/* the rows of the legend; the title texts are already set. labelBase is the control table of the panel, pairBase its image pairs */
void RefreshRows(CPlayerStatisticGraph &graph, int dialog, uintptr_t labelBase, uintptr_t pairBase)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();

    /* reset: no players, the first eight entries of the player list are -1, the eight visibility flags are 0 */
    graph.playerCount = 0;
    for (int k = 0; k < kRowCount; ++k)
        graph.players[k] = -1;
    for (int k = 0; k < kRowCount; ++k)
        graph.visible[k] = 0;

    const int32_t current = ReadInt(kCurrentPlayer);
    const int32_t currentTeam = ReadInt(kTeamTable + 4 * static_cast<uintptr_t>(current));
    const int32_t count = ReadInt(kPlayerCount);

    for (int32_t i = 1; i <= count; ++i) {
        const uintptr_t recordAddr = kRecords + kRecordSize * static_cast<uintptr_t>(i - 1);
        char text[kTextSize];
        if (CGameType::Current()->notSinglePlayer != 0) {
            /* only the players of the current player's team get a row */
            if (ReadInt(kTeamTable + 4 * static_cast<uintptr_t>(i)) != currentTeam)
                continue;
            const uintptr_t player = static_cast<uintptr_t>(ReadInt(recordAddr + kRecordPlayer));
            ConvertName(recordAddr, text);
            const int32_t row = graph.playerCount;
            graph.players[row] = i;
            const uintptr_t rowAddr = labelBase + kRowStride * static_cast<uintptr_t>(row);
            gui->SetText(dialog, ReadInt(rowAddr), text);
            gui->SetImages(dialog, ReadInt(rowAddr + 4), ReadInt(pairBase + 8 * player + 4), ReadInt(pairBase + 8 * player));
            gui->SetControlVisibility(dialog, ReadInt(rowAddr), true);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 4), true);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 8), true);
            ++graph.playerCount;
        } else {
            /* single player: the last (count - hidden) players are skipped; the row is the player's own index i - 1 */
            if (i - 1 >= count - ReadInt(kHiddenCount))
                continue;
            graph.players[graph.playerCount] = i;
            ++graph.playerCount;
            const uintptr_t player = static_cast<uintptr_t>(ReadInt(recordAddr + kRecordPlayer));
            ConvertName(recordAddr, text);
            const uintptr_t rowAddr = labelBase + kRowStride * static_cast<uintptr_t>(i - 1);
            gui->SetText(dialog, ReadInt(rowAddr), text);
            gui->SetImages(dialog, ReadInt(rowAddr + 4), ReadInt(pairBase + 8 * player + 4), ReadInt(pairBase + 8 * player));
            gui->SetControlVisibility(dialog, ReadInt(rowAddr), true);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 4), true);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 8), true);
        }
    }

    /* the rows that have a player are selected, the others hidden */
    for (int k = 0; k < kRowCount; ++k) {
        const uintptr_t rowAddr = labelBase + kRowStride * static_cast<uintptr_t>(k);
        if (k < graph.playerCount) {
            gui->SelectControl(dialog, ReadInt(rowAddr + 4), true);
        } else {
            gui->SetControlVisibility(dialog, ReadInt(rowAddr), false);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 4), false);
            gui->SetControlVisibility(dialog, ReadInt(rowAddr + 8), false);
        }
    }
}

/* 0x56A990: dialog 0x4B, the title on control 0x60C */
void RefreshLegend4B()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine::Current()->SetText(0x4B, 0x60C, reinterpret_cast<const char *>(kTitleText));
    RefreshRows(CPlayerStatisticGraph::Panel4B(), 0x4B, EXE_ADDRESS(0x006617B4), EXE_ADDRESS(0x00661814));
}

/* 0x56C170: dialog 0x1C, the titles on controls 0x638 and 0x63C */
void RefreshLegend1C()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x1C, 0x638, reinterpret_cast<const char *>(kTitleText));
    gui->SetText(0x1C, 0x63C, reinterpret_cast<const char *>(kSecondTitleText));
    RefreshRows(CPlayerStatisticGraph::Panel1C(), 0x1C, EXE_ADDRESS(0x00661854), EXE_ADDRESS(0x006618B4));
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
