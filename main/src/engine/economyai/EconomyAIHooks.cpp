/*
 * EconomyAIHooks.cpp - installs the rebuilt functions of EconomyAI.dll (engine::economyai). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read from the file with pefile.
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/economyai/EconomyAIHooks.hpp"
#include "engine/economyai/EcoAllocatedRecord.hpp"
#include "engine/economyai/EcoBudgetEstimate.hpp"
#include "engine/economyai/EcoCounterRecord.hpp"
#include "engine/economyai/EcoDecisionPlanner.hpp"
#include "engine/economyai/EcoDemandRecord.hpp"
#include "engine/economyai/EcoGoalPlan.hpp"
#include "engine/economyai/EcoGoalSlots.hpp"
#include "engine/economyai/EcoGridArithmetic.hpp"
#include "engine/economyai/EcoKindRules.hpp"
#include "engine/economyai/EcoKindSlotTable.hpp"
#include "engine/economyai/EcoLinkedRecord.hpp"
#include "engine/economyai/EcoListNode.hpp"
#include "engine/economyai/EcoNoResult.hpp"
#include "engine/economyai/EcoNodeList.hpp"
#include "engine/economyai/EcoNodeRegistry.hpp"
#include "engine/economyai/EcoPackedKeyList.hpp"
#include "engine/economyai/EcoPairDistance.hpp"
#include "engine/economyai/EcoPairList.hpp"
#include "engine/economyai/EcoPlanningLimits.hpp"
#include "engine/economyai/EcoRateRecord.hpp"
#include "engine/economyai/EcoRecord.hpp"
#include "engine/economyai/EcoScoredRecord.hpp"
#include "engine/economyai/EcoSectorAiObject.hpp"
#include "engine/economyai/EcoSectorBuffer.hpp"
#include "engine/economyai/EcoSectorPlanner.hpp"
#include "engine/economyai/EcoSectorStorage.hpp"
#include "engine/economyai/EcoSlotRecord.hpp"
#include "engine/economyai/EcoStockRecord.hpp"
#include "engine/economyai/EcoTaskRecord.hpp"
#include "engine/economyai/EcoTransferRecord.hpp"
#include "engine/economyai/EcoTransportJob.hpp"
#include "engine/economyai/EcoWeightedMatches.hpp"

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
};

} /* namespace */

void S4R_InstallEconomyAIHooks()
{
    InstallDllHooks("EconomyAI.dll", 0x19800000u, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace engine::economyai */
