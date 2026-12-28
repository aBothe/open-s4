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
    for (uint32_t record = 0x00A17B80u; record < 0x00A17E30u; record += 16)
        StoreDword(record, -1);

    const int32_t race = LocalRace();
    StoreByte(0x00A17E28u, 1);
    StoreDword(0x00A17E2Cu, 0x338);
    StoreByte(0x00A17E38u, 1);
    StoreDword(0x00A17E3Cu, 0x33A);
    StoreByte(0x00A17E40u, 1);
    StoreDword(0x00A17E44u, 0x33B);
    StoreByte(0x00A17E30u, 1);
    StoreDword(0x00A17E34u, 0x339);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreByte(0x00A17E39u, 7);
        StoreByte(0x00A17E29u, 8);
        StoreByte(0x00A17E41u, 5);
        StoreByte(0x00A17E31u, 8);
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        StoreByte(0x00A17E39u, 7);
        StoreByte(0x00A17E29u, 8);
        StoreByte(0x00A17E41u, 6);
        StoreByte(0x00A17E31u, 8);
    } else {
        StoreByte(0x00A17E29u, 8);
        StoreByte(0x00A17E39u, 7);
        StoreByte(0x00A17E41u, 5);
        StoreByte(0x00A17E31u, 7);
    }

    StoreDword(0x00A17C08u, 1);
    StoreDword(0x00A17C0Cu, 0x32B);
    StoreDword(0x00A17C10u, 0x33D);
    StoreDword(0x00A17C28u, 1);
    StoreDword(0x00A17C2Cu, 0x32C);
    StoreDword(0x00A17C30u, 0x33E);
    StoreDword(0x00A17CF8u, 1);
    StoreDword(0x00A17CFCu, 0x32D);
    StoreDword(0x00A17D00u, 0x33F);
    StoreDword(0x00A17C38u, 1);
    StoreDword(0x00A17C3Cu, 0x32E);
    StoreDword(0x00A17C40u, 0x340);
    StoreDword(0x00A17C78u, 1);
    StoreDword(0x00A17C7Cu, 0x32F);
    StoreDword(0x00A17C80u, 0x341);
    StoreDword(0x00A17DB8u, 1);
    StoreDword(0x00A17DBCu, 0x330);
    StoreDword(0x00A17DC0u, 0x342);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(0x00A17CE8u, 1);
        StoreDword(0x00A17CECu, 0x331);
        StoreDword(0x00A17CF0u, 0x343);
        StoreDword(0x00A17CA8u, 1);
        StoreDword(0x00A17CACu, 0x336);
        StoreDword(0x00A17CB0u, 0x344);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(0x00A17DA8u, 1);
        StoreDword(0x00A17DACu, 0x331);
        StoreDword(0x00A17DB0u, 0x343);
        StoreDword(0x00A17B88u, 1);
        StoreDword(0x00A17B8Cu, 0x336);
        StoreDword(0x00A17B90u, 0x344);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(0x00A17E08u, 1);
        StoreDword(0x00A17E0Cu, 0x331);
        StoreDword(0x00A17E10u, 0x343);
        StoreDword(0x00A17E18u, 1);
        StoreDword(0x00A17E1Cu, 0x336);
        StoreDword(0x00A17E20u, 0x344);
    } else {
        StoreDword(0x00A17DC8u, 1);
        StoreDword(0x00A17DCCu, 0x331);
        StoreDword(0x00A17DD0u, 0x343);
    }

    StoreDword(0x00A17D98u, 3);
    StoreDword(0x00A17D9Cu, 0x32B);
    StoreDword(0x00A17DA0u, 0x33D);
    StoreDword(0x00A17BF8u, 3);
    StoreDword(0x00A17BFCu, 0x32C);
    StoreDword(0x00A17C00u, 0x33E);
    StoreDword(0x00A17BA8u, 3);
    StoreDword(0x00A17BACu, 0x32E);
    StoreDword(0x00A17BB0u, 0x340);
    StoreDword(0x00A17D88u, 3);
    StoreDword(0x00A17D8Cu, 0x331);
    StoreDword(0x00A17D90u, 0x343);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(0x00A17BC8u, 3);
        StoreDword(0x00A17BCCu, 0x32D);
        StoreDword(0x00A17BD0u, 0x33F);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(0x00A17C88u, 3);
        StoreDword(0x00A17C8Cu, 0x336);
        StoreDword(0x00A17C90u, 0x344);
        StoreDword(0x00A17BD8u, 3);
        StoreDword(0x00A17BDCu, 0x32D);
        StoreDword(0x00A17BE0u, 0x33F);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(0x00A17DF8u, 3);
        StoreDword(0x00A17DFCu, 0x336);
        StoreDword(0x00A17E00u, 0x344);
        StoreDword(0x00A17DD8u, 3);
        StoreDword(0x00A17DDCu, 0x32D);
        StoreDword(0x00A17DE0u, 0x33F);
    } else {
        StoreDword(0x00A17B98u, 3);
        StoreDword(0x00A17B9Cu, 0x336);
        StoreDword(0x00A17BA0u, 0x344);
    }

    StoreDword(0x00A17C70u, 0x343);
    StoreDword(0x00A17D30u, 0x343);
    StoreDword(0x00A17BE8u, 0);
    StoreDword(0x00A17C18u, 0);
    StoreDword(0x00A17C58u, 0);
    StoreDword(0x00A17C68u, 0);
    StoreDword(0x00A17CB8u, 0);
    StoreDword(0x00A17CC8u, 0);
    StoreDword(0x00A17CD8u, 0);
    StoreDword(0x00A17CDCu, 0x32B);
    StoreDword(0x00A17D78u, 0);
    StoreDword(0x00A17C9Cu, 0x32B);
    StoreDword(0x00A17D80u, 0x33F);
    StoreDword(0x00A17BC0u, 0x33F);
    StoreDword(0x00A17C6Cu, 0x331);
    StoreDword(0x00A17D2Cu, 0x331);

    StoreDword(0x00A17BECu, 0x32C);
    StoreDword(0x00A17BF0u, 0x33E);
    StoreDword(0x00A17C1Cu, 0x336);
    StoreDword(0x00A17C20u, 0x344);
    StoreDword(0x00A17C5Cu, 0x32E);
    StoreDword(0x00A17C60u, 0x340);
    StoreDword(0x00A17CBCu, 0x32F);
    StoreDword(0x00A17CC0u, 0x341);
    StoreDword(0x00A17CCCu, 0x330);
    StoreDword(0x00A17CD0u, 0x342);
    StoreDword(0x00A17CE0u, 0x33D);
    StoreDword(0x00A17D7Cu, 0x32D);
    StoreDword(0x00A17C98u, 2);
    StoreDword(0x00A17CA0u, 0x33D);
    StoreDword(0x00A17D08u, 2);
    StoreDword(0x00A17D0Cu, 0x330);
    StoreDword(0x00A17D10u, 0x342);
    StoreDword(0x00A17D28u, 2);
    StoreDword(0x00A17D38u, 2);
    StoreDword(0x00A17D3Cu, 0x32E);
    StoreDword(0x00A17D40u, 0x340);
    StoreDword(0x00A17D48u, 2);
    StoreDword(0x00A17D4Cu, 0x32F);
    StoreDword(0x00A17D50u, 0x341);
    StoreDword(0x00A17D68u, 2);
    StoreDword(0x00A17D6Cu, 0x32C);
    StoreDword(0x00A17D70u, 0x33E);
    StoreDword(0x00A17BB8u, 2);
    StoreDword(0x00A17BBCu, 0x32D);

    S4R_NO_TAIL_JUMP();
}

/* 0x5505D0 (cdecl, no arguments; ret 0): table 0xA17E80, dialog 0x36 */
void CC_CDECL S4R_FillDialog36RecordTable()
{
    /* the 43 records 0xA17E80..0xA18120: the dword at +0 is -1 */
    for (uint32_t record = 0x00A17E80u; record < 0x00A18130u; record += 16)
        StoreDword(record, -1);

    const int32_t race = LocalRace();
    StoreByte(0x00A17E58u, 1);
    StoreDword(0x00A17E5Cu, 0x34A);
    StoreByte(0x00A17E68u, 1);
    StoreDword(0x00A17E6Cu, 0x34C);
    StoreByte(0x00A17E70u, 1);
    StoreDword(0x00A17E74u, 0x34D);
    StoreByte(0x00A17E60u, 1);
    StoreDword(0x00A17E64u, 0x34B);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreByte(0x00A17E69u, 7);
        StoreByte(0x00A17E59u, 8);
        StoreByte(0x00A17E71u, 5);
        StoreByte(0x00A17E61u, 8);
    } else if (game::IsRace(race, game::RaceKind::Mayans) || game::IsRace(race, game::RaceKind::Trojans)) {
        StoreByte(0x00A17E69u, 7);
        StoreByte(0x00A17E59u, 8);
        StoreByte(0x00A17E71u, 6);
        StoreByte(0x00A17E61u, 8);
    } else {
        StoreByte(0x00A17E59u, 8);
        StoreByte(0x00A17E69u, 7);
        StoreByte(0x00A17E71u, 5);
        StoreByte(0x00A17E61u, 7);
    }

    StoreDword(0x00A17F08u, 1);
    StoreDword(0x00A17F0Cu, 0x356);
    StoreDword(0x00A17F10u, 0x360);
    StoreDword(0x00A17F28u, 1);
    StoreDword(0x00A17F2Cu, 0x357);
    StoreDword(0x00A17F30u, 0x361);
    StoreDword(0x00A17FF8u, 1);
    StoreDword(0x00A17FFCu, 0x358);
    StoreDword(0x00A18000u, 0x362);
    StoreDword(0x00A17F38u, 1);
    StoreDword(0x00A17F3Cu, 0x359);
    StoreDword(0x00A17F40u, 0x363);
    StoreDword(0x00A17F78u, 1);
    StoreDword(0x00A17F7Cu, 0x35A);
    StoreDword(0x00A17F80u, 0x364);
    StoreDword(0x00A180B8u, 1);
    StoreDword(0x00A180BCu, 0x35B);
    StoreDword(0x00A180C0u, 0x365);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(0x00A17FE8u, 1);
        StoreDword(0x00A17FECu, 0x35C);
        StoreDword(0x00A17FF0u, 0x366);
        StoreDword(0x00A17FA8u, 1);
        StoreDword(0x00A17FACu, 0x35D);
        StoreDword(0x00A17FB0u, 0x367);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(0x00A180A8u, 1);
        StoreDword(0x00A180ACu, 0x35C);
        StoreDword(0x00A180B0u, 0x366);
        StoreDword(0x00A17E88u, 1);
        StoreDword(0x00A17E8Cu, 0x35D);
        StoreDword(0x00A17E90u, 0x367);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(0x00A18108u, 1);
        StoreDword(0x00A1810Cu, 0x35C);
        StoreDword(0x00A18110u, 0x366);
        StoreDword(0x00A18118u, 1);
        StoreDword(0x00A1811Cu, 0x35D);
        StoreDword(0x00A18120u, 0x367);
    } else {
        StoreDword(0x00A180C8u, 1);
        StoreDword(0x00A180CCu, 0x35C);
        StoreDword(0x00A180D0u, 0x366);
    }

    StoreDword(0x00A18098u, 3);
    StoreDword(0x00A1809Cu, 0x356);
    StoreDword(0x00A180A0u, 0x360);
    StoreDword(0x00A17EF8u, 3);
    StoreDword(0x00A17EFCu, 0x357);
    StoreDword(0x00A17F00u, 0x361);
    StoreDword(0x00A17EA8u, 3);
    StoreDword(0x00A17EACu, 0x359);
    StoreDword(0x00A17EB0u, 0x363);
    StoreDword(0x00A18088u, 3);
    StoreDword(0x00A1808Cu, 0x35C);
    StoreDword(0x00A18090u, 0x366);

    if (game::IsRace(race, game::RaceKind::Vikings)) {
        StoreDword(0x00A17EC8u, 3);
        StoreDword(0x00A17ECCu, 0x358);
        StoreDword(0x00A17ED0u, 0x362);
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        StoreDword(0x00A17F88u, 3);
        StoreDword(0x00A17F8Cu, 0x35D);
        StoreDword(0x00A17F90u, 0x367);
        StoreDword(0x00A17ED8u, 3);
        StoreDword(0x00A17EDCu, 0x358);
        StoreDword(0x00A17EE0u, 0x362);
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        StoreDword(0x00A180F8u, 3);
        StoreDword(0x00A180FCu, 0x35D);
        StoreDword(0x00A18100u, 0x367);
        StoreDword(0x00A180D8u, 3);
        StoreDword(0x00A180DCu, 0x358);
        StoreDword(0x00A180E0u, 0x362);
    } else {
        StoreDword(0x00A17E98u, 3);
        StoreDword(0x00A17E9Cu, 0x35D);
        StoreDword(0x00A17EA0u, 0x367);
    }

    StoreDword(0x00A17F70u, 0x366);
    StoreDword(0x00A18030u, 0x366);
    StoreDword(0x00A17EE8u, 0);
    StoreDword(0x00A17F18u, 0);
    StoreDword(0x00A17F58u, 0);
    StoreDword(0x00A17F68u, 0);
    StoreDword(0x00A17FB8u, 0);
    StoreDword(0x00A17FC8u, 0);
    StoreDword(0x00A17FD8u, 0);
    StoreDword(0x00A17FDCu, 0x356);
    StoreDword(0x00A18078u, 0);
    StoreDword(0x00A17F9Cu, 0x356);
    StoreDword(0x00A18080u, 0x362);
    StoreDword(0x00A17EC0u, 0x362);
    StoreDword(0x00A17F6Cu, 0x35C);
    StoreDword(0x00A1802Cu, 0x35C);

    StoreDword(0x00A17EECu, 0x357);
    StoreDword(0x00A17EF0u, 0x361);
    StoreDword(0x00A17F1Cu, 0x35D);
    StoreDword(0x00A17F20u, 0x367);
    StoreDword(0x00A17F5Cu, 0x359);
    StoreDword(0x00A17F60u, 0x363);
    StoreDword(0x00A17FBCu, 0x35A);
    StoreDword(0x00A17FC0u, 0x364);
    StoreDword(0x00A17FCCu, 0x35B);
    StoreDword(0x00A17FD0u, 0x365);
    StoreDword(0x00A17FE0u, 0x360);
    StoreDword(0x00A1807Cu, 0x358);
    StoreDword(0x00A17F98u, 2);
    StoreDword(0x00A17FA0u, 0x360);
    StoreDword(0x00A18008u, 2);
    StoreDword(0x00A1800Cu, 0x35B);
    StoreDword(0x00A18010u, 0x365);
    StoreDword(0x00A18028u, 2);
    StoreDword(0x00A18038u, 2);
    StoreDword(0x00A1803Cu, 0x359);
    StoreDword(0x00A18040u, 0x363);
    StoreDword(0x00A18048u, 2);
    StoreDword(0x00A1804Cu, 0x35A);
    StoreDword(0x00A18050u, 0x364);
    StoreDword(0x00A18068u, 2);
    StoreDword(0x00A1806Cu, 0x357);
    StoreDword(0x00A18070u, 0x361);
    StoreDword(0x00A17EB8u, 2);
    StoreDword(0x00A17EBCu, 0x358);

    S4R_NO_TAIL_JUMP();
}
