/*
 * WrapperId.hpp - the vtable-slot wrappers that call a member directly (not part of the original), one id each.
 * A row: the id, the address of the slot's only body, the name for S4REBUILD_SKIP. See WrapperTrace.hpp.
 */
#ifndef S4R_WRAPPERID_HPP
#define S4R_WRAPPERID_HPP

#define S4R_WRAPPERS(X) \
    X(CMapCheck_KeyHashSlot0, 0x4F04E0, "wrapper:CMapCheck::CallKeyHash") \
    X(CMapCheck_Lookup, 0x4F0570, "wrapper:CMapCheck::CallLookup") \
    X(CTiling_RowMaskConflict, 0x523020, "wrapper:CTiling::CallRowMaskConflict") \
    X(CAddOn_IsAvailable, 0x4E43D0, "wrapper:CAddOn::CallIsAvailable") \
    X(CMissionCD2_IsAvailable, 0x4E43D0, "wrapper:CMissionCD2::CallIsAvailable") \
    X(CWarriorBehavior_Init, 0x47B350, "wrapper:CWarriorBehavior::CallInit") \
    X(CEffects_PopRing, 0x4A32D0, "wrapper:CEffects::CallPopRing") \
    X(CEffects_PlaceEntry, 0x4A38F0, "wrapper:CEffects::CallPlaceEntry") \
    X(CEffects_PlaceResourceEntry, 0x4A3750, "wrapper:CEffects::CallPlaceResourceEntry") \
    X(CEffects_PlaceSettlerEntry, 0x4A3960, "wrapper:CEffects::CallPlaceSettlerEntry") \
    X(CEffects_ReleaseEntry, 0x4A39E0, "wrapper:CEffects::CallReleaseEntry") \
    X(CEffects_AddEntry, 0x4A3A50, "wrapper:CEffects::CallAddEntry") \
    X(CEffects_SampleEntry, 0x4A3B50, "wrapper:CEffects::CallSampleEntry") \
    X(CEffects_SetEntryScale, 0x4A3C10, "wrapper:CEffects::CallSetEntryScale") \
    X(CEffects_RefillEntry, 0x4A3C60, "wrapper:CEffects::CallRefillEntry") \
    X(CEffects_FillFromFreeHead, 0x4A3D60, "wrapper:CEffects::CallFillFromFreeHead") \
    X(CEffects_SetPartnerPair, 0x4A3DE0, "wrapper:CEffects::CallSetPartnerPair") \
    X(CEffects_RefillFromPartner, 0x4A3E20, "wrapper:CEffects::CallRefillFromPartner") \
    X(CFerryShip_PickNearbyCell, 0x466B70, "wrapper:CFerryShip::CallPickNearbyCell") \
    X(CGroupMgr_RemoveWord, 0x4747E0, "wrapper:CGroupMgr::CallRemoveWord") \
    X(CGroupMgr_ClearEntries, 0x474610, "wrapper:CGroupMgr::CallClearEntries") \
    X(CGroupMgr_ProcessTable, 0x474900, "wrapper:CGroupMgr::CallProcessTable") \
    X(CGroupMgr_DrainEntry, 0x474970, "wrapper:CGroupMgr::CallDrainEntry") \
    X(CGroupMgr_AddWord, 0x4746B0, "wrapper:CGroupMgr::CallAddWord") \
    X(CGroupMgr_DispatchTasks, 0x474C70, "wrapper:CGroupMgr::CallDispatchTasks") \
    X(CRingBuffer_PutTailEntry, 0x4E72A0, "wrapper:CRingBuffer_CEvn_Logic::CallPutTailEntry") \
    X(CRingBuffer_SaveHead, 0x4E7370, "wrapper:CRingBuffer_CEvn_Logic::CallSaveHead") \
    X(CRingBuffer_SavedHeadIsNotTail, 0x4E7380, "wrapper:CRingBuffer_CEvn_Logic::CallSavedHeadIsNotTail") \
    X(CRingBuffer_TakeSavedEntry, 0x4E7390, "wrapper:CRingBuffer_CEvn_Logic::CallTakeSavedEntry") \
    X(CHJBMgr_Ask, 0x44DF70, "wrapper:CHJBMgr::CallAsk") \
    X(CHJBMgr_Answer, 0x44DFD0, "wrapper:CHJBMgr::CallAnswer") \
    X(CAIMain_IsActive, 0x50AF30, "wrapper:CAIMain::CallIsActive") \
    X(CAIMain_HasPlayer, 0x50B0C0, "wrapper:CAIMain::CallHasPlayer") \
    X(CAIMain_ForwardPlayerRecordField, 0x50B3C0, "wrapper:CAIMain::CallForwardPlayerRecordField") \
    X(CAnimal_UpdateByState, 0x413780, "wrapper:CAnimal::CallUpdateByState") \
    X(CFogging_IsCellVisible, 0x51B630, "wrapper:CFogging::CallIsCellVisible") \
    X(CFogging_Update, 0x51B080, "wrapper:CFogging::CallUpdate") \
    X(CFogging_AttachGrid, 0x51AD30, "wrapper:CFogging::CallAttachGrid") \
    X(CFogging_Reset, 0x51AD90, "wrapper:CFogging::CallReset") \
    X(CFogging_SwitchMode, 0x51B130, "wrapper:CFogging::CallSwitchMode") \
    X(CFogging_Stamp, 0x51B4C0, "wrapper:CFogging::CallStamp") \
    X(CTiling_ResetTables, 0x522660, "wrapper:CTiling::CallResetTables") \
    X(CTiling_Init, 0x5225B0, "wrapper:CTiling::CallInit") \
    X(CWalking_SetPosition, 0x523A20, "wrapper:CWalking::CallSetPosition") \
    X(CWalking_Walk, 0x523EA0, "wrapper:CWalking::CallWalk") \
    X(CWalking_Priority, 0x524BD0, "wrapper:CWalking::CallPriority") \
    X(CClientList_ScalarDeleting, 0x572E40, "wrapper:CClientList::CallScalarDeleting") \
    X(CGameHost_DeletingDestructor, 0x574270, "wrapper:CGameHost::CallDeletingDestructor") \
    X(CSimpleNet_Delete, 0x57EBF0, "wrapper:CSimpleNet::CallDelete") \
    X(CSimpleNet_ReturnByteCC, 0x57EC10, "wrapper:CSimpleNet::CallReturnByteCC") \
    X(CSimpleNet_CopyBufferTo, 0x57EC20, "wrapper:CSimpleNet::CallCopyBufferTo") \
    X(CSimpleNet_ReturnDword10, 0x57ED60, "wrapper:CSimpleNet::CallReturnDword10") \
    X(CSimpleNet_PollNodes, 0x580170, "wrapper:CSimpleNet::CallPollNodes") \
    X(CSimpleNet_SendPacket, 0x57FF80, "wrapper:CSimpleNet::CallSendPacket") \
    X(CSimpleNet_StoreAddressAndConvert, 0x580590, "wrapper:CSimpleNet::CallStoreAddressAndConvert") \
    X(CSimpleNet_RemoveMessagesForAddress, 0x57FEE0, "wrapper:CSimpleNet::CallRemoveMessagesForAddress") \
    X(CSimpleNet_IsListedOrCurrent, 0x5805B0, "wrapper:CSimpleNet::CallIsListedOrCurrent") \
    X(ObjectBase_SetPosAndRegister, 0x472960, "wrapper:ObjectBase::CallSetPosAndRegister") \
    X(ObjectBase_UnregisterAndHold, 0x4729B0, "wrapper:ObjectBase::CallUnregisterAndHold") \
    X(ObjectBase_NotifyWithValue, 0x472910, "wrapper:ObjectBase::CallNotifyWithValue") \
    X(ObjectBase_UnregisterAndHoldVirtual, 0x4729B0, "wrapper:ObjectBase::CallUnregisterAndHoldVirtual") \
    X(ISettlerRole_BaseStepBody, 0x458F20, "wrapper:ISettlerRole::CallBaseStepBody") \
    X(CSlaveRole_SpiralStep, 0x45ADB0, "wrapper:CSlaveRole::CallSpiralStep") \
    X(CEntityTask_Write, 0x472E00, "wrapper:CEntityTask::CallWrite") \
    X(CAITaskForce_Delete, 0x514750, "wrapper:CAITaskForce::CallDelete") \
    X(CAIMain_Start, 0x50AED0, "wrapper:CAIMain::CallStart") \
    X(CFogging_SetLifted, 0x51A3A0, "wrapper:CFogging::CallSetLifted") \
    X(CTiling_ReturnGlobalDifference, 0x522F10, "wrapper:CTiling::CallReturnGlobalDifference") \
    X(CTiling_ExcludeCellRing, 0x5226C0, "wrapper:CTiling::CallExcludeCellRing") \
    X(CTiling_SetCellBit9, 0x522750, "wrapper:CTiling::CallSetCellBit9") \
    X(CTiling_ClearExcludedCellRing, 0x5228D0, "wrapper:CTiling::CallClearExcludedCellRing") \
    X(CTiling_ClearCellBit9, 0x5229C0, "wrapper:CTiling::CallClearCellBit9") \
    X(CTiling_ChangeCellOwner, 0x522B40, "wrapper:CTiling::CallChangeCellOwner") \
    X(CFileEx_GetSize, 0x58A2B0, "wrapper:CFileEx::CallGetSize") \
    X(CFogging_SectorRowsDone, 0x51A450, "wrapper:CFogging::CallSectorRowsDone") \
    X(ISettlerRole_SetWord20, 0x444A90, "wrapper:ISettlerRole::CallSetWord20") \
    X(ISettlerRole_StartWalkTasks, 0x459260, "wrapper:ISettlerRole::CallStartWalkTasks") \
    X(MovingEntity_ClearEvents, 0x471340, "wrapper:MovingEntity::CallClearEvents") \
    X(CWalking_PendingNextPos, 0x524CC0, "wrapper:CWalking::CallPendingNextPos") \
    X(CConfigManager_GetInt, 0x598270, "wrapper:CConfigManager::GetInt") \
    X(CConfigManager_GetString, 0x598950, "wrapper:CConfigManager::GetString") \
    X(CConfigManager_GetEntry, 0x596790, "wrapper:CConfigManager::GetEntry") \
    X(CConfigManager_RegisterTable, 0x598020, "wrapper:CConfigManager::RegisterTable") \
    X(CConfigManager_Save, 0x598D60, "wrapper:CConfigManager::Save") \
    X(CConfigManager_GetKeyCount, 0x598E50, "wrapper:CConfigManager::GetKeyCount") \
    X(CConfigManager_Register, 0x5990C0, "wrapper:CConfigManager::Register") \
    X(CConfigManager_LoadFile, 0x5966F0, "wrapper:CConfigManager::LoadFile") \
    X(CConfigManager_LookupValue, 0x597EF0, "wrapper:CConfigManager::CallLookupValue") \
    X(CConfigManager_GetIntIfPresent, 0x598470, "wrapper:CConfigManager::CallGetIntIfPresent") \
    X(CConfigManager_HasKey, 0x598F30, "wrapper:CConfigManager::CallHasKey") \
    X(CRandomMaps_Init, 0x4F1E00, "wrapper:CRandomMaps::CallInit") \
    X(CRandomMaps_ReleaseOwned, 0x4F1DC0, "wrapper:CRandomMaps::CallReleaseOwned") \
    X(CRandomMaps_RunGenerator, 0x4F1EE0, "wrapper:CRandomMaps::CallRunGenerator") \
    X(CRandomMaps_ReturnDword10, 0x4F1DA0, "wrapper:CRandomMaps::CallReturnDword10") \
    X(CRandomMaps_ForwardToSlot5, 0x4F2220, "wrapper:CRandomMaps::CallForwardToSlot5") \
    X(CRandomMaps_ParseSettings, 0x4F1F10, "wrapper:CRandomMaps::CallParseSettings") \
    X(CRandomMaps_EncodeSettings, 0x4F2240, "wrapper:CRandomMaps::CallEncodeSettings") \
    X(CRandomMaps_Slot8, 0x4F26B0, "wrapper:CRandomMaps::CallSlot8") \
    X(CRandomMaps_ParseMapName, 0x4F2450, "wrapper:CRandomMaps::CallParseMapName") \
    X(CRandomMaps_FormatSettingsName, 0x4F2B60, "wrapper:CRandomMaps::CallFormatSettingsName") \
    X(CRandomMaps_ResolveMapName, 0x4F2C20, "wrapper:CRandomMaps::CallResolveMapName") \
    X(CRandomMaps_ReturnDword0CIfFlag04, 0x4F2F30, "wrapper:CRandomMaps::CallReturnDword0CIfFlag04") \
    X(CRandomMaps_ReturnDword08Plus0xC4IfFlag04, 0x4F2F40, "wrapper:CRandomMaps::CallReturnDword08Plus0xC4IfFlag04") \
    X(CClipboard_SetFromString, 0x4E2350, "wrapper:CClipboard::CallSetFromString") \
    X(CClipboard_SetText, 0x4E22D0, "wrapper:CClipboard::CallSetText") \
    X(CClipboard_GetText, 0x4E2370, "wrapper:CClipboard::CallGetText") \
    X(CFutureEvents_Schedule, 0x4A4A00, "wrapper:CFutureEvents::CallSchedule") \
    X(CDarkTribe_Slot0, 0x48F0C0, "wrapper:CDarkTribe::CallSlot0") \
    X(CDarkTribe_Slot1, 0x48F1F0, "wrapper:CDarkTribe::CallSlot1") \
    X(CDarkTribe_Slot2, 0x48F2D0, "wrapper:CDarkTribe::CallSlot2") \
    X(CDarkTribe_Slot3, 0x48F330, "wrapper:CDarkTribe::CallSlot3") \
    X(CDarkTribe_Slot4, 0x48F640, "wrapper:CDarkTribe::CallSlot4") \
    X(CDarkTribe_Slot5, 0x48F840, "wrapper:CDarkTribe::CallSlot5") \
    X(CDarkTribe_Slot6, 0x48EE30, "wrapper:CDarkTribe::CallSlot6") \
    X(CGroupMgr_ValueAt68, 0x474650, "wrapper:CGroupMgr::CallValueAt68") \
    X(CGroupMgr_AddressAt6C, 0x474680, "wrapper:CGroupMgr::CallAddressAt6C") \
    X(CInstallationInfo_LoadStartupConfigs, 0x4E1350, "wrapper:CInstallationInfo::CallLoadStartupConfigs") \
    X(CInstallationInfo_RunStartResources, 0x4E13D0, "wrapper:CInstallationInfo::CallRunStartResources") \
    X(CInstallationInfo_LoadStartupGfx, 0x4E1390, "wrapper:CInstallationInfo::CallLoadStartupGfx") \
    X(CInstallationInfo_CheckInstallation, 0x4E1920, "wrapper:CInstallationInfo::CallCheckInstallation") \
    X(CErrorMessages_Text, 0x4E3AF0, "wrapper:CErrorMessages::CallText") \
    X(CAIShaman_SearchByMask, 0x514360, "wrapper:CAIShaman::CallSearchByMask") \
    X(CAIShaman_NearestObject, 0x5143C0, "wrapper:CAIShaman::CallNearestObject") \
    X(CAIShaman_FindNearby, 0x5144C0, "wrapper:CAIShaman::CallFindNearby")

namespace hooks {

enum class WrapperId : int {
#define S4R_WRAPPER_ENUM(id, address, name) id,
    S4R_WRAPPERS(S4R_WRAPPER_ENUM)
#undef S4R_WRAPPER_ENUM
    Count
};

} // namespace hooks

#endif
