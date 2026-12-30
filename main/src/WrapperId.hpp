/*
 * WrapperId.hpp - the vtable-slot wrappers that call a member directly (not part of the original), one id each.
 * A row: the id, the name of the kHooks row of the slot's only body (GameStart.cpp), the name for S4REBUILD_SKIP. See WrapperTrace.hpp.
 */
#ifndef S4R_WRAPPERID_HPP
#define S4R_WRAPPERID_HPP

#define S4R_WRAPPERS(X) \
    X(CAddOn_IsAvailable, "CExtraCD::IsAvailable", "wrapper:CAddOn::CallIsAvailable") \
    X(CMissionCD2_IsAvailable, "CExtraCD::IsAvailable", "wrapper:CMissionCD2::CallIsAvailable") \
    X(CWarriorBehavior_Init, "CWarriorBehavior::Init (0x47B350)", "wrapper:CWarriorBehavior::CallInit") \
    X(CFerryShip_PickNearbyCell, "game::simulation::CFerryShip::PickNearbyCell (slot 35; 0x466B70)", "wrapper:CFerryShip::CallPickNearbyCell") \
    X(CAIMain_IsActive, "CAIMain::IsActive", "wrapper:CAIMain::CallIsActive") \
    X(CAIMain_HasPlayer, "CAIMain::HasPlayer", "wrapper:CAIMain::CallHasPlayer") \
    X(CAIMain_ForwardPlayerRecordField, "CAIMain::ForwardPlayerRecordField (slot 12)", "wrapper:CAIMain::CallForwardPlayerRecordField") \
    X(CWalking_SetPosition, "CWalkingBase::SetPosition", "wrapper:CWalking::CallSetPosition") \
    X(CWalking_Walk, "CWalkingBase::Walk", "wrapper:CWalking::CallWalk") \
    X(CWalking_Priority, "CWalkingBase::Priority", "wrapper:CWalking::CallPriority") \
    X(ObjectBase_SetPosAndRegister, "ObjectBase::SetPosAndRegister", "wrapper:ObjectBase::CallSetPosAndRegister") \
    X(ObjectBase_UnregisterAndHold, "ObjectBase::UnregisterAndHold", "wrapper:ObjectBase::CallUnregisterAndHold") \
    X(ObjectBase_NotifyWithValue, "ObjectBase::NotifyWithValue", "wrapper:ObjectBase::CallNotifyWithValue") \
    X(ObjectBase_UnregisterAndHoldVirtual, "ObjectBase::UnregisterAndHold", "wrapper:ObjectBase::CallUnregisterAndHoldVirtual") \
    X(ISettlerRole_BaseStepBody, "ISettlerRole::BaseStepBody (slot 4)", "wrapper:ISettlerRole::CallBaseStepBody") \
    X(CSlaveRole_SpiralStep, "CSlaveRole::SpiralStep", "wrapper:CSlaveRole::CallSpiralStep") \
    X(CAITaskForce_Delete, "taskforce::CAITaskForce::Delete", "wrapper:CAITaskForce::CallDelete") \
    X(CAIMain_Start, "CAIMain::Start", "wrapper:CAIMain::CallStart") \
    X(CFileEx_GetSize, "CFileEx::GetSize", "wrapper:CFileEx::CallGetSize") \
    X(ISettlerRole_SetWord20, "ISelectableSettlerRole::SetWord20", "wrapper:ISettlerRole::CallSetWord20") \
    X(ISettlerRole_StartWalkTasks, "game::roles::ISettlerRole::StartWalkTasks", "wrapper:ISettlerRole::CallStartWalkTasks") \
    X(MovingEntity_ClearEvents, "game::simulation::MovingEntity::ClearEvents (slot 26)", "wrapper:MovingEntity::CallClearEvents") \
    X(CWalking_PendingNextPos, "CWalkingBase::PendingNextPos", "wrapper:CWalking::CallPendingNextPos") \
    X(CConfigManager_GetInt, "CConfigManager::GetInt (slot 3 of 0x604EF0; 0x598270; thiscall; ret 0xC)", "wrapper:CConfigManager::GetInt") \
    X(CConfigManager_GetString, "CConfigManager::GetString (slot 5 of 0x604EF0; 0x598950; thiscall; ret 0x10)", "wrapper:CConfigManager::GetString") \
    X(CConfigManager_GetEntry, "config::CConfigManager::FindVar (0x596790; thiscall; two args; ret 8)", "wrapper:CConfigManager::GetEntry") \
    X(CConfigManager_RegisterTable, "config::CConfigManager::RegisterTable (0x598020; thiscall; table and count; ret 8; virtual slot 7)", "wrapper:CConfigManager::RegisterTable") \
    X(CConfigManager_Save, "config::CConfigManager::Save (0x598D60; thiscall; two args; ret 8; bool; virtual slot 9)", "wrapper:CConfigManager::Save") \
    X(CConfigManager_GetKeyCount, "config::CConfigManager::SectionKeyCount (slot 10 of 0x604EF0; 0x598E50; thiscall; ret 4)", "wrapper:CConfigManager::GetKeyCount") \
    X(CConfigManager_Register, "config::CConfigManager::Register (0x5990C0; thiscall; three args; ret 0xC; virtual slot 12)", "wrapper:CConfigManager::Register") \
    X(CConfigManager_LoadFile, "CConfigManager::LoadFile (slot 16 of 0x604EF0; 0x5966F0)", "wrapper:CConfigManager::LoadFile") \
    X(CConfigManager_LookupValue, "CConfigManager::LookupValue (slot 8 of 0x604EF0; 0x597EF0)", "wrapper:CConfigManager::CallLookupValue") \
    X(CConfigManager_GetIntIfPresent, "config::CConfigManager::GetIntIfPresent (0x598470; thiscall; ret 0xC; virtual slot 13)", "wrapper:CConfigManager::CallGetIntIfPresent") \
    X(CConfigManager_HasKey, "config::CConfigManager::HasKey (0x598F30; thiscall; two args; ret 8; bool)", "wrapper:CConfigManager::CallHasKey") \
    X(CRandomMaps_Init, "CRandomMaps::Init (vtable slot 0; 0x4F1E00)", "wrapper:CRandomMaps::CallInit") \
    X(CRandomMaps_ReleaseOwned, "CRandomMaps::ReleaseOwned (vtable slot 1; 0x4F1DC0)", "wrapper:CRandomMaps::CallReleaseOwned") \
    X(CRandomMaps_RunGenerator, "CRandomMaps::RunGenerator (vtable slot 2; 0x4F1EE0)", "wrapper:CRandomMaps::CallRunGenerator") \
    X(CRandomMaps_ReturnDword10, "CRandomMaps::ReturnDword10 (slot 3; 0x4F1DA0; returns the dword at +0x10)", "wrapper:CRandomMaps::CallReturnDword10") \
    X(CRandomMaps_ForwardToSlot5, "CRandomMaps::ForwardToSlot5 (vtable slot 4; 0x4F2220)", "wrapper:CRandomMaps::CallForwardToSlot5") \
    X(CRandomMaps_ParseSettings, "CRandomMaps::ParseSettings (vtable slot 5; 0x4F1F10; stdcall ret 8)", "wrapper:CRandomMaps::CallParseSettings") \
    X(CRandomMaps_EncodeSettings, "CRandomMaps::EncodeSettings (vtable slot 7; 0x4F2240; stdcall ret 8)", "wrapper:CRandomMaps::CallEncodeSettings") \
    X(CRandomMaps_Slot8, "CRandomMaps::Slot8 (vtable slot 8; 0x4F26B0)", "wrapper:CRandomMaps::CallSlot8") \
    X(CRandomMaps_ParseMapName, "CRandomMaps::ParseMapName (vtable slot 9; 0x4F2450; stdcall ret 8)", "wrapper:CRandomMaps::CallParseMapName") \
    X(CRandomMaps_FormatSettingsName, "CRandomMaps::FormatSettingsName (slot 10) (0x4F2B60)", "wrapper:CRandomMaps::CallFormatSettingsName") \
    X(CRandomMaps_ResolveMapName, "CRandomMaps::ResolveMapName (slot 13) (0x4F2C20)", "wrapper:CRandomMaps::CallResolveMapName") \
    X(CRandomMaps_ReturnDword0CIfFlag04, "CRandomMaps::ReturnDword0CIfFlag04 (0x4F2F30; thiscall; ret 0)", "wrapper:CRandomMaps::CallReturnDword0CIfFlag04") \
    X(CRandomMaps_ReturnDword08Plus0xC4IfFlag04, "CRandomMaps::ReturnDword08Plus0xC4IfFlag04 (0x4F2F40; thiscall; ret 0)", "wrapper:CRandomMaps::CallReturnDword08Plus0xC4IfFlag04") \
    X(CDarkTribe_Slot0, "CDarkTribe::Slot0 (vtable slot 0; 0x48F0C0)", "wrapper:CDarkTribe::CallSlot0") \
    X(CDarkTribe_Slot1, "CDarkTribe::Slot1 (vtable slot 1; 0x48F1F0)", "wrapper:CDarkTribe::CallSlot1") \
    X(CDarkTribe_Slot2, "CDarkTribe::Slot2 (vtable slot 2; 0x48F2D0)", "wrapper:CDarkTribe::CallSlot2") \
    X(CDarkTribe_Slot3, "CDarkTribe::Slot3 (0x48F330)", "wrapper:CDarkTribe::CallSlot3") \
    X(CDarkTribe_Slot4, "CDarkTribe::Slot4 (vtable slot 4; 0x48F640)", "wrapper:CDarkTribe::CallSlot4") \
    X(CDarkTribe_Slot5, "CDarkTribe::Slot5 (vtable slot 5; 0x48F840)", "wrapper:CDarkTribe::CallSlot5") \
    X(CDarkTribe_Slot6, "CDarkTribe::Slot6 (vtable slot 6; 0x48EE30)", "wrapper:CDarkTribe::CallSlot6") \
    X(CAIShaman_SearchByMask, "darktribe::CAIShaman::SearchByMask (slot 1)", "wrapper:CAIShaman::CallSearchByMask") \
    X(CAIShaman_NearestObject, "darktribe::CAIShaman::NearestObject (slot 2)", "wrapper:CAIShaman::CallNearestObject") \
    X(CAIShaman_FindNearby, "darktribe::CAIShaman::FindNearby (slot 3)", "wrapper:CAIShaman::CallFindNearby")

namespace hooks {

enum class WrapperId : int {
#define S4R_WRAPPER_ENUM(id, target, name) id,
    S4R_WRAPPERS(S4R_WRAPPER_ENUM)
#undef S4R_WRAPPER_ENUM
    Count
};

} // namespace hooks

#endif
