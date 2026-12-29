/* game/CellOffsetTable.hpp - the spiral of the cell offsets of S4_Main.exe, used by the ferry search (CFerrySearch::Find),
   the settlers' report (CSettlers::Report) and the other scans. The steps are pairs of signed bytes, 4 bytes per step: the
   byte at p[-1] pairs with x, the byte at p[0] with y.
   The bytes are copied from the exe: 0x66E6EC up to 0x681CB0, the 19825 steps of the spiral. What follows in the exe
   is not part of the table: a runtime type record, which is not copied, and then the variables the game writes. */
#ifndef S4R_GAME_CELLOFFSETTABLE_HPP
#define S4R_GAME_CELLOFFSETTABLE_HPP

#include "game/RingStepTable.hpp"
#include "msvc6.h"

namespace game {

struct CellOffsetTable {
    static constexpr uint32_t kStepTotal = 19825;

    /* 0x66E6EC: the spiral bytes, 19825 steps of 4 (0x66E6EC..0x681CAF) */
    static inline const int8_t kSpiralBytes[79300] = {
#include "game/CellOffsetTableSpiral.inc"
    };

    /* 0x66E6EC: the first byte of the spiral (dx of step 0) */
    static const int8_t *Spiral() { return kSpiralBytes; }
    /* 0x66E6ED: the first step of the table (dx at -1, dy at 0); the steps follow at 4 bytes each */
    static const int8_t *Steps() { return kSpiralBytes + 1; }
    /* 0x66E87D: the end of the table of steps (100 steps of 4 bytes from Steps()); the scans run while below it */
    static const int8_t *StepsEnd() { return kSpiralBytes + 1 + 400; }
    /* 0x66E5C6: the number of steps after the first one (the ferry scan is inclusive: 0..count) */
    static uint16_t &StepCount() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x0Eu)); }
    /* 0x66E5BE: the index of the last step of the ring of a radius (a word per radius at +4 * radius; the ring is scanned
       inclusive, steps 0..last). The scans of GetAmountInArea and Delete (ScriptPileNatives.cpp) and of CAIAgentGeologists use it. */
    static uint16_t LastStepOfRing(uint32_t radius) { return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u) + 4u * radius); }
    /* 0x66E5FA: the index of the last step of the neighbour ring (FindPlaceNear, 0x457DE0 scans the steps 0..this inclusive) */
    static uint16_t NeighbourLastStep() { return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x42u)); }
    /* 0x66E6EC: the dx of step `step` (signed byte at 4 * step); the dy of the step is StepDy (the next byte) */
    static const int8_t &StepDx(uint32_t step) { return kSpiralBytes[4u * step]; }
    /* 0x66E6ED: the dy of step `step` (signed byte at 4 * step + 1) */
    static const int8_t &StepDy(uint32_t step) { return kSpiralBytes[4u * step + 1u]; }
    /* 0x66E5B8: the first step of the ring of a radius (a word per radius at +4 * radius) */
    static uint16_t RingLowStep(uint32_t radius) { return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x00u) + 4u * radius); }
    /* 0x66E5C4: the end of the ring of a radius (a word per radius at +4 * radius), before the -1 that the scans apply */
    static uint16_t RingHighStep(uint32_t radius) { return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x0Cu) + 4u * radius); }
};

}

#endif
