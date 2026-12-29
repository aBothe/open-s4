/* GuiDialogRecordTables.cpp - the two record-table fills of the dialog open handlers (see GuiDialogRecordTables.hpp).
 *
 * Each function stores the same values in the same order as the original; the race
 * of the local player (dword at 0x7D19B4 + 48 * LocalPlayer(), CPlayerInfo::race) selects one of four branches: race 1,
 * race 2, race 4, and any other race. The numbers of the races are the game's; the branch table is literal.
 */
#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/InGameDialogState.hpp"
#include "game/RaceKind.hpp"

namespace {

/* the race of the local player, the selector of the branches */
int32_t LocalRace()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

} // namespace

/* 0x54F720 (cdecl, no arguments; ret 0): table 0xA17B80, dialog 0x35 */
void CC_CDECL S4R_FillDialog35RecordTable()
{
    /* no row has a second control yet */
    game::InGameDialogState &state = game::InGameDialogState::Instance();
    for (game::DialogGoodsRow &row : state.dialog35Rows)
        row.secondControl = -1;

    const int32_t race = LocalRace();
    state.dialog35Categories[0].hidden = 1;
    state.dialog35Categories[0].control = 0x338;
    state.dialog35Categories[2].hidden = 1;
    state.dialog35Categories[2].control = 0x33A;
    state.dialog35Categories[3].hidden = 1;
    state.dialog35Categories[3].control = 0x33B;
    state.dialog35Categories[1].hidden = 1;
    state.dialog35Categories[1].control = 0x339;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog35Categories[2].variant = 7;
        state.dialog35Categories[0].variant = 8;
        state.dialog35Categories[3].variant = 5;
        state.dialog35Categories[1].variant = 8;
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog35Categories[2].variant = 7;
        state.dialog35Categories[0].variant = 8;
        state.dialog35Categories[3].variant = 6;
        state.dialog35Categories[1].variant = 8;
    } else {
        state.dialog35Categories[0].variant = 8;
        state.dialog35Categories[2].variant = 7;
        state.dialog35Categories[3].variant = 5;
        state.dialog35Categories[1].variant = 7;
    }

    state.dialog35Rows[9].category = 1;
    state.dialog35Rows[9].control = 0x32B;
    state.dialog35Rows[9].secondControl = 0x33D;
    state.dialog35Rows[11].category = 1;
    state.dialog35Rows[11].control = 0x32C;
    state.dialog35Rows[11].secondControl = 0x33E;
    state.dialog35Rows[24].category = 1;
    state.dialog35Rows[24].control = 0x32D;
    state.dialog35Rows[24].secondControl = 0x33F;
    state.dialog35Rows[12].category = 1;
    state.dialog35Rows[12].control = 0x32E;
    state.dialog35Rows[12].secondControl = 0x340;
    state.dialog35Rows[16].category = 1;
    state.dialog35Rows[16].control = 0x32F;
    state.dialog35Rows[16].secondControl = 0x341;
    state.dialog35Rows[36].category = 1;
    state.dialog35Rows[36].control = 0x330;
    state.dialog35Rows[36].secondControl = 0x342;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog35Rows[23].category = 1;
        state.dialog35Rows[23].control = 0x331;
        state.dialog35Rows[23].secondControl = 0x343;
        state.dialog35Rows[19].category = 1;
        state.dialog35Rows[19].control = 0x336;
        state.dialog35Rows[19].secondControl = 0x344;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        state.dialog35Rows[35].category = 1;
        state.dialog35Rows[35].control = 0x331;
        state.dialog35Rows[35].secondControl = 0x343;
        state.dialog35Rows[1].category = 1;
        state.dialog35Rows[1].control = 0x336;
        state.dialog35Rows[1].secondControl = 0x344;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog35Rows[41].category = 1;
        state.dialog35Rows[41].control = 0x331;
        state.dialog35Rows[41].secondControl = 0x343;
        state.dialog35Rows[42].category = 1;
        state.dialog35Rows[42].control = 0x336;
        state.dialog35Rows[42].secondControl = 0x344;
    } else {
        state.dialog35Rows[37].category = 1;
        state.dialog35Rows[37].control = 0x331;
        state.dialog35Rows[37].secondControl = 0x343;
    }

    state.dialog35Rows[34].category = 3;
    state.dialog35Rows[34].control = 0x32B;
    state.dialog35Rows[34].secondControl = 0x33D;
    state.dialog35Rows[8].category = 3;
    state.dialog35Rows[8].control = 0x32C;
    state.dialog35Rows[8].secondControl = 0x33E;
    state.dialog35Rows[3].category = 3;
    state.dialog35Rows[3].control = 0x32E;
    state.dialog35Rows[3].secondControl = 0x340;
    state.dialog35Rows[33].category = 3;
    state.dialog35Rows[33].control = 0x331;
    state.dialog35Rows[33].secondControl = 0x343;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog35Rows[5].category = 3;
        state.dialog35Rows[5].control = 0x32D;
        state.dialog35Rows[5].secondControl = 0x33F;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        state.dialog35Rows[17].category = 3;
        state.dialog35Rows[17].control = 0x336;
        state.dialog35Rows[17].secondControl = 0x344;
        state.dialog35Rows[6].category = 3;
        state.dialog35Rows[6].control = 0x32D;
        state.dialog35Rows[6].secondControl = 0x33F;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog35Rows[40].category = 3;
        state.dialog35Rows[40].control = 0x336;
        state.dialog35Rows[40].secondControl = 0x344;
        state.dialog35Rows[38].category = 3;
        state.dialog35Rows[38].control = 0x32D;
        state.dialog35Rows[38].secondControl = 0x33F;
    } else {
        state.dialog35Rows[2].category = 3;
        state.dialog35Rows[2].control = 0x336;
        state.dialog35Rows[2].secondControl = 0x344;
    }

    state.dialog35Rows[15].secondControl = 0x343;
    state.dialog35Rows[27].secondControl = 0x343;
    state.dialog35Rows[7].category = 0;
    state.dialog35Rows[10].category = 0;
    state.dialog35Rows[14].category = 0;
    state.dialog35Rows[15].category = 0;
    state.dialog35Rows[20].category = 0;
    state.dialog35Rows[21].category = 0;
    state.dialog35Rows[22].category = 0;
    state.dialog35Rows[22].control = 0x32B;
    state.dialog35Rows[32].category = 0;
    state.dialog35Rows[18].control = 0x32B;
    state.dialog35Rows[32].secondControl = 0x33F;
    state.dialog35Rows[4].secondControl = 0x33F;
    state.dialog35Rows[15].control = 0x331;
    state.dialog35Rows[27].control = 0x331;

    state.dialog35Rows[7].control = 0x32C;
    state.dialog35Rows[7].secondControl = 0x33E;
    state.dialog35Rows[10].control = 0x336;
    state.dialog35Rows[10].secondControl = 0x344;
    state.dialog35Rows[14].control = 0x32E;
    state.dialog35Rows[14].secondControl = 0x340;
    state.dialog35Rows[20].control = 0x32F;
    state.dialog35Rows[20].secondControl = 0x341;
    state.dialog35Rows[21].control = 0x330;
    state.dialog35Rows[21].secondControl = 0x342;
    state.dialog35Rows[22].secondControl = 0x33D;
    state.dialog35Rows[32].control = 0x32D;
    state.dialog35Rows[18].category = 2;
    state.dialog35Rows[18].secondControl = 0x33D;
    state.dialog35Rows[25].category = 2;
    state.dialog35Rows[25].control = 0x330;
    state.dialog35Rows[25].secondControl = 0x342;
    state.dialog35Rows[27].category = 2;
    state.dialog35Rows[28].category = 2;
    state.dialog35Rows[28].control = 0x32E;
    state.dialog35Rows[28].secondControl = 0x340;
    state.dialog35Rows[29].category = 2;
    state.dialog35Rows[29].control = 0x32F;
    state.dialog35Rows[29].secondControl = 0x341;
    state.dialog35Rows[31].category = 2;
    state.dialog35Rows[31].control = 0x32C;
    state.dialog35Rows[31].secondControl = 0x33E;
    state.dialog35Rows[4].category = 2;
    state.dialog35Rows[4].control = 0x32D;

    S4R_NO_TAIL_JUMP();
}

/* 0x5505D0 (cdecl, no arguments; ret 0): table 0xA17E80, dialog 0x36 */
void CC_CDECL S4R_FillDialog36RecordTable()
{
    /* no row has a second control yet */
    game::InGameDialogState &state = game::InGameDialogState::Instance();
    for (game::DialogGoodsRow &row : state.dialog36Rows)
        row.secondControl = -1;

    const int32_t race = LocalRace();
    state.dialog36Categories[0].hidden = 1;
    state.dialog36Categories[0].control = 0x34A;
    state.dialog36Categories[2].hidden = 1;
    state.dialog36Categories[2].control = 0x34C;
    state.dialog36Categories[3].hidden = 1;
    state.dialog36Categories[3].control = 0x34D;
    state.dialog36Categories[1].hidden = 1;
    state.dialog36Categories[1].control = 0x34B;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog36Categories[2].variant = 7;
        state.dialog36Categories[0].variant = 8;
        state.dialog36Categories[3].variant = 5;
        state.dialog36Categories[1].variant = 8;
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog36Categories[2].variant = 7;
        state.dialog36Categories[0].variant = 8;
        state.dialog36Categories[3].variant = 6;
        state.dialog36Categories[1].variant = 8;
    } else {
        state.dialog36Categories[0].variant = 8;
        state.dialog36Categories[2].variant = 7;
        state.dialog36Categories[3].variant = 5;
        state.dialog36Categories[1].variant = 7;
    }

    state.dialog36Rows[9].category = 1;
    state.dialog36Rows[9].control = 0x356;
    state.dialog36Rows[9].secondControl = 0x360;
    state.dialog36Rows[11].category = 1;
    state.dialog36Rows[11].control = 0x357;
    state.dialog36Rows[11].secondControl = 0x361;
    state.dialog36Rows[24].category = 1;
    state.dialog36Rows[24].control = 0x358;
    state.dialog36Rows[24].secondControl = 0x362;
    state.dialog36Rows[12].category = 1;
    state.dialog36Rows[12].control = 0x359;
    state.dialog36Rows[12].secondControl = 0x363;
    state.dialog36Rows[16].category = 1;
    state.dialog36Rows[16].control = 0x35A;
    state.dialog36Rows[16].secondControl = 0x364;
    state.dialog36Rows[36].category = 1;
    state.dialog36Rows[36].control = 0x35B;
    state.dialog36Rows[36].secondControl = 0x365;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog36Rows[23].category = 1;
        state.dialog36Rows[23].control = 0x35C;
        state.dialog36Rows[23].secondControl = 0x366;
        state.dialog36Rows[19].category = 1;
        state.dialog36Rows[19].control = 0x35D;
        state.dialog36Rows[19].secondControl = 0x367;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        state.dialog36Rows[35].category = 1;
        state.dialog36Rows[35].control = 0x35C;
        state.dialog36Rows[35].secondControl = 0x366;
        state.dialog36Rows[1].category = 1;
        state.dialog36Rows[1].control = 0x35D;
        state.dialog36Rows[1].secondControl = 0x367;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog36Rows[41].category = 1;
        state.dialog36Rows[41].control = 0x35C;
        state.dialog36Rows[41].secondControl = 0x366;
        state.dialog36Rows[42].category = 1;
        state.dialog36Rows[42].control = 0x35D;
        state.dialog36Rows[42].secondControl = 0x367;
    } else {
        state.dialog36Rows[37].category = 1;
        state.dialog36Rows[37].control = 0x35C;
        state.dialog36Rows[37].secondControl = 0x366;
    }

    state.dialog36Rows[34].category = 3;
    state.dialog36Rows[34].control = 0x356;
    state.dialog36Rows[34].secondControl = 0x360;
    state.dialog36Rows[8].category = 3;
    state.dialog36Rows[8].control = 0x357;
    state.dialog36Rows[8].secondControl = 0x361;
    state.dialog36Rows[3].category = 3;
    state.dialog36Rows[3].control = 0x359;
    state.dialog36Rows[3].secondControl = 0x363;
    state.dialog36Rows[33].category = 3;
    state.dialog36Rows[33].control = 0x35C;
    state.dialog36Rows[33].secondControl = 0x366;

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        state.dialog36Rows[5].category = 3;
        state.dialog36Rows[5].control = 0x358;
        state.dialog36Rows[5].secondControl = 0x362;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        state.dialog36Rows[17].category = 3;
        state.dialog36Rows[17].control = 0x35D;
        state.dialog36Rows[17].secondControl = 0x367;
        state.dialog36Rows[6].category = 3;
        state.dialog36Rows[6].control = 0x358;
        state.dialog36Rows[6].secondControl = 0x362;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        state.dialog36Rows[40].category = 3;
        state.dialog36Rows[40].control = 0x35D;
        state.dialog36Rows[40].secondControl = 0x367;
        state.dialog36Rows[38].category = 3;
        state.dialog36Rows[38].control = 0x358;
        state.dialog36Rows[38].secondControl = 0x362;
    } else {
        state.dialog36Rows[2].category = 3;
        state.dialog36Rows[2].control = 0x35D;
        state.dialog36Rows[2].secondControl = 0x367;
    }

    state.dialog36Rows[15].secondControl = 0x366;
    state.dialog36Rows[27].secondControl = 0x366;
    state.dialog36Rows[7].category = 0;
    state.dialog36Rows[10].category = 0;
    state.dialog36Rows[14].category = 0;
    state.dialog36Rows[15].category = 0;
    state.dialog36Rows[20].category = 0;
    state.dialog36Rows[21].category = 0;
    state.dialog36Rows[22].category = 0;
    state.dialog36Rows[22].control = 0x356;
    state.dialog36Rows[32].category = 0;
    state.dialog36Rows[18].control = 0x356;
    state.dialog36Rows[32].secondControl = 0x362;
    state.dialog36Rows[4].secondControl = 0x362;
    state.dialog36Rows[15].control = 0x35C;
    state.dialog36Rows[27].control = 0x35C;

    state.dialog36Rows[7].control = 0x357;
    state.dialog36Rows[7].secondControl = 0x361;
    state.dialog36Rows[10].control = 0x35D;
    state.dialog36Rows[10].secondControl = 0x367;
    state.dialog36Rows[14].control = 0x359;
    state.dialog36Rows[14].secondControl = 0x363;
    state.dialog36Rows[20].control = 0x35A;
    state.dialog36Rows[20].secondControl = 0x364;
    state.dialog36Rows[21].control = 0x35B;
    state.dialog36Rows[21].secondControl = 0x365;
    state.dialog36Rows[22].secondControl = 0x360;
    state.dialog36Rows[32].control = 0x358;
    state.dialog36Rows[18].category = 2;
    state.dialog36Rows[18].secondControl = 0x360;
    state.dialog36Rows[25].category = 2;
    state.dialog36Rows[25].control = 0x35B;
    state.dialog36Rows[25].secondControl = 0x365;
    state.dialog36Rows[27].category = 2;
    state.dialog36Rows[28].category = 2;
    state.dialog36Rows[28].control = 0x359;
    state.dialog36Rows[28].secondControl = 0x363;
    state.dialog36Rows[29].category = 2;
    state.dialog36Rows[29].control = 0x35A;
    state.dialog36Rows[29].secondControl = 0x364;
    state.dialog36Rows[31].category = 2;
    state.dialog36Rows[31].control = 0x357;
    state.dialog36Rows[31].secondControl = 0x361;
    state.dialog36Rows[4].category = 2;
    state.dialog36Rows[4].control = 0x358;

    S4R_NO_TAIL_JUMP();
}
