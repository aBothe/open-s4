/*
 * EcoSectorPlanner.cpp - EcoSectorPlanner of EconomyAI.dll: constructor (0x19811490), ConfigureIndexPairs (0x19811520) and
 * the virtual slots that only forward or do nothing.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "game/ecosector/IAIEcoManager.hpp"

namespace engine {
namespace economyai {

namespace {

/* the part of a node is read as a request: its four key words are the request's +0x0C..+0x18 */
EcoPlanRequest *RequestOf(EcoListNode *part)
{
    return reinterpret_cast<EcoPlanRequest *>(part);
}

} /* namespace */

/* 0x19811490 (thiscall, two arguments: context, variant; ret 8; returns this). */
EcoSectorPlanner::EcoSectorPlanner(EcoSectorContext *contextArgument, int32_t variant)
{
    context = contextArgument;
    childObject = contextArgument->childObject;
    valueOne = contextArgument->valueOne;
    valueThree = contextArgument->valueThree;
    valueFour = contextArgument->valueFour;
    valueTwo = contextArgument->valueTwo;
    childResult = reinterpret_cast<void *>(static_cast<uintptr_t>(
        static_cast<uint32_t>(static_cast<game::ecosector::IAIEcoManager *>(childObject)->Slot34())));
    unknownAt44 = 0;
    ConfigureIndexPairs(variant);
}

/* 0x19811520 (thiscall, one argument: value; ret 4). The nine pairs are the original's calls, in the same order. */
void EcoSectorPlanner::ConfigureIndexPairs(int32_t value)
{
    configuredValue = value;
    AppendAction(1, 1);
    AppendAction(2, 2);
    AppendAction(4, 3);
    AppendAction(8, 8);
    AppendAction(3, 10);
    AppendAction(5, 4);
    AppendAction(6, 5);
    AppendAction(9, 9);
    AppendAction(10, 11);
}

EcoListOwner *EcoSectorPlanner::CandidatesOfAction(int32_t actionId, EcoListNode *part)
{
    return static_cast<EcoListOwner *>(BuildKindRecords(actionId, RequestOf(part)));
}

/* 0x19813C90 (slot 2; thiscall, ret 8): mov eax, 1; ecx = kind - 2; if ecx == 0 then eax = 2; ret 8 */
int32_t EcoSectorPlanner::CheckAction(int32_t kind, EcoListNode *part)
{
    return kind == 2 ? 2 : 1;
}

EcoOwningListNode *EcoSectorPlanner::RequirementsOfAction(int32_t kind, EcoListNode *part)
{
    return EcoPlannerDecision::Decide(*this, kind, RequestOf(part));
}

/* 0x19813CB0 (ret 8): empty */
void EcoSectorPlanner::VisitAction(int32_t actionId, EcoListNode *part)
{
}

/* 0x19813CC0: xor eax, eax; ret */
int32_t EcoSectorPlanner::UnusedSlot5()
{
    return 0;
}

/* 0x19813CD0 (ret 4): empty */
void EcoSectorPlanner::UnusedSlot6(int32_t argument)
{
}

/* 0x19813CF0 (ret 8): empty */
void EcoSectorPlanner::UnusedSlot8(int32_t firstArgument, int32_t secondArgument)
{
}

/* 0x19813A80 (slot 9; thiscall, ret 8):
 *   eax = 0; if kind < 4 (signed) return 0; if kind <= 5 return 2; if kind == 8 return 2; return 0. */
int32_t EcoSectorPlanner::ProbeAction(int32_t kind, EcoListNode *part)
{
    if (kind < 4)
        return 0;
    if (kind <= 5)
        return 2;
    if (kind == 8)
        return 2;
    return 0;
}

int32_t EcoSectorPlanner::ApplyAction(int32_t count, EcoListNode *part)
{
    return ReadKindBNodeState(count, RequestOf(part));
}

} /* namespace economyai */
} /* namespace engine */
