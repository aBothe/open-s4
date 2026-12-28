/* GuiDialogRecordTables.cpp - the two record-table fills of the dialog open handlers (see GuiDialogRecordTables.hpp).
 *
 * The record fields are not named yet. Each function stores the same values in the same order as the original; the race
 * of the local player (dword at 0x7D19B4 + 48 * LocalPlayer(), CPlayerInfo::race) selects one of four branches: race 1,
 * race 2, race 4, and any other race. The numbers of the races are the game's; the branch table is literal.
 */
#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/RaceKind.hpp"

namespace {

/* stores into the game's record tables, by absolute address */
void StoreDword(uint32_t address, int32_t value)
{
    *reinterpret_cast<int32_t *>(address) = value;
}

void StoreByte(uint32_t address, uint8_t value)
{
    *reinterpret_cast<uint8_t *>(address) = value;
}

/* the race of the local player, the selector of the branches */
int32_t LocalRace()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

} // namespace

/* 0x54F720 (cdecl, no arguments; ret 0): table 0xA17B80, dialog 0x35 */
void CC_CDECL S4R_FillDialog35RecordTable()
{
    /* the 43 records 0xA17B80..0xA17E20: the dword at +0 is -1 */
    for (uint32_t record = EXE_ADDRESS(0x00A17B80); record < EXE_ADDRESS(0x00A17E30); record += 16)
        StoreDword(record, -1);

    const int32_t race = LocalRace();
    StoreByte(EXE_ADDRESS(0x00A17E28), 1);
    StoreDword(EXE_ADDRESS(0x00A17E2C), 0x338);
    StoreByte(EXE_ADDRESS(0x00A17E38), 1);
    StoreDword(EXE_ADDRESS(0x00A17E3C), 0x33A);
    StoreByte(EXE_ADDRESS(0x00A17E40), 1);
    StoreDword(EXE_ADDRESS(0x00A17E44), 0x33B);
    StoreByte(EXE_ADDRESS(0x00A17E30), 1);
    StoreDword(EXE_ADDRESS(0x00A17E34), 0x339);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreByte(EXE_ADDRESS(0x00A17E39), 7);
        StoreByte(EXE_ADDRESS(0x00A17E29), 8);
        StoreByte(EXE_ADDRESS(0x00A17E41), 5);
        StoreByte(EXE_ADDRESS(0x00A17E31), 8);
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        StoreByte(EXE_ADDRESS(0x00A17E39), 7);
        StoreByte(EXE_ADDRESS(0x00A17E29), 8);
        StoreByte(EXE_ADDRESS(0x00A17E41), 6);
        StoreByte(EXE_ADDRESS(0x00A17E31), 8);
    } else {
        StoreByte(EXE_ADDRESS(0x00A17E29), 8);
        StoreByte(EXE_ADDRESS(0x00A17E39), 7);
        StoreByte(EXE_ADDRESS(0x00A17E41), 5);
        StoreByte(EXE_ADDRESS(0x00A17E31), 7);
    }

    StoreDword(EXE_ADDRESS(0x00A17C08), 1);
    StoreDword(EXE_ADDRESS(0x00A17C0C), 0x32B);
    StoreDword(EXE_ADDRESS(0x00A17C10), 0x33D);
    StoreDword(EXE_ADDRESS(0x00A17C28), 1);
    StoreDword(EXE_ADDRESS(0x00A17C2C), 0x32C);
    StoreDword(EXE_ADDRESS(0x00A17C30), 0x33E);
    StoreDword(EXE_ADDRESS(0x00A17CF8), 1);
    StoreDword(EXE_ADDRESS(0x00A17CFC), 0x32D);
    StoreDword(EXE_ADDRESS(0x00A17D00), 0x33F);
    StoreDword(EXE_ADDRESS(0x00A17C38), 1);
    StoreDword(EXE_ADDRESS(0x00A17C3C), 0x32E);
    StoreDword(EXE_ADDRESS(0x00A17C40), 0x340);
    StoreDword(EXE_ADDRESS(0x00A17C78), 1);
    StoreDword(EXE_ADDRESS(0x00A17C7C), 0x32F);
    StoreDword(EXE_ADDRESS(0x00A17C80), 0x341);
    StoreDword(EXE_ADDRESS(0x00A17DB8), 1);
    StoreDword(EXE_ADDRESS(0x00A17DBC), 0x330);
    StoreDword(EXE_ADDRESS(0x00A17DC0), 0x342);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(EXE_ADDRESS(0x00A17CE8), 1);
        StoreDword(EXE_ADDRESS(0x00A17CEC), 0x331);
        StoreDword(EXE_ADDRESS(0x00A17CF0), 0x343);
        StoreDword(EXE_ADDRESS(0x00A17CA8), 1);
        StoreDword(EXE_ADDRESS(0x00A17CAC), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17CB0), 0x344);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(EXE_ADDRESS(0x00A17DA8), 1);
        StoreDword(EXE_ADDRESS(0x00A17DAC), 0x331);
        StoreDword(EXE_ADDRESS(0x00A17DB0), 0x343);
        StoreDword(EXE_ADDRESS(0x00A17B88), 1);
        StoreDword(EXE_ADDRESS(0x00A17B8C), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17B90), 0x344);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(EXE_ADDRESS(0x00A17E08), 1);
        StoreDword(EXE_ADDRESS(0x00A17E0C), 0x331);
        StoreDword(EXE_ADDRESS(0x00A17E10), 0x343);
        StoreDword(EXE_ADDRESS(0x00A17E18), 1);
        StoreDword(EXE_ADDRESS(0x00A17E1C), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17E20), 0x344);
    } else {
        StoreDword(EXE_ADDRESS(0x00A17DC8), 1);
        StoreDword(EXE_ADDRESS(0x00A17DCC), 0x331);
        StoreDword(EXE_ADDRESS(0x00A17DD0), 0x343);
    }

    StoreDword(EXE_ADDRESS(0x00A17D98), 3);
    StoreDword(EXE_ADDRESS(0x00A17D9C), 0x32B);
    StoreDword(EXE_ADDRESS(0x00A17DA0), 0x33D);
    StoreDword(EXE_ADDRESS(0x00A17BF8), 3);
    StoreDword(EXE_ADDRESS(0x00A17BFC), 0x32C);
    StoreDword(EXE_ADDRESS(0x00A17C00), 0x33E);
    StoreDword(EXE_ADDRESS(0x00A17BA8), 3);
    StoreDword(EXE_ADDRESS(0x00A17BAC), 0x32E);
    StoreDword(EXE_ADDRESS(0x00A17BB0), 0x340);
    StoreDword(EXE_ADDRESS(0x00A17D88), 3);
    StoreDword(EXE_ADDRESS(0x00A17D8C), 0x331);
    StoreDword(EXE_ADDRESS(0x00A17D90), 0x343);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(EXE_ADDRESS(0x00A17BC8), 3);
        StoreDword(EXE_ADDRESS(0x00A17BCC), 0x32D);
        StoreDword(EXE_ADDRESS(0x00A17BD0), 0x33F);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(EXE_ADDRESS(0x00A17C88), 3);
        StoreDword(EXE_ADDRESS(0x00A17C8C), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17C90), 0x344);
        StoreDword(EXE_ADDRESS(0x00A17BD8), 3);
        StoreDword(EXE_ADDRESS(0x00A17BDC), 0x32D);
        StoreDword(EXE_ADDRESS(0x00A17BE0), 0x33F);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(EXE_ADDRESS(0x00A17DF8), 3);
        StoreDword(EXE_ADDRESS(0x00A17DFC), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17E00), 0x344);
        StoreDword(EXE_ADDRESS(0x00A17DD8), 3);
        StoreDword(EXE_ADDRESS(0x00A17DDC), 0x32D);
        StoreDword(EXE_ADDRESS(0x00A17DE0), 0x33F);
    } else {
        StoreDword(EXE_ADDRESS(0x00A17B98), 3);
        StoreDword(EXE_ADDRESS(0x00A17B9C), 0x336);
        StoreDword(EXE_ADDRESS(0x00A17BA0), 0x344);
    }

    StoreDword(EXE_ADDRESS(0x00A17C70), 0x343);
    StoreDword(EXE_ADDRESS(0x00A17D30), 0x343);
    StoreDword(EXE_ADDRESS(0x00A17BE8), 0);
    StoreDword(EXE_ADDRESS(0x00A17C18), 0);
    StoreDword(EXE_ADDRESS(0x00A17C58), 0);
    StoreDword(EXE_ADDRESS(0x00A17C68), 0);
    StoreDword(EXE_ADDRESS(0x00A17CB8), 0);
    StoreDword(EXE_ADDRESS(0x00A17CC8), 0);
    StoreDword(EXE_ADDRESS(0x00A17CD8), 0);
    StoreDword(EXE_ADDRESS(0x00A17CDC), 0x32B);
    StoreDword(EXE_ADDRESS(0x00A17D78), 0);
    StoreDword(EXE_ADDRESS(0x00A17C9C), 0x32B);
    StoreDword(EXE_ADDRESS(0x00A17D80), 0x33F);
    StoreDword(EXE_ADDRESS(0x00A17BC0), 0x33F);
    StoreDword(EXE_ADDRESS(0x00A17C6C), 0x331);
    StoreDword(EXE_ADDRESS(0x00A17D2C), 0x331);

    StoreDword(EXE_ADDRESS(0x00A17BEC), 0x32C);
    StoreDword(EXE_ADDRESS(0x00A17BF0), 0x33E);
    StoreDword(EXE_ADDRESS(0x00A17C1C), 0x336);
    StoreDword(EXE_ADDRESS(0x00A17C20), 0x344);
    StoreDword(EXE_ADDRESS(0x00A17C5C), 0x32E);
    StoreDword(EXE_ADDRESS(0x00A17C60), 0x340);
    StoreDword(EXE_ADDRESS(0x00A17CBC), 0x32F);
    StoreDword(EXE_ADDRESS(0x00A17CC0), 0x341);
    StoreDword(EXE_ADDRESS(0x00A17CCC), 0x330);
    StoreDword(EXE_ADDRESS(0x00A17CD0), 0x342);
    StoreDword(EXE_ADDRESS(0x00A17CE0), 0x33D);
    StoreDword(EXE_ADDRESS(0x00A17D7C), 0x32D);
    StoreDword(EXE_ADDRESS(0x00A17C98), 2);
    StoreDword(EXE_ADDRESS(0x00A17CA0), 0x33D);
    StoreDword(EXE_ADDRESS(0x00A17D08), 2);
    StoreDword(EXE_ADDRESS(0x00A17D0C), 0x330);
    StoreDword(EXE_ADDRESS(0x00A17D10), 0x342);
    StoreDword(EXE_ADDRESS(0x00A17D28), 2);
    StoreDword(EXE_ADDRESS(0x00A17D38), 2);
    StoreDword(EXE_ADDRESS(0x00A17D3C), 0x32E);
    StoreDword(EXE_ADDRESS(0x00A17D40), 0x340);
    StoreDword(EXE_ADDRESS(0x00A17D48), 2);
    StoreDword(EXE_ADDRESS(0x00A17D4C), 0x32F);
    StoreDword(EXE_ADDRESS(0x00A17D50), 0x341);
    StoreDword(EXE_ADDRESS(0x00A17D68), 2);
    StoreDword(EXE_ADDRESS(0x00A17D6C), 0x32C);
    StoreDword(EXE_ADDRESS(0x00A17D70), 0x33E);
    StoreDword(EXE_ADDRESS(0x00A17BB8), 2);
    StoreDword(EXE_ADDRESS(0x00A17BBC), 0x32D);

    S4R_NO_TAIL_JUMP();
}

/* 0x5505D0 (cdecl, no arguments; ret 0): table 0xA17E80, dialog 0x36 */
void CC_CDECL S4R_FillDialog36RecordTable()
{
    /* the 43 records 0xA17E80..0xA18120: the dword at +0 is -1 */
    for (uint32_t record = EXE_ADDRESS(0x00A17E80); record < EXE_ADDRESS(0x00A18130); record += 16)
        StoreDword(record, -1);

    const int32_t race = LocalRace();
    StoreByte(EXE_ADDRESS(0x00A17E58), 1);
    StoreDword(EXE_ADDRESS(0x00A17E5C), 0x34A);
    StoreByte(EXE_ADDRESS(0x00A17E68), 1);
    StoreDword(EXE_ADDRESS(0x00A17E6C), 0x34C);
    StoreByte(EXE_ADDRESS(0x00A17E70), 1);
    StoreDword(EXE_ADDRESS(0x00A17E74), 0x34D);
    StoreByte(EXE_ADDRESS(0x00A17E60), 1);
    StoreDword(EXE_ADDRESS(0x00A17E64), 0x34B);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreByte(EXE_ADDRESS(0x00A17E69), 7);
        StoreByte(EXE_ADDRESS(0x00A17E59), 8);
        StoreByte(EXE_ADDRESS(0x00A17E71), 5);
        StoreByte(EXE_ADDRESS(0x00A17E61), 8);
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        StoreByte(EXE_ADDRESS(0x00A17E69), 7);
        StoreByte(EXE_ADDRESS(0x00A17E59), 8);
        StoreByte(EXE_ADDRESS(0x00A17E71), 6);
        StoreByte(EXE_ADDRESS(0x00A17E61), 8);
    } else {
        StoreByte(EXE_ADDRESS(0x00A17E59), 8);
        StoreByte(EXE_ADDRESS(0x00A17E69), 7);
        StoreByte(EXE_ADDRESS(0x00A17E71), 5);
        StoreByte(EXE_ADDRESS(0x00A17E61), 7);
    }

    StoreDword(EXE_ADDRESS(0x00A17F08), 1);
    StoreDword(EXE_ADDRESS(0x00A17F0C), 0x356);
    StoreDword(EXE_ADDRESS(0x00A17F10), 0x360);
    StoreDword(EXE_ADDRESS(0x00A17F28), 1);
    StoreDword(EXE_ADDRESS(0x00A17F2C), 0x357);
    StoreDword(EXE_ADDRESS(0x00A17F30), 0x361);
    StoreDword(EXE_ADDRESS(0x00A17FF8), 1);
    StoreDword(EXE_ADDRESS(0x00A17FFC), 0x358);
    StoreDword(EXE_ADDRESS(0x00A18000), 0x362);
    StoreDword(EXE_ADDRESS(0x00A17F38), 1);
    StoreDword(EXE_ADDRESS(0x00A17F3C), 0x359);
    StoreDword(EXE_ADDRESS(0x00A17F40), 0x363);
    StoreDword(EXE_ADDRESS(0x00A17F78), 1);
    StoreDword(EXE_ADDRESS(0x00A17F7C), 0x35A);
    StoreDword(EXE_ADDRESS(0x00A17F80), 0x364);
    StoreDword(EXE_ADDRESS(0x00A180B8), 1);
    StoreDword(EXE_ADDRESS(0x00A180BC), 0x35B);
    StoreDword(EXE_ADDRESS(0x00A180C0), 0x365);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(EXE_ADDRESS(0x00A17FE8), 1);
        StoreDword(EXE_ADDRESS(0x00A17FEC), 0x35C);
        StoreDword(EXE_ADDRESS(0x00A17FF0), 0x366);
        StoreDword(EXE_ADDRESS(0x00A17FA8), 1);
        StoreDword(EXE_ADDRESS(0x00A17FAC), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A17FB0), 0x367);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(EXE_ADDRESS(0x00A180A8), 1);
        StoreDword(EXE_ADDRESS(0x00A180AC), 0x35C);
        StoreDword(EXE_ADDRESS(0x00A180B0), 0x366);
        StoreDword(EXE_ADDRESS(0x00A17E88), 1);
        StoreDword(EXE_ADDRESS(0x00A17E8C), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A17E90), 0x367);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(EXE_ADDRESS(0x00A18108), 1);
        StoreDword(EXE_ADDRESS(0x00A1810C), 0x35C);
        StoreDword(EXE_ADDRESS(0x00A18110), 0x366);
        StoreDword(EXE_ADDRESS(0x00A18118), 1);
        StoreDword(EXE_ADDRESS(0x00A1811C), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A18120), 0x367);
    } else {
        StoreDword(EXE_ADDRESS(0x00A180C8), 1);
        StoreDword(EXE_ADDRESS(0x00A180CC), 0x35C);
        StoreDword(EXE_ADDRESS(0x00A180D0), 0x366);
    }

    StoreDword(EXE_ADDRESS(0x00A18098), 3);
    StoreDword(EXE_ADDRESS(0x00A1809C), 0x356);
    StoreDword(EXE_ADDRESS(0x00A180A0), 0x360);
    StoreDword(EXE_ADDRESS(0x00A17EF8), 3);
    StoreDword(EXE_ADDRESS(0x00A17EFC), 0x357);
    StoreDword(EXE_ADDRESS(0x00A17F00), 0x361);
    StoreDword(EXE_ADDRESS(0x00A17EA8), 3);
    StoreDword(EXE_ADDRESS(0x00A17EAC), 0x359);
    StoreDword(EXE_ADDRESS(0x00A17EB0), 0x363);
    StoreDword(EXE_ADDRESS(0x00A18088), 3);
    StoreDword(EXE_ADDRESS(0x00A1808C), 0x35C);
    StoreDword(EXE_ADDRESS(0x00A18090), 0x366);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(EXE_ADDRESS(0x00A17EC8), 3);
        StoreDword(EXE_ADDRESS(0x00A17ECC), 0x358);
        StoreDword(EXE_ADDRESS(0x00A17ED0), 0x362);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(EXE_ADDRESS(0x00A17F88), 3);
        StoreDword(EXE_ADDRESS(0x00A17F8C), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A17F90), 0x367);
        StoreDword(EXE_ADDRESS(0x00A17ED8), 3);
        StoreDword(EXE_ADDRESS(0x00A17EDC), 0x358);
        StoreDword(EXE_ADDRESS(0x00A17EE0), 0x362);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(EXE_ADDRESS(0x00A180F8), 3);
        StoreDword(EXE_ADDRESS(0x00A180FC), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A18100), 0x367);
        StoreDword(EXE_ADDRESS(0x00A180D8), 3);
        StoreDword(EXE_ADDRESS(0x00A180DC), 0x358);
        StoreDword(EXE_ADDRESS(0x00A180E0), 0x362);
    } else {
        StoreDword(EXE_ADDRESS(0x00A17E98), 3);
        StoreDword(EXE_ADDRESS(0x00A17E9C), 0x35D);
        StoreDword(EXE_ADDRESS(0x00A17EA0), 0x367);
    }

    StoreDword(EXE_ADDRESS(0x00A17F70), 0x366);
    StoreDword(EXE_ADDRESS(0x00A18030), 0x366);
    StoreDword(EXE_ADDRESS(0x00A17EE8), 0);
    StoreDword(EXE_ADDRESS(0x00A17F18), 0);
    StoreDword(EXE_ADDRESS(0x00A17F58), 0);
    StoreDword(EXE_ADDRESS(0x00A17F68), 0);
    StoreDword(EXE_ADDRESS(0x00A17FB8), 0);
    StoreDword(EXE_ADDRESS(0x00A17FC8), 0);
    StoreDword(EXE_ADDRESS(0x00A17FD8), 0);
    StoreDword(EXE_ADDRESS(0x00A17FDC), 0x356);
    StoreDword(EXE_ADDRESS(0x00A18078), 0);
    StoreDword(EXE_ADDRESS(0x00A17F9C), 0x356);
    StoreDword(EXE_ADDRESS(0x00A18080), 0x362);
    StoreDword(EXE_ADDRESS(0x00A17EC0), 0x362);
    StoreDword(EXE_ADDRESS(0x00A17F6C), 0x35C);
    StoreDword(EXE_ADDRESS(0x00A1802C), 0x35C);

    StoreDword(EXE_ADDRESS(0x00A17EEC), 0x357);
    StoreDword(EXE_ADDRESS(0x00A17EF0), 0x361);
    StoreDword(EXE_ADDRESS(0x00A17F1C), 0x35D);
    StoreDword(EXE_ADDRESS(0x00A17F20), 0x367);
    StoreDword(EXE_ADDRESS(0x00A17F5C), 0x359);
    StoreDword(EXE_ADDRESS(0x00A17F60), 0x363);
    StoreDword(EXE_ADDRESS(0x00A17FBC), 0x35A);
    StoreDword(EXE_ADDRESS(0x00A17FC0), 0x364);
    StoreDword(EXE_ADDRESS(0x00A17FCC), 0x35B);
    StoreDword(EXE_ADDRESS(0x00A17FD0), 0x365);
    StoreDword(EXE_ADDRESS(0x00A17FE0), 0x360);
    StoreDword(EXE_ADDRESS(0x00A1807C), 0x358);
    StoreDword(EXE_ADDRESS(0x00A17F98), 2);
    StoreDword(EXE_ADDRESS(0x00A17FA0), 0x360);
    StoreDword(EXE_ADDRESS(0x00A18008), 2);
    StoreDword(EXE_ADDRESS(0x00A1800C), 0x35B);
    StoreDword(EXE_ADDRESS(0x00A18010), 0x365);
    StoreDword(EXE_ADDRESS(0x00A18028), 2);
    StoreDword(EXE_ADDRESS(0x00A18038), 2);
    StoreDword(EXE_ADDRESS(0x00A1803C), 0x359);
    StoreDword(EXE_ADDRESS(0x00A18040), 0x363);
    StoreDword(EXE_ADDRESS(0x00A18048), 2);
    StoreDword(EXE_ADDRESS(0x00A1804C), 0x35A);
    StoreDword(EXE_ADDRESS(0x00A18050), 0x364);
    StoreDword(EXE_ADDRESS(0x00A18068), 2);
    StoreDword(EXE_ADDRESS(0x00A1806C), 0x357);
    StoreDword(EXE_ADDRESS(0x00A18070), 0x361);
    StoreDword(EXE_ADDRESS(0x00A17EB8), 2);
    StoreDword(EXE_ADDRESS(0x00A17EBC), 0x358);

    S4R_NO_TAIL_JUMP();
}
