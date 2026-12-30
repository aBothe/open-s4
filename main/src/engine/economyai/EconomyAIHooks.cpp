/*
 * EconomyAIHooks.cpp - installs the rebuilt functions of EconomyAI.dll (engine::economyai). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read from the file with pefile.
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/economyai/EconomyAIHooks.hpp"
#include "engine/economyai/planning/EcoDecisionPlanner.hpp"
#include "engine/economyai/records/EcoRecord.hpp"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/support/EcoStubFunctions.hpp"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"
#include "engine/economyai/sector/EcoPlannerActions.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"

namespace engine::economyai {

namespace {

const DllHook kHooks[] = {
    {0x1980EA00, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorBuffer_ReleaseBlock), "EcoSectorBuffer::ReleaseBlock (0x1980EA00)"},
    {0x19810D10, {0x6A, 0xFF, 0x68, 0x71, 0x58}, reinterpret_cast<void *>(S4R_EcoRecord_CopyConstruct), "EcoRecord::CopyConstructInto (0x19810D10)"},
    {0x19810E00, {0x51, 0x53, 0x55, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoRecord_AssignFrom), "EcoRecord::AssignFrom (0x19810E00)"},
    {0x198113A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_DestroyAndFree), "EcoSectorAiObject::DestroyAndFree (0x198113A0 slot 0)"},
    {0x198113C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_AppendObject), "EcoSectorAiObject::AppendObject (0x198113C0 slot 2)"},
    {0x19811450, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_GetValue), "EcoSectorAiObject::GetValue (0x19811450 slot 3)"},
    {0x19811460, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_SetValue), "EcoSectorAiObject::SetValue (0x19811460 slot 4)"},
    {0x19811470, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_StorageFinish), "EcoSectorAiObject::StorageFinish (0x19811470 slot 1)"},
    {0x19813A80, {0x8B, 0x4C, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindFourFiveEight), "EcoDecisionPlanner::ClassifyKindFourFiveEight (slot 9; 0x19813A80)"},
    {0x19813C90, {0x8B, 0x4C, 0x24, 0x04, 0xB8}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindTwoOrOne), "EcoDecisionPlanner::ClassifyKindTwoOrOne (slot 2; 0x19813C90)"},
    {0x198130D0, {0x6A, 0xFF, 0x68, 0x59, 0x5C}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_BuildKindRecords), "EcoSectorPlanner::BuildKindRecords (0x198130D0)"},
    {0x19813CB0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_19813CB0), "EcoStub::NoOpStdcallTwo (0x19813CB0)"},
    {0x19813CC0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoReturnZero_19813CC0), "EcoStub::ReturnZero (0x19813CC0)"},
    {0x19813CD0, {0xC2, 0x04, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallOne_19813CD0), "EcoStub::NoOpStdcallOne (0x19813CD0)"},
    {0x19813CF0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_19813CF0), "EcoStub::NoOpStdcallTwo (0x19813CF0)"},
    {0x19814300, {0x68, 0x50, 0xA4, 0x81, 0x19}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_InitializeFrequency), "EcoPhaseTimer::InitializeFrequency (0x19814300)"},
    {0x19814490, {0x56, 0x8B, 0xF1, 0x56, 0xFF}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Reset), "EcoPhaseTimer::Reset (0x19814490)"},
    {0x19813AA0, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_ReadKindBNodeState), "EcoSectorPlanner::ReadKindBNodeState (0x19813AA0)"},
    {0x19814130, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_IAIEcoSectorAI_CreateEcoSectorAI), "IAIEcoSectorAI::CreateEcoSectorAI (0x19814130 stdcall one argument ret 4)"},
    {0x198138A0, {0x51, 0x8B, 0x44, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoPlannerActions_RateRequest), "EcoPlannerActions::RateRequest (0x198138A0)"},
    {0x19813D00, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoPlannerActions_QueueRequestJob), "EcoPlannerActions::QueueRequestJob (0x19813D00)"},
    {0x198115A0, {0x6A, 0xFF, 0x64, 0xA1, 0x00}, reinterpret_cast<void *>(S4R_EcoPlannerDecision_Decide), "EcoPlannerDecision::Decide (0x198115A0)"},
};

} /* namespace */

void S4R_InstallEconomyAIHooks()
{
    InstallDllHooks("EconomyAI.dll", 0x19800000u, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace engine::economyai */
