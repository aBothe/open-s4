/*
 * RaceName.cpp - the race name lookup 0x4F3100 (RaceName.hpp): the pointer table at 0x65D760 indexed by the race, or "<INVALID>".
 */
#include "msvc6.h"
#include "game/RaceName.hpp"

namespace game {

namespace {
/* 0x65D760 of the original */
constexpr const char *kRaceNames[5] = {"ROMAN", "VIKING", "MAYA", "DARK", "TROJAN"};
}

/* 0x4F3100: cmp eax,5; jae -> "<INVALID>"; else mov eax,[kRaceNames + eax*4]; ret */
const char *RaceName::Of(RaceKind race)
{
    const uint32_t index = static_cast<uint32_t>(race);
    if (index >= 5)
        return "<INVALID>";
    return kRaceNames[index];
}

}

/* the hook entry */
const char *CC_CDECL S4R_RaceName_Of(uint32_t race)
{
    /* the original compares all 32 bits; 5 stands for every value outside the enum's byte */
    return game::RaceName::Of(static_cast<game::RaceKind>(race < 5 ? race : 5));
}
