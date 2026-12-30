/*
 * EconomyAIHooks.cpp - installs the rebuilt functions of EconomyAI.dll (engine::economyai). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read from the file with pefile.
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/economyai/EconomyAIHooks.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/records/EcoCounterRecord.hpp"
#include "engine/economyai/planning/EcoDecisionPlanner.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/support/EcoGridArithmetic.hpp"
#include "engine/economyai/records/EcoKindRules.hpp"
#include "engine/economyai/records/EcoKindSlotTable.hpp"
#include "engine/economyai/records/EcoLinkedRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/support/EcoNoResult.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"
#include "engine/economyai/support/EcoPairDistance.hpp"
#include "engine/economyai/support/EcoPairList.hpp"
#include "engine/economyai/planning/EcoPlanningLimits.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/records/EcoRecord.hpp"
#include "engine/economyai/records/EcoScoredRecord.hpp"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoSlotRecord.hpp"
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/support/EcoWeightedMatches.hpp"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/support/EcoDebugIndentation.hpp"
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
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/support/EcoNoOperation.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/support/EcoIdPrefixRelation.hpp"
#include "engine/economyai/nodes/EcoValueListNode.hpp"
#include "engine/economyai/support/EcoKeyPairs.hpp"
#include "engine/economyai/support/EcoCodeSet.hpp"
#include "engine/economyai/nodes/EcoKindNode.hpp"
#include "engine/economyai/nodes/EcoNodeHoldingList.hpp"
#include "engine/economyai/support/EcoStubFunctions.hpp"
#include "engine/economyai/planning/EcoPhaseTimer.hpp"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/support/EcoWordStores.hpp"
#include "engine/economyai/support/EcoCopyDwordRange.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"
#include "engine/economyai/sector/EcoNodeIndexView.hpp"
#include "engine/economyai/support/EcoLimitSlots.hpp"
#include "engine/economyai/support/EcoDoubleMinimum.hpp"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/planning/EcoGoalSlotsConstructor.hpp"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"
#include "engine/economyai/sector/EcoStorageUpdate.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"
#include "engine/economyai/sector/EcoPlannerActions.hpp"

namespace engine::economyai {

namespace {

const DllHook kHooks[] = {
    {0x19802000, {0x8A, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoListNode_ScalarDeletingDestructor), "EcoListNode::ScalarDeletingDestructor (0x19802000)"},
    {0x19802C10, {0x8B, 0xC1, 0x33, 0xC9, 0x89}, reinterpret_cast<void *>(S4R_EcoNodeList_Construct), "EcoNodeList::Construct (0x19802C10)"},
    {0x19802C30, {0x8B, 0x01, 0x85, 0xC0, 0x74}, reinterpret_cast<void *>(S4R_EcoNodeList_Append), "EcoNodeList::Append (0x19802C30)"},
    {0x19802C90, {0x8B, 0xC1, 0x33, 0xC9, 0xC7}, reinterpret_cast<void *>(S4R_EcoListNode_Construct), "EcoListNode::Construct (0x19802C90)"},
    {0x19802CB0, {0xDB, 0x41, 0x08, 0xC2, 0x04}, reinterpret_cast<void *>(S4R_EcoListNode_IndexAsFloat), "EcoListNode::IndexAsFloat (0x19802CB0)"},
    {0x19802CC0, {0x8B, 0x41, 0x08, 0x8B, 0x54}, reinterpret_cast<void *>(S4R_EcoNodeList_FindByIndex), "EcoNodeList::FindByIndex (0x19802CC0)"},
    {0x19802CF0, {0x8B, 0x11, 0x33, 0xC0, 0x85}, reinterpret_cast<void *>(S4R_EcoNodeList_RenumberNodes), "EcoNodeList::RenumberNodes (0x19802CF0)"},
    {0x19802D30, {0x53, 0x8B, 0x54, 0x24, 0x0C}, reinterpret_cast<void *>(S4R_EcoNodeList_InsertAt), "EcoNodeList::InsertAt (0x19802D30)"},
    {0x19802DC0, {0x8B, 0x54, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoNodeList_RemoveAt), "EcoNodeList::RemoveAt (0x19802DC0)"},
    {0x19802E30, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoNodeList_Remove), "EcoNodeList::Remove (0x19802E30)"},
    {0x19803220, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoGoalSlots_DeletingDestructor), "EcoGoalSlots::DeletingDestructor (0x19803220)"},
    {0x19803240, {0x6A, 0xFF, 0x68, 0x68, 0x4F}, reinterpret_cast<void *>(S4R_EcoGoalSlots_DestructorBody), "EcoGoalSlots::DestructorBody (0x19803240)"},
    {0x19803530, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoGoalSlots_IsEnabled), "EcoGoalSlots::IsEnabled (0x19803530)"},
    {0x19803540, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, reinterpret_cast<void *>(S4R_EcoGoalSlots_RefreshAndCheckGate), "EcoGoalSlots::RefreshAndCheckGate (0x19803540)"},
    {0x19803560, {0x33, 0xC0, 0x8D, 0x91, 0x10}, reinterpret_cast<void *>(S4R_EcoGoalSlots_StoreInFirstFreeFiveSlot), "EcoGoalSlots::StoreInFirstFreeFiveSlot (0x19803560)"},
    {0x19803590, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoGoalSlots_RemoveFromFiveSlots), "EcoGoalSlots::RemoveFromFiveSlots (0x19803590)"},
    {0x198035D0, {0x33, 0xC0, 0x8D, 0x91, 0x24}, reinterpret_cast<void *>(S4R_EcoGoalSlots_StoreInFirstFreeTenSlot), "EcoGoalSlots::StoreInFirstFreeTenSlot (0x198035D0)"},
    {0x19803600, {0x8B, 0x54, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(S4R_EcoGoalSlots_ContainsInTenSlots), "EcoGoalSlots::ContainsInTenSlots (0x19803600)"},
    {0x19803630, {0x56, 0x8B, 0x74, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoGoalSlots_RemoveFromTenSlots), "EcoGoalSlots::RemoveFromTenSlots (0x19803630)"},
    {0x19803C80, {0x32, 0xC0, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoGoalSlots_ReturnsFalse), "EcoGoalSlots::ReturnsFalse (0x19803C80)"},
    {0x19803C90, {0x8B, 0x54, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(S4R_EcoGoalSlots_FindRecordIndex), "EcoGoalSlots::FindRecordIndex (0x19803C90)"},
    {0x19804010, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, reinterpret_cast<void *>(S4R_EcoSlotRecord_Initialize), "EcoSlotRecord::Initialize (0x19804010)"},
    {0x19804030, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSlotRecord_Destruct), "EcoSlotRecord::Destruct (0x19804030)"},
    {0x19804040, {0x56, 0x8B, 0xF1, 0xE8, 0x48}, reinterpret_cast<void *>(S4R_EcoTransportJob_Construct), "EcoTransportJob::Construct (0x19804040)"},
    {0x198040B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoTransportJob_DeletingDestructor), "EcoTransportJob::DeletingDestructor (0x198040B0)"},
    {0x198040D0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoTransportJob_DestructorBody), "EcoTransportJob::DestructorBody (0x198040D0)"},
    {0x198044C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_DeletingDestructor), "EcoPackedKeyList::DeletingDestructor (0x198044C0)"},
    {0x198044E0, {0x51, 0x56, 0x8B, 0xF1, 0xC7}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_DestructorBody), "EcoPackedKeyList::DestructorBody (0x198044E0)"},
    {0x19804670, {0x32, 0xC0, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_ReturnsFalseSlotThree), "EcoPackedKeyList::ReturnsFalseSlotThree (0x19804670)"},
    {0x19804680, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_ReturnsTrueSlotFour), "EcoPackedKeyList::ReturnsTrueSlotFour (0x19804680)"},
    {0x19804690, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_ReturnsTrueSlotFive), "EcoPackedKeyList::ReturnsTrueSlotFive (0x19804690)"},
    {0x198046A0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_ContainsPackedKey), "EcoPackedKeyList::ContainsPackedKey (0x198046A0)"},
    {0x19804740, {0x56, 0x8B, 0xF1, 0xE8, 0x48}, reinterpret_cast<void *>(S4R_EcoGoalPlan_Construct), "EcoGoalPlan::Construct (0x19804740)"},
    {0x198047B0, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, reinterpret_cast<void *>(S4R_EcoGoalPlan_DeletingDestructor), "EcoGoalPlan::DeletingDestructor (0x198047B0)"},
    {0x19805030, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, reinterpret_cast<void *>(S4R_EcoBudgetEstimate_Construct), "EcoBudgetEstimate::Construct (0x19805030)"},
    {0x19805070, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoBudgetEstimate_DeletingDestructor), "EcoBudgetEstimate::DeletingDestructor (0x19805070)"},
    {0x19805090, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoBudgetEstimate_ResetToBaseVtable), "EcoBudgetEstimate::ResetToBaseVtable (0x19805090)"},
    {0x198050A0, {0x51, 0x8B, 0x41, 0x1C, 0x8B}, reinterpret_cast<void *>(S4R_EcoBudgetEstimate_EstimateValue), "EcoBudgetEstimate::EstimateValue (0x198050A0)"},
    {0x19805EA0, {0x8B, 0x44, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(S4R_EcoKindRules_IsSelectedKind), "EcoKindRules::IsSelectedKind (0x19805EA0)"},
    {0x19806C00, {0x8B, 0x44, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(S4R_EcoKindRules_KindNumber), "EcoKindRules::KindNumber (0x19806C00)"},
    {0x19806C50, {0x53, 0x55, 0x56, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoPairDistance_Construct), "EcoPairDistance::Construct (0x19806C50)"},
    {0x19806CD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoPairDistance_DeletingDestructor), "EcoPairDistance::DeletingDestructor (0x19806CD0)"},
    {0x19806CF0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoPairDistance_ResetToBaseVtable), "EcoPairDistance::ResetToBaseVtable (0x19806CF0)"},
    {0x19806D00, {0x51, 0x8B, 0x51, 0x0C, 0xB8}, reinterpret_cast<void *>(S4R_EcoPairDistance_RemainingScore), "EcoPairDistance::RemainingScore (0x19806D00)"},
    {0x19806D20, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, reinterpret_cast<void *>(S4R_EcoScoredRecord_Construct), "EcoScoredRecord::Construct (0x19806D20)"},
    {0x19806D50, {0x51, 0x8B, 0x51, 0x0C, 0xB8}, reinterpret_cast<void *>(S4R_EcoScoredRecord_RemainingScore), "EcoScoredRecord::RemainingScore (0x19806D50)"},
    {0x19806D70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoTaskRecord_Construct), "EcoTaskRecord::Construct (0x19806D70)"},
    {0x19806D90, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, reinterpret_cast<void *>(S4R_EcoTaskRecord_DeletingDestructor), "EcoTaskRecord::DeletingDestructor (0x19806D90)"},
    {0x19806DB0, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, reinterpret_cast<void *>(S4R_EcoTaskRecord_ConstructWithArgument), "EcoTaskRecord::ConstructWithArgument (0x19806DB0)"},
    {0x19806E10, {0x6A, 0xFF, 0x68, 0x58, 0x52}, reinterpret_cast<void *>(S4R_EcoTaskRecord_ReleaseOwnedObjects), "EcoTaskRecord::ReleaseOwnedObjects (0x19806E10)"},
    {0x198077D0, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, reinterpret_cast<void *>(S4R_EcoCounterRecord_Construct), "EcoCounterRecord::Construct (0x198077D0)"},
    {0x19807800, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoCounterRecord_DeletingDestructor), "EcoCounterRecord::DeletingDestructor (0x19807800)"},
    {0x19807820, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoCounterRecord_DestructBody), "EcoCounterRecord::DestructBody (0x19807820)"},
    {0x19807860, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, reinterpret_cast<void *>(S4R_EcoRateRecord_Construct), "EcoRateRecord::Construct (0x19807860)"},
    {0x19807890, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoRateRecord_DeletingDestructor), "EcoRateRecord::DeletingDestructor (0x19807890)"},
    {0x198078B0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoRateRecord_DestructBody), "EcoRateRecord::DestructBody (0x198078B0)"},
    {0x198078C0, {0xDB, 0x41, 0x14, 0xC3, 0x90}, reinterpret_cast<void *>(S4R_EcoRateRecord_ThirdValueAsExtended), "EcoRateRecord::ThirdValueAsExtended (0x198078C0)"},
    {0x19807E60, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, reinterpret_cast<void *>(S4R_EcoDemandRecord_Construct), "EcoDemandRecord::Construct (0x19807E60)"},
    {0x19807ED0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoDemandRecord_DeletingDestructor), "EcoDemandRecord::DeletingDestructor (0x19807ED0)"},
    {0x19807EF0, {0x6A, 0xFF, 0x68, 0x58, 0x53}, reinterpret_cast<void *>(S4R_EcoDemandRecord_DestructBody), "EcoDemandRecord::DestructBody (0x19807EF0)"},
    {0x19807F60, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoDemandRecord_VerifyOwnerIdentifier), "EcoDemandRecord::VerifyOwnerIdentifier (0x19807F60)"},
    {0x19808230, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoDemandRecord_AdvanceState), "EcoDemandRecord::AdvanceState (0x19808230)"},
    {0x198082A0, {0x8B, 0x41, 0x0C, 0x8B, 0x49}, reinterpret_cast<void *>(S4R_EcoDemandRecord_IsOwnerAcceptingIdentifier), "EcoDemandRecord::IsOwnerAcceptingIdentifier (0x198082A0)"},
    {0x198082C0, {0x6A, 0xFF, 0x68, 0x98, 0x53}, reinterpret_cast<void *>(S4R_EcoStockRecord_Construct), "EcoStockRecord::Construct (0x198082C0)"},
    {0x19808370, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoStockRecord_DeletingDestructor), "EcoStockRecord::DeletingDestructor (0x19808370)"},
    {0x19808390, {0x6A, 0xFF, 0x68, 0xB8, 0x53}, reinterpret_cast<void *>(S4R_EcoStockRecord_DestructBody), "EcoStockRecord::DestructBody (0x19808390)"},
    {0x198083F0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoStockRecord_VerifyOwnerStock), "EcoStockRecord::VerifyOwnerStock (0x198083F0)"},
    {0x19808640, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoStockRecord_AdvanceStock), "EcoStockRecord::AdvanceStock (0x19808640)"},
    {0x19808670, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoStockRecord_IsOwnerAcceptingIdentifier), "EcoStockRecord::IsOwnerAcceptingIdentifier (0x19808670)"},
    {0x198086D0, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, reinterpret_cast<void *>(S4R_EcoTransferRecord_DeletingDestructor), "EcoTransferRecord::DeletingDestructor (0x198086D0)"},
    {0x198086F0, {0x53, 0x56, 0x8B, 0xF1, 0xE8}, reinterpret_cast<void *>(S4R_EcoTransferRecord_Construct), "EcoTransferRecord::Construct (0x198086F0)"},
    {0x19808810, {0x8A, 0x41, 0x4C, 0x84, 0xC0}, reinterpret_cast<void *>(S4R_EcoTransferRecord_ReviewTransferStatus), "EcoTransferRecord::ReviewTransferStatus (0x19808810)"},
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
    {0x1980B8D0, {0x8B, 0x41, 0x04, 0x8B, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind4ByKey34), "EcoSectorStorage::FindKind4ByKey34 (0x1980B8D0)"},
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
    {0x1980C4B0, {0x8B, 0x41, 0x04, 0x53, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind2ClearedByKey54), "EcoSectorStorage::FindKind2ClearedByKey54 (0x1980C4B0)"},
    {0x1980C510, {0x83, 0xEC, 0x08, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_EvaluateRecords), "EcoSectorStorage::EvaluateRecords (0x1980C510)"},
    {0x1980C590, {0x6A, 0xFF, 0x68, 0x88, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectRecordsWithinLimit), "EcoSectorStorage::CollectRecordsWithinLimit (0x1980C590)"},
    {0x1980C950, {0x83, 0xEC, 0x08, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoSectorStorage_UpdateNearestDistance), "EcoSectorStorage::UpdateNearestDistance (0x1980C950)"},
    {0x1980CA80, {0x6A, 0xFF, 0x68, 0xD8, 0x56}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectCellsAroundKind2), "EcoSectorStorage::CollectCellsAroundKind2 (0x1980CA80)"},
    {0x1980CBF0, {0x8B, 0x44, 0x24, 0x04, 0x53}, reinterpret_cast<void *>(S4R_EcoWeightedMatches_Sum), "EcoWeightedMatches::Sum (0x1980CBF0)"},
    {0x1980CC50, {0x51, 0x8B, 0x54, 0x24, 0x10}, reinterpret_cast<void *>(S4R_EcoSectorStorage_NearRecordWithinLimit), "EcoSectorStorage::NearRecordWithinLimit (0x1980CC50)"},
    {0x1980CCB0, {0x81, 0xEC, 0xB4, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectRecordPairsWithinLimit), "EcoSectorStorage::CollectRecordPairsWithinLimit (0x1980CCB0)"},
    {0x1980D6D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoKindSlotTable_FindSlotIndex), "EcoKindSlotTable::FindSlotIndex (0x1980D6D0)"},
    {0x1980D970, {0x8B, 0x4C, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoPairList_ContainsPair), "EcoPairList::ContainsPair (0x1980D970)"},
    {0x1980E220, {0x8B, 0x44, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_EcoPlanningLimits_StoreDefaults), "EcoPlanningLimits::StoreDefaults (0x1980E220)"},
    {0x1980EA00, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorBuffer_ReleaseBlock), "EcoSectorBuffer::ReleaseBlock (0x1980EA00)"},
    {0x1980EAB0, {0x33, 0xC0, 0xC2, 0x08, 0x00}, reinterpret_cast<void *>(S4R_EcoNoResult_Answer), "EcoNoResult::Answer (0x1980EAB0)"},
    {0x1980F540, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_ClassifyNodeReference), "EcoNodeRegistry::ClassifyNodeReference (0x1980F540)"},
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
    {0x19811210, {0x8B, 0xC1, 0xC7, 0x40, 0x20}, reinterpret_cast<void *>(S4R_EcoSectorAiObject_DefaultConstruct), "EcoSectorAiObject::DefaultConstruct (0x19811210)"},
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
    {0x19813A20, {0x8B, 0x44, 0x24, 0x08, 0x55}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_BestItemScore), "EcoDecisionPlanner::BestItemScore (0x19813A20)"},
    {0x19813A70, {0xB8, 0xF4, 0x01, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_FixedItemScore), "EcoDecisionPlanner::FixedItemScore (0x19813A70)"},
    {0x19813A80, {0x8B, 0x4C, 0x24, 0x04, 0x33}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindFourFiveEight), "EcoDecisionPlanner::ClassifyKindFourFiveEight (slot 9; 0x19813A80)"},
    {0x19813C90, {0x8B, 0x4C, 0x24, 0x04, 0xB8}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDecisionPlanner_ClassifyKindTwoOrOne), "EcoDecisionPlanner::ClassifyKindTwoOrOne (slot 2; 0x19813C90)"},
    {0x19813E40, {0x6A, 0xFF, 0x68, 0x9B, 0x5C}, reinterpret_cast<void *>(engine::economyai::S4R_EcoAllocatedRecord_Construct), "EcoAllocatedRecord::Construct (0x19813E40)"},
    {0x19813EB0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(engine::economyai::S4R_EcoAllocatedRecord_DeletingDestructor), "EcoAllocatedRecord::DeletingDestructor (0x19813EB0)"},
    {0x19813ED0, {0x56, 0x8B, 0x71, 0x04, 0x85}, reinterpret_cast<void *>(engine::economyai::S4R_EcoAllocatedRecord_DestructBody), "EcoAllocatedRecord::DestructBody (0x19813ED0)"},
    {0x19814010, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLinkedRecord_Construct), "EcoLinkedRecord::Construct (0x19814010)"},
    {0x19814030, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLinkedRecord_DeletingDestructor), "EcoLinkedRecord::DeletingDestructor (0x19814030)"},
    {0x198140B0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLinkedRecord_ResetToBaseVtable), "EcoLinkedRecord::ResetToBaseVtable (0x198140B0)"},
    {0x198011F0, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_PrintEconomyIndentation), "PrintEconomyIndentation (0x198011F0)"},
    {0x19801220, {0x6A, 0xFF, 0x68, 0x66, 0x4C}, reinterpret_cast<void *>(S4R_EcoActionQueue_InsertNode), "EcoActionQueue::InsertNode (0x19801220)"},
    {0x19801950, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoActionQueue_ProbeAndApply), "EcoActionQueue::ProbeAndApply (0x19801950)"},
    {0x19801F50, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoOwnerNode_SetEntry), "EcoOwnerNode::SetEntry (0x19801F50)"},
    {0x19801F60, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, reinterpret_cast<void *>(S4R_EcoActionNode_Construct), "EcoActionNode::Construct (0x19801F60)"},
    {0x19801F90, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, reinterpret_cast<void *>(S4R_EcoActionNode_DeletingDestructor), "EcoActionNode::DeletingDestructor (0x19801F90)"},
    {0x19801FF0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoActionNode_DestructorBody), "EcoActionNode::DestructorBody (0x19801FF0)"},
    {0x19802040, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoOwnerNode_DeletingDestructor), "EcoOwnerNode::DeletingDestructor (0x19802040)"},
    {0x19802060, {0x6A, 0xFF, 0x68, 0x28, 0x4D}, reinterpret_cast<void *>(S4R_EcoOwnerNode_DestructorBody), "EcoOwnerNode::DestructorBody (0x19802060)"},
    {0x198020E0, {0x56, 0x8B, 0xF1, 0xE8, 0xA8}, reinterpret_cast<void *>(S4R_EcoOwnerNode_Construct), "EcoOwnerNode::Construct (0x198020E0)"},
    {0x19802110, {0x8B, 0xC1, 0xBA, 0x01, 0x00}, reinterpret_cast<void *>(S4R_EcoCandidateEntry_Construct), "EcoCandidateEntry::Construct (0x19802110)"},
    {0x19802140, {0x6A, 0xFF, 0x68, 0x53, 0x4D}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_ConstructFirst), "EcoPartHolderNode::ConstructFirst (0x19802140)"},
    {0x198021D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_DeletingDestructorFirst), "EcoPartHolderNode::DeletingDestructorFirst (0x198021D0)"},
    {0x198021F0, {0x6A, 0xFF, 0x68, 0x68, 0x4D}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_DestructorBodyFirst), "EcoPartHolderNode::DestructorBodyFirst (0x198021F0)"},
    {0x19802240, {0x6A, 0xFF, 0x68, 0x93, 0x4D}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_ConstructSecond), "EcoPartHolderNode::ConstructSecond (0x19802240)"},
    {0x198022D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_DeletingDestructorSecond), "EcoPartHolderNode::DeletingDestructorSecond (0x198022D0)"},
    {0x198022F0, {0x6A, 0xFF, 0x68, 0xA8, 0x4D}, reinterpret_cast<void *>(S4R_EcoPartHolderNode_DestructorBodySecond), "EcoPartHolderNode::DestructorBodySecond (0x198022F0)"},
    {0x19802340, {0x6A, 0xFF, 0x68, 0xD3, 0x4D}, reinterpret_cast<void *>(S4R_EcoNodeListNode_Construct), "EcoNodeListNode::Construct (0x19802340)"},
    {0x198023B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoNodeListNode_DeletingDestructor), "EcoNodeListNode::DeletingDestructor (0x198023B0)"},
    {0x198023D0, {0x6A, 0xFF, 0x68, 0xE8, 0x4D}, reinterpret_cast<void *>(S4R_EcoNodeListNode_DestructorBody), "EcoNodeListNode::DestructorBody (0x198023D0)"},
    {0x19802430, {0x8B, 0x41, 0x0C, 0x8B, 0x40}, reinterpret_cast<void *>(S4R_EcoOwningListNode_ListCountAt0x19802430), "EcoOwningListNode::ListCountAt0x19802430 (0x19802430 same body as 0x19802B70)"},
    {0x19802440, {0x6A, 0xFF, 0x68, 0x0B, 0x4E}, reinterpret_cast<void *>(S4R_EcoOwningListNode_AppendRecord), "EcoOwningListNode::AppendRecord (0x19802440)"},
    {0x198024D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoKeyedListNode_ScalarDeletingDestructor), "EcoKeyedListNode::ScalarDeletingDestructor (0x198024D0)"},
    {0x198024F0, {0x6A, 0xFF, 0x68, 0x28, 0x4E}, reinterpret_cast<void *>(S4R_EcoKeyedListNode_DestructBody), "EcoKeyedListNode::DestructBody (0x198024F0)"},
    {0x19802560, {0x6A, 0xFF, 0x68, 0x5E, 0x4E}, reinterpret_cast<void *>(S4R_EcoKeyedListNode_Construct), "EcoKeyedListNode::Construct (0x19802560)"},
    {0x19802680, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoKeyedListNode_AppendNode), "EcoKeyedListNode::AppendNode (0x19802680)"},
    {0x19802690, {0x6A, 0xFF, 0x68, 0x9B, 0x4E}, reinterpret_cast<void *>(S4R_EcoListOwner_ConstructWithList), "EcoListOwner::ConstructWithList (0x19802690)"},
    {0x19802700, {0x56, 0x8B, 0x31, 0x85, 0xF6}, reinterpret_cast<void *>(S4R_EcoListOwner_ReleaseList), "EcoListOwner::ReleaseList (0x19802700)"},
    {0x19802720, {0x8B, 0x01, 0x8B, 0x40, 0x04}, reinterpret_cast<void *>(S4R_EcoListOwner_ListCount), "EcoListOwner::ListCount (0x19802720)"},
    {0x19802730, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoListOwner_FindListNodeByIndex), "EcoListOwner::FindListNodeByIndex (0x19802730)"},
    {0x19802920, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, reinterpret_cast<void *>(S4R_EcoKeyNode_ConstructFrom), "EcoKeyNode::ConstructFrom (0x19802920)"},
    {0x19802950, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, reinterpret_cast<void *>(S4R_EcoKeyNode_ScalarDeletingDestructor), "EcoKeyNode::ScalarDeletingDestructor (0x19802950)"},
    {0x19802970, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoKeyNode_ConstructWithKey), "EcoKeyNode::ConstructWithKey (0x19802970)"},
    {0x19802A10, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, reinterpret_cast<void *>(S4R_EcoKeyNode_ConstructZeroed), "EcoKeyNode::ConstructZeroed (0x19802A10)"},
    {0x19802A30, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoKeyNode_ResetToBaseVtable), "EcoKeyNode::ResetToBaseVtable (0x19802A30)"},
    {0x19802A40, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoKeyNode_HasSameKey), "EcoKeyNode::HasSameKey (0x19802A40)"},
    {0x19802A80, {0x6A, 0xFF, 0x68, 0xE3, 0x4E}, reinterpret_cast<void *>(S4R_EcoOwningListNode_ConstructWithList), "EcoOwningListNode::ConstructWithList (0x19802A80)"},
    {0x19802AF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoOwningListNode_ScalarDeletingDestructor), "EcoOwningListNode::ScalarDeletingDestructor (0x19802AF0)"},
    {0x19802B10, {0x6A, 0xFF, 0x68, 0xF8, 0x4E}, reinterpret_cast<void *>(S4R_EcoOwningListNode_DestructBody), "EcoOwningListNode::DestructBody (0x19802B10)"},
    {0x19802B70, {0x8B, 0x41, 0x0C, 0x8B, 0x40}, reinterpret_cast<void *>(S4R_EcoOwningListNode_ListCount), "EcoOwningListNode::ListCount (0x19802B70)"},
    {0x19802B80, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoOwningListNode_FindListNodeByIndex), "EcoOwningListNode::FindListNodeByIndex (0x19802B80)"},
    {0x19802B90, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoOwningListNode_AppendListNode), "EcoOwningListNode::AppendListNode (0x19802B90)"},
    {0x198043E0, {0x56, 0x8B, 0xF1, 0x83, 0x7E}, reinterpret_cast<void *>(S4R_EcoSectorRecord_ApplyEvaluatorAcceptance), "EcoSectorRecord::ApplyEvaluatorAcceptance (0x198043E0)"},
    {0x19804410, {0x8B, 0x41, 0x44, 0x8B, 0x51}, reinterpret_cast<void *>(S4R_EcoSectorRecord_IsPackedPointAccepted), "EcoSectorRecord::IsPackedPointAccepted (0x19804410)"},
    {0x198046E0, {0x8B, 0x41, 0x28, 0xC7, 0x41}, reinterpret_cast<void *>(S4R_EcoSectorRecord_IsNotBlockedBy), "EcoSectorRecord::IsNotBlockedBy (0x198046E0)"},
    {0x19804B10, {0x6A, 0xFF, 0x68, 0xB1, 0x50}, reinterpret_cast<void *>(S4R_EcoSectorAgent_UpdateEntries), "EcoSectorAgent::UpdateEntries (0x19804B10)"},
    {0x19804F50, {0x6A, 0xFF, 0x68, 0xCB, 0x50}, reinterpret_cast<void *>(S4R_EcoSectorRecord_AddDemandChild), "EcoSectorRecord::AddDemandChild (0x19804F50)"},
    {0x19804FE0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoGoalPlan_ApplyRegistryNodeState), "EcoGoalPlan::ApplyRegistryNodeState (0x19804FE0)"},
    {0x19805190, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19805190)"},
    {0x198051A0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoListNode_StepDownToBaseVtable), "EcoListNode::StepDownToBaseVtable (0x198051A0)"},
    {0x19805220, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, reinterpret_cast<void *>(S4R_EcoKindEightRecord_Construct), "EcoKindEightRecord::Construct (0x19805220)"},
    {0x19805250, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoKindEightRecord_DeletingDestructor), "EcoKindEightRecord::DeletingDestructor (0x19805250)"},
    {0x19805590, {0x8B, 0x44, 0x24, 0x04, 0x8D}, reinterpret_cast<void *>(S4R_EcoSectorRecord_ClampedCountFromValue), "EcoSectorRecord::ClampedCountFromValue (0x19805590)"},
    {0x198055D0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoSectorRecord_EvaluateLimitTotal), "EcoSectorRecord::EvaluateLimitTotal (0x198055D0)"},
    {0x19805930, {0x53, 0x8B, 0xD9, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorRecord_PushCountedLimitToEvaluator), "EcoSectorRecord::PushCountedLimitToEvaluator (0x19805930)"},
    {0x198059D0, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, reinterpret_cast<void *>(S4R_EcoKindFourRecord_Construct), "EcoKindFourRecord::Construct (0x198059D0)"},
    {0x19805A20, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoKindFourRecord_DeletingDestructor), "EcoKindFourRecord::DeletingDestructor (0x19805A20)"},
    {0x19805A50, {0x56, 0x8B, 0xF1, 0x8B, 0x4E}, reinterpret_cast<void *>(S4R_EcoKindFourRecord_TickCountdownAndCompare), "EcoKindFourRecord::TickCountdownAndCompare (0x19805A50)"},
    {0x19805F50, {0x56, 0x8B, 0xF1, 0xE8, 0xF8}, reinterpret_cast<void *>(S4R_EcoModeTask_DeletingDestructor), "EcoModeTask::DeletingDestructor (0x19805F50)"},
    {0x19805F90, {0x56, 0x8B, 0xF1, 0xE8, 0xF8}, reinterpret_cast<void *>(S4R_EcoModeTask_Construct), "EcoModeTask::Construct (0x19805F90)"},
    {0x19806060, {0x6A, 0xFF, 0x68, 0xE8, 0x51}, reinterpret_cast<void *>(S4R_EcoSectorAgent_ChooseAction), "EcoSectorAgent::ChooseAction (0x19806060)"},
    {0x198068D0, {0x56, 0x8B, 0xF1, 0x83, 0x7E}, reinterpret_cast<void *>(S4R_EcoModeTask_CheckEvaluator), "EcoModeTask::CheckEvaluator (0x198068D0)"},
    {0x19806900, {0x8B, 0x41, 0x5C, 0x83, 0xF8}, reinterpret_cast<void *>(S4R_EcoModeTask_CountDown), "EcoModeTask::CountDown (0x19806900)"},
    {0x19806BC0, {0x56, 0x8B, 0xF1, 0x6A, 0x01}, reinterpret_cast<void *>(S4R_EcoModeTask_CheckModeThreshold), "EcoModeTask::CheckModeThreshold (0x19806BC0)"},
    {0x19806E80, {0x6A, 0xFF, 0x68, 0xE0, 0x52}, reinterpret_cast<void *>(S4R_EcoSectorAgent_RecomputeCellRecords), "EcoSectorAgent::RecomputeCellRecords (0x19806E80)"},
    {0x198075E0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoTaskRecord_ReturnsTrue), "EcoTaskRecord::ReturnsTrue (0x198075E0)"},
    {0x198075F0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoTaskRecord_CheckFieldKey), "EcoTaskRecord::CheckFieldKey (0x198075F0)"},
    {0x198091F0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, reinterpret_cast<void *>(S4R_EcoRecordTable_AppendEntry), "EcoRecordTable::AppendEntry (0x198091F0)"},
    {0x198092A0, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_EcoRecordTable_FindEntryNumber), "EcoRecordTable::FindEntryNumber (0x198092A0)"},
    {0x198092F0, {0xA1, 0x58, 0xA3, 0x81, 0x19}, reinterpret_cast<void *>(S4R_EcoRecordTable_InitializeFixedRows), "EcoRecordTable::InitializeFixedRows (0x198092F0)"},
    {0x19809AC0, {0x8B, 0x54, 0x24, 0x04, 0x57}, reinterpret_cast<void *>(S4R_EcoProductionTable_AddRecord), "EcoProductionTable::AddRecord (0x19809AC0)"},
    {0x19809BB0, {0x8B, 0x54, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoProductionTable_FindProductIdBySearchKey), "EcoProductionTable::FindProductIdBySearchKey (0x19809BB0)"},
    {0x19809C30, {0x53, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(S4R_EcoProductionTable_FindNthProductIdByMatchKey), "EcoProductionTable::FindNthProductIdByMatchKey (0x19809C30)"},
    {0x1980A4E0, {0x8B, 0x4C, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoIdPrefixRelation_IsEqualOrDecimalPrefix), "EcoIdPrefixRelation::IsEqualOrDecimalPrefix (0x1980A4E0)"},
    {0x1980A8C0, {0x56, 0x8B, 0xF1, 0xE8, 0xC8}, reinterpret_cast<void *>(S4R_EcoValueListNode_InitializeEmpty), "EcoValueListNode::InitializeEmpty (0x1980A8C0)"},
    {0x1980A8E0, {0x56, 0x8B, 0xF1, 0xE8, 0x48}, reinterpret_cast<void *>(S4R_EcoValueListNode_DeletingDestructor), "EcoValueListNode::DeletingDestructor (0x1980A8E0)"},
    {0x1980A900, {0x56, 0x8B, 0xF1, 0xE8, 0x88}, reinterpret_cast<void *>(S4R_EcoValueListNode_InitializeWithValues), "EcoValueListNode::InitializeWithValues (0x1980A900)"},
    {0x1980A930, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoValueListNode_DestructBody), "EcoValueListNode::DestructBody (0x1980A930)"},
    {0x1980A9F0, {0x6A, 0xFF, 0x68, 0xB8, 0x54}, reinterpret_cast<void *>(S4R_EcoNodeHoldingList_DestructBody), "EcoNodeHoldingList::DestructBody (0x1980A9F0)"},
    {0x1980AA50, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, reinterpret_cast<void *>(S4R_EcoKindNode_Construct), "EcoKindNode::Construct (0x1980AA50)"},
    {0x1980AA80, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoKindNode_DeletingDestructor), "EcoKindNode::DeletingDestructor (0x1980AA80)"},
    {0x1980AAA0, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoKindNode_DestructBody), "EcoKindNode::DestructBody (0x1980AAA0)"},
    {0x1980AAD0, {0x6A, 0xFF, 0x68, 0xF9, 0x55}, reinterpret_cast<void *>(S4R_EcoSectorStorage_AddInitialRecords), "EcoSectorStorage::AddInitialRecords (0x1980AAD0)"},
    {0x1980CF30, {0x56, 0x57, 0x8B, 0xF9, 0x33}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ReplaceKind2Keys), "EcoSectorStorage::ReplaceKind2Keys (0x1980CF30)"},
    {0x1980CF90, {0x6A, 0xFF, 0x68, 0x14, 0x57}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKindSlotCells), "EcoSectorStorage::CollectKindSlotCells (0x1980CF90)"},
    {0x1980D910, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_CopyKeyPairsUntilZeroKey), "CopyKeyPairsUntilZeroKey (0x1980D910)"},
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
    {0x19813EF0, {0x83, 0xEC, 0x08, 0x53, 0x55}, reinterpret_cast<void *>(engine::economyai::S4R_EcoAllocatedRecord_InsertByScore), "EcoAllocatedRecord::InsertByScore (0x19813EF0)"},
    {0x19813FF0, {0x8B, 0x41, 0x04, 0x33, 0xC9}, reinterpret_cast<void *>(engine::economyai::S4R_EcoAllocatedRecord_NodeAtPosition), "EcoAllocatedRecord::NodeAtPosition (0x19813FF0)"},
    {0x19814050, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLinkedRecord_ConstructFromSource), "EcoLinkedRecord::ConstructFromSource (0x19814050)"},
    {0x198140C0, {0xDD, 0x41, 0x20, 0xC3, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLinkedRecord_StoredDouble), "EcoLinkedRecord::StoredDouble (0x198140C0)"},
    {0x19814120, {0xB8, 0x02, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_EcoReturnTwo_19814120), "EcoStub::ReturnTwo (0x19814120)"},
    {0x198142A0, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallTwo_198142A0), "EcoStub::NoOpStdcallTwo (0x198142A0)"},
    {0x198142B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoDeleteFirstStdcallTwo_198142B0), "EcoStub::DeleteFirstStdcallTwo (0x198142B0)"},
    {0x198142C0, {0xC2, 0x04, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNoOpStdcallOne_198142C0), "EcoStub::NoOpStdcallOne (0x198142C0)"},
    {0x19814300, {0x68, 0x50, 0xA4, 0x81, 0x19}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_InitializeFrequency), "EcoPhaseTimer::InitializeFrequency (0x19814300)"},
    {0x19814370, {0x83, 0xEC, 0x08, 0x8B, 0x41}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_ElapsedMilliseconds), "EcoPhaseTimer::ElapsedMilliseconds (0x19814370)"},
    {0x19814490, {0x56, 0x8B, 0xF1, 0x56, 0xFF}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Reset), "EcoPhaseTimer::Reset (0x19814490)"},
    {0x198144C0, {0x56, 0x8B, 0xF1, 0x57, 0x8D}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Sample), "EcoPhaseTimer::Sample (0x198144C0)"},
    {0x19814510, {0x8B, 0x81, 0xA0, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_AverageMilliseconds), "EcoPhaseTimer::AverageMilliseconds (0x19814510)"},
    {0x19801170, {0x6A, 0xFF, 0x68, 0x3B, 0x4C}, reinterpret_cast<void *>(S4R_EcoActionQueue_AppendAction), "EcoActionQueue::AppendAction (0x19801170)"},
    {0x19801CF0, {0x8B, 0x44, 0x24, 0x04, 0x85}, reinterpret_cast<void *>(S4R_EcoActionQueue_ApplySlot7ToKeyedTreeIfPresent), "EcoActionQueue::ApplySlot7ToKeyedTreeIfPresent (0x19801CF0)"},
    {0x19801D10, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoActionQueue_ApplySlot8ToKeyedTree), "EcoActionQueue::ApplySlot8ToKeyedTree (0x19801D10)"},
    {0x19801D80, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoActionQueue_ApplySlot7ToKeyedTree), "EcoActionQueue::ApplySlot7ToKeyedTree (0x19801D80)"},
    {0x198027A0, {0x56, 0x8B, 0xF1, 0x6A, 0x18}, reinterpret_cast<void *>(S4R_EcoListOwner_AddOwnerNode), "EcoListOwner::AddOwnerNode (0x198027A0)"},
    {0x198027E0, {0x6A, 0xFF, 0x68, 0xC6, 0x4E}, reinterpret_cast<void *>(S4R_EcoListOwner_InsertOwnerNodeSorted), "EcoListOwner::InsertOwnerNodeSorted (0x198027E0)"},
    {0x19802E40, {0x57, 0x8B, 0xF9, 0x8B, 0x0F}, reinterpret_cast<void *>(S4R_EcoNodeList_Clear), "EcoNodeList::Clear (0x19802E40)"},
    {0x198034A0, {0x6A, 0xFF, 0x68, 0xAB, 0x4F}, reinterpret_cast<void *>(S4R_EcoSectorAgent_AddDemandRecord), "EcoSectorAgent::AddDemandRecord (0x198034A0)"},
    {0x19804300, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoSectorAgent_RunStateStep), "EcoSectorAgent::RunStateStep (0x19804300)"},
    {0x19804A10, {0x6A, 0xFF, 0x68, 0x7E, 0x50}, reinterpret_cast<void *>(S4R_EcoGoalPlan_DestructorBody), "EcoGoalPlan::DestructorBody (0x19804A10)"},
    {0x19804FD0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSectorAgent_ReturnsTrueSlot57), "EcoSectorAgent::ReturnsTrueSlot57 (0x19804FD0)"},
    {0x19805180, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19805180; same body as 0x19805190)"},
    {0x198051B0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, reinterpret_cast<void *>(S4R_EcoListNode_ScalarDeletingDestructor), "EcoListNode::ScalarDeletingDestructor (0x198051B0; same body)"},
    {0x19805270, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoListNode_StepDownToBaseVtable), "EcoListNode::StepDownToBaseVtable (0x19805270)"},
    {0x19805470, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSectorAgent_ReturnsTrueSlot66), "EcoSectorAgent::ReturnsTrueSlot66 (0x19805470)"},
    {0x19805A40, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoListNode_StepDownToBaseVtable), "EcoListNode::StepDownToBaseVtable (0x19805A40)"},
    {0x19805CC0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSectorAgent_ReturnsTrueSlot72), "EcoSectorAgent::ReturnsTrueSlot72 (0x19805CC0)"},
    {0x19805DF0, {0x8B, 0x41, 0x28, 0x56, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorAgent_LookupKindEntry), "EcoSectorAgent::LookupKindEntry (0x19805DF0)"},
    {0x19806050, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoListNode_StepDownToBaseVtable), "EcoListNode::StepDownToBaseVtable (0x19806050)"},
    {0x19806930, {0x57, 0x8B, 0x79, 0x54, 0x83}, reinterpret_cast<void *>(S4R_EcoSectorAgent_StateProductionValue), "EcoSectorAgent::StateProductionValue (0x19806930)"},
    {0x19807560, {0x6A, 0xFF, 0x68, 0xFB, 0x52}, reinterpret_cast<void *>(S4R_EcoSectorAgent_AddGoalPlanWithoutKindSeven), "EcoSectorAgent::AddGoalPlanWithoutKindSeven (0x19807560)"},
    {0x19807AE0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, reinterpret_cast<void *>(S4R_EcoEconomyObject_Construct), "EcoEconomyObject::Construct (0x19807AE0)"},
    {0x19807B00, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoEconomyObject_DestructorBody), "EcoEconomyObject::DestructorBody (0x19807B00)"},
    {0x19807B10, {0x8B, 0x81, 0x20, 0x03, 0x00}, reinterpret_cast<void *>(S4R_EcoEconomyObject_AddOrReplaceEntry), "EcoEconomyObject::AddOrReplaceEntry (0x19807B10)"},
    {0x19807BC0, {0x51, 0x53, 0x55, 0x56, 0x57}, reinterpret_cast<void *>(S4R_EcoEconomyObject_FindEntryResult), "EcoEconomyObject::FindEntryResult (0x19807BC0)"},
    {0x19807C50, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_EcoEconomyObject_CheckCode), "EcoEconomyObject::CheckCode (0x19807C50)"},
    {0x19807DE0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, reinterpret_cast<void *>(S4R_EcoEconomyObject_ReturnsZeroForArgument), "EcoEconomyObject::ReturnsZeroForArgument (0x19807DE0)"},
    {0x19807E20, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoListNode_ScalarDeletingDestructor), "EcoListNode::ScalarDeletingDestructor (0x19807E20; same body)"},
    {0x19807E40, {0xC7, 0x01, 0xD0, 0x60, 0x81}, reinterpret_cast<void *>(S4R_EcoListNode_StepDownToBaseVtable), "EcoListNode::StepDownToBaseVtable (0x19807E40)"},
    {0x19807E50, {0xC2, 0x08, 0x00, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoNoOperation_Ignore), "EcoNoOperation::Ignore (0x19807E50; same body as 0x19805190)"},
    {0x19808E90, {0x56, 0x8B, 0xF1, 0xB8, 0x01}, reinterpret_cast<void *>(S4R_EcoSectorAgent_StepEvaluatorWhenModeIsOne), "EcoSectorAgent::StepEvaluatorWhenModeIsOne (0x19808E90)"},
    {0x19808EC0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_EcoSectorAgent_StepEvaluatorWhenKeyUnlisted), "EcoSectorAgent::StepEvaluatorWhenKeyUnlisted (0x19808EC0)"},
    {0x19809F70, {0x51, 0x56, 0x8B, 0x74, 0x24}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindField18ByKeyAndId), "EcoNodeRegistry::FindField18ByKeyAndId (0x19809F70)"},
    {0x19809FC0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_AppendNodeUnlessKeyFound), "EcoNodeRegistry::AppendNodeUnlessKeyFound (0x19809FC0)"},
    {0x1980A020, {0x51, 0x89, 0x4C, 0x24, 0x00}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_FindNodeByField2CAndId), "EcoNodeRegistry::FindNodeByField2CAndId (0x1980A020)"},
    {0x1980A110, {0x8B, 0x44, 0x24, 0x08, 0x53}, reinterpret_cast<void *>(S4R_EcoNodeRegistry_RemoveMatchingNodes), "EcoNodeRegistry::RemoveMatchingNodes (0x1980A110)"},
    {0x1980A7C0, {0x8B, 0x41, 0x14, 0xC3, 0x90}, reinterpret_cast<void *>(S4R_EcoSectorStorage_SecondArgument), "EcoSectorStorage::SecondArgument (0x1980A7C0)"},
    {0x1980A7D0, {0x8B, 0x41, 0x14, 0x85, 0xC0}, reinterpret_cast<void *>(S4R_EcoSectorStorage_TryClaimSecondArgument), "EcoSectorStorage::TryClaimSecondArgument (0x1980A7D0)"},
    {0x1980A820, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, reinterpret_cast<void *>(S4R_EcoSectorStorage_ResetWhenSecondArgumentIs), "EcoSectorStorage::ResetWhenSecondArgumentIs (0x1980A820)"},
    {0x1980A940, {0x6A, 0xFF, 0x68, 0xA3, 0x54}, reinterpret_cast<void *>(S4R_EcoNodeHoldingList_Construct), "EcoNodeHoldingList::Construct (0x1980A940)"},
    {0x1980A9D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoNodeHoldingList_DeletingDestructor), "EcoNodeHoldingList::DeletingDestructor (0x1980A9D0)"},
    {0x1980DB90, {0x8B, 0x49, 0x04, 0x33, 0xC0}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CountKind2RecordsByKey54), "EcoSectorStorage::CountKind2RecordsByKey54 (0x1980DB90)"},
    {0x19813AA0, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, reinterpret_cast<void *>(S4R_EcoSectorPlanner_ReadKindBNodeState), "EcoSectorPlanner::ReadKindBNodeState (0x19813AA0)"},
    {0x198144B0, {0x83, 0xC1, 0x10, 0x51, 0xFF}, reinterpret_cast<void *>(S4R_EcoPhaseTimer_StampLastCounter), "EcoPhaseTimer::StampLastCounter (0x198144B0)"},
    {0x198029A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoKeyNode_SetKeyWords), "EcoKeyNode::SetKeyWords (0x198029A0)"},
    {0x198029C0, {0x8B, 0x44, 0x24, 0x04, 0x48}, reinterpret_cast<void *>(S4R_EcoKeyNode_SetKeyWord), "EcoKeyNode::SetKeyWord (0x198029C0)"},
    {0x19801F10, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoListNode_SetNextAndIndex), "EcoListNode::SetNextAndIndex (0x19801F10)"},
    {0x19801F30, {0x8B, 0x41, 0x0C, 0x8B, 0x54}, reinterpret_cast<void *>(S4R_StoreWordPlusAddendAtOffsetFourteen), "StoreWordPlusAddendAtOffsetFourteen (0x19801F30)"},
    {0x19801F40, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_StoreDwordThroughPointer), "StoreDwordThroughPointer (0x19801F40)"},
    {0x198024B0, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, reinterpret_cast<void *>(S4R_EcoKeyedListNode_ConstructNodeOnly), "EcoKeyedListNode::ConstructNodeOnly (0x198024B0)"},
    {0x19802020, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, reinterpret_cast<void *>(S4R_EcoOwnerNode_ConstructNodeOnly), "EcoOwnerNode::ConstructNodeOnly (0x19802020)"},
    {0x198051D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_EcoCopyDwordRange), "EconomyAI::EcoCopyDwordRange (0x198051D0)"},
    {0x19805F70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, reinterpret_cast<void *>(S4R_EcoModeTask_ConstructWithoutArguments), "EcoModeTask::ConstructWithoutArguments (0x19805F70)"},
    {0x19807620, {0x56, 0x8B, 0xF1, 0x57, 0x33}, reinterpret_cast<void *>(S4R_EcoDemandRecord_ClearPathList), "EcoDemandRecord::ClearPathList (0x19807620)"},
    {0x19807830, {0x56, 0x57, 0x8B, 0xF9, 0x33}, reinterpret_cast<void *>(S4R_EcoDemandRecord_AdvanceModeAfterPathScan), "EcoDemandRecord::AdvanceModeAfterPathScan (0x19807830)"},
    {0x19805CD0, {0x53, 0x56, 0x8B, 0xF1, 0x6A}, reinterpret_cast<void *>(S4R_EcoKindFourRecord_AdvanceState), "EcoKindFourRecord::AdvanceState (0x19805CD0)"},
    {0x19805EC0, {0x6A, 0xFF, 0x68, 0xC8, 0x51}, reinterpret_cast<void *>(S4R_EcoModeTask_ConstructAndRunTemporary), "EcoModeTask::ConstructAndRunTemporary (0x19805EC0)"},
    {0x19807650, {0x6A, 0xFF, 0x68, 0x1B, 0x53}, reinterpret_cast<void *>(S4R_EcoDemandRecord_AddPathEntry), "EcoDemandRecord::AddPathEntry (0x19807650)"},
    {0x198078D0, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, reinterpret_cast<void *>(S4R_EcoKindSlot_Construct), "EcoKindSlot::Construct (0x198078D0)"},
    {0x19807AA0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoKindSlot_Destruct), "EcoKindSlot::Destruct (0x19807AA0)"},
    {0x19807770, {0x53, 0x8B, 0xD9, 0x57, 0x33}, reinterpret_cast<void *>(S4R_EcoDemandRecord_CopyPathEntriesTo), "EcoDemandRecord::CopyPathEntriesTo (0x19807770)"},
    {0x19807710, {0x53, 0x55, 0x56, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoSectorRecord_IsCoveredByNodeList), "EcoSectorRecord::IsCoveredByNodeList (0x19807710)"},
    {0x1980A560, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_LinkedNodeOfId), "EconomyAI::EcoNodeIndexView::LinkedNodeOfId (0x1980A560)"},
    {0x1980A3A0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_FindNodeWords), "EconomyAI::EcoNodeIndexView::FindNodeWords (0x1980A3A0)"},
    {0x1980A3E0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_SetNodeUnknown1C), "EconomyAI::EcoNodeIndexView::SetNodeUnknown1C (0x1980A3E0)"},
    {0x1980A400, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_FindNodePackedLinkedId), "EconomyAI::EcoNodeIndexView::FindNodePackedLinkedId (0x1980A400)"},
    {0x1980A440, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_LinkedIdOfNode), "EconomyAI::EcoNodeIndexView::LinkedIdOfNode (0x1980A440)"},
    {0x1980A460, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_Unknown1COfNode), "EconomyAI::EcoNodeIndexView::Unknown1COfNode (0x1980A460)"},
    {0x1980A480, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_Field2COfNode), "EconomyAI::EcoNodeIndexView::Field2COfNode (0x1980A480)"},
    {0x1980A4A0, {0x8B, 0x44, 0x24, 0x04, 0x50}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeIndexView_IdOfLinkedNode), "EconomyAI::EcoNodeIndexView::IdOfLinkedNode (0x1980A4A0)"},
    {0x19809C90, {0x8B, 0x44, 0x24, 0x08, 0x83}, reinterpret_cast<void *>(engine::economyai::S4R_EcoLimitSlots_StoreLimitSlot), "EconomyAI::StoreLimitSlot (0x19809C90)"},
    {0x19809C00, {0x8B, 0x44, 0x24, 0x08, 0x8D}, reinterpret_cast<void *>(engine::economyai::S4R_EcoProductionTable_SearchKeyOfProduct), "EconomyAI::EcoProductionTable::SearchKeyOfProduct (0x19809C00)"},
    {0x1980A5C0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, reinterpret_cast<void *>(engine::economyai::S4R_EcoNodeRegistry_FindNodeByField18), "EconomyAI::EcoNodeRegistry::FindNodeByField18 (0x1980A5C0)"},
    {0x19808DE0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(engine::economyai::S4R_EcoTransferRecord_AdvanceAndNotifyOwner), "EconomyAI::EcoTransferRecord::AdvanceAndNotifyOwner (0x19808DE0)"},
    {0x1980DAD0, {0x8B, 0x41, 0x04, 0x56, 0x33}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKind2PairsByKey54), "EcoSectorStorage::CollectKind2PairsByKey54 (0x1980DAD0)"},
    {0x1980DB30, {0x53, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoSectorStorage_FindKind9Key30ByPackedPoint), "EcoSectorStorage::FindKind9Key30ByPackedPoint (0x1980DB30)"},
    {0x1980EA30, {0x53, 0x8B, 0x5C, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoSectorStorage_CollectKind9EntriesAndCountKind5), "EcoSectorStorage::CollectKind9EntriesAndCountKind5 (0x1980EA30)"},
    {0x198100F0, {0xDD, 0x44, 0x24, 0x04, 0xDC}, reinterpret_cast<void *>(S4R_EcoDoubleMinimum), "EcoDoubleMinimum (0x198100F0; naked; x87 body)"},
    {0x19814130, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(engine::economyai::S4R_IAIEcoSectorAI_CreateEcoSectorAI), "IAIEcoSectorAI::CreateEcoSectorAI (0x19814130 stdcall one argument ret 4)"},
    {0x198142D0, {0xA1, 0x80, 0xA5, 0x81, 0x19}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_InitializeAndClear), "EcoPhaseTimer::InitializeAndClear (0x198142D0)"},
    {0x19814330, {0x56, 0x8B, 0xF1, 0xFF, 0x15}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Start), "EcoPhaseTimer::Start (0x19814330)"},
    {0x19814350, {0x56, 0x8B, 0xF1, 0x8D, 0x46}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_Stop), "EcoPhaseTimer::Stop (0x19814350)"},
    {0x198143D0, {0x8B, 0x44, 0x24, 0x04, 0x83}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_FormatElapsed), "EcoPhaseTimer::FormatElapsed (0x198143D0)"},
    {0x19814550, {0x83, 0xEC, 0x10, 0x8D, 0x44}, reinterpret_cast<void *>(engine::economyai::S4R_EcoPhaseTimer_FormatReportLine), "EcoPhaseTimer::FormatReportLine (0x19814550)"},
    {0x19802130, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoCandidateEntry_Destruct), "EcoCandidateEntry::Destruct (0x19802130)"},
    {0x19802C20, {0xE9, 0x1B, 0x02, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoNodeList_Destruct), "EcoNodeList::Destruct (0x19802C20)"},
    {0x19804000, {0x8B, 0xC1, 0xC3, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoSlotRecord_ConstructElement), "EcoSlotRecord::ConstructElement (0x19804000)"},
    {0x198091E0, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoRecordTable_DestructEntries), "EcoRecordTable::DestructEntries (0x198091E0)"},
    {0x19809AB0, {0xC3, 0x90, 0x90, 0x90, 0x90}, reinterpret_cast<void *>(S4R_EcoRecordTable_DestructFixedRows), "EcoRecordTable::DestructFixedRows (0x19809AB0)"},
    {0x19808F80, {0xA1, 0x54, 0xA3, 0x81, 0x19}, reinterpret_cast<void *>(S4R_EcoRecordTable_InitializeEntries), "EcoRecordTable::InitializeEntries (0x19808F80)"},
    {0x19809D10, {0x6A, 0xFF, 0x68, 0x31, 0x54}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_Construct), "EcoNumberedNodeRegistry::Construct (0x19809D10)"},
    {0x19809DE0, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_AddNumberedNode), "EcoNumberedNodeRegistry::AddNumberedNode (0x19809DE0)"},
    {0x19809F20, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, reinterpret_cast<void *>(S4R_EcoNumberedNodeRegistry_DestructBody), "EcoNumberedNodeRegistry::DestructBody (0x19809F20)"},
    {0x19801000, {0x6A, 0xFF, 0x68, 0x06, 0x4C}, reinterpret_cast<void *>(S4R_EcoActionQueue_Construct), "EcoActionQueue::Construct (0x19801000)"},
    {0x19801300, {0x6A, 0xFF, 0x68, 0x86, 0x4C}, reinterpret_cast<void *>(S4R_EcoActionQueue_InsertIntoList), "EcoActionQueue::InsertIntoList (0x19801300)"},
    {0x19801670, {0x6A, 0xFF, 0x68, 0xB1, 0x4C}, reinterpret_cast<void *>(S4R_EcoActionQueue_ChooseAlternative), "EcoActionQueue::ChooseAlternative (0x19801670)"},
    {0x198019A0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, reinterpret_cast<void *>(S4R_EcoActionQueue_ScoreKeyedNode), "EcoActionQueue::ScoreKeyedNode (0x198019A0)"},
    {0x19801AC0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, reinterpret_cast<void *>(S4R_EcoActionQueue_IsCheckedAction), "EcoActionQueue::IsCheckedAction (0x19801AC0)"},
    {0x19802F30, {0x6A, 0xFF, 0x68, 0x4E, 0x4F}, reinterpret_cast<void *>(S4R_EcoGoalSlots_Construct), "EcoGoalSlots::Construct (0x19802F30)"},
    {0x19804440, {0x51, 0x56, 0x8B, 0xF1, 0xE8}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_Construct), "EcoPackedKeyList::Construct (0x19804440)"},
    {0x19804540, {0x6A, 0xFF, 0x68, 0x0B, 0x50}, reinterpret_cast<void *>(S4R_EcoPackedKeyList_UpdateAndPlan), "EcoPackedKeyList::UpdateAndPlan (0x19804540)"},
    {0x1980A1E0, {0x83, 0xEC, 0x10, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_CollectRelatedNodes), "EcoCandidateSearch::CollectRelatedNodes (0x1980A1E0)"},
    {0x1980A750, {0x8B, 0x44, 0x24, 0x10, 0x53}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_NoEntryRejectsPoint), "EcoCandidateSearch::NoEntryRejectsPoint (0x1980A750)"},
    {0x1980E240, {0x83, 0xEC, 0x10, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_FindBestPoint), "EcoCandidateSearch::FindBestPoint (0x1980E240)"},
    {0x1980E030, {0x6A, 0xFF, 0x68, 0x88, 0x57}, reinterpret_cast<void *>(S4R_EcoCandidateSearch_ReleaseSurplusObject), "EcoCandidateSearch::ReleaseSurplusObject (0x1980E030)"},
    {0x1980B370, {0x6A, 0xFF, 0x68, 0x2E, 0x56}, reinterpret_cast<void *>(S4R_EcoStorageScoring_AddProductRecords), "EcoStorageScoring::AddProductRecords (0x1980B370)"},
    {0x1980DDC0, {0x6A, 0xFF, 0x68, 0x6B, 0x57}, reinterpret_cast<void *>(S4R_EcoStorageScoring_CentrePointForCode), "EcoStorageScoring::CentrePointForCode (0x1980DDC0)"},
    {0x1980D700, {0x83, 0xEC, 0x10, 0x8B, 0x44}, reinterpret_cast<void *>(S4R_EcoStorageScoring_ChooseSlot), "EcoStorageScoring::ChooseSlot (0x1980D700)"},
    {0x1980D880, {0x6A, 0xFF, 0x68, 0x28, 0x57}, reinterpret_cast<void *>(S4R_EcoStorageScoring_TotalForKey), "EcoStorageScoring::TotalForKey (0x1980D880)"},
    {0x19806600, {0x6A, 0xFF, 0x68, 0x37, 0x52}, reinterpret_cast<void *>(S4R_EcoModeTask_Step), "EcoModeTask::Step (0x19806600)"},
    {0x198069F0, {0x83, 0xEC, 0x10, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoModeTask_CheckSupply), "EcoModeTask::CheckSupply (0x198069F0)"},
    {0x19808770, {0x6A, 0xFF, 0x68, 0x03, 0x54}, reinterpret_cast<void *>(S4R_EcoTransferRecord_DestructBody), "EcoTransferRecord::DestructBody (0x19808770)"},
    {0x19808A00, {0x83, 0xEC, 0x08, 0xC6, 0x41}, reinterpret_cast<void *>(S4R_EcoTransferRecord_AppendPendingPoint), "EcoTransferRecord::AppendPendingPoint (0x19808A00)"},
    {0x19808BC0, {0x83, 0xEC, 0x14, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoTransferRecord_QueueCellsAroundTargets), "EcoTransferRecord::QueueCellsAroundTargets (0x19808BC0)"},
    {0x1980F950, {0x6A, 0xFF, 0x68, 0x28, 0x58}, reinterpret_cast<void *>(S4R_EcoStorageUpdate_GiveAmountsToUnit), "EcoStorageUpdate::GiveAmountsToUnit (0x1980F950)"},
    {0x1980FD10, {0x6A, 0xFF, 0x68, 0x4B, 0x58}, reinterpret_cast<void *>(S4R_EcoStorageUpdate_ProcessManagerEvents), "EcoStorageUpdate::ProcessManagerEvents (0x1980FD10)"},
    {0x1980E8B0, {0x6A, 0xFF, 0x68, 0xC8, 0x57}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_CollectScoredRecords), "EcoStoragePointScoring::CollectScoredRecords (0x1980E8B0)"},
    {0x1980EAC0, {0x83, 0xEC, 0x1C, 0x53, 0x55}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_ScorePoint), "EcoStoragePointScoring::ScorePoint (0x1980EAC0)"},
    {0x198141B0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, reinterpret_cast<void *>(S4R_EcoStoragePointScoring_ReleaseEntries), "EcoStoragePointScoring::ReleaseEntries (0x198141B0)"},
    {0x198138A0, {0x51, 0x8B, 0x44, 0x24, 0x08}, reinterpret_cast<void *>(S4R_EcoPlannerActions_RateRequest), "EcoPlannerActions::RateRequest (0x198138A0)"},
    {0x19813D00, {0x64, 0xA1, 0x00, 0x00, 0x00}, reinterpret_cast<void *>(S4R_EcoPlannerActions_QueueRequestJob), "EcoPlannerActions::QueueRequestJob (0x19813D00)"},
    {0x198140D0, {0x8B, 0x44, 0x24, 0x08, 0x56}, reinterpret_cast<void *>(S4R_EcoPlannerActions_ScoreNode), "EcoPlannerActions::ScoreNode (0x198140D0)"},
};

} /* namespace */

void S4R_InstallEconomyAIHooks()
{
    InstallDllHooks("EconomyAI.dll", 0x19800000u, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace engine::economyai */
