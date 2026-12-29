/* util/MapFormatInitialisers.cpp - the initialisers of the global map file name formats (see MapFormatInitialisers.hpp).
 *
 * The literals are the originals' strings (0x652FFC, 0x652FD8, 0x652FB8, 0x652F94 for Mission CD 2; 0x653754, 0x653730,
 * 0x653710, 0x6536EC for Mission CD 3; 0x65342C for the tutorial).
 */
#include "util/MapFileNameFormats.hpp"
#include "util/MapFormatInitialisers.hpp"
#include "util/StringInitialiserSteps.hpp"

/* 0x4D6280 (thiscall, no stack arguments; ret 0): the Mission CD 2 map formats. roman (0x7B8770) and maya (0x7B8790) go
 * through _Grow, viking (0x7B8780) and trojan (0x7B87A0) through assign(text, n). */
void CC_THISCALL S4R_StaticStringInit_4D6280(void)
{
    util::AssignLiteralThroughGrow(util::MapFileNameFormats::missionCd2[0], "Map\\Campaign\\mcd2_roman%01i.map");
    util::AssignLiteralByImport(util::MapFileNameFormats::missionCd2[1], "Map\\Campaign\\mcd2_viking%01i.map");
    util::AssignLiteralThroughGrow(util::MapFileNameFormats::missionCd2[2], "Map\\Campaign\\mcd2_maya%01i.map");
    util::AssignLiteralByImport(util::MapFileNameFormats::missionCd2[3], "Map\\Campaign\\mcd2_trojan%01i.map");
    S4R_NO_TAIL_JUMP();
}

/* 0x4DE410 (thiscall, no stack arguments; ret 0): the Mission CD 3 map formats. roman (0x7B8968) and maya (0x7B8988) go
 * through _Grow, viking (0x7B8978) and trojan (0x7B8998) through assign(text, n). */
void CC_THISCALL S4R_StaticStringInit_4DE410(void)
{
    util::AssignLiteralThroughGrow(util::MapFileNameFormats::missionCd3[0], "Map\\Campaign\\xmd3_roman%01i.map");
    util::AssignLiteralByImport(util::MapFileNameFormats::missionCd3[1], "Map\\Campaign\\xmd3_viking%01i.map");
    util::AssignLiteralThroughGrow(util::MapFileNameFormats::missionCd3[2], "Map\\Campaign\\xmd3_maya%01i.map");
    util::AssignLiteralByImport(util::MapFileNameFormats::missionCd3[3], "Map\\Campaign\\xmd3_trojan%01i.map");
    S4R_NO_TAIL_JUMP();
}

/* 0x4DCF20 (thiscall, no stack arguments; ret 0): the tutorial map format at 0x7B8930, assigned inline by the original */
void CC_THISCALL S4R_StaticStringInit_4DCF20(void)
{
    util::AssignLiteralInlined(util::MapFileNameFormats::tutorial, "Map\\Tutorial\\Tutorial%02i.map");
    S4R_NO_TAIL_JUMP();
}
