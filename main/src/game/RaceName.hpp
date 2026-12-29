/* game/RaceName.hpp - the name of a race (RaceKind: Romans, Vikings, Mayans, DarkTribe, Trojans) from the table at 0x65D760.
   The class is a guess from the table: the five names match RaceKind's values 0..4 exactly. */
#ifndef S4R_RACENAME_HPP
#define S4R_RACENAME_HPP

#include "msvc6.h"
#include "game/RaceKind.hpp"

namespace game {

class RaceName {
public:
    /* 0x4F3100 (cdecl; one stack argument; plain ret): the name of the race (0..4: ROMAN, VIKING, MAYA, DARK, TROJAN),
       "<INVALID>" for any other value. */
    static const char *Of(RaceKind race);
};

}

/* the hook entry */
const char *CC_CDECL S4R_RaceName_Of(uint32_t race); /* 0x4F3100 (cdecl; plain ret) */

#endif
