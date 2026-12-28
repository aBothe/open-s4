/*
 * CStateEndStatistic_Statistic.cpp - the two functions that fill the end statistic dialog (0xD): InitStatistic 0x5413E0
 * (the header texts and the eight player rows) and UpdateStatistic 0x540CF0 (the value columns of the chosen page). Both
 * are cdecl without arguments; no caller reads eax. The EH frame of 0x5413E0 (handler 0x5BBD9C) only releases the player
 * name while unwinding and is not reproduced.
 * The CStatistic getters 0x4B8FD0, 0x4B9260, 0x4BA1C0, 0x4BA1F0 and 0x4BA230 are called as members of the statistic.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_string.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ForBuild.hpp"
#include "resources/CTextManager.hpp"
#include "game/CEndStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "msvc6_crt.h"

using ::game::CEndStatistic;
using ::game::states::menus::CStateEndStatistic;

#define ES_DIALOG          0x0D
#define ES_PERCENT         ("%") /* "%" */

/* control ids of the eight rows, indexed by player - 1 */
#define ES_CTRL(address)   (reinterpret_cast<const int *>(address))
/* image ids, indexed by the value */


static engine::IGuiEngine *Gui() { return engine::IGuiEngine::Current(); }
static const char *Text(int id) { return resources::CTextManager::Current()->GetText(id); }

/* the number as text in the 16-byte buffer */
static const char *Number(int value, char *buffer) { return crt_itoa(value, buffer, 10); }

/* a value scaled by 256 as a percentage with its sign */
static const char *Percent(int value, char *buffer)
{
    char *text = crt_itoa((int)((unsigned)value * 100u) >> 8, buffer, 10);
    strcat(text, ES_PERCENT);
    return text;
}

// Origin (inferred): compiler-generated from ordinary C++: fild qword, fmul by 0.001f, _ftol in UpdateStatistic (0x540CF0)
// Float to int: _ftol truncation
/* milliseconds = ticks * 71; the original multiplies the unsigned product by 0.001f on the x87 stack and truncates with
 * the game's _ftol (0x5B043E) */
static const float &ThousandthFactor() { static const float value = 0x1.0624de0000000p-10f; /* 0.001000000047 */ return value; }

static uint32_t SecondsOfTicks(uint32_t ticks)
{
    const uint64_t milliseconds = (uint32_t)(ticks * 71u);
    uint32_t low, high;
    void *ftol = reinterpret_cast<void *>(EXE_ADDRESS(0x005B043E));
    __asm__ __volatile__("fildq %3\n\t"
                         "fmuls %4\n\t"
                         "call *%2"
                         : "=a"(low), "=d"(high), "+c"(ftol)
                         : "m"(milliseconds), "m"(ThousandthFactor())
                         : "cc", "memory");
    return low;
}

/* the two ratios in a player's block (scaled by 256): CEndStatistic +0x219C for player 1, 0x1128 bytes per player */
static const int *RatioRecord(const CEndStatistic &stats, int player)
{
    return reinterpret_cast<const int *>(reinterpret_cast<const char *>(&stats) + 0x219C + 0x1128 * (player - 1));
}

namespace game::states::menus {

/* 0x540CF0 (cdecl, no arguments; plain ret): the value columns. With the flag at 0xA161B2 set: a score per player (the
 * highest in a second font), two counters, two percentages and another counter; else six counters. */
void CC_CDECL CStateEndStatistic::UpdateStatistic()
{
    char *buffer = static_cast<char *>(game_new(0x10));
    CEndStatistic &stats = CEndStatistic::Instance();
    if (CStateEndStatistic::StrengthPage() != 0) {
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA67, 0xA66), 0x367, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA68, 0xA67), 0x362, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA69, 0xA68), 0x364, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6A, 0xA69), 0x363, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6B, 0xA6A), 0x365, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6C, 0xA6B), 0xADD, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA67, 0xA66), 0xF6, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA68, 0xA67), 0xF1, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA69, 0xA68), 0xF3, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6A, 0xA69), 0xF2, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6B, 0xA6A), 0xF4, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6C, 0xA6B), 0x14D, 0);

        /* all eight players are scored, also those without a row */
        int scores[8];
        int best = 0;
        for (int player = 1; player <= 8; ++player) {
            unsigned sum = stats.PlayerSlotWordAB8(player, 0xE);
            sum += stats.PlayerWord220(player);
            sum += stats.PlayerSumSlotWord114Classes1To6(player);
            const unsigned kills = stats.PlayerKind1ByAttackerTotal(player);
            sum = kills * 5u + sum * 2u;
            sum += stats.PlayerSumAtADC(player);
            sum += stats.PlayerSumAtAE0(player);
            sum += stats.PlayerWord1068(player);
            sum += stats.PlayerWord760(player);
            const int score = (int)sum / 10;
            if (score > best)
                best = score;
            scores[player - 1] = score;
        }

        for (int player = 1; player <= 8; ++player) {
            const int hidden = CStateEndStatistic::FirstHidden();
            if (player > stats.NumPlayers() - hidden)
                continue;
            const int row = player - 1;
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column0()[row], Number((int)stats.PlayerSumSlotWord114Classes1To6(player), buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column1()[row], Number((int)stats.PlayerKind1ByAttackerTotal(player), buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column2()[row], Percent(RatioRecord(stats, player)[1], buffer));
            Gui()->SetFontTemplate(ES_DIALOG, CStateEndStatistic::Score()[row], scores[row] != best ? 1 : 0);
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Score()[row], Number(scores[row], buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column3()[row], Percent(RatioRecord(stats, player)[0], buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column4()[row], Number((int)stats.PlayerSumAt6CC(player), buffer));
        }
    } else {
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA67, 0xA66), 0x35C, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA68, 0xA67), 0x357, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA69, 0xA68), 0x359, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6A, 0xA69), 0x35B, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6B, 0xA6A), 0x358, 0);
        Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA6C, 0xA6B), 0x35A, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA67, 0xA66), 0xF0, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA68, 0xA67), 0xEB, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA69, 0xA68), 0xED, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6A, 0xA69), 0xEF, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6B, 0xA6A), 0xEC, 0);
        Gui()->SetImages(ES_DIALOG, engine::ForBuild(0xA6C, 0xA6B), 0xEE, 0);

        for (int player = 1; player <= 8; ++player) {
            const int hidden = CStateEndStatistic::FirstHidden();
            if (player > stats.NumPlayers() - hidden)
                continue;
            const int row = player - 1;
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column0()[row], Number((int)stats.PlayerWord220(player), buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column1()[row], Number((int)stats.PlayerWord760(player), buffer));
            char *text = crt_itoa((int)stats.PlayerMaxDisplayStrength(player), buffer, 10);
            strcat(text, ES_PERCENT);
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column2()[row], text);
            Gui()->SetFontTemplate(ES_DIALOG, CStateEndStatistic::Score()[row], 3);
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Score()[row], Number((int)stats.PlayerWord1068(player), buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column3()[row], Number((int)stats.PlayerSumAtAE0(player), buffer));
            Gui()->SetText(ES_DIALOG, CStateEndStatistic::Column4()[row], Number((int)stats.PlayerSumAtADC(player), buffer));
        }
    }
    game_delete(buffer);
}

/* 0x5413E0 (cdecl, no arguments; plain ret): the game time, the header texts, the map's file name without path and
 * extension, then a row per player (name, colour, race, team and the winner or loser icon) and the value columns.
 * Nothing happens without the text manager. */
void CC_CDECL CStateEndStatistic::InitStatistic()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    CEndStatistic &stats = CEndStatistic::Instance();

    const uint32_t seconds = SecondsOfTicks((uint32_t)stats.GameTime());
    char time[0x34];
    crt_snprintf(time, 0x32, "%02u:%02u:%02u", /* "%02u:%02u:%02u" */
                seconds / 3600u, (seconds / 60u) % 60u, seconds % 60u);

    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA18, 0xA17), 0x356, 0);
    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA19, 0xA18), 0x361, 0);
    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA07, 0xA06), 0x353, 0);
    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA66, 0xA65), 0x35D, 0);
    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA62, 0xA61), 0x36B, 0);
    Gui()->SetText(ES_DIALOG, engine::ForBuild(0xA66, 0xA65), time);
    const char *label = Text(0x36B);
    Gui()->SetText(ES_DIALOG, engine::ForBuild(0xA62, 0xA61), label);
    label = Text(0x360);
    Gui()->SetText(ES_DIALOG, engine::ForBuild(0xA63, 0xA62), label);
    label = Text(0x35D);
    Gui()->SetText(ES_DIALOG, engine::ForBuild(0xA64, 0xA63), label);
    Gui()->SetTooltipID(ES_DIALOG, engine::ForBuild(0xA65, 0xA64), 0x360, 0);

    char map[0x400];
    if (stats.MapName() != nullptr) {
        strcpy(map, stats.MapName());
        char *name = crt_strrchr(map, '\\');
        if (name != nullptr) {
            ++name;
            char *end = crt_strchr(name, '.');
            if (end == nullptr)
                end = name + strlen(name);
            const unsigned length = (unsigned)(end - name);
            crt_strncpy(map, name, length);
            map[length] = 0;
        }
    } else {
        map[0] = 0;
    }
    Gui()->SetText(ES_DIALOG, engine::ForBuild(0xA65, 0xA64), map);
    if (!static_cast<CRandomMaps *>(CStateEndStatistic::Obj65D6D0())->CallParseMapName(map, nullptr))
        Gui()->SetControlVisibility(ES_DIALOG, engine::ForBuild(0xA71, 0xA70), false);

    for (int player = 1; player <= 8; ++player) {
        const int row = player - 1;
        const int hidden = CStateEndStatistic::FirstHidden();
        if (player > stats.NumPlayers() - hidden) {
            Gui()->SetControlVisibility(ES_DIALOG, CStateEndStatistic::Name()[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, CStateEndStatistic::Color()[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, CStateEndStatistic::Race()[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, CStateEndStatistic::Team()[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, CStateEndStatistic::Winner()[row], false);
            continue;
        }
        Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Name()[row], 0x368, 0);
        Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Color()[row], 0x355, 0);
        Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Race()[row], 0x369, 0);
        Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Team()[row], 0x36A, 0);

        msvc6::MsvcWString name;
        stats.PlayerName(&name, player);
        char *narrow = static_cast<char *>(game_new(name.len + 1));
        crt_wcstombs(narrow, name.CStr(), name.len);
        narrow[name.len] = 0;
        Gui()->SetText(ES_DIALOG, CStateEndStatistic::Name()[row], narrow);
        game_delete(narrow);

        Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Color()[row], CStateEndStatistic::ColorImage()[stats.Color(player)], 0);
        Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Race()[row], CStateEndStatistic::RaceImage()[stats.Race(player)], 0);
        Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Team()[row], CStateEndStatistic::TeamImage()[stats.Team(player)], 0);
        if (!stats.HasGameInfo()) {
            Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Winner()[row], 0xFB, 0);
            Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Winner()[row], 0x35E, 0);
        } else {
            const int team = stats.Team(player);
            if (team == stats.GameInfo()) {
                Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Winner()[row], 0xFD, 0);
                Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Winner()[row], 0x36C, 0);
            } else {
                Gui()->SetImages(ES_DIALOG, CStateEndStatistic::Winner()[row], 0xFC, 0);
                Gui()->SetTooltipID(ES_DIALOG, CStateEndStatistic::Winner()[row], 0x35F, 0);
            }
        }
        name.Free(); /* the inline release of a wide string: the count byte before the buffer, the block at ptr - 2 */
    }

    UpdateStatistic();
}

}
