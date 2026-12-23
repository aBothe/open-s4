/*
 * CStateEndStatistic_Statistic.cpp - the two functions that fill the end statistic dialog (0xD): InitStatistic 0x5413E0
 * (the header texts and the eight player rows) and UpdateStatistic 0x540CF0 (the value columns of the chosen page). Both
 * are cdecl without arguments; no caller reads eax. The EH frame of 0x5413E0 (handler 0x5BBD9C) only releases the player
 * name while unwinding and is not reproduced.
 * Still original, called by address: 0x4B8FD0, 0x4B9260, 0x4BA1C0, 0x4BA1F0 and 0x4BA230 (CStatistic getters).
 */
#include "s4.h"
#include "msvc6_string.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CEndStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"

using ::game::CEndStatistic;
using ::game::states::menus::CStateEndStatistic;

#define ES_DIALOG          0x0D
#define ES_OBJ_65D6D0      GAME_VAR(void *, 0x0065D6D0)
#define ES_FIRST_HIDDEN    GAME_VAR(int, 0x007936AC)   /* subtracted from the player count: the rows shown */
#define ES_PERCENT         (reinterpret_cast<const char *>(0x0066149C)) /* "%" */
#define g_esStrengthPage   GAME_VAR(uint8_t, 0x00A161B2) /* set by the 0xA18 / 0xA19 buttons */

/* control ids of the eight rows, indexed by player - 1 */
#define ES_CTRL(address)   (reinterpret_cast<const int *>(address))
#define ES_NAME            ES_CTRL(0x005FE834)
#define ES_COLOR           ES_CTRL(0x005FE854)
#define ES_TEAM            ES_CTRL(0x005FE874)
#define ES_RACE            ES_CTRL(0x005FE894)
#define ES_WINNER          ES_CTRL(0x005FE8B4)
#define ES_COLUMN0         ES_CTRL(0x005FE720)
#define ES_COLUMN1         ES_CTRL(0x005FE740)
#define ES_COLUMN2         ES_CTRL(0x005FE760)
#define ES_COLUMN3         ES_CTRL(0x005FE780)
#define ES_COLUMN4         ES_CTRL(0x005FE7A0)
#define ES_SCORE           ES_CTRL(0x005FE7C0)
/* image ids, indexed by the value */
#define ES_COLOR_IMAGE     ES_CTRL(0x005FE7E0)
#define ES_TEAM_IMAGE      ES_CTRL(0x005FE7FC)
#define ES_RACE_IMAGE      ES_CTRL(0x005FE820)

#define ES_Stat8FD0        ((int (CC_THISCALL *)(void *, int, int))0x004B8FD0)
#define ES_Stat9260        ((int (CC_THISCALL *)(void *, int))0x004B9260)
#define ES_StatA1C0        ((int (CC_THISCALL *)(void *, int))0x004BA1C0)
#define ES_StatA1F0        ((int (CC_THISCALL *)(void *, int))0x004BA1F0)
#define ES_StatA230        ((int (CC_THISCALL *)(void *, int))0x004BA230)

#define ES_snprintf        ((int (CC_CDECL *)(char *, unsigned, const char *, ...))IAT_PTR(0x005C1770))
#define ES_itoa            ((char *(CC_CDECL *)(int, char *, int))IAT_PTR(0x005C160C))
#define ES_strrchr         ((char *(CC_CDECL *)(const char *, int))IAT_PTR(0x005C16F4))
#define ES_strchr          ((char *(CC_CDECL *)(const char *, int))IAT_PTR(0x005C16F8))
#define ES_strncpy         ((char *(CC_CDECL *)(char *, const char *, unsigned))IAT_PTR(0x005C1744))
#define ES_wcstombs        ((unsigned (CC_CDECL *)(char *, const wchar_t *, unsigned))IAT_PTR(0x005C1728))

static engine::IGuiEngine *Gui() { return engine::IGuiEngine::Current(); }
static const char *Text(int id) { return resources::CTextManager::Current()->GetText(id); }

/* the number as text in the 16-byte buffer */
static const char *Number(int value, char *buffer) { return ES_itoa(value, buffer, 10); }

/* a value scaled by 256 as a percentage with its sign */
static const char *Percent(int value, char *buffer)
{
    char *text = ES_itoa((int)((unsigned)value * 100u) >> 8, buffer, 10);
    strcat(text, ES_PERCENT);
    return text;
}

/* milliseconds = ticks * 71; the original multiplies the unsigned product by 0.001f on the x87 stack and truncates with
 * the game's _ftol (0x5B043E) */
static uint32_t SecondsOfTicks(uint32_t ticks)
{
    const uint64_t milliseconds = (uint32_t)(ticks * 71u);
    uint32_t low, high;
    void *ftol = reinterpret_cast<void *>(0x005B043E);
    __asm__ __volatile__("fildq %3\n\t"
                         "fmuls %4\n\t"
                         "call *%2"
                         : "=a"(low), "=d"(high), "+c"(ftol)
                         : "m"(milliseconds), "m"(*reinterpret_cast<const float *>(0x005FDC58))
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
    if (g_esStrengthPage != 0) {
        Gui()->SetTooltipID(ES_DIALOG, 0xA67, 0x367, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA68, 0x362, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA69, 0x364, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6A, 0x363, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6B, 0x365, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6C, 0xADD, 0);
        Gui()->SetImages(ES_DIALOG, 0xA67, 0xF6, 0);
        Gui()->SetImages(ES_DIALOG, 0xA68, 0xF1, 0);
        Gui()->SetImages(ES_DIALOG, 0xA69, 0xF3, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6A, 0xF2, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6B, 0xF4, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6C, 0x14D, 0);

        /* all eight players are scored, also those without a row */
        int scores[8];
        int best = 0;
        for (int player = 1; player <= 8; ++player) {
            unsigned sum = (unsigned)ES_Stat8FD0(&stats, player, 0xE);
            sum += stats.PlayerWord220(player);
            sum += (unsigned)ES_Stat9260(&stats, player);
            const unsigned kills = stats.PlayerKind1ByAttackerTotal(player);
            sum = kills * 5u + sum * 2u;
            sum += (unsigned)ES_StatA230(&stats, player);
            sum += (unsigned)ES_StatA1F0(&stats, player);
            sum += stats.PlayerWord1068(player);
            sum += stats.PlayerWord760(player);
            const int score = (int)sum / 10;
            if (score > best)
                best = score;
            scores[player - 1] = score;
        }

        for (int player = 1; player <= 8; ++player) {
            const int hidden = ES_FIRST_HIDDEN;
            if (player > stats.NumPlayers() - hidden)
                continue;
            const int row = player - 1;
            Gui()->SetText(ES_DIALOG, ES_COLUMN0[row], Number(ES_Stat9260(&stats, player), buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN1[row], Number((int)stats.PlayerKind1ByAttackerTotal(player), buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN2[row], Percent(RatioRecord(stats, player)[1], buffer));
            Gui()->SetFontTemplate(ES_DIALOG, ES_SCORE[row], scores[row] != best ? 1 : 0);
            Gui()->SetText(ES_DIALOG, ES_SCORE[row], Number(scores[row], buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN3[row], Percent(RatioRecord(stats, player)[0], buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN4[row], Number(ES_StatA1C0(&stats, player), buffer));
        }
    } else {
        Gui()->SetTooltipID(ES_DIALOG, 0xA67, 0x35C, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA68, 0x357, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA69, 0x359, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6A, 0x35B, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6B, 0x358, 0);
        Gui()->SetTooltipID(ES_DIALOG, 0xA6C, 0x35A, 0);
        Gui()->SetImages(ES_DIALOG, 0xA67, 0xF0, 0);
        Gui()->SetImages(ES_DIALOG, 0xA68, 0xEB, 0);
        Gui()->SetImages(ES_DIALOG, 0xA69, 0xED, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6A, 0xEF, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6B, 0xEC, 0);
        Gui()->SetImages(ES_DIALOG, 0xA6C, 0xEE, 0);

        for (int player = 1; player <= 8; ++player) {
            const int hidden = ES_FIRST_HIDDEN;
            if (player > stats.NumPlayers() - hidden)
                continue;
            const int row = player - 1;
            Gui()->SetText(ES_DIALOG, ES_COLUMN0[row], Number((int)stats.PlayerWord220(player), buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN1[row], Number((int)stats.PlayerWord760(player), buffer));
            char *text = ES_itoa((int)stats.PlayerMaxDisplayStrength(player), buffer, 10);
            strcat(text, ES_PERCENT);
            Gui()->SetText(ES_DIALOG, ES_COLUMN2[row], text);
            Gui()->SetFontTemplate(ES_DIALOG, ES_SCORE[row], 3);
            Gui()->SetText(ES_DIALOG, ES_SCORE[row], Number((int)stats.PlayerWord1068(player), buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN3[row], Number(ES_StatA1F0(&stats, player), buffer));
            Gui()->SetText(ES_DIALOG, ES_COLUMN4[row], Number(ES_StatA230(&stats, player), buffer));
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
    ES_snprintf(time, 0x32, reinterpret_cast<const char *>(0x0066148C), /* "%02u:%02u:%02u" */
                seconds / 3600u, (seconds / 60u) % 60u, seconds % 60u);

    Gui()->SetTooltipID(ES_DIALOG, 0xA18, 0x356, 0);
    Gui()->SetTooltipID(ES_DIALOG, 0xA19, 0x361, 0);
    Gui()->SetTooltipID(ES_DIALOG, 0xA07, 0x353, 0);
    Gui()->SetTooltipID(ES_DIALOG, 0xA66, 0x35D, 0);
    Gui()->SetTooltipID(ES_DIALOG, 0xA62, 0x36B, 0);
    Gui()->SetText(ES_DIALOG, 0xA66, time);
    const char *label = Text(0x36B);
    Gui()->SetText(ES_DIALOG, 0xA62, label);
    label = Text(0x360);
    Gui()->SetText(ES_DIALOG, 0xA63, label);
    label = Text(0x35D);
    Gui()->SetText(ES_DIALOG, 0xA64, label);
    Gui()->SetTooltipID(ES_DIALOG, 0xA65, 0x360, 0);

    char map[0x400];
    if (stats.MapName() != nullptr) {
        strcpy(map, stats.MapName());
        char *name = ES_strrchr(map, '\\');
        if (name != nullptr) {
            ++name;
            char *end = ES_strchr(name, '.');
            if (end == nullptr)
                end = name + strlen(name);
            const unsigned length = (unsigned)(end - name);
            ES_strncpy(map, name, length);
            map[length] = 0;
        }
    } else {
        map[0] = 0;
    }
    Gui()->SetText(ES_DIALOG, 0xA65, map);
    void *object = ES_OBJ_65D6D0;
    if (!((bool (CC_THISCALL *)(void *, const char *, void *))VFUNC(object, 9))(object, map, nullptr))
        Gui()->SetControlVisibility(ES_DIALOG, 0xA71, false);

    for (int player = 1; player <= 8; ++player) {
        const int row = player - 1;
        const int hidden = ES_FIRST_HIDDEN;
        if (player > stats.NumPlayers() - hidden) {
            Gui()->SetControlVisibility(ES_DIALOG, ES_NAME[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, ES_COLOR[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, ES_RACE[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, ES_TEAM[row], false);
            Gui()->SetControlVisibility(ES_DIALOG, ES_WINNER[row], false);
            continue;
        }
        Gui()->SetTooltipID(ES_DIALOG, ES_NAME[row], 0x368, 0);
        Gui()->SetTooltipID(ES_DIALOG, ES_COLOR[row], 0x355, 0);
        Gui()->SetTooltipID(ES_DIALOG, ES_RACE[row], 0x369, 0);
        Gui()->SetTooltipID(ES_DIALOG, ES_TEAM[row], 0x36A, 0);

        msvc6::MsvcWString name;
        stats.PlayerName(&name, player);
        char *narrow = static_cast<char *>(game_new(name.len + 1));
        ES_wcstombs(narrow, name.CStr(), name.len);
        narrow[name.len] = 0;
        Gui()->SetText(ES_DIALOG, ES_NAME[row], narrow);
        game_delete(narrow);

        Gui()->SetImages(ES_DIALOG, ES_COLOR[row], ES_COLOR_IMAGE[stats.Color(player)], 0);
        Gui()->SetImages(ES_DIALOG, ES_RACE[row], ES_RACE_IMAGE[stats.Race(player)], 0);
        Gui()->SetImages(ES_DIALOG, ES_TEAM[row], ES_TEAM_IMAGE[stats.Team(player)], 0);
        if (!stats.HasGameInfo()) {
            Gui()->SetImages(ES_DIALOG, ES_WINNER[row], 0xFB, 0);
            Gui()->SetTooltipID(ES_DIALOG, ES_WINNER[row], 0x35E, 0);
        } else {
            const int team = stats.Team(player);
            if (team == stats.GameInfo()) {
                Gui()->SetImages(ES_DIALOG, ES_WINNER[row], 0xFD, 0);
                Gui()->SetTooltipID(ES_DIALOG, ES_WINNER[row], 0x36C, 0);
            } else {
                Gui()->SetImages(ES_DIALOG, ES_WINNER[row], 0xFC, 0);
                Gui()->SetTooltipID(ES_DIALOG, ES_WINNER[row], 0x35F, 0);
            }
        }
        name.Free(); /* the inline release of a wide string: the count byte before the buffer, the block at ptr - 2 */
    }

    UpdateStatistic();
}

}
