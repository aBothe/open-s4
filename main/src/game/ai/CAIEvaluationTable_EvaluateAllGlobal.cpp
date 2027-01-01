/**
 * @file CAIEvaluationTable_EvaluateAllGlobal.cpp
 * @brief The entry at 0x50AF70: EvaluateAll of the static CAIEvaluationTable object at 0x7D8978.
 */
#include "msvc6.h"
#include "game/ai/CAIEvaluationTable.hpp"

/* 0x50AF70 (ret 0): the original sets ecx to 0x7D8978 and jumps to CAIEvaluationTable::EvaluateAll (0x50AAA0). CAIMain::CreatePlayer
   calls EvaluateAll on Instance() directly; this entry stays for any caller that still reaches 0x50AF70 by address. */
void CC_CDECL S4R_CAIEvaluationTable_EvaluateAllGlobal_50AF70(void)
{
    game::ai::CAIEvaluationTable::Instance().EvaluateAll();
}
