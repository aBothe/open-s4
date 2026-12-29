/* game/RaceKind.hpp - the races (tribes) of the game: the low nibble of an object's byte +0x20, a player's race, and the
   kind number the race-based priority classes take (the low byte of the constructor's argument). DarkTribe is played only by the AI, so it has no building supply priority and no
   good transport table. */
#ifndef S4R_RACEKIND_HPP
#define S4R_RACEKIND_HPP

#include <stdint.h>

namespace game {

enum class RaceKind : uint8_t {
    Romans = 0,
    Vikings = 1,
    Mayans = 2,
    DarkTribe = 3,   /* AI-only: no supply priority, no transport table */
    Trojans = 4,
};

/* for the race fields and variables that are plain integers of several widths: compares without narrowing them */
constexpr bool IsRace(int race, RaceKind kind)
{
    return race == static_cast<int>(kind);
}

}

#endif
