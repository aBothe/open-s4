/*
 * RaceName.cpp - the race name lookup 0x4F3100 (RaceName.hpp): the pointer table at 0x65D760 indexed by the race, or "<INVALID>".
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/RaceName.hpp"

namespace game {

#define RACE_NAMES ((const char *const *)EXE_ADDRESS(0x0065D760))

/* 0x4F3100: cmp eax,5; jae -> "<INVALID>"; else mov eax,[RACE_NAMES + eax*4]; ret */
const char *RaceName::Of(uint32_t race)
{
    if (race >= 5)
        return "<INVALID>";
    return RACE_NAMES[race];
}

}

/* the hook entry */
const char *CC_CDECL S4R_RaceName_Of(uint32_t race) { return game::RaceName::Of(race); }
