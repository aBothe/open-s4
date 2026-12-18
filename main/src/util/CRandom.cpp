/**
 * @file CRandom.cpp
 * @brief util::CRandom (CRandom.hpp): the game's random generator (name a guess; `CGameType` holds one at +0x2C)
 * @details
 *   The generator holds the seed and a draw count. `Next` 0x4533C0 (thiscall, no arguments; ret 0): the counter at +4 goes up, the
 *   seed at +0 becomes seed * 0x6C078965 + 1, and the upper 16 bits of it are returned. Its one direct caller in the original is
 *   CSettler::CreateAndPlace (0x45322C), for the new settler's heading; the other draws of the game are inlined.
 */
#include "util/CRandom.hpp"

namespace util {

/* 0x4533C0 */
uint32_t CRandom::Next()
{
    return Step() >> 16;
}

}

uint32_t CC_THISCALL S4R_CRandom_Next(util::CRandom *self)
{
    return self->Next();
}
