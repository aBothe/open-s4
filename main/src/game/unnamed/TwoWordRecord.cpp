/* game/unnamed/TwoWordRecord.cpp - 0x497020, the constructor of TwoWordRecord (see the header) */
#include "msvc6.h"
#include "game/unnamed/TwoWordRecord.hpp"

game::unnamed::TwoWordRecord *CC_STDCALL S4R_TwoWordRecord_Construct(uint32_t firstWord, uint32_t secondWord)
{
    auto *const record = static_cast<game::unnamed::TwoWordRecord *>(msvc6::OperatorNew(sizeof(game::unnamed::TwoWordRecord)));
    record->firstWord = firstWord;
    record->secondWord = secondWord;
    S4R_NO_TAIL_JUMP();
    return record;
}
