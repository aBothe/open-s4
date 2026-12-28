/*
 * CStateEndStatistic_InitDetails.cpp - InitDetails 0x535C60 (cdecl, one argument: the player; plain ret): fills the rows of the
 * details dialog (0x15) of the end statistic for one player. It is called by CStateEndStatistic::HandleEvent (the details
 * command) with the player index of the event. It calls SetDetailHeaders and SetDetailRows (CStateEndStatistic_Details.cpp).
 *
 * The rows are written in order into the table StatDetailEntry::Table(); the row cursor is the original's ebp. The rows depend
 * on the race of the player (CEndStatistic::Race): race 3 has its own rows at the start, the switch on the race adds the rows of
 * the race (cases 0..4; other races add nothing), and the rows of the chosen player end with the time of the game (ticks from
 * the player's word at +0x106C, or the game time when that word is zero), the player's name and the images.
 * The EH frame of the original only releases the player name while unwinding and is reproduced by the local object's destructor.
 * The original's writes to the caller's stack ([esp+0x80] and [esp+0x84]) are not reproduced.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_string.h"
#include "msvc6_crt.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CEndStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/StatDetailEntry.hpp"
#include "game/RaceKind.hpp"

using ::game::CEndStatistic;
using ::game::states::menus::CStateEndStatistic;
using ::game::states::menus::StatDetailEntry;

namespace game::states::menus {

namespace {

#define IDS_DIALOG          0x15 /* the details dialog */
#define IDS_ROWS_MAX        100  /* entries of the table (StatDetailEntry::Table) */

/* the text of a table id */
const char *Text(int id) { return resources::CTextManager::Current()->GetText(id); }

/* the literal line of dashes (0x6614A0) */
const char *Dashes() { return "----------------------------------------------------------------------------------------------------------------------"; }

/* the "%" suffix (0x66149C) */
const char *PercentSign() { return "%"; }

/* the three image tables of the players, indexed by the colour, the race and the team of the player (0x5FDC04, 0x5FDC44, 0x5FDC20) */
const int *ColorIcons() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FDC04)); }
const int *RaceIcons() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FDC44)); }
const int *TeamIcons() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FDC20)); }

/* the player's word at +0x106C of its block (0x4BA280); the getter is not named in CStatistic yet. The blocks are 0x1128 bytes */
uint32_t PlayerWord106C(const game::statistics::CStatistic &stats, uint32_t player)
{
    return stats.PlayerWord106C(player);
}

namespace {

/* the float 0.001 that scales the milliseconds to seconds (0x5FDC58; the same constant as the statistic's) */
const float &ThousandthFactor() { return GAME_VAR(const float, EXE_ADDRESS(0x005FDC58u)); }

} /* namespace */

/* milliseconds = ticks * 71, times 0.001f on the x87 stack, truncated by the game's _ftol (0x5B043E); the same as the statistic's
 * SecondsOfTicks (CStateEndStatistic_Statistic.cpp) */
uint32_t SecondsOfTicks(uint32_t ticks)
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

/* the writer of the rows: the next row index (the original's ebp) and the number as text */
class DetailRows {
public:
    DetailRows(CEndStatistic &stats, int player) : stats_(stats), player_(player), next_(0) {}

    int Next() const { return next_; }

    /* one row: first text, second text (nullptr: keep the row's second text), font (negative: keep the row's font) */
    void Put(const char *first, const char *second, int font = -1)
    {
        StatDetailEntry &entry = StatDetailEntry::Table()[next_];
        entry.first.Assign(first);
        if (second != nullptr)
            entry.second.Assign(second);
        if (font >= 0)
            entry.font = font;
        ++next_;
    }

    /* an empty row (both texts empty) */
    void Blank() { Put("", ""); }

    /* a row with a text and a value (or nullptr: no value) */
    void Entry(int id, const char *second, int font = -1) { Put(Text(id), second, font); }

    /* the number as text, in the row buffer; valid until the next call */
    const char *Number(int value) { return crt_itoa(value, buf_, 10); }

    /* the number followed by "%" */
    const char *Percent(int value)
    {
        crt_itoa(value, buf_, 10);
        strcat(buf_, PercentSign());
        return buf_;
    }

    CEndStatistic &Stats() const { return stats_; }
    int Player() const { return player_; }

private:
    CEndStatistic &stats_;
    int player_;
    int next_;
    char buf_[0x20];
};

} /* namespace */

/* 0x535C60 (cdecl, one argument: the player; ret) */
void CC_CDECL CStateEndStatistic::InitDetails(int player)
{
    if (resources::CTextManager::Current() == nullptr) {
        return;
    }
    SetDetailHeaders();

    /* every entry: both texts empty and the font 1 */
    for (int k = 0; k < IDS_ROWS_MAX; ++k) {
        StatDetailEntry &entry = StatDetailEntry::Table()[k];
        entry.font = 1;
        entry.first.Assign("");
        entry.second.Assign("");
    }

    CEndStatistic &stats = CEndStatistic::Instance();
    DetailRows rows(stats, player);

    /* the rows common to all races: 0..17 */
    rows.Entry(0x931, nullptr, 0x11);
    rows.Put(Dashes(), "", 0xC);
    rows.Entry(0x933, rows.Number(stats.PlayerWord220(player)));
    rows.Entry(0x935, rows.Number(stats.PlayerWord760(player)));
    rows.Entry(0x937, rows.Percent(stats.PlayerMaxDisplayStrength(player)));
    rows.Entry(0x939, rows.Number(stats.PlayerSumAtAE0(player)));
    rows.Entry(0x93B, rows.Number(stats.PlayerSlotWordAB8(player, 0xA)));
    rows.Entry(0x93D, rows.Number(stats.PlayerSlotWordAB8(player, 0x15)));
    rows.Entry(0x943, rows.Number(stats.PlayerSlotWordAB8(player, 0xF)));
    rows.Entry(0x941, rows.Number(stats.PlayerSlotWordAB8(player, 0x21)));
    rows.Entry(0x945, rows.Number(stats.PlayerSumAtADC(player)));
    rows.Entry(0x949, rows.Number(stats.PlayerSlotWordAB8(player, 0xB)));
    rows.Entry(0x947, rows.Number(stats.PlayerSlotWordAB8(player, 0x9)));
    rows.Entry(0x94B, rows.Number(stats.PlayerSlotWordAB8(player, 0x18)));
    rows.Entry(0x94D, rows.Number(stats.PlayerWord1068(player)));
    rows.Blank();
    rows.Entry(0x951, nullptr, 0x11);
    rows.Put(Dashes(), "", 0xC);

    const int race = stats.Race(player);

    /* the rows 18.. of the race 3 (path B) or of the other races (path A) */
    if (game::IsRace(race, game::RaceKind::DarkTribe)) {
        rows.Entry(0x967, rows.Number(stats.PlayerKindWord614(player, 0x31)));
        rows.Blank();
    } else {
        rows.Entry(0x957, nullptr, 0);
        rows.Entry(0x955, rows.Number(stats.PlayerKindWord614(player, 0x2E)));
        rows.Entry(0x959, rows.Number(stats.PlayerKindWord614(player, 0x2F)));
        rows.Entry(0x95D, rows.Number(stats.PlayerKindWord614(player, 0x30)));
        rows.Blank();
        rows.Entry(0x95F, nullptr, 0);
        rows.Entry(0x961, rows.Number(stats.PlayerKindWord614(player, 0x14)));
        rows.Entry(0x963, rows.Number(stats.PlayerKindWord614(player, 0x13)));
        rows.Entry(0x965, rows.Number(stats.PlayerKindWord614(player, 0x16)));
        rows.Blank();
    }

    /* the rows of the race 3 (path C and D) or of the other races (the rows 28..37) */
    if (game::IsRace(race, game::RaceKind::DarkTribe)) {
        rows.Entry(0x971, rows.Number(stats.PlayerSlotWord114(player, 0x1D)));
        rows.Blank();
        rows.Entry(0x975, rows.Number(stats.PlayerSlotWord114(player, 0x20)));
        rows.Blank();
    } else {
        rows.Entry(0x969, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x1D)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x1E)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x1F)));
        rows.Blank();
        rows.Entry(0x973, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x20)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x21)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x22)));
        rows.Blank();
    }

    /* the switch on the race: the rows of the race */
    switch (race) {
    case 0:
        rows.Entry(0x92E, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x23)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x24)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x25)));
        break;
    case 1:
        rows.Entry(0x977, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x26)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x27)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x28)));
        break;
    case 2:
        rows.Entry(0x92C, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x29)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x2A)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x2B)));
        break;
    case 3:
        /* the rows only when their value is positive (a signed test in the original) */
        if (static_cast<int32_t>(stats.PlayerSlotWord114(player, 0x36)) > 0)
            rows.Entry(0x930, rows.Number(stats.PlayerSlotWord114(player, 0x36)));
        if (static_cast<int32_t>(stats.PlayerSlotWord114(player, 0x34)) > 0)
            rows.Entry(0x932, rows.Number(stats.PlayerSlotWord114(player, 0x34)));
        if (static_cast<int32_t>(stats.PlayerSlotWord114(player, 0x37)) > 0)
            rows.Entry(0x934, rows.Number(stats.PlayerSlotWord114(player, 0x37)));
        break;
    case 4:
        rows.Entry(0x11A, nullptr, 0);
        rows.Entry(0x96B, rows.Number(stats.PlayerSlotWord114(player, 0x3D)));
        rows.Entry(0x96D, rows.Number(stats.PlayerSlotWord114(player, 0x3E)));
        rows.Entry(0x96F, rows.Number(stats.PlayerSlotWord114(player, 0x3F)));
        break;
    default:
        break;
    }

    /* the tail: the total of the race (not race 3), then the rows shared by all races */
    if (!game::IsRace(race, game::RaceKind::DarkTribe)) {
        rows.Entry(0x936, rows.Number(stats.PlayerSlotWord114(player, 0x2C)));
    }
    rows.Blank();
    rows.Entry(0x938, nullptr, 0);
    rows.Entry(0x93A, rows.Number(stats.PlayerSlotWordB84(player, 1)));
    rows.Entry(0x93C, rows.Number(stats.PlayerSlotWordB84(player, 3)));
    rows.Entry(0x93E, rows.Number(stats.PlayerSlotWordB84(player, 4)));
    rows.Blank();
    rows.Entry(0x944, rows.Number(stats.PlayerKind1ByAttackerTotal(player)));
    rows.Entry(0x942, rows.Number(stats.PlayerKind1ByOwnerTotal(player)));
    rows.Blank();
    rows.Entry(0x946, rows.Number(stats.PlayerKind24ByAttackerTotal(player)));
    rows.Entry(0x94A, rows.Number(stats.PlayerKind24ByOwnerTotal(player)));
    rows.Blank();
    rows.Entry(0x948, rows.Number(stats.PlayerSumAt430(player)));
    rows.Entry(0x94C, rows.Number(stats.PlayerSumAt57C(player)));

    DetailRowCount() = rows.Next();

    /* the player's name (narrow for the dialog) and the time of the game */
    msvc6::MsvcWString name;
    name.InitEmpty();
    stats.PlayerName(&name, player);
    const unsigned nameLength = name.len;
    char *narrow = static_cast<char *>(game_new(nameLength + 1));
    crt_wcstombs(narrow, name.CStr(), nameLength);
    narrow[nameLength] = '\0';
    engine::IGuiEngine::Current()->SetText(IDS_DIALOG, 0x83E, narrow);
    game_delete(narrow);

    uint32_t ticks = PlayerWord106C(stats, player);
    if (ticks == 0) {
        ticks = (uint32_t)stats.GameTime();
    }
    const uint32_t seconds = SecondsOfTicks(ticks);
    char timeText[0x32];
    crt_snprintf(timeText, sizeof(timeText), "%02u:%02u:%02u", (unsigned)(seconds / 3600), (unsigned)((seconds / 60) % 60),
                 (unsigned)(seconds % 60));

    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    gui->SetTooltipID(IDS_DIALOG, 0x83A, 0x352, 0);
    gui->SetTooltipID(IDS_DIALOG, 0x83F, 0x35D, 0);
    gui->SetTooltipID(IDS_DIALOG, 0x83B, 0x36B, 0);
    gui->SetTooltipID(IDS_DIALOG, 0x85B, 0x355, 0);
    gui->SetTooltipID(IDS_DIALOG, 0x859, 0x369, 0);
    gui->SetTooltipID(IDS_DIALOG, 0x85A, 0x36A, 0);
    gui->SetText(IDS_DIALOG, 0x83F, timeText);
    gui->SetImages(IDS_DIALOG, 0x85B, ColorIcons()[stats.Color(player)], 0);
    gui->SetImages(IDS_DIALOG, 0x859, RaceIcons()[stats.Race(player)], 0);
    gui->SetImages(IDS_DIALOG, 0x85A, TeamIcons()[stats.Team(player)], 0);

    SetDetailRows();

    name.Free();
}

} /* namespace game::states::menus */
