/*
 * EconomyAIHooks.cpp - installs the rebuilt functions of EconomyAI.dll (engine::economyai). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read from the file with pefile.
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/economyai/EconomyAIHooks.hpp"
#include "engine/economyai/planning/EcoDecisionPlanner.hpp"
#include "engine/economyai/support/EcoGridArithmetic.hpp"
#include "engine/economyai/records/EcoKindRules.hpp"
#include "engine/economyai/records/EcoKindSlotTable.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/records/EcoRecord.hpp"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoSlotRecord.hpp"
#include "engine/economyai/support/EcoWeightedMatches.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoActionNode.hpp"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/nodes/EcoPartHolderNode.hpp"
#include "engine/economyai/nodes/EcoNodeListNode.hpp"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoListOwner.hpp"
#include "engine/economyai/support/EcoNoOperation.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/support/EcoIdPrefixRelation.hpp"
#include "engine/economyai/nodes/EcoValueListNode.hpp"
#include "engine/economyai/support/EcoCodeSet.hpp"
#include "engine/economyai/nodes/EcoKindNode.hpp"
#include "engine/economyai/nodes/EcoNodeHoldingList.hpp"
#include "engine/economyai/support/EcoStubFunctions.hpp"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/support/EcoCopyDwordRange.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"
#include "engine/economyai/sector/EcoStorageUpdate.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"
#include "engine/economyai/sector/EcoPlannerActions.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"

namespace engine::economyai {

namespace {

const DllHook kHooks[] = {
    {0x19804010, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, reinterpret_cast<void *>(S4R_EcoSlotRecord_Initialize), "EcoSlotRecord::Initialize (0x19804010)"},
    {0x19804030, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSlotRecord_Destruct), "EcoSlotRecord::Destruct (0x19804030)"},
    {0x19805EA0, {0x8B, 0x44, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(S4R_EcoKindRules_IsSelectedKind), "EcoKindRules::IsSelectedKind (0x19805EA0)"},
    {0x1980A4C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoGridArithmetic_IndexInTenWideRows), "EconomyAI::EcoGridArithmetic::IndexInTenWideRows (0x1980A4C0)"},
    {0x1980A870, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoGridArithmetic_PositionsShareBlock), "EconomyAI::EcoGridArithmetic::PositionsShareBlock (0x1980A870)"},
    {0x1980B0A0, {0x56, 0x8B, 0xF1, 0x83, 0x7E}, reinterpret_cast<void *>(S4R_EcoSectorStorage_BuildKindSlots), "EcoSectorStorage::BuildKindSlots (0x1980B0A0)"},
    {0x1980B5E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_Initialize), "EcoSectorStorage::Initialize (0x1980B5E0)"},
    {0x1980B680, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ReleaseOwnedObjects), "EcoSectorStorage::ReleaseOwnedObjects (0x1980B680)"},
    {0x1980B6C0, {0x6A, 0xFF, 0x68, 0x6B, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ScanRecordsFromCursor), "EcoSectorStorage::ScanRecordsFromCursor (0x1980B6C0)"},
    {0x1980B830, {0x8B, 0x41, 0x1C, 0x8D, 0x50}, reinterpret_cast<void *>(S4R_EcoSectorStorage_NextRecordId), "EcoSectorStorage::NextRecordId (0x1980B830)"},
    {0x1980B840, {0x56, 0x57, 0x8B, 0x7C, 0x24}, reinterpret_cast<void *>(S4R_EcoSectorStorage_AddRecord), "EcoSectorStorage::AddRecord (0x1980B840)"},
    {0x1980B870, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorStorage_AddRecordWithValue), "EcoSectorStorage::AddRecordWithValue (0x1980B870)"},
    {0x1980B890, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindRecordById), "EcoSectorStorage::FindRecordById (0x1980B890)"},
    {0x1980B8B0, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindRecordByKind), "EcoSectorStorage::FindRecordByKind (0x1980B8B0)"},
    {0x1980B900, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind5ByKey2C), "EcoSectorStorage::FindKind5ByKey2C (0x1980B900)"},
    {0x1980B930, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind2ByKeys2CAnd30), "EcoSectorStorage::FindKind2ByKeys2CAnd30 (0x1980B930)"},
    {0x1980B970, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind7ByKey58), "EcoSectorStorage::FindKind7ByKey58 (0x1980B970)"},
    {0x1980B9A0, {0x6A, 0x06, 0xE8, 0x09, 0xFF}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ForwardToKind6Record), "EcoSectorStorage::ForwardToKind6Record (0x1980B9A0)"},
    {0x1980B9C0, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind9ByKeys30And34), "EcoSectorStorage::FindKind9ByKeys30And34 (0x1980B9C0)"},
    {0x1980BA00, {0x53, 0x55, 0x56, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CopyKind9Entries), "EcoSectorStorage::CopyKind9Entries (0x1980BA00)"},
    {0x1980BA80, {0x8B, 0x41, 0x04, 0x55, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind9ByPackedPoint), "EcoSectorStorage::FindKind9ByPackedPoint (0x1980BA80)"},
    {0x1980BAD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountForCode), "EcoSectorStorage::CountForCode (0x1980BAD0)"},
    {0x1980BC10, {0x53, 0x56, 0x57, 0x8B, 0x7C}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountForCodeWithinLimit), "EcoSectorStorage::CountForCodeWithinLimit (0x1980BC10)"},
    {0x1980BC40, {0x51, 0x53, 0x55, 0x56, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ClassifyAtCell), "EcoSectorStorage::ClassifyAtCell (0x1980BC40)"},
    {0x1980BD90, {0x83, 0xEC, 0x0C, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountMatchingCells), "EcoSectorStorage::CountMatchingCells (0x1980BD90)"},
    {0x1980BF40, {0x83, 0xEC, 0x40, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_UpdateBestCell), "EcoSectorStorage::UpdateBestCell (0x1980BF40)"},
    {0x1980C2E0, {0x83, 0xEC, 0x28, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindBestCellInWindow), "EcoSectorStorage::FindBestCellInWindow (0x1980C2E0)"},
    {0x1980C480, {0x8B, 0x41, 0x04, 0x33, 0xC9}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ClearKind2Flags), "EcoSectorStorage::ClearKind2Flags (0x1980C480)"},
    {0x1980C950, {0x83, 0xEC, 0x08, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoSectorStorage_UpdateNearestDistance), "EcoSectorStorage::UpdateNearestDistance (0x1980C950)"},
    {0x1980CA80, {0x6A, 0xFF, 0x68, 0xD8, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectCellsAroundKind2), "EcoSectorStorage::CollectCellsAroundKind2 (0x1980CA80)"},
    {0x1980CBF0, {0x8B, 0x44, 0x24, 0x04, 0x53}, reinterpret_cast<void *>(S4R_EcoWeightedMatches_Sum), "EcoWeightedMatches::Sum (0x1980CBF0)"},
    {0x1980CC50, {0x51, 0x8B, 0x54, 0x24, 0x10}, reinterpret_cast<void *>(S4R_EcoSectorStorage_NearRecordWithinLimit), "EcoSectorStorage::NearRecordWithinLimit (0x1980CC50)"},
    {0x1980D6D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoKindSlotTable_FindSlotIndex), "EcoKindSlotTable::FindSlotIndex (0x1980D6D0)"},
    {0x1980EA00, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorBuffer_ReleaseBlock), "EcoSectorBuffer::ReleaseBlock (0x1980EA00)"},
    {0x1980F5B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_SetNodeStateFromFlag), "EcoNodeRegistry::SetNodeStateFromFlag (0x1980F5B0)"},
    {0x1980F6E0, {0x55, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindIdOfKindBNode), "EcoNodeRegistry::FindIdOfKindBNode (0x1980F6E0)"},
    {0x1980F760, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_ReadNodeReference), "EcoNodeRegistry::ReadNodeReference (0x1980F760)"},
    {0x1980F7A0, {0x53, 0x55, 0x8B, 0xE9, 0x56}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_ContainsIdInIdLists), "EcoNodeRegistry::ContainsIdInIdLists (0x1980F7A0)"},
    {0x1980F820, {0x56, 0x57, 0x8B, 0x7C, 0x24}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FollowKindBChainId), "EcoNodeRegistry::FollowKindBChainId (0x1980F820)"},
    {0x1980F8D0, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_ContainsKindSevenNode), "EcoNodeRegistry::ContainsKindSevenNode (0x1980F8D0)"},
    {0x1980F900, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_SetFieldsOfKindSevenChild), "EcoNodeRegistry::SetFieldsOfKindSevenChild (0x1980F900)"},
    {0x1980FC30, {0x55, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_NoUnclaimedKindBNodeWith), "EcoNodeRegistry::NoUnclaimedKindBNodeWith (0x1980FC30)"},
    {0x1980FC80, {0x56, 0x57, 0x8B, 0xF9, 0x33}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_MarkKindBNodesWithLinkedId), "EcoNodeRegistry::MarkKindBNodesWithLinkedId (0x1980FC80)"},
    {0x1980FCD0, {0x55, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindKindCNodeByField2C), "EcoNodeRegistry::FindKindCNodeByField2C (0x1980FCD0)"},
    {0x19810D10, {0x6A, 0xFF, 0x68, 0x71, 0x58}, reinterpret_cast<void *>(S4R_EcoRecord_CopyConstruct), "EcoRecord::CopyConstructInto (0x19810D10)"},
    {0x19810E00, {0x51, 0x53, 0x55, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoRecord_AssignFrom), "EcoRecord::AssignFrom (0x19810E00)"},
    {0x19810FF0, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, reinterpret_cast<void *>(S4R_EcoRecord_ScalarDeletingDestructor), "EcoRecord::ScalarDeletingDestructor (0x19810FF0)"},
    {0x19811220, {0x6A, 0xFF, 0x68, 0xAC, 0x58}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_Initialize), "EcoSectorAiObject::Initialize (0x19811220)"},
    {0x19811330, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_ReleaseMembers), "EcoSectorAiObject::ReleaseMembers (0x19811330)"},
    {0x198113A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_DestroyAndFree), "EcoSectorAiObject::DestroyAndFree (0x198113A0 slot 0)"},
    {0x198113C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_AppendObject), "EcoSectorAiObject::AppendObject (0x198113C0 slot 2)"},
    {0x19811450, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_GetValue), "EcoSectorAiObject::GetValue (0x19811450 slot 3)"},
    {0x19811460, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_SetValue), "EcoSectorAiObject::SetValue (0x19811460 slot 4)"},
    {0x19811470, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_StorageFinish), "EcoSectorAiObject::StorageFinish (0x19811470 slot 1)"},
    {0x19811490, {0x6A, 0xFF, 0x68, 0xE8, 0x58}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_Construct), "EcoSectorPlanner::Construct (0x19811490)"},
    {0x19811520, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_ConfigureIndexPairs), "EcoSectorPlanner::ConfigureIndexPairs (0x19811520)"},
    {0x19811590, {0xC7, 0x01, 0x98, 0x62, 0x81}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_DestroyBody), "EcoSectorPlanner::DestroyBody (0x19811590)"},
    {0x198130B0, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ResetState), "EcoDecisionPlanner::ResetState (0x198130B0)"},
    {0x19813A80, {0x8B, 0x4C, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindFourFiveEight), "EcoDecisionPlanner::ClassifyKindFourFiveEight (slot 9; 0x19813A80)"},
    {0x19813C90, {0x8B, 0x4C, 0x24, 0x04, 0xB8}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindTwoOrOne), "EcoDecisionPlanner::ClassifyKindTwoOrOne (slot 2; 0x19813C90)"},
    {0x19805190, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19805190)"},
    {0x198091F0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, reinterpret_cast<void *>(S4R_EcoRecordTable_AppendEntry), "EcoRecordTable::AppendEntry (0x198091F0)"},
    {0x198092F0, {0xA1, 0x58, 0xA3, 0x81, 0x19}, reinterpret_cast<void *>(S4R_EcoProductionTable_InitializeFixedRows), "EcoProductionTable::InitializeFixedRows (0x198092F0)"},
    {0x19809AC0, {0x8B, 0x54, 0x24, 0x04, 0x57}, reinterpret_cast<void *>(S4R_EcoProductionTable_AddRecord), "EcoProductionTable::AddRecord (0x19809AC0)"},
    {0x19809BB0, {0x8B, 0x54, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoProductionTable_FindProductIdBySearchKey), "EcoProductionTable::FindProductIdBySearchKey (0x19809BB0)"},
    {0x19809C30, {0x53, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(S4R_EcoProductionTable_FindNthProductIdByMatchKey), "EcoProductionTable::FindNthProductIdByMatchKey (0x19809C30)"},
    {0x1980A4E0, {0x8B, 0x4C, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoIdPrefixRelation_IsEqualOrDecimalPrefix), "EcoIdPrefixRelation::IsEqualOrDecimalPrefix (0x1980A4E0)"},
    {0x1980AAD0, {0x6A, 0xFF, 0x68, 0xF9, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_AddInitialRecords), "EcoSectorStorage::AddInitialRecords (0x1980AAD0)"},
    {0x1980CF30, {0x56, 0x57, 0x8B, 0xF9, 0x33}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ReplaceKind2Keys), "EcoSectorStorage::ReplaceKind2Keys (0x1980CF30)"},
    {0x1980CF90, {0x6A, 0xFF, 0x68, 0x14, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKindSlotCells), "EcoSectorStorage::CollectKindSlotCells (0x1980CF90)"},
    {0x1980D9B0, {0x6A, 0xFF, 0x68, 0x48, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKeyedPairs), "EcoSectorStorage::CollectKeyedPairs (0x1980D9B0)"},
    {0x1980DBC0, {0x8B, 0x44, 0x24, 0x0C, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountKind9AboveEvaluatorValue), "EcoSectorStorage::CountKind9AboveEvaluatorValue (0x1980DBC0)"},
    {0x1980DC50, {0x8B, 0x49, 0x04, 0x33, 0xC0}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountKind2ByKey54WhenKey30IsThree), "EcoSectorStorage::CountKind2ByKey54WhenKey30IsThree (0x1980DC50)"},
    {0x1980DC90, {0x55, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind9PointByKey30), "EcoSectorStorage::FindKind9PointByKey30 (0x1980DC90)"},
    {0x1980DCF0, {0x83, 0xEC, 0x18, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_NearestKind6Point), "EcoSectorStorage::NearestKind6Point (0x1980DCF0)"},
    {0x1980DFE0, {0x56, 0x8B, 0xF1, 0x6A, 0x29}, reinterpret_cast<void *>(S4R_EcoSectorStorage_StatusCode), "EcoSectorStorage::StatusCode (0x1980DFE0)"},
    {0x1980E1D0, {0x8B, 0x44, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(S4R_IsListedCode), "IsListedCode (0x1980E1D0)"},
    {0x1980E350, {0x6A, 0xFF, 0x68, 0xA8, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ScoreCodeAtPoints), "EcoSectorStorage::ScoreCodeAtPoints (0x1980E350)"},
    {0x1980EDF0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ScoreRecordsForCode), "EcoSectorStorage::ScoreRecordsForCode (0x1980EDF0)"},
    {0x1980EFE0, {0x6A, 0xFF, 0x68, 0xF6, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectWindowCellsAroundKind6Points), "EcoSectorStorage::CollectWindowCellsAroundKind6Points (0x1980EFE0)"},
    {0x1980F860, {0x51, 0x56, 0x8B, 0xF1, 0x8D}, reinterpret_cast<void *>(S4R_EcoSectorStorage_UpdateKindSevenNodes), "EcoSectorStorage::UpdateKindSevenNodes (0x1980F860)"},
    {0x198130D0, {0x6A, 0xFF, 0x68, 0x59, 0x5C}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_BuildKindRecords), "EcoSectorPlanner::BuildKindRecords (0x198130D0)"},
    {0x19813CB0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_19813CB0), "EcoStub::NoOpStdcallTwo (0x19813CB0)"},
    {0x19813CC0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoReturnZero_19813CC0), "EcoStub::ReturnZero (0x19813CC0)"},
    {0x19813CD0, {0xC2, 0x04, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallOne_19813CD0), "EcoStub::NoOpStdcallOne (0x19813CD0)"},
    {0x19813CF0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_19813CF0), "EcoStub::NoOpStdcallTwo (0x19813CF0)"},
    {0x198142A0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_198142A0), "EcoStub::NoOpStdcallTwo (0x198142A0)"},
    {0x198142B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDeleteFirstStdcallTwo_198142B0), "EcoStub::DeleteFirstStdcallTwo (0x198142B0)"},
    {0x198142C0, {0xC2, 0x04, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallOne_198142C0), "EcoStub::NoOpStdcallOne (0x198142C0)"},
    {0x19814300, {0x68, 0x50, 0xA4, 0x81, 0x19}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_InitializeFrequency), "EcoPhaseTimer::InitializeFrequency (0x19814300)"},
    {0x19814490, {0x56, 0x8B, 0xF1, 0x56, 0xFF}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Reset), "EcoPhaseTimer::Reset (0x19814490)"},
    {0x198144C0, {0x56, 0x8B, 0xF1, 0x57, 0x8D}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Sample), "EcoPhaseTimer::Sample (0x198144C0)"},
    {0x19805180, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19805180; same body as 0x19805190)"},
    {0x19807AE0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, reinterpret_cast<void *>(S4R_EcoEconomyObject_Construct), "EcoEconomyObject::Construct (0x19807AE0)"},
    {0x19807B00, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoEconomyObject_DestructorBody), "EcoEconomyObject::DestructorBody (0x19807B00)"},
    {0x19807B10, {0x8B, 0x81, 0x20, 0x03, 0x00}, reinterpret_cast<void *>(S4R_EcoEconomyObject_AddOrReplaceEntry), "EcoEconomyObject::AddOrReplaceEntry (0x19807B10)"},
    {0x19807BC0, {0x51, 0x53, 0x55, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoEconomyObject_FindEntryResult), "EcoEconomyObject::FindEntryResult (0x19807BC0)"},
    {0x19807C50, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoEconomyObject_CheckCode), "EcoEconomyObject::CheckCode (0x19807C50)"},
    {0x19807DE0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, reinterpret_cast<void *>(S4R_EcoEconomyObject_ReturnsZeroForArgument), "EcoEconomyObject::ReturnsZeroForArgument (0x19807DE0)"},
    {0x19807E50, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19807E50; same body as 0x19805190)"},
    {0x19809F70, {0x51, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindField18ByKeyAndId), "EcoNodeRegistry::FindField18ByKeyAndId (0x19809F70)"},
    {0x19809FC0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_AppendNodeUnlessKeyFound), "EcoNodeRegistry::AppendNodeUnlessKeyFound (0x19809FC0)"},
    {0x1980A020, {0x51, 0x89, 0x4C, 0x24, 0x00}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindNodeByField2CAndId), "EcoNodeRegistry::FindNodeByField2CAndId (0x1980A020)"},
    {0x1980A110, {0x8B, 0x44, 0x24, 0x08, 0x53}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_RemoveMatchingNodes), "EcoNodeRegistry::RemoveMatchingNodes (0x1980A110)"},
    {0x1980A7C0, {0x8B, 0x41, 0x14, 0xC3, 0x90}, reinterpret_cast<void *>(S4R_EcoSectorStorage_SecondArgument), "EcoSectorStorage::SecondArgument (0x1980A7C0)"},
    {0x1980A7D0, {0x8B, 0x41, 0x14, 0x85, 0xC0}, reinterpret_cast<void *>(S4R_EcoSectorStorage_TryClaimSecondArgument), "EcoSectorStorage::TryClaimSecondArgument (0x1980A7D0)"},
    {0x1980A820, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ResetWhenSecondArgumentIs), "EcoSectorStorage::ResetWhenSecondArgumentIs (0x1980A820)"},
    {0x1980DB90, {0x8B, 0x49, 0x04, 0x33, 0xC0}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountKind2RecordsByKey54), "EcoSectorStorage::CountKind2RecordsByKey54 (0x1980DB90)"},
    {0x19813AA0, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_ReadKindBNodeState), "EcoSectorPlanner::ReadKindBNodeState (0x19813AA0)"},
    {0x198144B0, {0x83, 0xC1, 0x10, 0x51, 0xFF}, reinterpret_cast<void *>(S4R_EcoPhaseTimer_StampLastCounter), "EcoPhaseTimer::StampLastCounter (0x198144B0)"},
    {0x198051D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoCopyDwordRange), "EconomyAI::EcoCopyDwordRange (0x198051D0)"},
    {0x198078D0, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, reinterpret_cast<void *>(S4R_EcoKindSlot_Construct), "EcoKindSlot::Construct (0x198078D0)"},
    {0x19807AA0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoKindSlot_Destruct), "EcoKindSlot::Destruct (0x19807AA0)"},
    {0x1980A560, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNumberedNodeRegistry_LinkedNodeOfId), "EconomyAI::EcoNumberedNodeRegistry::LinkedNodeOfId (0x1980A560)"},
    {0x1980A3A0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNumberedNodeRegistry_FindNodeWords), "EconomyAI::EcoNumberedNodeRegistry::FindNodeWords (0x1980A3A0)"},
    {0x1980A440, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNumberedNodeRegistry_LinkedIdOfNode), "EconomyAI::EcoNumberedNodeRegistry::LinkedIdOfNode (0x1980A440)"},
    {0x1980A480, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNumberedNodeRegistry_Field2COfNode), "EconomyAI::EcoNumberedNodeRegistry::Field2COfNode (0x1980A480)"},
    {0x1980A4A0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNumberedNodeRegistry_IdOfLinkedNode), "EconomyAI::EcoNumberedNodeRegistry::IdOfLinkedNode (0x1980A4A0)"},
    {0x19809C00, {0x8B, 0x44, 0x24, 0x08, 0x8D}, reinterpret_cast<void *>(engine::economyai::S4R_EcoProductionTable_SearchKeyOfProduct), "EconomyAI::EcoProductionTable::SearchKeyOfProduct (0x19809C00)"},
    {0x1980DAD0, {0x8B, 0x41, 0x04, 0x56, 0x33}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKind2PairsByKey54), "EcoSectorStorage::CollectKind2PairsByKey54 (0x1980DAD0)"},
    {0x19814130, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_IAIEcoSectorAI_CreateEcoSectorAI), "IAIEcoSectorAI::CreateEcoSectorAI (0x19814130 stdcall one argument ret 4)"},
    {0x198142D0, {0xA1, 0x80, 0xA5, 0x81, 0x19}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_InitializeAndClear), "EcoPhaseTimer::InitializeAndClear (0x198142D0)"},
    {0x19804000, {0x8B, 0xC1, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSlotRecord_ConstructElement), "EcoSlotRecord::ConstructElement (0x19804000)"},
    {0x198091E0, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoRecordTable_DestructEntries), "EcoRecordTable::DestructEntries (0x198091E0)"},
    {0x19809AB0, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoProductionTable_DestructFixedRows), "EcoProductionTable::DestructFixedRows (0x19809AB0)"},
    {0x19808F80, {0xA1, 0x54, 0xA3, 0x81, 0x19}, reinterpret_cast<void *>(S4R_EcoRecordTable_InitializeEntries), "EcoRecordTable::InitializeEntries (0x19808F80)"},
    {0x19809D10, {0x6A, 0xFF, 0x68, 0x31, 0x54}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_Construct), "EcoNumberedNodeRegistry::Construct (0x19809D10)"},
    {0x19809DE0, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_AddNumberedNode), "EcoNumberedNodeRegistry::AddNumberedNode (0x19809DE0)"},
    {0x19809F20, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_DestructBody), "EcoNumberedNodeRegistry::DestructBody (0x19809F20)"},
    {0x1980A1E0, {0x83, 0xEC, 0x10, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_CollectRelatedNodes), "EcoCandidateSearch::CollectRelatedNodes (0x1980A1E0)"},
    {0x1980A750, {0x8B, 0x44, 0x24, 0x10, 0x53}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_NoEntryRejectsPoint), "EcoCandidateSearch::NoEntryRejectsPoint (0x1980A750)"},
    {0x1980E240, {0x83, 0xEC, 0x10, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_FindBestPoint), "EcoCandidateSearch::FindBestPoint (0x1980E240)"},
    {0x1980E030, {0x6A, 0xFF, 0x68, 0x88, 0x57}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_ReleaseSurplusObject), "EcoCandidateSearch::ReleaseSurplusObject (0x1980E030)"},
    {0x1980B370, {0x6A, 0xFF, 0x68, 0x2E, 0x56}, reinterpret_cast<void *>(S4R_EcoStorageScoring_AddProductRecords), "EcoStorageScoring::AddProductRecords (0x1980B370)"},
    {0x1980DDC0, {0x6A, 0xFF, 0x68, 0x6B, 0x57}, reinterpret_cast<void *>(S4R_EcoStorageScoring_CentrePointForCode), "EcoStorageScoring::CentrePointForCode (0x1980DDC0)"},
    {0x1980D700, {0x83, 0xEC, 0x10, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoStorageScoring_ChooseSlot), "EcoStorageScoring::ChooseSlot (0x1980D700)"},
    {0x1980D880, {0x6A, 0xFF, 0x68, 0x28, 0x57}, reinterpret_cast<void *>(S4R_EcoStorageScoring_TotalForKey), "EcoStorageScoring::TotalForKey (0x1980D880)"},
    {0x1980F950, {0x6A, 0xFF, 0x68, 0x28, 0x58}, reinterpret_cast<void *>(S4R_EcoStorageUpdate_GiveAmountsToUnit), "EcoStorageUpdate::GiveAmountsToUnit (0x1980F950)"},
    {0x1980FD10, {0x6A, 0xFF, 0x68, 0x4B, 0x58}, reinterpret_cast<void *>(S4R_EcoStorageUpdate_ProcessManagerEvents), "EcoStorageUpdate::ProcessManagerEvents (0x1980FD10)"},
    {0x1980E8B0, {0x6A, 0xFF, 0x68, 0xC8, 0x57}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_CollectScoredRecords), "EcoStoragePointScoring::CollectScoredRecords (0x1980E8B0)"},
    {0x1980EAC0, {0x83, 0xEC, 0x1C, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_ScorePoint), "EcoStoragePointScoring::ScorePoint (0x1980EAC0)"},
    {0x198141B0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_ReleaseEntries), "EcoStoragePointScoring::ReleaseEntries (0x198141B0)"},
    {0x198138A0, {0x51, 0x8B, 0x44, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoPlannerActions_RateRequest), "EcoPlannerActions::RateRequest (0x198138A0)"},
    {0x19813D00, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoPlannerActions_QueueRequestJob), "EcoPlannerActions::QueueRequestJob (0x19813D00)"},
    {0x198140D0, {0x8B, 0x44, 0x24, 0x08, 0x56}, reinterpret_cast<void *>(S4R_EcoPlannerActions_ScoreNode), "EcoPlannerActions::ScoreNode (0x198140D0)"},
    {0x1980F3B0, {0x6A, 0xFF, 0x68, 0x0B, 0x58}, reinterpret_cast<void *>(S4R_EcoSectorStorage_AveragePointForCode), "EcoSectorStorage::AveragePointForCode (0x1980F3B0)"},
    {0x19813B00, {0x53, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_FillRequiredCodes), "EcoSectorPlanner::FillRequiredCodes (0x19813B00)"},
    {0x19813BD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_TargetPointOfProduct), "EcoSectorPlanner::TargetPointOfProduct (0x19813BD0)"},
    {0x198115A0, {0x6A, 0xFF, 0x64, 0xA1, 0x00}, reinterpret_cast<void *>(S4R_EcoPlannerDecision_Decide), "EcoPlannerDecision::Decide (0x198115A0)"},
};

} /* namespace */

void S4R_InstallEconomyAIHooks()
{
    InstallDllHooks("EconomyAI.dll", 0x19800000u, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace engine::economyai */
