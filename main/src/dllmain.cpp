/**
 * @file dllmain.cpp
 * @brief CAddOn, CClient, CClientList, CEcoSector, CEcoSectorIterator, CEcoSectorManager
 * @details
 *   S4Rebuild.dll: installs the rebuilt functions into S4_Main.exe.
 *   kHooks[] is the hook table: {original address, its expected first 5 bytes, the replacement, a name}. The DLL checks the bytes
 *   before it installs a hook.
 */

/*
 * dllmain.cpp - S4Rebuild.dll: installs the rebuilt functions into S4_Main.exe.
 *
 * S4Rebuild.exe starts S4_Main.exe suspended and loads this DLL into it before
 * the game's entry point runs. DllMain then overwrites the first 5 bytes of
 * every original function listed in kHooks with "jmp <rebuilt function>", so
 * all callers - including code that was not rebuilt - end up in the rebuilt code.
 * kHooks is constant data: it must not need a dynamic initializer, since the
 * MSVC-ABI C++ initializer table (.CRT$XCU) is not run by the MinGW DLL startup.
 */
#include "util/TSparseMapU8.hpp"
#include "CGuiEventHandler.hpp"
#include "game/ai/SAIBuildingChainCursor.hpp"
#include "game/tasks/CTaskEntryList.hpp"
#include "game/ai/ObjectKindSectorKey.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "game/net/CNet_Event.hpp"
#include "io/IFSNode.hpp"
#include "config/TStaticConfigIntArray.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "CClipboard.hpp"
#include "game/persistence/SerialError.hpp"
#include "game/persistence/BadClassID.hpp"
#include "s4.h"
#include "game/simulation/CObjectList.hpp"
#include "game/CGameClock.hpp"
#include "util/CRandom.hpp"
#include "util/ByteRanges.hpp"
#include "game/ecosector/CGoodTransportPriority.hpp"
#include "game/objects/ObjectPairOwner.hpp"
#include "game/objects/ObjectSubobjectForward.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIResourceMap.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/AILog.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/agents/CAIAgentEvaluation.hpp"
#include "game/ai/agents/CAIAgentEvalDefence.hpp"
#include "game/ai/agents/CAIAgentEvalOffence.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/agents/CAIAgentIntruderCombat.hpp"
#include "game/ai/agents/CAIAgentSquads.hpp"
#include "game/ai/agents/SAISquadList.hpp"
#include "game/ai/agents/SAISquadTable.hpp"
#include "game/ai/agents/CAIAgentGlobalSuicideMission.hpp"
#include "game/ai/agents/CAIAgentSuicideMissions.hpp"
#include "game/ai/agents/CAIAgentThieves.hpp"
#include "game/ai/agents/CAIAgentTowerOccupation.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeDarkGardeners.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopters.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeMushroomFarms.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeRecruitment.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeShamans.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeSquadManager.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIRandomTable.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "io/PackedDecoder.hpp"
#include "msvc6/MsvcListNode.hpp"
#include "msvc6/MsvcListHead.hpp"
#include "msvc6/MsvcPairIterBool.hpp"
#include "msvc6/MsvcNodeCursor.hpp"
#include "io/TextLineReader.hpp"
#include "game/ecosector/CEcoSector_Dtor.hpp"
#include "game/ecosector/CEcoSector_Ctor.hpp"
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoTripleList.hpp"
#include "game/ecosector/CEcoTreeNode.hpp"
#include "game/ecosector/CEcoRecord.hpp"
#include "game/ecosector/CEcoRecordList.hpp"
#include "game/ecosector/CEcoListItem.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/ecosector/CEcoPairList.hpp"
#include "game/ecosector/CEcoFlaggedPairList.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/states/CStateAOSplash.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/CErrorMessages.hpp"
#include "game/CTutorial.hpp"
#include "game/info/SBuildingMenu.hpp"
#include "game/CDarkTribe.hpp"
#include "game/CNetInputProcessor.hpp"
#include "game/CMapCheck.hpp"
#include "game/CCDDrive.hpp"
#include "game/CGroupMgr.hpp"
#include "game/states/CStateCredits.hpp"
#include "game/states/CStateEcoStatistic.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/CStateLocalType.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/CStateSlideshow.hpp"
#include "game/states/CStateTutorial.hpp"
#include "game/states/CStateVictoryScreen.hpp"
#include "game/states/CStateVideo.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/states/campaigns/CStateMDCampaigns.hpp"
#include "game/states/campaigns/CStateMDBriefing.hpp"
#include "game/states/campaigns/CStateMDCampaignRoman.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/campaigns/CStateMDCampaignMayan.hpp"
#include "game/states/campaigns/CStateMDCampaignViking.hpp"
#include "game/states/campaigns/CStateMDCampaignsEcoConflict.hpp"
#include "game/states/campaigns/CStateAOBriefing.hpp"
#include "game/states/campaigns/CStateAOCampaignBonus.hpp"
#include "game/states/campaigns/CStateAOCampaignMayan.hpp"
#include "game/states/campaigns/CStateAOCampaignRoman.hpp"
#include "game/states/campaigns/CStateAOCampaignsSettle.hpp"
#include "game/states/campaigns/CStateAOCampaignTrojan.hpp"
#include "game/states/campaigns/CStateAOCampaignViking.hpp"
#include "game/states/campaigns/CStateMD2Campaigns.hpp"
#include "game/states/campaigns/CStateXMD3Campaigns.hpp"
#include "game/states/campaigns/CStateMD2Briefing.hpp"
#include "game/states/campaigns/CStateXMD3Briefing.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/CStateLobbyLoadMP.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "game/savegame/CUserLogoChunk.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/savegame/CStateLoadType.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CExtraCD.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "addons/CRegistry.hpp"
#include "config/CConfigVar.hpp"
#include "config/CConfigVarArray.hpp"
#include "config/CConfigManager.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/CTree.hpp"
#include "game/objects/CPlant.hpp"
#include "game/objects/CMushroom.hpp"
#include "game/objects/CShadowHerb.hpp"
#include "game/objects/CStone.hpp"
#include "game/objects/CHive.hpp"
#include "game/simulation/CNotifyExceptMushroomfarmer.hpp"
#include "util/MinHeap.hpp"
#include "game/map/HexDistance.hpp"
#include "game/ai/darktribe/SAIKindIterator.hpp"
#include "game/astar/CAStar64.hpp"
#include "game/movement/CAStar64Normal.hpp"
#include "game/movement/CAStar64Worker.hpp"
#include "game/movement/CAStar64Catapult.hpp"
#include "game/movement/CAStar64Ship.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/CEndStatistic.hpp"
#include "game/CGameType.hpp"
#include "game/map/CFogging.hpp"
#include "game/CHJBMgr.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/map/CMapHeader.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CScreenManager.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CSystemEventHandler.hpp"
#include "game/CTextScroller.hpp"
#include "game/InstallationCheck.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/objects/CRomanWarShip.hpp"
#include "game/objects/CCatapultMixin.hpp"
#include "game/objects/CWarShipMixin.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/map/BlockList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/AlertSlots.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/info/CInfoRecord.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "game/ai/entities/CAIEntityInfoEx.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"
#include "game/ai/agents/CAIAgentGardeners.hpp"
#include "game/ai/agents/CAIAgentMovingHome.hpp"
#include "game/ai/agents/CAIAgentRecruitment.hpp"
#include "game/ai/agents/CAIAgentGeologists.hpp"
#include "game/ai/agents/CAIAgentPioneers.hpp"
#include "game/ai/config/CAIConfigInt.hpp"
#include "game/ai/config/CAIConfigIntEx.hpp"
#include "game/ai/entities/CAIWatchTowers.hpp"
#include "game/ai/sectors/CAIEcoSectorAIEx.hpp"
#include "game/ai/CAIEventQueue.hpp"
#include "game/ai/CAIScripting.hpp"
#include "game/ai/CAIGoalCache.hpp"
#include "game/objects/CRomanCatapult.hpp"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CTrojanCatapult.hpp"
#include "game/objects/CVikingWarShip.hpp"
#include "game/objects/CMayaWarShip.hpp"
#include "game/objects/CTrojanWarShip.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"
#include "game/ai/CBitCursor.hpp"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/astar/WeightPolynomials.hpp"
#include "game/astar/RangeTally.hpp"
#include "game/ai/CAIAreaTable.hpp"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "game/ai/players/CAINormalPlayerAI.hpp"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsRoman.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsViking.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsMaya.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsTrojan.hpp"
#include "game/ai/taskforce/CTaskForceWarShips.hpp"
#include "game/ai/taskforce/CTaskForceWarMachines.hpp"
#include "game/ai/taskforce/CAITaskForceDarkGardeners.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAITaskForceManakopters.hpp"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/darktribe/CAIShaman.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/info/CMilitaryBuildingInfo.hpp"
#include "game/info/CPortGoodsOutBarInfo.hpp"
#include "game/info/CPortGoodsTradeBarInfo.hpp"
#include "game/info/CPortInfo.hpp"
#include "game/info/CResourceCollectorInfo.hpp"
#include "game/info/CResourceUpgradeInfo.hpp"
#include "game/info/CSettlerProductionInfo.hpp"
#include "game/info/CSettlerStatisticInfo.hpp"
#include "game/info/CSmallTempleInfo.hpp"
#include "game/info/CSoldierInfo.hpp"
#include "game/info/CSpecialistsInfo.hpp"
#include "game/info/CStorageInfo.hpp"
#include "game/info/CStorageSideBarInfo.hpp"
#include "game/info/CTransportpriorityInfo.hpp"
#include "game/info/CVehicleInfo.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "game/info/CVehicleInfoMgr.hpp"
#include "game/info/CVehicleProductionInfo.hpp"
#include "game/info/CWeaponSideBarInfo.hpp"
#include "game/info/CAddSoldierSideBarInfo.hpp"
#include "game/info/CAddToolSideBarInfo.hpp"
#include "game/info/CAddVehicleBarInfo.hpp"
#include "game/info/CBarracksInfo.hpp"
#include "game/info/CBuildingInfoEx.hpp"
#include "game/info/CBuildingSiteInfo.hpp"
#include "game/info/CEconomyGameInfo.hpp"
#include "game/info/CExtendedMenuInfo.hpp"
#include "game/info/CEyeCatcherBarInfo.hpp"
#include "game/info/CFerryLoadInfo.hpp"
#include "game/info/CFreeCarrierInfo.hpp"
#include "game/info/CGoodDistributionInfo.hpp"
#include "game/info/CGoodsStatisticInfo.hpp"
#include "game/info/CGroupSideBarInfo.hpp"
#include "game/info/CInfoExchangeEx.hpp"
#include "game/info/CInfoExchangeInt.hpp"
#include "game/info/CMagicSpellSideBarInfo.hpp"
#include "game/simulation/PileRoleOwner.hpp"
#include "game/roles/piles/PileRoleFactory.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/StateList.hpp"
#include "game/animals/AnimalPool.hpp"
#include "util/BlockPool.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/ecosector/supply/SupplyKindEntry.hpp"
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/supply/CSupplyKindMap.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/movement/CWalkingNormal.hpp"
#include "game/movement/ship/CWalkingShip.hpp"
#include "game/movement/WalkKinds.hpp"
#include "game/movement/ship/CShipCoastMap.hpp"
#include "game/movement/ship/CShipRegistry.hpp"
#include "game/movement/ship/CShipRegistryLeaves.hpp"
#include "game/movement/ship/CShipMark.hpp"
#include "game/movement/ship/CShipCoast.hpp"
#include "game/movement/ship/CShipSearch.hpp"
#include "game/map/HexDistance.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/net/CClient.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CMessageStack.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/net/CNetGame.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CHouseWorkerRole.hpp"
#include "game/roles/settlers/CHunterRole.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "io/PackedEncoder.hpp"

/* 0x4c1eb0 (cdecl, three arguments; ret 0): the thunk of game::savegame::CopyWide (SaveLoader.cpp), which returns dst */
wchar_t *S4R_SaveLoader_CopyWide(wchar_t *dst, const wchar_t *src, unsigned n);
#include "game/CFerrySearch.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/jobs/CJobGate.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "msvc6_deque.h"
#include "msvc6_ehvec.h"
#include "game/simulation/CSettlers.hpp"
#include "game/garrison/CGarrisonSlot.hpp"
#include "game/garrison/CGarrisonPlan.hpp"
#include "game/roles/CLookupResult.hpp"
#include "game/jobs/CJobRecord.hpp"
#include "game/jobs/CJobRecordList.hpp"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/roles/settlers/CDoorRole.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/roles/buildings/CLookoutTowerRole.hpp"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/ObjectTaskDispatch.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/tasks/ObjectTaskArm.hpp"
#include "game/tasks/TaskOwnerFields.hpp"
#include "game/tasks/ObjectTaskNoOp.hpp"
#include "game/tasks/ObjectTaskRelease.hpp"
#include "game/tasks/KeyPairCount.hpp"
#include "game/simulation/ObjectFlag13D.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/RecordListRelease.hpp"
#include "game/simulation/OwnerNotify.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/tasks/ArmTask.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/simulation/BucketUnlink.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"
#include "game/tasks/ReleaseObjectTasks.hpp"
#include "game/tasks/KeyPairRemoveKindOne.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/persistence/LoadObjectByKind.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/savegame/GeneralEntry.hpp"
#include "addons/IExtraCD.hpp"
#include "CS4InvalidMapException.hpp"
#include "CS4ErrorException.hpp"
#include "CGame_InitNetwork.hpp"
#include "CRingBuffer_CEvn_Logic.hpp"
#include "CLogicRingBuffer.hpp"
#include "CFutureEvents.hpp"
#include "CWorldManager.hpp"
#include "CInputProcessor.hpp"
#include "IEventHandler.hpp"
#include "game/net/CSimpleNet.hpp"
#include "CRandomMaps.hpp"
#include "game/script/IScriptFile.hpp"
#include "game/trade/CInternationalTrader.hpp"
#include "game/unnamed/CUnnamedVptrA.hpp"
#include "game/unnamed/CUnnamedVptrB.hpp"
#include "engine/ISoundEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/script/CScriptManager.hpp"
#include "game/script/CStdScriptFile.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/states/CStateGame.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "io/CMapFile.hpp"
#include "io/Cipher.hpp"
#include "io/FileLookup.hpp"
#include "io/archive/CLibraryArchive.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"
#include "util/CTraceRing.hpp"
#include "util/CTrace.hpp"
#include "util/CStringEngineEx.hpp"
#include "util/CStringEngine.hpp"
#include "util/CStdCargoCounter.hpp"
#include "game/CEffects.hpp"
#include "game/CMapGeneratorHost.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/CTilingBlock.hpp"
#include "game/map/TileIdSet.hpp"
#include "game/map/TileWalkQueue.hpp"
#include "game/map/TileLinks.hpp"
#include "game/map/TileRecord.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/roles/CHJBRole.hpp"
#include "util/Adler32.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/CPlayerManager.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "util/CBBObject.hpp"
#include "util/DwordVector.hpp"
#include "util/SUShortVector.hpp"
#include "util/StaticRegistry.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/savegame/SaveEntry.hpp"
#include "game/map/CellIndex.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/GameState.hpp"
#include "game/CGameSettings.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/ecosector/supply/CSupplyKindTable.hpp"

using game::CGameStateHandler;
using game::CTextMsgHandler;
using game::script::CGameScriptManager;
using game::states::addons::CStateAOSplash;
using game::states::campaigns::CStateBriefing;
using game::states::menus::CStateCredits;
using game::states::menus::CStateEcoStatistic;
using game::states::menus::CStateEndStatistic;
using game::states::campaigns::CStateLocalType;
using game::states::menus::CStateMainMenu;
using game::states::menus::CStateMessageBox;
using game::states::menus::CStateSlideshow;
using game::states::menus::CStateTutorial;
using game::states::menus::CStateVictoryScreen;
using game::states::menus::CStateVideo;
using game::states::addons::CStateAOCampaigns;
using game::states::campaigns::CStateCampaign3X3;
using game::states::campaigns::CStateCampaignDark;
using game::states::menus::CStateLoadGame;
using game::states::menus::CStateLoadType;

/* The only export. Exporting one symbol explicitly also stops the MinGW linker from exporting
 * every global symbol of the DLL (it does that when nothing is marked dllexport). */
extern "C" const char S4RebuildInfo[] = "S4Rebuild.dll - rebuilt functions of S4_Main.exe";
/* written by hand: __declspec(dllexport) in an MSVC-target object names "_S4RebuildInfo", and the
 * MinGW-mode linker adds another underscore */
__asm__(".section .drectve\n\t.ascii \" -export:S4RebuildInfo,data\"\n\t.text");

/* ---------------------------------------------------------------------- */
/* log file next to this DLL: S4Rebuild.log                               */
/* ---------------------------------------------------------------------- */
static char g_logPath[MAX_PATH];

void S4R_Log(const char *fmt, ...)
{
    char       line[1100];
    va_list    ap;
    SYSTEMTIME t;

    if (!g_logPath[0])
        return;
    GetLocalTime(&t);
    int n = wsprintfA(line, "%02u:%02u:%02u.%03u  ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_start(ap, fmt);
    n += wvsprintfA(line + n, fmt, ap); /* wvsprintfA writes at most 1024 chars */
    va_end(ap);
    line[n++] = '\r';
    line[n++] = '\n';

    HANDLE f = CreateFileA(g_logPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written;
    WriteFile(f, line, n, &written, NULL);
    CloseHandle(f);
}

/* ---------------------------------------------------------------------- */
/* function replacement                                                   */
/* ---------------------------------------------------------------------- */
namespace hooks {
struct Hook {
    uintptr_t   original;
    const BYTE  expected[5]; /* first bytes of the original, to refuse patching a different build */
    void       *rebuilt;
    const char *name;
    bool        assumedUnused = false; /* true: the static analysis found no caller left; the first call is logged (TrapHit) */
};
}

static const hooks::Hook kHooks[] = {
    {0x00582800, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_WinMain, "WinMain"},
    {0x004F69B0, {0x8B, 0x4C, 0x24, 0x04, 0x81}, (void *)S4R_Trace, "Trace"},
    {0x00583710, {0x83, 0xEC, 0x10, 0x8D, 0x44}, (void *)S4R_GetFileVersion, "GetFileVersion", true},
    {0x005836E0, {0x8B, 0x4C, 0x24, 0x04, 0x32}, (void *)S4R_IsDirectory, "IsDirectory", true},
    {0x00583500, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_FixupWorkingDirectory, "FixupWorkingDirectory", true},
    {0x00583650, {0x83, 0xEC, 0x24, 0x53, 0x8B}, (void *)S4R_FormatModuleBuildDate, "FormatModuleBuildDate", true},
    {0x00583480, {0x83, 0xEC, 0x0C, 0x68, 0x18}, (void *)S4R_ReadSerialNumber, "ReadSerialNumber", true},
    {0x00583280, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_ParseCommandLine, "ParseCommandLine", true},
    {0x005833C0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CountCommandLineArgs, "CountCommandLineArgs", true},
    {0x00583440, {0xA1, 0x90, 0x26, 0xA3, 0x00}, (void *)S4R_FreeCommandLine, "FreeCommandLine", true},
    {0x004E2A70, {0x56, 0x57, 0xB9, 0x17, 0x00}, (void *)S4R_CheckSystem, "CheckSystem", true},
    {0x005824D0, {0xFF, 0x15, 0xB4, 0x18, 0x5C}, (void *)S4R_ShowFatalError, "ShowFatalError"},
    {0x004E2D70, {0x81, 0xEC, 0x94, 0x00, 0x00}, (void *)S4R_CheckOS, "CheckOS", true},
    {0x004E2B60, {0xA1, 0xDC, 0x8A, 0x7B, 0x00}, (void *)S4R_IsSupportedOS, "IsSupportedOS", true},
    {0x004E2F80, {0x83, 0xEC, 0x50, 0x8D, 0x44}, (void *)S4R_CheckCPU, "CheckCPU", true},
    {0x004E3080, {0x83, 0xEC, 0x20, 0xB9, 0x08}, (void *)S4R_CheckMemory, "CheckMemory", true},
    {0x004E30D0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CheckSystemStub, "CheckSystem stub", true},
    {0x004E2B90, {0x56, 0x8B, 0x35, 0x64, 0x10}, (void *)S4R_TraceSystemInfo, "TraceSystemInfo", true},
    {0x004E36F0, {0x55, 0x8B, 0xEC, 0x51, 0xC7}, (void *)S4R_CpuidSupported, "CpuidSupported"},
    {0x004E3520, {0x55, 0x8B, 0xEC, 0x51, 0x56}, (void *)S4R_CpuFeatures, "CpuFeatures"},
    {0x004E9060, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CountResolutions, "CountResolutions", true},
    {0x004ECA70, {0x56, 0x68, 0x60, 0xD2, 0x65}, (void *)S4R_InitRTCompiler, "InitRTCompiler", true},
    {0x0057D390, {0xA1, 0xF8, 0x1B, 0xA3, 0x00}, (void *)S4R_PlayGuiSound, "PlayGuiSound"},
    {0x0057E5D0, {0x56, 0x8B, 0x35, 0xDC, 0x12}, (void *)S4R_HasWinsock2, "HasWinsock2", true},
    {0x004E0660, {0x81, 0xEC, 0xD0, 0x00, 0x00}, (void *)S4R_SaveScreenshot, "SaveScreenshot", true},
    {0x004E0A90, {0x83, 0xEC, 0x44, 0xA1, 0xAC}, (void *)S4R_GrabScreen, "GrabScreen"},
    {0x00583090, {0x81, 0xEC, 0x48, 0x09, 0x00}, (void *)S4R_ClearReadOnly, "ClearReadOnly", true},
    {0x00583060, {0x68, 0x24, 0x61, 0x66, 0x00}, (void *)S4R_ClearReadOnlyGfxFiles, "ClearReadOnlyGfxFiles", true},
    {0x00583170, {0x6A, 0xFF, 0x68, 0xAB, 0xEC}, (void *)S4R_CreateEventEngine, "CreateEventEngine", true},
    {0x005825A0, {0x81, 0xEC, 0xD0, 0x04, 0x00}, (void *)S4R_GetSystemLanguage, "GetSystemLanguage", true},
    {0x004EC100, {0x6A, 0x00, 0x68, 0x20, 0xCD}, (void *)S4R_RegisterLibraries, "RegisterLibraries", true},
    {0x004F5650, {0x6A, 0xFF, 0x68, 0x4B, 0x9E}, (void *)S4R_CreateTextManager, "CreateTextManager", true},
    {0x00581C00, {0xA1, 0x10, 0x2A, 0xA3, 0x00}, (void *)S4R_RegisterWindowClass, "RegisterWindowClass", true},
    {0x004EBD70, {0xE8, 0x6B, 0xD7, 0x0A, 0x00}, (void *)S4R_RegisterConfigTables, "RegisterConfigTables", true},
    {0x004E8FF0, {0xA1, 0xD8, 0x8A, 0x7B, 0x00}, (void *)S4R_ApplyConfigOverrides, "ApplyConfigOverrides", true},
    {0x004EADF0, {0x6A, 0xFF, 0x68, 0xF0, 0x95}, (void *)CGameStateHandler::Init, "CGameStateHandler::Init", true},
    {0x004EB4C0, {0x8B, 0x0D, 0x14, 0x2A, 0xA3}, (void *)CGameStateHandler::Shutdown, "Shutdown", true},
    {0x00583250, {0xE8, 0x6B, 0x82, 0xF6, 0xFF}, (void *)CGameStateHandler::Cleanup, "Cleanup"},
    {0x004E3C70, {0x6A, 0xFF, 0x68, 0x5B, 0x90}, (void *)S4R_NewMissionCD, "new CMissionCD", true},
    {0x004E3CF0, {0x6A, 0xFF, 0x68, 0x7B, 0x90}, (void *)S4R_NewAddOn, "new CAddOn", true},
    {0x004E3D70, {0x6A, 0xFF, 0x68, 0x9B, 0x90}, (void *)S4R_NewMissionCD2, "new CMissionCD2", true},
    {0x004E3DF0, {0x6A, 0xFF, 0x68, 0xBB, 0x90}, (void *)S4R_NewMissionCD3, "new CMissionCD3", true},
    {0x004E43D0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_ExtraCD_IsAvailable, "CExtraCD::IsAvailable"},
    {0x004E43F0, {0x56, 0xE8, 0x8A, 0xE0, 0x08}, (void *)S4R_ExtraCD_ShowMainScreen, "CExtraCD::ShowMainScreen"},
    {0x004E4180, {0x6A, 0xFF, 0x68, 0x84, 0x91}, (void *)S4R_ExtraCD_LoadGuiSet, "CExtraCD::LoadGuiSet", true},
    {0x004E9F00, {0x8B, 0xC1, 0xC7, 0x00, 0x40}, (void *)S4R_CSystemEventHandler_ctor, "CSystemEventHandler ctor", true},
    {0x0057C6B0, {0x8B, 0xC1, 0x33, 0xC9, 0x88}, (void *)S4R_CNetGame_ctor, "CNetGame ctor"},
    {0x0057C730, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CNetGame_Start, "CNetGame::Start"},
    {0x0057C6F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CNetGame_DeletingDestructor, "game::net::CNetGame deleting destructor (0x57C6F0)"},
    {0x004E73B0, {0x56, 0x8B, 0xF1, 0x8B, 0x4E}, (void *)S4R_CRingBuffer_CEvn_Logic_DeletingDestructor, "CRingBuffer<CEvn_Logic> deleting destructor (0x4E73B0)"},
    {0x004A48A0, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, (void *)S4R_CFutureEvents_DeletingDestructor, "CFutureEvents deleting destructor (0x4A48A0)"},
    {0x004015B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWorldManager_DeletingDestructor, "CWorldManager deleting destructor (0x4015B0)"},
    {0x004018E0, {0xA1, 0xFC, 0x1D, 0x68, 0x00}, (void *)S4R_CWorldManager_ReleaseGlobals, "CWorldManager::ReleaseGlobals (0x4018E0)"},
    {0x004A99D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CInputProcessor_DeletingDestructor, "CInputProcessor deleting destructor (0x4A99D0)"},
    {0x004AA5F0, {0x6A, 0xFF, 0x68, 0x83, 0x63}, (void *)S4R_CInputProcessor_DtorBody, "CInputProcessor::DtorBody (0x4AA5F0)"},
    {0x004A99A0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_IEventHandler_DeletingDestructor, "IEventHandler deleting destructor (0x4A99A0)"},
    {0x0057EBF0, {0x56, 0x8B, 0xF1, 0x85, 0xF6}, (void *)S4R_CSimpleNet_Delete, "CSimpleNet::Delete (0x57EBF0)"},
    {0x0057F210, {0x6A, 0xFF, 0x68, 0xC8, 0xEA}, (void *)S4R_CSimpleNet_DestructBody, "CSimpleNet::DestructBody (0x57F210)"},
    {0x0057ED60, {0x8B, 0x41, 0x10, 0xC3, 0x90}, (void *)S4R_CSimpleNet_ReturnDword10, "CSimpleNet::ReturnDword10 (slot 4; 0x57ED60; returns the dword at +0x10)"},
    {0x0057ED70, {0x8B, 0x81, 0x7C, 0x01, 0x00}, (void *)S4R_CSimpleNet_ReturnDword17C, "CSimpleNet::ReturnDword17C (slot 9; 0x57ED70; returns the dword at +0x17C)"},
    {0x0057ED80, {0x8B, 0x81, 0x9C, 0x01, 0x00}, (void *)S4R_CSimpleNet_ReturnDword19C, "CSimpleNet::ReturnDword19C (slot 10; 0x57ED80; returns the dword at +0x19C)"},
    {0x0057EC10, {0x8A, 0x81, 0xCC, 0x00, 0x00}, (void *)S4R_CSimpleNet_ReturnByteCC, "CSimpleNet::ReturnByteCC (slot 1; 0x57EC10; returns the byte at +0xCC)"},
    {0x004F1DA0, {0x8B, 0x41, 0x10, 0xC3, 0x90}, (void *)S4R_CRandomMaps_ReturnDword10, "CRandomMaps::ReturnDword10 (slot 3; 0x4F1DA0; returns the dword at +0x10)"},
    {0x004961E0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x4961E0; std::string release)"},
    {0x00496040, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x496040; std::string release)"},
    {0x004C5300, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x4C5300; std::string release copy)"},
    {0x00589300, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x589300; std::string release copy)"},
    {0x00594380, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x594380; std::string release copy)"},
    {0x00599E60, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_MsvcString_ReleaseShared, "BasicString<char>::ReleaseShared (0x599E60; std::string release copy)"},
    {0x00599300, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CConfigVarArray_DestructBody, "config::CConfigVarArray::DestructBody (guess; 0x599300; vtable 0x604F34)"},
    {0x005992E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CConfigVarArray_DeletingDestructor, "config::CConfigVarArray::DeletingDestructor (guess; 0x5992E0; slot 9)"},
    {0x00599BA0, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CConfigVarArray_Buffer, "config::CConfigVarArray::Buffer (guess; slot 3; 0x599BA0)"},
    {0x00599B90, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CConfigVarArray_Buffer, "config::CConfigVarArray::Buffer (guess; slot 4; 0x599B90)"},
    {0x00431180, {0x51, 0x8A, 0x44, 0x24, 0x08}, (void *)S4R_CConfigVar_DefaultString, "config::CConfigVar::DefaultString (slot 2; 0x431180; empty string)"},
    {0x00579620, {0x8B, 0x41, 0x14, 0x85, 0xC0}, (void *)S4R_CGameHost_SetStacksOnce, "CGameHost::SetStacksOnce", true},
    {0x004D56C0, {0x51, 0xA0, 0x10, 0x8E, 0x7B}, (void *)S4R_GetManualPath, "GetManualPath"},
    {0x004D5800, {0x51, 0xA0, 0x50, 0x8E, 0x7B}, (void *)S4R_GetTipsPath, "GetTipsPath", true},
    {0x004E4150, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_AllFilesExist, "AllFilesExist", true},
    {0x004E4430, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_MissionCD_Detect, "CMissionCD::Detect"},
    {0x004E44D0, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_AddOn_Detect, "CAddOn::Detect"},
    {0x004E4550, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_MissionCD2_Detect, "CMissionCD2::Detect"},
    {0x004E45F0, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_MissionCD3_Detect, "CMissionCD3::Detect"},
    {0x004E4480, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_MissionCD_ShowStartScreen, "CMissionCD::ShowStartScreen"},
    {0x004E4520, {0x56, 0x8B, 0xF1, 0x68, 0xEC}, (void *)S4R_AddOn_ShowStartScreen, "CAddOn::ShowStartScreen"},
    {0x004E45A0, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_MissionCD2_ShowStartScreen, "CMissionCD2::ShowStartScreen"},
    {0x004E4640, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_MissionCD3_ShowStartScreen, "CMissionCD3::ShowStartScreen"},
    {0x004F3020, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_Registry_KeyExists, "CRegistry::KeyExists"},
    {0x004E65F0, {0x51, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_MapAddOnsAvailable, "MapAddOnsAvailable"},
    {0x004CE490, {0x8A, 0x81, 0xC4, 0x41, 0x00}, (void *)S4R_RandomizeRaces, "RandomizeRaces"},
    {0x0053F1D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_BuildMainScreen, "BuildMainScreen", true},
    {0x004D6050, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CreateGuiEngine, "CreateGuiEngine", true},
    {0x004EAB90, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)CGameStateHandler::Tick, "GameLoopTick", true},
    {0x004D4A40, {0x6A, 0xFF, 0x68, 0x7B, 0x83}, (void *)game::states::menus::CStateMainMenu::Create, "CStateMainMenu factory"},
    {0x004D4AA0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_MainMenuState_ctor, "CStateMainMenu ctor", true},
    {0x004D5130, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_MainMenuState_DeletingDtor, "CStateMainMenu deleting dtor"},
    {0x004D5150, {0x6A, 0xFF, 0x68, 0x48, 0x84}, (void *)S4R_MainMenuState_dtor, "CStateMainMenu dtor", true},
    {0x004D51A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_MainMenuState_HandleEvent, "CStateMainMenu::HandleEvent"},
    {0x004D5940, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_MainMenuState_Run, "CStateMainMenu::Run"},
    {0x004D59C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_OpenStartScreens, "OpenStartScreens", true},
    {0x00540420, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_MainScreenDialogProc, "MainScreenDialogProc"},
    {0x0053D8F0, {0xA1, 0x3C, 0x2A, 0xA3, 0x00}, (void *)S4R_InitGameSetupDialog, "InitGameSetupDialog"},
    {0x00532E70, {0x6A, 0xFF, 0x68, 0x5B, 0xB6}, (void *)S4R_UpdateLobbyList, "UpdateLobbyList"},
    {0x005994E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_GetConfig, "GetConfig"},
    {0x00599320, {0x6A, 0xFF, 0x68, 0x58, 0x04}, (void *)S4R_ConfigVarBase_ctor, "ConfigVarBase ctor"},
    {0x004498C0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_ConfigVar_ctor, "config::CStaticConfigVarInt::CStaticConfigVarInt (0x4498C0)"},
    {0x004498F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_ConfigVar_DeletingDtor, "config::CStaticConfigVarInt deleting destructor (0x4498F0)"},
    {0x00449910, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_ConfigVar_dtor, "config::CStaticConfigVarInt::~CStaticConfigVarInt (0x449910)"},
    {0x004EBEC0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_LoadConfigFile, "LoadConfigFile", true},
    {0x004EBF70, {0x6A, 0xFF, 0x68, 0x69, 0x96}, (void *)S4R_LoadConfigFiles, "LoadConfigFiles"},
    {0x004EC0D0, {0x8B, 0x0D, 0x34, 0x2A, 0xA3}, (void *)S4R_CreateTextManagerFromConfig, "CreateTextManagerFromConfig", true},
    {0x004BF870, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_SaveGameSettings, "SaveGameSettings"},
    {0x004E8490, {0x6A, 0xFF, 0x68, 0x28, 0x94}, (void *)S4R_ReadSettings, "ReadSettings", true},
    {0x004E90A0, {0x6A, 0xFF, 0x68, 0x55, 0x94}, (void *)S4R_SetPlayerName, "SetPlayerName"},
    {0x004E9220, {0x6A, 0xFF, 0x68, 0x84, 0x94}, (void *)S4R_LoadAINames, "LoadAINames", true},
    /* tutorial (CStateTutorial.cpp) */
    {0x004DD060, {0x6A, 0xFF, 0x68, 0x4B, 0x8C}, (void *)game::states::menus::CStateTutorial::Create, "CStateTutorial factory"},
    {0x004DD0C0, {0x6A, 0xFF, 0x68, 0x68, 0x8C}, (void *)S4R_CStateTutorial_ctor, "CStateTutorial ctor", true},
    {0x004DD140, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateTutorial_DeletingDtor, "CStateTutorial deleting dtor"},
    {0x004DD160, {0x6A, 0xFF, 0x68, 0x88, 0x8C}, (void *)S4R_CStateTutorial_dtor, "CStateTutorial dtor", true},
    {0x004DD1B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateTutorial_HandleEvent, "CStateTutorial::HandleEvent"},
    {0x004DD6E0, {0xA0, 0x4A, 0x89, 0x7B, 0x00}, (void *)S4R_CStateTutorial_Run, "CStateTutorial::Run"},
    {0x004DD750, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateTutorial_Open, "CStateTutorial::Open"},
    /* message box (CStateMessageBox.cpp) */
    {0x004DC020, {0x6A, 0xFF, 0x68, 0xAB, 0x8A}, (void *)game::states::menus::CStateMessageBox::Create, "CStateMessageBox factory"},
    {0x004DC080, {0x6A, 0xFF, 0x68, 0xC8, 0x8A}, (void *)S4R_CStateMessageBox_ctor, "CStateMessageBox ctor", true},
    {0x004DC240, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMessageBox_DeletingDtor, "CStateMessageBox deleting dtor"},
    {0x004DC260, {0x6A, 0xFF, 0x68, 0xE8, 0x8A}, (void *)S4R_CStateMessageBox_dtor, "CStateMessageBox dtor", true},
    {0x004DC2B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMessageBox_HandleEvent, "CStateMessageBox::HandleEvent"},
    {0x004DC380, {0xA0, 0x20, 0x89, 0x7B, 0x00}, (void *)S4R_CStateMessageBox_Run, "CStateMessageBox::Run"},
    {0x004DC3F0, {0x6A, 0xFF, 0x68, 0x64, 0x8B}, (void *)S4R_CStateMessageBox_Open, "CStateMessageBox::Open", true},
    {0x004DC690, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMessageBox_CreateGui, "CStateMessageBox::CreateGui", true},
    /* victory screen (CStateVictoryScreen.cpp) */
    {0x004DD7F0, {0x6A, 0xFF, 0x68, 0xEB, 0x8C}, (void *)game::states::menus::CStateVictoryScreen::Create, "CStateVictoryScreen factory", true},
    {0x004DD850, {0x6A, 0xFF, 0x68, 0x08, 0x8D}, (void *)S4R_CStateVictoryScreen_ctor, "CStateVictoryScreen ctor", true},
    {0x004DD8E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateVictoryScreen_DeletingDtor, "CStateVictoryScreen deleting dtor"},
    {0x004DD900, {0x6A, 0xFF, 0x68, 0x28, 0x8D}, (void *)S4R_CStateVictoryScreen_dtor, "CStateVictoryScreen dtor", true},
    {0x004DD960, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CStateVictoryScreen_HandleEvent, "CStateVictoryScreen::HandleEvent"},
    {0x004DD990, {0xA0, 0x56, 0x89, 0x7B, 0x00}, (void *)S4R_CStateVictoryScreen_Run, "CStateVictoryScreen::Run"},
    {0x004DDA00, {0x6A, 0xFF, 0x68, 0x84, 0x8D}, (void *)S4R_CStateVictoryScreen_Open, "CStateVictoryScreen::Open", true},
    {0x004DDCA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateVictoryScreen_CreateGui, "CStateVictoryScreen::CreateGui", true},
    /* credits (CStateCredits.cpp) */
    {0x004C3270, {0x6A, 0xFF, 0x68, 0x9B, 0x73}, (void *)game::states::menus::CStateCredits::Create, "CStateCredits factory"},
    {0x004C32D0, {0x6A, 0xFF, 0x68, 0xB8, 0x73}, (void *)S4R_CStateCredits_ctor, "CStateCredits ctor", true},
    {0x004C3350, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateCredits_DeletingDtor, "CStateCredits deleting dtor"},
    {0x004C3370, {0x6A, 0xFF, 0x68, 0xD8, 0x73}, (void *)S4R_CStateCredits_dtor, "CStateCredits dtor", true},
    {0x004C3410, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateCredits_HandleEvent, "CStateCredits::HandleEvent"},
    {0x004C3620, {0xA0, 0x70, 0x45, 0x7B, 0x00}, (void *)S4R_CStateCredits_Run, "CStateCredits::Run"},
    {0x004C3690, {0x8B, 0x0D, 0x20, 0x2A, 0xA3}, (void *)S4R_CStateCredits_Open, "CStateCredits::Open", true},
    /* single player (CStateLocalType.cpp) */
    {0x004D4560, {0x6A, 0xFF, 0x68, 0xFB, 0x82}, (void *)game::states::campaigns::CStateLocalType::Create, "CStateLocalType factory"},
    {0x004D45C0, {0x6A, 0xFF, 0x68, 0x18, 0x83}, (void *)S4R_CStateLocalType_ctor, "CStateLocalType ctor", true},
    {0x004D4630, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLocalType_DeletingDtor, "CStateLocalType deleting dtor"},
    {0x004D4650, {0x6A, 0xFF, 0x68, 0x38, 0x83}, (void *)S4R_CStateLocalType_dtor, "CStateLocalType dtor", true},
    {0x004D46A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateLocalType_HandleEvent, "CStateLocalType::HandleEvent"},
    {0x004D4930, {0xA0, 0x52, 0x87, 0x7B, 0x00}, (void *)S4R_CStateLocalType_Run, "CStateLocalType::Run"},
    {0x004D49A0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateLocalType_Open, "CStateLocalType::Open", true},
    {0x0053CAD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_LocalTypeDialogProc, "LocalTypeDialogProc", true},
    {0x0053CA30, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InitLocalTypeDialog, "InitLocalTypeDialog", true},
    {0x004C2A10, {0x6A, 0xFF, 0x68, 0x9B, 0x72}, (void *)CStateCampaign3X3::Create, "CStateCampaign3X3 factory"},
    {0x004C2A70, {0x6A, 0xFF, 0x68, 0xB8, 0x72}, (void *)S4R_CStateCampaign3X3_ctor, "CStateCampaign3X3 ctor", true},
    {0x004C2AF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateCampaign3X3_DeletingDtor, "CStateCampaign3X3 deleting dtor"},
    {0x004C2B10, {0x6A, 0xFF, 0x68, 0xD8, 0x72}, (void *)S4R_CStateCampaign3X3_dtor, "CStateCampaign3X3 dtor", true},
    {0x004C2B60, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateCampaign3X3_HandleEvent, "CStateCampaign3X3::HandleEvent"},
    {0x004C2CE0, {0xA0, 0x58, 0x45, 0x7B, 0x00}, (void *)S4R_CStateCampaign3X3_Run, "CStateCampaign3X3::Run"},
    {0x004C2D50, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateCampaign3X3_Open, "CStateCampaign3X3::Open", true},
    {0x00533DE0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_Campaign3X3DialogProc, "Campaign3X3DialogProc", true},
    {0x00533BF0, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InitCampaign3X3Dialog, "InitCampaign3X3Dialog", true},
    {0x004E9470, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_GetCampaignProgress, "GetCampaignProgress"},
    {0x004C0EB0, {0x6A, 0xFF, 0x68, 0x5B, 0x71}, (void *)game::states::campaigns::CStateBriefing::Create, "CStateBriefing factory"},
    {0x004C1310, {0x6A, 0xFF, 0x68, 0x87, 0x71}, (void *)S4R_CStateBriefing_ctor, "CStateBriefing ctor", true},
    {0x004C15D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateBriefing_DeletingDtor, "CStateBriefing deleting dtor"},
    {0x004C15F0, {0x6A, 0xFF, 0x68, 0xA8, 0x71}, (void *)S4R_CStateBriefing_dtor, "CStateBriefing dtor", true},
    /* CStateBriefing::HandleEvent (0x4C1640) is not hooked. With its OK case rebuilt, a mayans1 save (same DLL, same
       PlaySec 5) is 397205 bytes and fails to load (invalid map exception), while the control with the hook skipped
       is 439327 bytes and loads. The cause is still open. CStateBriefing::CopyGfx35To1 (0x4D0670) is hooked. */
    {0x004C1EE0, {0xA0, 0x2A, 0x44, 0x7B, 0x00}, (void *)S4R_CStateBriefing_Run, "CStateBriefing::Run"},
    {0x004C1F70, {0x8A, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CStateBriefing_ShowPreview, "CStateBriefing::ShowPreview", true},
    {0x004C2030, {0x6A, 0xFF, 0x68, 0x64, 0x72}, (void *)S4R_CStateBriefing_Open, "CStateBriefing::Open"},
    {0x004C22D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateBriefing_CreateGui, "CStateBriefing::CreateGui", true},
    {0x004C2420, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)game::states::campaigns::CStateBriefing::SetTexts, "CStateBriefing::SetTexts", true},
    {0x004D0670, {0x6A, 0xFF, 0x68, 0x54, 0x80}, (void *)game::states::campaigns::CStateBriefing::CopyGfx35To1, "CStateBriefing::CopyGfx35To1"},
    {0x004E3AF0, {0x8B, 0x4C, 0x24, 0x04, 0xE8}, (void *)&CErrorMessages::Text, "CErrorMessages::Text (vtable slot 0; 0x4E3AF0)"},
    {0x004E3B20, {0xC7, 0x05, 0x3C, 0x8B, 0x7B}, (void *)S4R_CErrorMessages_SetVtableOnly, "CErrorMessages::SetVtableOnly (0x4E3B20)"},
    {0x004BBE20, {0xC7, 0x05, 0x98, 0x3F, 0x7B}, (void *)S4R_CTutorial_SetVtableOnly, "CTutorial::SetVtableOnly (0x4BBE20)"},
    {0x004F0660, {0xC7, 0x05, 0xF4, 0x93, 0x7B}, (void *)S4R_CMapCheck_SetVtableOnly, "CMapCheck::SetVtableOnly (0x4F0660)"},
    {0x004F5810, {0xC7, 0x05, 0xE0, 0x20, 0x7D}, (void *)S4R_CTextMsgHandler_SetVtableOnly, "game::CTextMsgHandler::SetVtableOnly (0x4F5810)"},
    {0x00514600, {0xC7, 0x05, 0x48, 0x70, 0x80}, (void *)S4R_CAIShaman_SetVtableOnly, "game::ai::darktribe::CAIShaman::SetVtableOnly (0x514600)"},
    {0x0046CDF0, {0xC7, 0x05, 0x94, 0x2B, 0x73}, (void *)S4R_CVehicleInfoMgr_SetVtableOnly, "game::info::CVehicleInfoMgr::SetVtableOnly (0x46CDF0)"},
    {0x004F0E40, {0xC7, 0x05, 0xAC, 0x19, 0x7D}, (void *)S4R_CPlayerManager_SetVtableOnly, "game::CPlayerManager::SetVtableOnly (0x4F0E40)"},
    {0x004F3070, {0xC7, 0x05, 0xA0, 0x20, 0x7D}, (void *)S4R_CRegistry_SetVtableOnly, "addons::CRegistry::SetVtableOnly (0x4F3070)"},
    {0x004B87D0, {0xC7, 0x05, 0x20, 0x59, 0x79}, (void *)S4R_CNetInputProcessor_SetVtableOnly, "CNetInputProcessor::SetVtableOnly (0x4B87D0)"},
    {0x0051F3F0, {0xC7, 0x05, 0xF0, 0x40, 0x90}, (void *)S4R_CTiling_SetVtableOnly, "game::map::CTiling::SetVtableOnly (0x51F3F0)"},
    {0x0048FB20, {0xC7, 0x05, 0x6C, 0x98, 0x77}, (void *)S4R_CDarkTribe_SetVtableOnly, "CDarkTribe::SetVtableOnly (0x48FB20)"},
    {0x004F0510, {0x8B, 0x4C, 0x24, 0x14, 0x8B}, (void *)CMapCheck::KeyHash, "CMapCheck::KeyHash (0x4F0510)"},
    {0x004F0570, {0xA1, 0x2C, 0xD5, 0x65, 0x00}, (void *)CMapCheck::Lookup, "CMapCheck::Lookup (vtable slot 1; 0x4F0570)"},
    {0x004F05D0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)CMapCheck::Match, "CMapCheck::Match (0x4F05D0)"},
    {0x004DFE10, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CCDDrive_DriveType, "CCDDrive::DriveType (0x4DFE10)"},
    {0x004DFE50, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_CCDDrive_ProbeDrive, "CCDDrive::ProbeDrive (vtable slot 0; 0x4DFE50)"},
    {0x004DFEF0, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CCDDrive_SetDriveLetter, "CCDDrive::SetDriveLetter (vtable slot 1; 0x4DFEF0)"},
    {0x004DFDC0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)CCDDrive::FileExists, "CCDDrive::FileExists (0x4DFDC0)"},
    {0x004F04E0, {0x8B, 0x44, 0x24, 0x14, 0x8B}, (void *)CMapCheck::KeyHashSlot0, "CMapCheck::KeyHash slot 0 (0x4F04E0)"},
    {0x00534570, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_BriefingDialogProc, "BriefingDialogProc", true},
    {0x00534460, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_InitBriefingDialog, "InitBriefingDialog", true},
    {0x004C3ED0, {0x6A, 0xFF, 0x68, 0x0B, 0x75}, (void *)game::states::menus::CStateEndStatistic::Create, "CStateEndStatistic factory", true},
    {0x004C3F30, {0x6A, 0xFF, 0x68, 0x31, 0x75}, (void *)S4R_CStateEndStatistic_ctor, "CStateEndStatistic ctor", true},
    {0x004C4030, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateEndStatistic_DeletingDtor, "CStateEndStatistic deleting dtor"},
    {0x004C4050, {0x6A, 0xFF, 0x68, 0x48, 0x75}, (void *)S4R_CStateEndStatistic_dtor, "CStateEndStatistic dtor", true},
    {0x004C40A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateEndStatistic_HandleEvent, "CStateEndStatistic::HandleEvent"},
    {0x004C4370, {0xA0, 0x80, 0x45, 0x7B, 0x00}, (void *)S4R_CStateEndStatistic_Run, "CStateEndStatistic::Run"},
    {0x004C43E0, {0x6A, 0xFF, 0x68, 0xD4, 0x75}, (void *)S4R_CStateEndStatistic_Open, "CStateEndStatistic::Open", true},
    {0x004C4680, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateEndStatistic_CreateGui, "CStateEndStatistic::CreateGui", true},
    {0x00541980, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_EndStatisticDialogProc, "EndStatisticDialogProc"},
    /* video state (CStateVideo.cpp) */
    {0x004DDE70, {0x6A, 0xFF, 0x68, 0xBB, 0x8D}, (void *)game::states::menus::CStateVideo::Create, "CStateVideo factory", true},
    {0x004DDED0, {0x6A, 0xFF, 0x68, 0xE3, 0x8D}, (void *)S4R_CStateVideo_ctor, "CStateVideo ctor", true},
    {0x004DE050, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateVideo_DeletingDtor, "CStateVideo deleting dtor"},
    {0x004DE070, {0x6A, 0xFF, 0x68, 0xF8, 0x8D}, (void *)S4R_CStateVideo_dtor, "CStateVideo dtor", true},
    {0x004DE0E0, {0x51, 0xA1, 0x18, 0x2A, 0xA3}, (void *)S4R_CStateVideo_Run, "CStateVideo::Run"},
    {0x004DE180, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CStateVideo_HandleEvent, "CStateVideo::HandleEvent"},
    {0x004DE1C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateVideo_PlayVideo, "CStateVideo::PlayVideo", true},
    {0x004DE2F0, {0x8A, 0x41, 0x08, 0x84, 0xC0}, (void *)S4R_CStateVideo_Stop, "CStateVideo::Stop", true},
    /* script manager and script files (CScriptManager.cpp, CStdScriptFile.cpp) */
    {0x004E0D30, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)io::S4R_FindFile, "file lookup FindFile", true},
    {0x004E14E0, {0x81, 0xEC, 0x00, 0x02, 0x00}, (void *)S4R_CheckConfigFile, "install check Config file", true},
    {0x004E1530, {0x81, 0xEC, 0x00, 0x02, 0x00}, (void *)S4R_CheckGfxFile, "install check Gfx file", true},
    {0x004E1580, {0xA1, 0x80, 0xB9, 0x5D, 0x00}, (void *)S4R_CheckConfigFiles, "install check config table"},
    {0x004E15C0, {0xA1, 0x40, 0xBA, 0x5D, 0x00}, (void *)S4R_CheckGfxFiles, "install check gfx table"},
    {0x0047F060, {0x56, 0x8B, 0xF1, 0xC7, 0x05}, (void *)game::script::S4R_LuaHolderCreate, "script Lua holder create"},
    {0x0047F0A0, {0x8B, 0x01, 0xA3, 0xE4, 0x40}, (void *)game::script::S4R_LuaHolderDestroy, "script Lua holder destroy"},
    {0x0047F0C0, {0x8B, 0x01, 0x56, 0x8B, 0x74}, (void *)game::script::S4R_RunScriptFile, "script run file", true},
    {0x0047F120, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)game::script::S4R_LoadScriptFile, "script load file", true},
    {0x0047F600, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::script::S4R_SetGlobalValue, "script set global value", true},
    {0x004E1600, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CheckInstallationScript, "install check script"},
    {0x00589290, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, (void *)io::S4R_CBlockCipher_ctor, "cipher init", true},
    {0x00589600, {0x83, 0xEC, 0x08, 0x8B, 0x51}, (void *)io::S4R_CBlockCipher_Byte, "cipher byte"},
    {0x004E98C0, {0x6A, 0xFF, 0x68, 0xA1, 0x94}, (void *)S4R_MapDecrypt, "map decrypt"},
    {0x0059E910, {0x6A, 0xFF, 0x68, 0x61, 0x05}, (void *)S4R_ArchiveDecrypt, "archive decrypt"},
    {0x0059D820, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)io::archive::S4R_CLibraryArchive_AddDir, "archive add dir", true},
    {0x0059D470, {0x51, 0x55, 0x56, 0x57, 0x8B}, (void *)io::archive::S4R_CLibraryArchive_Finish, "archive finish", true},
    {0x0059D940, {0x81, 0xEC, 0x04, 0x01, 0x00}, (void *)io::archive::S4R_CLibraryArchive_InsertFile, "archive insert file", true},
    {0x0059CF60, {0x83, 0xEC, 0x44, 0x53, 0x55}, (void *)io::archive::S4R_CLibraryArchive_Mount, "archive mount", true},
    {0x0059E010, {0x8B, 0x54, 0x24, 0x04, 0x81}, (void *)io::archive::S4R_CLibraryArchive_OpenFile, "archive open", true},
    {0x0059D780, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)io::archive::S4R_CLibraryArchive_FindDir, "archive find dir"},
    {0x0059DAE0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)io::archive::S4R_ArchiveFindFile, "archive find file"},
    {0x0059DFE0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)io::archive::S4R_CLibraryArchive_FindOpen, "archive find open"},
    {0x0059DD60, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)io::archive::S4R_CLibraryArchive_OpenLibrary, "archive open library"},
    {0x0059E180, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)io::archive::S4R_CLibraryArchive_ReadKey, "archive read", true},
    {0x0059E600, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)io::archive::S4R_CLibraryArchive_SizeKey, "archive size", true},
    {0x0059DF30, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)io::archive::S4R_CLibraryArchive_SplitName, "archive split name"},
    {0x0059E510, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)io::archive::S4R_CLibraryArchive_CloseKey, "archive close", true},
    {0x0059E580, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)io::archive::S4R_CLibraryArchive_SeekKey, "archive seek", true},
    {0x0059E6B0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)io::archive::S4R_CLibraryArchive_MapKey, "archive map", true},
    {0x0059E7F0, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)io::archive::S4R_CLibraryArchive_UnmapView, "archive unmap", true},
    {0x0059E8A0, {0x8B, 0x54, 0x24, 0x04, 0x81}, (void *)io::archive::S4R_CLibraryArchive_HasFile, "archive has file", true},
    {0x004C73D0, {0x8A, 0x81, 0xAA, 0x00, 0x00}, (void *)S4R_CStateGame_ClockRunning, "CStateGame::ClockRunning", true},
    {0x0040FC80, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)game::map::S4R_CellObjectInRange, "cell object in range", true},
    {0x004A0920, {0x56, 0x57, 0x8D, 0x71, 0x18}, (void *)game::ecosector::S4R_SectorTable_0x4a0920, "sector table 1", true},
    {0x004A0940, {0x56, 0x57, 0x8D, 0x71, 0x18}, (void *)game::ecosector::S4R_SectorTable_0x4a0940, "sector table 2", true},
    {0x004A0960, {0x56, 0x57, 0x8D, 0x71, 0x18}, (void *)game::ecosector::S4R_SectorTable_0x4a0960, "sector table 3", true},
    {0x00408100, {0x8B, 0xC1, 0x33, 0xC9, 0xC7}, (void *)io::stream::S4R_CMemStream_InitDefault, "stream init default"},
    {0x00408140, {0x8B, 0x44, 0x24, 0x08, 0xC7}, (void *)io::stream::S4R_CMemStream_InitWrap, "stream init wrap"},
    {0x00408170, {0x33, 0xC0, 0xC7, 0x41, 0x04}, (void *)io::stream::S4R_CMemStream_InitEmpty, "stream init empty"},
    {0x004081A0, {0x8A, 0x54, 0x24, 0x04, 0x56}, (void *)io::stream::S4R_CMemStream_InitOwned, "stream init owned"},
    {0x00408130, {0xC7, 0x01, 0x90, 0x1E, 0x5C}, (void *)io::stream::S4R_CMemStream_Dtor, "stream dtor"},
    {0x00408410, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)io::stream::S4R_CMemStream_AddSize, "stream add size", true},
    {0x00408420, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)io::stream::S4R_CMemStream_WriteBytes, "stream write bytes", true},
    {0x00408460, {0x83, 0x41, 0x08, 0x04, 0xC3}, (void *)io::stream::S4R_CMemStream_AddFour, "stream add four", true},
    {0x00408470, {0x8B, 0x41, 0x10, 0x89, 0x10}, (void *)io::stream::S4R_CMemStream_WriteDword, "stream write dword", true},
    {0x00408220, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)io::stream::S4R_CMemStream_Read, "stream read"},
    {0x004082C0, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)io::stream::S4R_CMemStream_ReadIndex, "stream read index"},
    {0x00408280, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)io::stream::S4R_CMemStream_ReadDword, "stream read dword"},
    {0x00408340, {0x8B, 0x4C, 0x24, 0x04, 0x56}, (void *)io::stream::S4R_CMemStream_ReadDwordExpect, "stream read dword expect"},
    {0x004083A0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)io::stream::S4R_CMemStream_WriteBytesV, "stream write bytes (virtual)"},
    {0x004083C0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)io::stream::S4R_CMemStream_WriteDwordV, "stream write dword (virtual)"},
    {0x004083D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)io::stream::S4R_CMemStream_WriteDwordV, "stream write dword (virtual 2)"},
    {0x004E13E0, {0x83, 0xEC, 0x08, 0x8D, 0x44}, (void *)S4R_CheckFileCore, "script file check core", true},
    {0x004E17D0, {0x81, 0xEC, 0x04, 0x02, 0x00}, (void *)game::script::S4R_LuaCheckFiles, "script LuaCheckFiles", true},
    {0x004E1720, {0x56, 0x57, 0x6A, 0x01, 0xE8}, (void *)game::script::S4R_LuaCheckFile, "script LuaCheckFile", true},
    {0x0047E560, {0x6A, 0xFF, 0x68, 0x9C, 0x49}, (void *)CGameScriptManager::ErrorMessage, "script _ERRORMESSAGE"},
    {0x0047E2C0, {0xA1, 0xA4, 0x92, 0x77, 0x00}, (void *)CGameScriptManager::RequestEvent, "script request_event"},
    {0x0047E350, {0xA1, 0xA4, 0x92, 0x77, 0x00}, (void *)CGameScriptManager::RequestEvents, "script request_events"},
    {0x0047E410, {0xA1, 0xA4, 0x92, 0x77, 0x00}, (void *)CGameScriptManager::UnrequestEvent, "script unrequest_event"},
    {0x0047E4A0, {0xA1, 0xA4, 0x92, 0x77, 0x00}, (void *)CGameScriptManager::UnrequestEvents, "script unrequest_events"},
    {0x0047F460, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::script::S4R_RegisterFunctionTable, "Lua RegisterFunctionTable", true},
    {0x0047F3C0, {0x8B, 0x01, 0x8B, 0x4C, 0x24}, (void *)game::script::S4R_RegisterCFunction, "Lua RegisterCFunction"},
    {0x0047F3F0, {0x8B, 0x01, 0x56, 0x57, 0xA3}, (void *)game::script::S4R_LuaSetLibraryFunction, "Lua SetLibraryFunction", true},
    {0x0047F4D0, {0x8B, 0x01, 0x56, 0x57, 0xA3}, (void *)game::script::S4R_LuaSetLibraryNumber, "Lua SetLibraryNumber", true},
    {0x0047F490, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)game::script::S4R_LuaRegisterFunctionLibrary, "Lua RegisterFunctionLibrary", true},
    {0x0047F540, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)game::script::S4R_LuaSetLibraryNumbers, "Lua SetLibraryNumbers"},
    {0x0047F580, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, (void *)game::script::S4R_LuaRegisterConstants, "Lua RegisterConstants", true},
    {0x004875F0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::script::S4R_LuaConstantLibraries, "Lua ConstantLibraries"},
    {0x00487750, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::script::S4R_LuaFunctionLibraries, "Lua FunctionLibraries"},
    {0x0047F800, {0x8B, 0x01, 0x8B, 0x4C, 0x24}, (void *)game::script::S4R_LuaEqualValues, "Lua LuaEqualValues", true},
    {0x0047F840, {0x8B, 0x01, 0x8B, 0x4C, 0x24}, (void *)game::script::S4R_LuaCheckArg, "Lua LuaCheckArg"},
    {0x00487C60, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CScriptManager_ctor, "CScriptManager ctor"},
    {0x00487CB0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CScriptManager_DeletingDtor, "CScriptManager deleting dtor"},
    {0x00487CD0, {0xC7, 0x01, 0x24, 0x67, 0x5D}, (void *)S4R_CScriptManager_dtor, "CScriptManager dtor", true},
    {0x00487CF0, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CScriptManager_FindRef, "CScriptManager::FindRef", true},
    {0x00487D50, {0x56, 0x8B, 0xF1, 0x57, 0x6A}, (void *)S4R_CScriptManager_Register, "CScriptManager::Register"},
    {0x00487B70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStdScriptFile_DeletingDtor, "CStdScriptFile deleting dtor"},
    {0x00487B90, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CStdScriptFile_dtor, "CStdScriptFile dtor"},
    {0x00487BC0, {0x8B, 0x41, 0x04, 0xC3, 0x90}, (void *)S4R_CStdScriptFile_Data, "CStdScriptFile::Data"},
    {0x00487BD0, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CStdScriptFile_Size, "CStdScriptFile::Size"},    /* Dark Tribe campaign menu (CStateCampaignDark.cpp) */
    {0x004C2DF0, {0x6A, 0xFF, 0x68, 0x1B, 0x73}, (void *)CStateCampaignDark::Create, "CStateCampaignDark factory"},
    {0x004C2E50, {0x6A, 0xFF, 0x68, 0x38, 0x73}, (void *)S4R_CStateCampaignDark_ctor, "CStateCampaignDark ctor", true},
    {0x004C2EB0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateCampaignDark_DeletingDtor, "CStateCampaignDark deleting dtor"},
    {0x004C2ED0, {0x6A, 0xFF, 0x68, 0x58, 0x73}, (void *)S4R_CStateCampaignDark_dtor, "CStateCampaignDark dtor", true},
    {0x004C2F20, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateCampaignDark_HandleEvent, "CStateCampaignDark::HandleEvent"},
    {0x004C3160, {0xA0, 0x60, 0x45, 0x7B, 0x00}, (void *)S4R_CStateCampaignDark_Run, "CStateCampaignDark::Run"},
    {0x004C31D0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateCampaignDark_Open, "CStateCampaignDark::Open", true},    /* Add-On campaigns menu (CStateAOCampaigns.cpp) */
    /* Mission CD campaigns menu (CStateMDCampaigns.cpp) */
    {0x004D9DB0, {0x6A, 0xFF, 0x68, 0x6B, 0x88}, (void *)game::states::addons::CStateMDCampaigns::Create, "CStateMDCampaigns factory"},
    {0x004D9E10, {0x6A, 0xFF, 0x68, 0x88, 0x88}, (void *)S4R_CStateMDCampaigns_ctor, "CStateMDCampaigns ctor", true},
    {0x004D9EA0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDCampaigns_DeletingDtor, "CStateMDCampaigns deleting dtor"},
    {0x004D9EC0, {0x6A, 0xFF, 0x68, 0xA8, 0x88}, (void *)S4R_CStateMDCampaigns_dtor, "CStateMDCampaigns dtor", true},
    {0x004D9F10, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDCampaigns_HandleEvent, "CStateMDCampaigns::HandleEvent"},
    {0x004DA1E0, {0xA0, 0x3E, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDCampaigns_Run, "CStateMDCampaigns::Run"},
    {0x004DA250, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDCampaigns_Open, "CStateMDCampaigns::Open", true},
    {0x005461F0, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateMDCampaigns_InitButtons, "CStateMDCampaigns::InitButtons", true},
    {0x005462B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDCampaigns::DialogProc, "CStateMDCampaigns dialog proc", true},
    /* Mission CD Roman campaign screen (CStateMDCampaignRoman.cpp): the factory, ctor, dtors, Run, HandleEvent, Open, the dialog */
    {0x004D99E0, {0x6A, 0xFF, 0x68, 0xEB, 0x87}, (void *)game::states::addons::CStateMDCampaignRoman::Create, "CStateMDCampaignRoman factory"},
    {0x004D9A40, {0x6A, 0xFF, 0x68, 0x08, 0x88}, (void *)S4R_CStateMDCampaignRoman_ctor, "CStateMDCampaignRoman ctor", true},
    {0x004D9AD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDCampaignRoman_DeletingDtor, "CStateMDCampaignRoman deleting dtor"},
    {0x004D9AF0, {0x6A, 0xFF, 0x68, 0x28, 0x88}, (void *)S4R_CStateMDCampaignRoman_dtor, "CStateMDCampaignRoman dtor", true},
    {0x004D9B40, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDCampaignRoman_HandleEvent, "CStateMDCampaignRoman::HandleEvent"},
    {0x004D9CA0, {0xA0, 0x36, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDCampaignRoman_Run, "CStateMDCampaignRoman::Run"},
    {0x004D9D10, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDCampaignRoman_Open, "CStateMDCampaignRoman::Open", true},
    {0x00545C50, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateMDCampaignRoman_InitButtons, "CStateMDCampaignRoman::InitButtons", true},
    {0x00545D90, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDCampaignRoman::DialogProc, "CStateMDCampaignRoman dialog proc", true},
    /* Random map parameters of the Single Player map settings (CStateMDRandomMapParameters.cpp, step 1): factory, dtors, Run, Open */
    {0x004DAB20, {0x6A, 0xFF, 0x68, 0xEB, 0x89}, (void *)game::states::addons::CStateMDRandomMapParameters::Create, "CStateMDRandomMapParameters factory"},
    {0x004DAB80, {0x6A, 0xFF, 0x68, 0x19, 0x8A}, (void *)S4R_CStateMDRandomMapParameters_ctor, "CStateMDRandomMapParameters ctor", true},
    {0x004DAEF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDRandomMapParameters_DeletingDtor, "CStateMDRandomMapParameters deleting dtor"},
    {0x004DAF10, {0x6A, 0xFF, 0x68, 0x38, 0x8A}, (void *)S4R_CStateMDRandomMapParameters_dtor, "CStateMDRandomMapParameters dtor", true},
    {0x004DAF60, {0x6A, 0xFF, 0x68, 0x8A, 0x8A}, (void *)S4R_CStateMDRandomMapParameters_HandleEvent, "CStateMDRandomMapParameters::HandleEvent"},
    {0x004DBC00, {0xA0, 0x59, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDRandomMapParameters_Run, "CStateMDRandomMapParameters::Run"},
    {0x004DBC70, {0xA1, 0x4C, 0x77, 0x7B, 0x00}, (void *)S4R_CStateMDRandomMapParameters_Open, "CStateMDRandomMapParameters::Open"},
    {0x004DBC90, {0x83, 0xEC, 0x18, 0x8B, 0x0D}, (void *)game::states::addons::CStateMDRandomMapParameters::DrawPreview, "CStateMDRandomMapParameters::DrawPreview"},
    {0x004DBD20, {0x81, 0xEC, 0xFC, 0x02, 0x00}, (void *)game::states::addons::CStateMDRandomMapParameters::RenderPreview, "CStateMDRandomMapParameters::RenderPreview", true},
    /* Mission CD Mayan campaign screen (CStateMDCampaignMayan.cpp) */
    {0x004D9610, {0x6A, 0xFF, 0x68, 0x6B, 0x87}, (void *)game::states::addons::CStateMDCampaignMayan::Create, "CStateMDCampaignMayan factory"},
    {0x004D9670, {0x6A, 0xFF, 0x68, 0x88, 0x87}, (void *)S4R_CStateMDCampaignMayan_ctor, "CStateMDCampaignMayan ctor", true},
    {0x004D9700, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDCampaignMayan_DeletingDtor, "CStateMDCampaignMayan deleting dtor"},
    {0x004D9720, {0x6A, 0xFF, 0x68, 0xA8, 0x87}, (void *)S4R_CStateMDCampaignMayan_dtor, "CStateMDCampaignMayan dtor", true},
    {0x004D9770, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDCampaignMayan_HandleEvent, "CStateMDCampaignMayan::HandleEvent"},
    {0x004D98D0, {0xA0, 0x32, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDCampaignMayan_Run, "CStateMDCampaignMayan::Run"},
    {0x004D9940, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDCampaignMayan_Open, "CStateMDCampaignMayan::Open", true},
    {0x005456B0, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateMDCampaignMayan_InitButtons, "CStateMDCampaignMayan::InitButtons", true},
    {0x005457F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDCampaignMayan::DialogProc, "CStateMDCampaignMayan dialog proc", true},
    /* Mission CD Viking campaign screen (CStateMDCampaignViking.cpp) */
    {0x004DA750, {0x6A, 0xFF, 0x68, 0x6B, 0x89}, (void *)game::states::addons::CStateMDCampaignViking::Create, "CStateMDCampaignViking factory"},
    {0x004DA7B0, {0x6A, 0xFF, 0x68, 0x88, 0x89}, (void *)S4R_CStateMDCampaignViking_ctor, "CStateMDCampaignViking ctor", true},
    {0x004DA840, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDCampaignViking_DeletingDtor, "CStateMDCampaignViking deleting dtor"},
    {0x004DA860, {0x6A, 0xFF, 0x68, 0xA8, 0x89}, (void *)S4R_CStateMDCampaignViking_dtor, "CStateMDCampaignViking dtor", true},
    {0x004DA8B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDCampaignViking_HandleEvent, "CStateMDCampaignViking::HandleEvent"},
    {0x004DAA10, {0xA0, 0x4C, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDCampaignViking_Run, "CStateMDCampaignViking::Run"},
    {0x004DAA80, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDCampaignViking_Open, "CStateMDCampaignViking::Open", true},
    {0x00546D70, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateMDCampaignViking_InitButtons, "CStateMDCampaignViking::InitButtons", true},
    {0x00546EB0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDCampaignViking::DialogProc, "CStateMDCampaignViking dialog proc", true},
    /* Mission CD Eco and Conflict campaigns screen (CStateMDCampaignsEcoConflict.cpp) */
    {0x004DA2F0, {0x6A, 0xFF, 0x68, 0xEB, 0x88}, (void *)game::states::addons::CStateMDCampaignsEcoConflict::Create, "CStateMDCampaignsEcoConflict factory"},
    {0x004DA350, {0x6A, 0xFF, 0x68, 0x08, 0x89}, (void *)S4R_CStateMDCampaignsEcoConflict_ctor, "CStateMDCampaignsEcoConflict ctor", true},
    {0x004DA3F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDCampaignsEcoConflict_DeletingDtor, "CStateMDCampaignsEcoConflict deleting dtor"},
    {0x004DA410, {0x6A, 0xFF, 0x68, 0x28, 0x89}, (void *)S4R_CStateMDCampaignsEcoConflict_dtor, "CStateMDCampaignsEcoConflict dtor", true},
    {0x004DA460, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDCampaignsEcoConflict_HandleEvent, "CStateMDCampaignsEcoConflict::HandleEvent"},
    {0x004DA640, {0xA0, 0x4A, 0x88, 0x7B, 0x00}, (void *)S4R_CStateMDCampaignsEcoConflict_Run, "CStateMDCampaignsEcoConflict::Run"},
    {0x004DA6B0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDCampaignsEcoConflict_Open, "CStateMDCampaignsEcoConflict::Open", true},
    {0x00546740, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateMDCampaignsEcoConflict_InitButtons, "CStateMDCampaignsEcoConflict::InitButtons", true},
    {0x005468B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDCampaignsEcoConflict::DialogProc, "CStateMDCampaignsEcoConflict dialog proc", true},
    /* Mission CD campaign briefing (CStateMDBriefing.cpp): the factory, the map formats (CRT static initializer and its atexit) */
    {0x004D7D30, {0x6A, 0xFF, 0x68, 0x9B, 0x86}, (void *)game::states::addons::CStateMDBriefing::Create, "CStateMDBriefing factory", true},
    {0x004D7D90, {0xE8, 0x0B, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDBriefing::StaticInit, "CStateMDBriefing map formats static init"},
    {0x004D7DA0, {0x51, 0x8A, 0x44, 0x24, 0x03}, (void *)game::states::addons::CStateMDBriefing::InitMapFormats, "CStateMDBriefing::InitMapFormats", true},
    {0x004D7FC0, {0x68, 0xD0, 0x7F, 0x4D, 0x00}, (void *)game::states::addons::CStateMDBriefing::RegisterDestroyMapFormats, "CStateMDBriefing::RegisterDestroyMapFormats", true},
    {0x004D7FD0, {0xA1, 0x30, 0x15, 0x5C, 0x00}, (void *)game::states::addons::CStateMDBriefing::DestroyMapFormats, "CStateMDBriefing::DestroyMapFormats", true},
    {0x00545170, {0xE8, 0x0B, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDBriefing::StaticInitScroller, "CStateMDBriefing scroller static init"},
    {0x00545180, {0x6A, 0x07, 0x68, 0x4D, 0x07}, (void *)game::states::addons::CStateMDBriefing::InitScroller, "CStateMDBriefing::InitScroller", true},
    {0x005451A0, {0x68, 0xB0, 0x51, 0x54, 0x00}, (void *)game::states::addons::CStateMDBriefing::RegisterDestroyScroller, "CStateMDBriefing::RegisterDestroyScroller", true},
    {0x005451B0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)game::states::addons::CStateMDBriefing::DestroyScroller, "CStateMDBriefing::DestroyScroller", true},
    {0x004D7FF0, {0x6A, 0xFF, 0x68, 0xB8, 0x86}, (void *)S4R_CStateMDBriefing_ctor, "CStateMDBriefing ctor", true},
    {0x004D83C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMDBriefing_DeletingDtor, "CStateMDBriefing deleting dtor"},
    {0x004D83E0, {0x6A, 0xFF, 0x68, 0xD8, 0x86}, (void *)S4R_CStateMDBriefing_dtor, "CStateMDBriefing dtor", true},
    {0x004D8430, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDBriefing_HandleEvent, "CStateMDBriefing::HandleEvent"},
    {0x004D8B90, {0xA0, 0xC4, 0x87, 0x7B, 0x00}, (void *)S4R_CStateMDBriefing_Run, "CStateMDBriefing::Run"},
    {0x004D8C00, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMDBriefing_Open, "CStateMDBriefing::Open", true},
    {0x004D8C20, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMDBriefing_CreateGui, "CStateMDBriefing::CreateGui", true},
    {0x004D8D70, {0x8B, 0x4C, 0x24, 0x04, 0x8D}, (void *)game::states::addons::CStateMDBriefing::SetTexts, "CStateMDBriefing::SetTexts", true},
    {0x005451C0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)game::states::addons::CStateMDBriefing::InitDialog, "CStateMDBriefing::InitDialog", true},
    {0x005452D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMDBriefing::DialogProc, "CStateMDBriefing::DialogProc", true},
    {0x004BF450, {0x6A, 0xFF, 0x68, 0x7B, 0x6E}, (void *)game::states::addons::CStateAOCampaigns::Create, "CStateAOCampaigns factory"},
    {0x004BF4B0, {0x6A, 0xFF, 0x68, 0x98, 0x6E}, (void *)S4R_CStateAOCampaigns_ctor, "CStateAOCampaigns ctor", true},
    {0x004BF530, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaigns_DeletingDtor, "CStateAOCampaigns deleting dtor"},
    {0x004BF550, {0x6A, 0xFF, 0x68, 0xB8, 0x6E}, (void *)S4R_CStateAOCampaigns_dtor, "CStateAOCampaigns dtor", true},
    {0x004BF5A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaigns_HandleEvent, "CStateAOCampaigns::HandleEvent"},
    {0x004BF8D0, {0xA0, 0x9C, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaigns_Run, "CStateAOCampaigns::Run"},
    {0x004BF940, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaigns_Open, "CStateAOCampaigns::Open", true},
    /* Add-On splash (CStateAOSplash.cpp) */    {0x004C06A0, {0x6A, 0xFF, 0x68, 0x8B, 0x70}, (void *)game::states::addons::CStateAOSplash::Create, "CStateAOSplash factory"},
    {0x004C0700, {0x6A, 0xFF, 0x68, 0xA8, 0x70}, (void *)S4R_CStateAOSplash_ctor, "CStateAOSplash ctor", true},
    {0x004C0780, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOSplash_DeletingDtor, "CStateAOSplash deleting dtor"},
    {0x004C07A0, {0x6A, 0xFF, 0x68, 0xC8, 0x70}, (void *)S4R_CStateAOSplash_dtor, "CStateAOSplash dtor", true},
    {0x004C0800, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CStateAOSplash_HandleEvent, "CStateAOSplash::HandleEvent"},
    {0x004C0860, {0xA0, 0xC4, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOSplash_Run, "CStateAOSplash::Run"},
    {0x004C08D0, {0x6A, 0xFF, 0x68, 0x24, 0x71}, (void *)S4R_CStateAOSplash_Open, "CStateAOSplash::Open", true},
    {0x004C0B80, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOSplash_CreateGui, "CStateAOSplash::CreateGui", true},
    /* slideshow (CStateSlideshow.cpp) */
    {0x004DC8E0, {0x6A, 0xFF, 0x68, 0x9B, 0x8B}, (void *)game::states::menus::CStateSlideshow::Create, "CStateSlideshow factory"},
    {0x004DC940, {0x6A, 0xFF, 0x68, 0xB8, 0x8B}, (void *)S4R_CStateSlideshow_ctor, "CStateSlideshow ctor", true},
    {0x004DC9C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateSlideshow_DeletingDtor, "CStateSlideshow deleting dtor"},
    {0x004DC9E0, {0x6A, 0xFF, 0x68, 0xF3, 0x8B}, (void *)S4R_CStateSlideshow_dtor, "CStateSlideshow dtor", true},
    {0x004DCCA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateSlideshow_HandleEvent, "CStateSlideshow::HandleEvent"},
    {0x004DCD70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateSlideshow_Run, "CStateSlideshow::Run"},
    /* economy statistic (CStateEcoStatistic.cpp) */
    {0x004C3780, {0x6A, 0xFF, 0x68, 0x1B, 0x74}, (void *)game::states::menus::CStateEcoStatistic::Create, "CStateEcoStatistic factory", true},
    {0x004C37E0, {0x6A, 0xFF, 0x68, 0x38, 0x74}, (void *)S4R_CStateEcoStatistic_ctor, "CStateEcoStatistic ctor", true},
    {0x004C3860, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateEcoStatistic_DeletingDtor, "CStateEcoStatistic deleting dtor"},
    {0x004C3880, {0x6A, 0xFF, 0x68, 0x58, 0x74}, (void *)S4R_CStateEcoStatistic_dtor, "CStateEcoStatistic dtor", true},
    {0x004C38D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateEcoStatistic_HandleEvent, "CStateEcoStatistic::HandleEvent"},
    {0x004C39F0, {0xA0, 0x7C, 0x45, 0x7B, 0x00}, (void *)S4R_CStateEcoStatistic_Run, "CStateEcoStatistic::Run"},
    {0x004C3A60, {0x6A, 0xFF, 0x68, 0xD4, 0x74}, (void *)S4R_CStateEcoStatistic_Open, "CStateEcoStatistic::Open", true},
    {0x004C3D00, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateEcoStatistic_CreateGui, "CStateEcoStatistic::CreateGui", true},
    /* io/CMapFile.cpp: CMapFile (the chunk file of save games) and its sub-object */
    {0x00403810, {0x6A, 0xFF, 0x68, 0xD2, 0x09}, (void *)S4R_CMapFile_ctor, "CMapFile ctor"},
    {0x00403CE0, {0x6A, 0xFF, 0x68, 0x8D, 0x0A}, (void *)S4R_CMapFile_dtor, "CMapFile dtor"},
    {0x00403F90, {0x83, 0xEC, 0x08, 0xA1, 0x58}, (void *)S4R_CMapFile_Open, "CMapFile::Open"},
    {0x00404220, {0x83, 0xEC, 0x0C, 0x55, 0x8B}, (void *)S4R_CMapFile_Close, "CMapFile::Close"},
    {0x00405020, {0x83, 0xEC, 0x20, 0x53, 0x56}, (void *)S4R_CMapFile_WriteSection, "CMapFile::WriteSection", true},
    {0x00404F80, {0x6A, 0xFF, 0x68, 0xE8, 0x0A}, (void *)S4R_CMapFile_WriteObject, "CMapFile::WriteObject", true},
    {0x00404E10, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CMapFile_Crc, "CMapFile::Crc", true},
    {0x00404AF0, {0x83, 0xEC, 0x1C, 0x53, 0x55}, (void *)S4R_CMapFile_WriteChunk, "CMapFile::WriteChunk"},
    {0x00404EA0, {0x6A, 0xFF, 0x68, 0xC8, 0x0A}, (void *)S4R_CMapFile_ReadChunk, "CMapFile::ReadChunk"},
    {0x004E3F60, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)io::S4R_FileExists, "FileExists", true},
    {0x004ED850, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)game::S4R_StateList_Erase, "StateList::Erase", true},
    {0x004BE800, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)game::S4R_StateList_Insert, "StateList::Insert"},
    {0x004BF960, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)game::S4R_StateList_PushBack, "StateList::PushBack"},
    {0x004C0230, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)game::S4R_GameState_Copy, "GameState copy"},
    {0x0059B3D0, {0x51, 0x8A, 0x0D, 0x00, 0x2D}, (void *)util::S4R_RegistryHolder_Get, "object registry"},
    {0x0057E9A0, {0xA1, 0x98, 0x25, 0xA3, 0x00}, (void *)S4R_UnloadWinsock, "Winsock unload", true},
    {0x00404BE0, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_PackedCompress, "chunk pack", true},
    {0x0059DD00, {0x8A, 0x44, 0x24, 0x14, 0x53}, (void *)S4R_PackedDecodeDriver, "packed decode driver"},
    {0x00589250, {0x8B, 0x44, 0x24, 0x14, 0x8B}, (void *)S4R_PackedDecoder_Core, "packed decode core"},
    {0x00589230, {0x68, 0x98, 0x00, 0x00, 0x00}, (void *)S4R_PackedDecoder_New, "packed decoder new"},
    {0x00589270, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_PackedDecoder_Delete, "packed decoder delete"},
    {0x0059EA20, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_RecordChecksum, "packed record checksum"},
    {0x00404C90, {0x6A, 0xFF, 0x68, 0xB1, 0x0A}, (void *)S4R_RecordEncrypt, "chunk record encrypt"},
    {0x00404DA0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_RecordChecksum, "chunk record checksum"},
    {0x005891E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_PackedBound, "packed bound"},
    {0x00406C50, {0x6A, 0xFF, 0x68, 0x20, 0x0B}, (void *)S4R_MapFileSub_Init, "MapFileSub::Init", true},
    {0x00407500, {0x6A, 0x00, 0x68, 0xD0, 0x65}, (void *)S4R_MapFileSub_Close, "MapFileSub::Close", true},
    {0x00407520, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_MapFileSub_Read, "MapFileSub::Read"},
    {0x00407560, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_MapFileSub_Write, "MapFileSub::Write", true},
    {0x00407580, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_MapFileSub_Seek, "MapFileSub::Seek"},
    /* CStateLoadGame.cpp */
    {0x004CB930, {0x6A, 0xFF, 0x68, 0x4B, 0x7B}, (void *)game::states::menus::CStateLoadType::Create, "CStateLoadType factory"},
    {0x004CB990, {0x6A, 0xFF, 0x68, 0x68, 0x7B}, (void *)S4R_CStateLoadType_ctor, "CStateLoadType ctor", true},
    {0x004CBA00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLoadType_DeletingDtor, "CStateLoadType deleting dtor"},
    {0x004CBA20, {0x6A, 0xFF, 0x68, 0x88, 0x7B}, (void *)S4R_CStateLoadType_dtor, "CStateLoadType dtor", true},
    {0x004CBA70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateLoadType_HandleEvent, "CStateLoadType::HandleEvent"},
    {0x004CBD00, {0xA0, 0xC8, 0x75, 0x7B, 0x00}, (void *)S4R_CStateLoadType_Run, "CStateLoadType::Run"},
    {0x004CBD70, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateLoadType_Open, "CStateLoadType::Open", true},
    {0x0053C680, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_LoadTypeDialogProc, "LoadTypeDialogProc", true},
    {0x0053C650, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InitLoadTypeDialog, "InitLoadTypeDialog", true},
    {0x004CAB50, {0x6A, 0xFF, 0x68, 0x3B, 0x7A}, (void *)game::states::menus::CStateLoadGame::Create, "CStateLoadGame factory"},
    {0x004CAC50, {0x6A, 0xFF, 0x68, 0x58, 0x7A}, (void *)S4R_CStateLoadGame_ctor, "CStateLoadGame ctor", true},
    {0x004CAD50, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLoadGame_DeletingDtor, "CStateLoadGame deleting dtor"},
    {0x004CAD70, {0x6A, 0xFF, 0x68, 0x78, 0x7A}, (void *)S4R_CStateLoadGame_dtor, "CStateLoadGame dtor", true},
    {0x004CADC0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateLoadGame_HandleEvent, "CStateLoadGame::HandleEvent"},
    {0x004CAFF0, {0xA0, 0xB8, 0x75, 0x7B, 0x00}, (void *)S4R_CStateLoadGame_Run, "CStateLoadGame::Run"},
    {0x004CB060, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateLoadGame_Open, "CStateLoadGame::Open", true},
    {0x0053C070, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_LoadGameDialogProc, "LoadGameDialogProc", true},
    {0x0053C040, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InitLoadGameDialog, "InitLoadGameDialog"},
    {0x0053BD70, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_UpdateSaveListRows, "UpdateSaveListRows"},
    {0x004CB080, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_BuildSaveList, "BuildSaveList"},
    {0x004CB520, {0xA1, 0xF8, 0x65, 0x7B, 0x00}, (void *)S4R_FreeSaveList, "FreeSaveList", true},
    {0x004CB560, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_SaveEntry_dtor, "SaveEntry dtor", true},
    {0x004CB600, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_ReadSaveHeader, "ReadSaveHeader", true},
    {0x004E69F0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_ReadSaveSettings, "ReadSettings (save header)"},
    {0x0055E480, {0xA0, 0x0C, 0x66, 0x7B, 0x00}, (void *)S4R_SelectSaveRow, "in-game save dialog: row chosen"},
    {0x004D5C50, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_LoadSave, "LoadSave", true},
    /* leaving a running game: Extras -> Quit -> Yes (CStateGame_Run.cpp) */
    {0x0056F1D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_ExtrasDialogProc, "ExtrasDialogProc"},
    {0x00564390, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_QuitDialogProc, "QuitDialogProc"},
    {0x00564360, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InitQuitDialog, "InitQuitDialog", true},
    {0x004C5B90, {0x6A, 0xFF, 0x68, 0xF9, 0x76}, (void *)S4R_CStateGame_OnGameEnd, "CStateGame::OnGameEnd", true},
    {0x004C54A0, {0x6A, 0xFF, 0x68, 0xE6, 0x76}, (void *)S4R_CStateGame_Run, "CStateGame::Run"},
    {0x004C75F0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CStateGame_HandleEvent, "CStateGame::HandleEvent"},
    {0x004E5030, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_GameRun_Run, "CGameRun::Run", true},
    {0x004E5D10, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_WriteSave, "WriteSave", true},
    {0x004E5C50, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_WriteSection, "save section", true},
    {0x004E5CD0, {0x8B, 0x44, 0x24, 0x18, 0x8B}, (void *)S4R_WriteObject, "save object", true},
    {0x004E7270, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_SaveCurrent, "save current part", true},
    {0x004025C0, {0x6A, 0xFF, 0x68, 0x78, 0x09}, (void *)S4R_SaveWorld, "save world part", true},
    {0x004E6E90, {0x81, 0xEC, 0x68, 0x08, 0x00}, (void *)S4R_SaveGeneral, "save general chunk", true},
    {0x00414EA0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_Animals_Save, "save animals chunk", true},
    {0x0041AD60, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_Piles_Save, "save piles chunk", true},
    {0x0046B7A0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_Vehicles_Save, "save vehicles chunk", true},
    {0x0040E120, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_DecoObjects_Save, "save deco objects chunk", true},
    {0x0046EE00, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_FlyingEntities_Save, "save flying entities chunk", true},
    {0x00454B30, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_Settlers_Save, "save settlers chunk", true},
    {0x00423F30, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_Buildings_Save, "save buildings chunks", true},
    {0x00475610, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_MapObjects_Save, "save map objects chunk", true},
    {0x004A0140, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_EcoSectors_Save, "save eco sectors chunk", true},
    {0x00407AC0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CGameChunkGeneral_Save, "general chunk save"},
    {0x00407CE0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CGameChunkGeneral_Crc, "general chunk checksum", true},
    {0x004077C0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CGameChunkGeneral_Load, "game::savegame::CGameChunkGeneral::Load (0x4077C0)"},
    {0x004E3F10, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_IExtraCD_DeletingDestructor, "addons::IExtraCD::DeletingDestructor (0x4E3F10)"},
    {0x004041E0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CS4InvalidMapException_DeletingDestructor, "CS4InvalidMapException deleting destructor (0x4041E0)"},
    {0x004E3B60, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CS4ErrorException_DeletingDestructor, "CS4ErrorException deleting destructor (0x4E3B60)"},
    {0x00573940, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGame_InitNetwork_DeletingDestructor, "CGame_InitNetwork deleting destructor (0x573940)"},
    {0x00487B50, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_IScriptFile_DeletingDestructor, "game::script::IScriptFile::DeletingDestructor (0x487B50)"},
    {0x004EC8E0, {0x56, 0x8B, 0xF1, 0xFF, 0x15}, (void *)S4R_ISoundEngine_DeletingDestructor, "engine::ISoundEngine::DeletingDestructor (0x4EC8E0)"},
    {0x00583230, {0x56, 0x8B, 0xF1, 0xFF, 0x15}, (void *)S4R_IEventEngine_DeletingDestructor, "engine::IEventEngine::DeletingDestructor (0x583230)"},
    {0x004B2730, {0x6A, 0xFF, 0x68, 0x18, 0x6B}, (void *)S4R_CLogic_DtorBody, "game::simulation::CLogic::DtorBody (0x4B2730)"},
    {0x00402FE0, {0x53, 0x8A, 0x5C, 0x24, 0x08}, (void *)S4R_CEvn_Logic_VectorDeletingDestructor, "engine::CEvn_Logic::VectorDeletingDestructor (0x402FE0)"},
    {0x00407750, {0x51, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_GeneralEntry_Load, "game::savegame::GeneralEntry::Load (0x407750)"},
    {0x00407F80, {0x8B, 0x01, 0x56, 0x8B, 0x74}, (void *)S4R_CrcByte, "crc byte", true},
    {0x00407F30, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CrcBuffer, "crc buffer", true},
    {0x00407EF0, {0x56, 0x8B, 0x31, 0x33, 0xC0}, (void *)S4R_CrcHigh16, "crc high 16", true},
    {0x004E2070, {0x81, 0xEC, 0x08, 0x01, 0x00}, (void *)S4R_DateString, "date string", true},
    {0x004E4BD0, {0x83, 0xEC, 0x14, 0x33, 0xC0}, (void *)S4R_UpdateCamera, "UpdateCamera", true},
    {0x004CAF90, {0x83, 0xEC, 0x08, 0xA1, 0x04}, (void *)S4R_CheckPlayTimeReminder, "PlayTimeReminder", true},
    {0x004F3200, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)CTextMsgHandler::GetKey, "CTextMsgHandler::GetKey"},
    {0x004F6110, {0x8B, 0x0D, 0x34, 0x2A, 0xA3}, (void *)CTextMsgHandler::Classify, "CTextMsgHandler::Classify", true},
    {0x004F6730, {0x8B, 0x44, 0x24, 0x04, 0x84}, (void *)CTextMsgHandler::LowestFlag, "CTextMsgHandler::LowestFlag", true},
    {0x004F6660, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)CTextMsgHandler::PlayerClass, "CTextMsgHandler::PlayerClass", true},
    {0x004F66D0, {0x8B, 0x0D, 0xD4, 0x20, 0x7D}, (void *)CTextMsgHandler::IsDuplicate, "CTextMsgHandler::IsDuplicate", true},
    {0x004F5850, {0x51, 0x8B, 0x0D, 0xD4, 0x20}, (void *)CTextMsgHandler::Add, "CTextMsgHandler::Add", true},
    {0x004F5A80, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)CTextMsgHandler::ShowChat, "CTextMsgHandler::ShowChat", true},
    {0x004F5B10, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)CTextMsgHandler::ShowText, "CTextMsgHandler::ShowText"},
    {0x004F5BB0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)CTextMsgHandler::ShowMessage, "CTextMsgHandler::ShowMessage"},
    {0x004F5C40, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)CTextMsgHandler::ShowMessageFmt, "CTextMsgHandler::ShowMessageFmt"},
    {0x004F5D40, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)CTextMsgHandler::ShowMessageAtFmt, "CTextMsgHandler::ShowMessageAtFmt"},
    {0x004F5E80, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)CTextMsgHandler::ShowMessageAt, "CTextMsgHandler::ShowMessageAt"},
    {0x004F5F40, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)CTextMsgHandler::ShowPlayerMessage, "CTextMsgHandler::ShowPlayerMessage", true},
    {0x004F5FE0, {0x83, 0xEC, 0x08, 0xA1, 0xD8}, (void *)CTextMsgHandler::Age, "CTextMsgHandler::Age", true},
    {0x004F60A0, {0x51, 0xA1, 0xD8, 0x20, 0x7D}, (void *)CTextMsgHandler::Clear, "CTextMsgHandler::Clear"},
    {0x004F6240, {0x8B, 0x0D, 0xD4, 0x20, 0x7D}, (void *)CTextMsgHandler::ActivateLast, "CTextMsgHandler::ActivateLast"},
    {0x004F6290, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)CTextMsgHandler::Activate, "CTextMsgHandler::Activate", true},
    {0x004F63B0, {0xA1, 0xA0, 0xDC, 0x65, 0x00}, (void *)CTextMsgHandler::SetMaxMessages, "CTextMsgHandler::SetMaxMessages"},
    {0x004F6470, {0x51, 0xA1, 0xD8, 0x20, 0x7D}, (void *)CTextMsgHandler::PurgeUnclassified, "CTextMsgHandler::PurgeUnclassified"},
    {0x004F6530, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)CTextMsgHandler::Refresh, "CTextMsgHandler::Refresh", true},
    {0x004F61C0, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)CTextMsgHandler::HandleEvent, "CTextMsgHandler::HandleEvent"},
    {0x004A1620, {0x53, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEcoSectorManager_Value, "CEcoSectorManager::Value"},
    {0x004B8B70, {0x8B, 0x81, 0x84, 0x00, 0x00}, (void *)S4R_CEcoSectorIterator_Reset, "CEcoSectorIterator::Reset"},
    {0x004B8B80, {0x8B, 0x81, 0x88, 0x00, 0x00}, (void *)S4R_CEcoSectorIterator_Next, "CEcoSectorIterator::Next"},
    {0x0049A730, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEcoSector_Push, "CEcoSector::Push"},
    {0x00497D90, {0xA1, 0xF8, 0xFF, 0x64, 0x00}, (void *)S4R_CEcoSector_ClassWord, "CEcoSector::ClassWord"},
    {0x0049A7C0, {0x8B, 0x54, 0x24, 0x04, 0x33}, (void *)S4R_CEcoSector_FirstId, "CEcoSector::FirstId"},
    {0x0049A7E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoSector_Remove, "CEcoSector::Remove"},
    {0x00497EA0, {0x6A, 0xFF, 0x68, 0x56, 0x5E}, (void *)S4R_CEcoSector_Destruct, "CEcoSector::~CEcoSector", true},
    {0x004975A0, {0x6A, 0xFF, 0x68, 0x02, 0x5E}, (void *)S4R_CEcoSector_Ctor, "CEcoSector::CEcoSector"},
    {0x004887F0, {0x83, 0xEC, 0x20, 0x89, 0x4C}, (void *)S4R_CBuildingSupplyPriority_BuildingsSuppliedWith, "CBuildingSupplyPriority::BuildingsSuppliedWith"},
    {0x004888D0, {0x83, 0xEC, 0x10, 0x8B, 0x41}, (void *)S4R_CBuildingSupplyPriority_CountBuildingsSuppliedWith, "CBuildingSupplyPriority::CountBuildingsSuppliedWith"},
    {0x00488990, {0x83, 0xEC, 0x10, 0x89, 0x4C}, (void *)S4R_CBuildingSupplyPriority_SetPriorities, "CBuildingSupplyPriority::SetPriorities"},
    {0x00488A60, {0x83, 0xEC, 0x10, 0x53, 0x8B}, (void *)S4R_CBuildingSupplyPriority_ChangePriority, "CBuildingSupplyPriority::ChangePriority"},
    {0x004881C0, {0xA1, 0xB0, 0xED, 0x64, 0x00}, (void *)S4R_CBuildingSupplyPriority_ReturnGlobal64EDB0, "CBuildingSupplyPriority::ReturnGlobal64EDB0 (slot 0; 0x4881C0; reads the global 0x64EDB0)"},
    {0x0049CC40, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEcoSector_GetSupplyPriorities, "CEcoSector::GetSupplyPriorities"},
    {0x0049CC70, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEcoSector_SetSupplyPriorities, "CEcoSector::SetSupplyPriorities"},
    {0x0049CC90, {0x0F, 0xBE, 0x44, 0x24, 0x0C}, (void *)S4R_CEcoSector_ChangeSupplyPriority, "CEcoSector::ChangeSupplyPriority"},
    {0x0049CCB0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEcoSector_GetTransportPriorities, "CEcoSector::GetTransportPriorities"},
    {0x0049CCE0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoSector_ChangeTransportPriority, "CEcoSector::ChangeTransportPriority"},
    {0x004A5A60, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGoodTransportPriority_Ctor, "CGoodTransportPriority::Construct", true},
    {0x004A5AE0, {0x8B, 0xD1, 0x57, 0xB9, 0x15}, (void *)S4R_CGoodTransportPriority_Romans, "CGoodTransportPriority::FillRomans"},
    {0x004A5C20, {0x8B, 0xD1, 0x57, 0xB9, 0x15}, (void *)S4R_CGoodTransportPriority_Vikings, "CGoodTransportPriority::FillVikings"},
    {0x004A5D70, {0x8B, 0xD1, 0x57, 0xB9, 0x15}, (void *)S4R_CGoodTransportPriority_Mayans, "CGoodTransportPriority::FillMayans"},
    {0x004A5ED0, {0x8B, 0xD1, 0x57, 0xB9, 0x15}, (void *)S4R_CGoodTransportPriority_Trojans, "CGoodTransportPriority::FillTrojans"},
    {0x004A5900, {0xA1, 0x24, 0x02, 0x65, 0x00}, (void *)S4R_CGoodTransportPriority_StampValue, "CGoodTransportPriority::StampValue"},
    {0x004A5910, {0x83, 0xEC, 0x08, 0x8B, 0x41}, (void *)S4R_CGoodTransportPriority_GoodsByPriority, "CGoodTransportPriority::GoodsByPriority"},
    {0x004A5990, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CGoodTransportPriority_ChangePriority, "CGoodTransportPriority::ChangePriority"},
    {0x004A5700, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CGoodTransportPriority_Save, "CGoodTransportPriority::Save (vtable slot 1; 0x4A5700)"},
    {0x004A57D0, {0x83, 0xEC, 0x18, 0x53, 0x56}, (void *)S4R_CGoodTransportPriority_Read, "CGoodTransportPriority::Read (the reader of Save; 0x4A57D0)"},
    {0x00499C30, {0x83, 0xEC, 0x2C, 0x53, 0x55}, (void *)S4R_CEcoSector_Save, "CEcoSector::Save"},
    {0x00472930, {0x8B, 0x49, 0x18, 0x8B, 0xC1}, (void *)S4R_ObjectBase_CellIndex, "ObjectBase::CellIndex"},
    {0x004A1190, {0x6A, 0xFF, 0x68, 0x20, 0x61}, (void *)S4R_CEcoSectorManager_Step, "CEcoSectorManager::Step"},
    {0x0049FEE0, {0x56, 0x8B, 0xF1, 0x8B, 0x8E}, (void *)S4R_CEcoSectorManager_Update, "CEcoSectorManager::Update", true},
    {0x0049FF70, {0x8B, 0x44, 0x24, 0x04, 0xC1}, (void *)S4R_CEcoSectorManager_Count, "CEcoSectorManager::Count"},
    {0x004A1600, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CEcoSectorManager_Base, "CEcoSectorManager::Base"},
    {0x0049FF10, {0xA1, 0x7C, 0x20, 0x7D, 0x00}, (void *)S4R_CEcoSectorManager_UpdateBases, "CEcoSectorManager::UpdateBases"},
    {0x004A1F60, {0x55, 0x56, 0x57, 0x8B, 0x79}, (void *)S4R_CEcoSectorManager_FindSlotOfOwner, "CEcoSectorManager::FindSlotOfOwner"},
    {0x004A1FA0, {0x8B, 0x44, 0x24, 0x08, 0x55}, (void *)S4R_CEcoSectorManager_FindSlotOfOwnerAfter, "CEcoSectorManager::FindSlotOfOwnerAfter"},
    {0x004A0080, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoSectorManager_SetSlot, "CEcoSectorManager::SetSlot"},
    {0x004A00C0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CEcoSectorManager_ClearSlot, "CEcoSectorManager::ClearSlot", true},
    {0x004A09D0, {0xC7, 0x01, 0x01, 0x00, 0x00}, (void *)S4R_CEcoSectorManager_SetFlag0, "CEcoSectorManager::SetFlag0"},
    {0x004A1F30, {0x8B, 0x41, 0x08, 0x83, 0xF8}, (void *)S4R_CEcoSectorManager_CallEachSlot, "CEcoSectorManager::CallEachSlot"},
    {0x004A0D10, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEcoSectorManager_RemoveSector, "CEcoSectorManager::RemoveSector", true},
    {0x004A09C0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoSectorManager_AddSectorWrap, "CEcoSectorManager::AddSector (forward)"},
    {0x004A0C70, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoSectorManager_RemoveSectorWrap, "CEcoSectorManager::RemoveSector (forward)"},
    {0x0049FE50, {0x51, 0x53, 0x55, 0x8B, 0xD9}, (void *)S4R_CEcoSectorManager_Reset, "CEcoSectorManager::Reset"},
    {0x0049FFA0, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CEcoSectorManager_CountTakenIn, "CEcoSectorManager::CountTakenIn"},
    {0x004A16C0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CEcoSectorManager_RemoveId, "CEcoSectorManager::RemoveId", true},
    {0x004F0BC0, {0x51, 0xA1, 0x80, 0x20, 0x7D}, (void *)S4R_UpdatePlayerColors, "UpdatePlayerColors"},
    {0x004B8D00, {0x56, 0x8B, 0xF1, 0xC7, 0x06}, (void *)S4R_CStatistic_Construct, "CStatistic::Construct"},
    {0x004B8D20, {0x8B, 0xD1, 0x57, 0xB9, 0x9A}, (void *)S4R_CStatistic_Reset, "CStatistic::Reset"},
    {0x004BA180, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CStatistic_Assign, "CStatistic::Assign", true},
    {0x004B8E30, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_Add, "CStatistic::Add", true},
    {0x004B8EA0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_Subtract, "CStatistic::Subtract", true},
    {0x0049DA10, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CEcoSector_AddStock, "CEcoSector::AddStock", true},
    {0x0041A500, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CPile_AddAmount, "CPile::AddAmount"},
    {0x0041A560, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_TakeAmount, "CPile::TakeAmount (0x41A560; thiscall; ret 4; takes items out, the reverse of AddAmount)"},
    {0x0041AAE0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CPile_CountAmount, "CPile::CountAmount"},
    {0x004A4110, {0x6A, 0xFF, 0x68, 0x99, 0x62}, (void *)S4R_CEndStatistic_Construct, "CEndStatistic::Construct"},
    {0x004A4080, {0x6A, 0xFF, 0x68, 0x5F, 0x62}, (void *)S4R_CEndStatistic_Destruct, "CEndStatistic::Destruct"},
    {0x004A41A0, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CEndStatistic_Clear, "CEndStatistic::Clear", true},
    {0x004A4290, {0xA1, 0x7C, 0x20, 0x7D, 0x00}, (void *)S4R_CEndStatistic_MarkGameEnd, "CEndStatistic::MarkGameEnd", true},
    {0x004A42A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEndStatistic_Store, "CEndStatistic::Store", true},
    {0x004A4410, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)S4R_PlayerRecordName, "PlayerRecordName"},
    {0x004A4550, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_WMove, "WString move"},
    {0x004A45A0, {0x8B, 0x81, 0x7C, 0x9A, 0x00}, (void *)S4R_CEndStatistic_MapName, "CEndStatistic::MapName"},
    {0x004A45B0, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)S4R_CEndStatistic_PlayerName, "CEndStatistic::PlayerName"},
    {0x004A4700, {0x8B, 0x81, 0x18, 0x9B, 0x00}, (void *)S4R_CEndStatistic_NumPlayers, "CEndStatistic::NumPlayers"},
    {0x004A4710, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEndStatistic_Race, "CEndStatistic::Race"},
    {0x004A4720, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEndStatistic_Color, "CEndStatistic::Color"},
    {0x004A4730, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEndStatistic_Team, "CEndStatistic::Team"},
    {0x004A4740, {0x8A, 0x81, 0x70, 0x9A, 0x00}, (void *)S4R_CEndStatistic_HasGameInfo, "CEndStatistic::HasGameInfo"},
    {0x004A4750, {0x8B, 0x81, 0x74, 0x9A, 0x00}, (void *)S4R_CEndStatistic_GameInfo, "CEndStatistic::GameInfo"},
    {0x004A4760, {0x8B, 0x81, 0x1C, 0x9B, 0x00}, (void *)S4R_CEndStatistic_GameTime, "CEndStatistic::GameTime"},
    {0x00572480, {0x6A, 0xFF, 0x68, 0xAB, 0xE1}, (void *)S4R_CScreenManager_Get, "CScreenManager::Get", true},
    {0x005724F0, {0xA1, 0x54, 0x0E, 0xA3, 0x00}, (void *)S4R_CScreenManager_Reset, "CScreenManager::Reset", true},
    {0x00572500, {0x56, 0x8B, 0x35, 0x54, 0x0E}, (void *)S4R_CScreenManager_Destroy, "CScreenManager::Destroy", true},
    {0x00572530, {0x8B, 0xC1, 0xC7, 0x00, 0xFF}, (void *)S4R_CScreenManager_Construct, "CScreenManager::Construct", true},
    {0x00572550, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CScreenManager_Show, "CScreenManager::Show", true},
    {0x005726B0, {0xA1, 0x1C, 0x2A, 0xA3, 0x00}, (void *)S4R_CScreenManager_Current, "CScreenManager::Current", true},
    {0x00572750, {0x8B, 0xD1, 0x57, 0xB9, 0xF4}, (void *)S4R_CTextScroller_Init, "CTextScroller::Init"},
    {0x005727A0, {0x8B, 0x81, 0xD4, 0x07, 0x00}, (void *)S4R_CTextScroller_Up, "CTextScroller::Up"},
    {0x005727E0, {0x8B, 0x91, 0xD0, 0x07, 0x00}, (void *)S4R_CTextScroller_Down, "CTextScroller::Down"},
    {0x00572830, {0x51, 0x8B, 0x15, 0x0C, 0x2A}, (void *)S4R_CTextScroller_WrapLine, "CTextScroller::WrapLine", true},
    {0x00572A70, {0x53, 0x8B, 0x1D, 0x00, 0x17}, (void *)S4R_CTextScroller_SkipLineEnd, "CTextScroller::SkipLineEnd", true},
    {0x00572AE0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CTextScroller_Layout, "CTextScroller::Layout", true},
    {0x00572B30, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CTextScroller_SetText, "CTextScroller::SetText"},
    {0x004CA8C0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CStateGame_UpdateView, "CStateGame::UpdateView"},
    {0x004CAA30, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_CStateGame_CenterOn, "CStateGame::CenterOn"},
    {0x004CA6C0, {0x6A, 0xFF, 0x68, 0xF9, 0x79}, (void *)S4R_CStateGame_ZoomUp, "CStateGame::ZoomUp"},
    {0x004CA7C0, {0x6A, 0xFF, 0x68, 0x19, 0x7A}, (void *)S4R_CStateGame_ZoomDown, "CStateGame::ZoomDown"},
    {0x004CA9B0, {0x8B, 0x81, 0xB4, 0x00, 0x00}, (void *)S4R_CStateGame_BorderScroll, "CStateGame::BorderScroll", true},
    {0x004CA9F0, {0x56, 0x8B, 0xF1, 0xC7, 0x86}, (void *)S4R_CStateGame_ResetViewRect, "CStateGame::ResetViewRect"},
    {0x004C6530, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CStateGame_TogglePause, "CStateGame::TogglePause"},
    {0x004C7520, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CStateGame_TicksAllowed, "CStateGame::TicksAllowed"},
    {0x004C65C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateGame_SendOrder, "CStateGame::SendOrder"},
    {0x004C6690, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStateGame_ScreenToMinimap, "CStateGame::ScreenToMinimap"},
    {0x005839F0, {0x8B, 0x51, 0x3C, 0x33, 0xC0}, (void *)S4R_CGameType_IsType4, "CGameType::IsType4"},
    {0x00583A00, {0x8B, 0x51, 0x3C, 0x33, 0xC0}, (void *)S4R_CGameType_IsType3, "CGameType::IsType3"},
    {0x00583A10, {0x8A, 0x41, 0x67, 0xC3, 0x90}, (void *)S4R_CGameType_Flag67, "CGameType::Flag67"},
    {0x0041EDD0, {0x8B, 0x11, 0x33, 0xC0, 0x85}, (void *)S4R_CTraceRing_Next, "util::CTraceRing::Next (0x41EDD0)"},
    {0x00507EE0, {0x56, 0x8B, 0xF1, 0x8B, 0x4E}, (void *)S4R_CAITaskForceMember_Release, "taskforce::CAITaskForceMember::Release (0x507EE0)", true},
    {0x004F0710, {0x8B, 0x01, 0x85, 0xC0, 0x7C}, (void *)S4R_CTraceRing_Stop, "CTraceRing::Stop"},
    {0x004F0720, {0x81, 0xEC, 0x14, 0x04, 0x00}, (void *)S4R_CTraceRing_Dump, "CTraceRing::Dump"},
    {0x004F6950, {0xC7, 0x01, 0xE0, 0x4F, 0x5F}, (void *)S4R_CTrace_BaseDestructor, "CTrace::BaseDestructor (0x4F6950)"},
    {0x004F6900, {0x8B, 0xC1, 0xC7, 0x00, 0xE0}, (void *)S4R_CTrace_Init, "CTrace::Init (0x4F6900)"},
    {0x004F6910, {0xA1, 0xE4, 0x27, 0x7D, 0x00}, (void *)S4R_CTrace_Register, "CTrace::Register (0x4F6910)"},
    {0x004F6960, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_CTrace_CopyValueFrom, "CTrace::CopyValueFrom (0x4F6960)"},
    {0x00464EE0, {0xA1, 0xB8, 0xC2, 0x62, 0x00}, (void *)S4R_CFerryShip_TypeId, "game::simulation::CFerryShip::TypeId (slot 0, 0x464EE0)"},
    {0x00464F10, {0x51, 0x56, 0x8B, 0xF1, 0xC7}, (void *)S4R_CFerryShip_BaseDestructor, "game::simulation::CFerryShip::BaseDestructor (0x464F10)"},
    {0x00464EF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CFerryShip_DeletingDestructor, "game::simulation::CFerryShip::DeletingDestructor (0x464EF0)"},
    {0x004667B0, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CFerryShip_MarkEntry, "game::simulation::CFerryShip::MarkEntry (slot 32, 0x4667B0)"},
    {0x004F0B70, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ApplyClassMask, "ApplyClassMask", true},
    {0x00476CF0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_Stub_00476CF0, "Stub 0x476CF0"},
    {0x00426020, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuildingLists_FirstObject, "CBuildingLists::FirstObject"},
    {0x00423EA0, {0x8B, 0xD1, 0x57, 0xB9, 0xEB}, (void *)S4R_CBuildingLists_Clear, "CBuildingLists::Clear (0x423EA0; thiscall; ret 0)"},
    {0x004261D0, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_CBuildingLists_CountOf, "CBuildingLists::CountOf (0x4261D0)"},
    {0x00508AD0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CBuildingLists_CountFor, "CBuildingLists::CountFor (0x508AD0)"},
    {0x00508AF0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CBuildingLists_FirstFor, "CBuildingLists::FirstFor (0x508AF0)"},
    {0x005096A0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIMain_AddToPlayerCounter, "CAIMain::AddToPlayerCounter (0x5096A0)"},
    {0x00508FA0, {0x8B, 0x4C, 0x24, 0x04, 0x81}, (void *)S4R_AILog, "AILog (0x508FA0)"},
    {0x005096C0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIMain_SubtractFromPlayerCounter, "CAIMain::SubtractFromPlayerCounter (0x5096C0)"},
    {0x0050E9A0, {0x83, 0xEC, 0x08, 0x8B, 0x4C}, (void *)S4R_CAIMain_TransferCellWeight, "CAIMain::TransferCellWeight (0x50E9A0)"},
    {0x0050E900, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAIMain_UpdateCellNeighbourhood, "CAIMain::UpdateCellNeighbourhood (0x50E900)"},
    {0x0050E980, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIMain_UpdateAroundPosition, "CAIMain::UpdateAroundPosition (0x50E980)"},
    {0x0050E280, {0x53, 0x56, 0x57, 0xB9, 0x10}, (void *)S4R_CAIResourceMap_Init, "CAIResourceMap::Init (0x50E280)"},
    {0x0050E880, {0xC7, 0x05, 0xC0, 0x5E, 0x80}, (void *)S4R_CAIResourceMap_Stop, "CAIResourceMap::Stop (0x50E880)"},
    {0x0050DFD0, {0x57, 0xB9, 0x10, 0x00, 0x00}, (void *)S4R_CAIResourceMap_SetupConstants, "CAIResourceMap::SetupConstants (0x50DFD0)"},
    {0x00428BE0, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CBuildingLists_HasManakopterHallWithin, "CBuildingLists::HasManakopterHallWithin (0x428BE0)"},
    {0x004BA860, {0xA0, 0xC4, 0xF3, 0x79, 0x00}, (void *)S4R_CStatistic_CopyStartValues, "CStatistic::CopyStartValues"},
    {0x004C66F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateGame_FillOptions, "CStateGame::FillOptions"},
    {0x004C6CE0, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CStateGame_ApplyOptions, "CStateGame::ApplyOptions"},
    {0x004C7230, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateGame_ApplySoundOptions, "CStateGame::ApplySoundOptions"},
    {0x004C70D0, {0x6A, 0xFF, 0x68, 0xFB, 0x77}, (void *)S4R_CStateGame_CheatCommand, "CStateGame::CheatCommand"},
    {0x0051AD90, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CFogging_Reset, "map::CFogging::Reset"},
    {0x0051AD30, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CFogging_AttachGrid, "map::CFogging::AttachGrid"},
    {0x0051AB30, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)S4R_CFogging_RefreshRows, "map::CFogging::RefreshRows", true},
    {0x0051B130, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CFogging_SwitchMode, "map::CFogging::SwitchMode"},
    {0x0051A470, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CFogging_SweepSectors, "map::CFogging::SweepSectors", true},
    {0x0051A4C0, {0x83, 0xEC, 0x14, 0xA1, 0xA8}, (void *)S4R_CFogging_ScanSector, "map::CFogging::ScanSector", true},
    {0x0051A7A0, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CFogging_ClearSecondaryRows, "map::CFogging::ClearSecondaryRows", true},
    {0x0051B750, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CFogging_ReadState, "map::CFogging::ReadState"},
    {0x0051B8D0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CFogging_WriteState, "map::CFogging::WriteState"},
    {0x0051A2A0, {0x51, 0x8A, 0x44, 0x24, 0x03}, (void *)S4R_CFogging_ctor, "map::CFogging::Construct"},
    {0x0051A6A0, {0x56, 0x8B, 0x35, 0xA8, 0x29}, (void *)S4R_CFogging_SliceRows, "map::CFogging::SliceRows", true},
    {0x0051A250, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CFogging_Destruct, "map::CFogging::Destruct"},
    {0x0051B630, {0x8B, 0x54, 0x24, 0x04, 0xA1}, (void *)S4R_CFogging_IsCellVisible, "map::CFogging::IsCellVisible"},
    {0x0051A650, {0x8A, 0x44, 0x24, 0x04, 0x55}, (void *)S4R_CFogging_FillLevels, "map::CFogging::FillLevels"},
    {0x0051A310, {0x8B, 0x41, 0x0C, 0x8B, 0x4C}, (void *)S4R_CFogging_CellLevelsPrimary, "map::CFogging::CellLevelsPrimary"},
    {0x0051A320, {0x8B, 0x41, 0x0C, 0x8B, 0x4C}, (void *)S4R_CFogging_CellLevelsSecondary, "map::CFogging::CellLevelsSecondary"},
    {0x0051A340, {0x8B, 0x41, 0x08, 0x8B, 0x4C}, (void *)S4R_CFogging_GridPrimary, "map::CFogging::GridPrimary"},
    {0x0051A360, {0x8B, 0x41, 0x08, 0x8B, 0x4C}, (void *)S4R_CFogging_GridSecondary, "map::CFogging::GridSecondary"},
    {0x0051A380, {0x8B, 0x41, 0x28, 0x85, 0xC0}, (void *)S4R_CFogging_HeapBlock28Ready, "map::CFogging::HeapBlock28Ready"},
    {0x0051A3A0, {0x8B, 0x41, 0x28, 0x85, 0xC0}, (void *)S4R_CFogging_StoreHeapBlock28Key, "map::CFogging::StoreHeapBlock28Key"},
    {0x0051A3F0, {0x8A, 0x44, 0x24, 0x04, 0x8A}, (void *)S4R_CFogging_SetFlag4D, "map::CFogging::SetFlag4D"},
    {0x0051A410, {0x8A, 0x51, 0x4D, 0x32, 0xC0}, (void *)S4R_CFogging_CommitFlag4D, "map::CFogging::CommitFlag4D"},
    {0x0051A430, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_CFogging_SetByte34, "map::CFogging::SetByte34"},
    {0x0051A450, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CFogging_SectorRowsDone, "map::CFogging::SectorRowsDone"},
    {0x0051B6C0, {0x83, 0xEC, 0x14, 0x8B, 0xC1}, (void *)S4R_CFogging_AddRevealRecord, "map::CFogging::AddRevealRecord"},
    {0x0051A6E0, {0x83, 0xEC, 0x0C, 0xA1, 0xA8}, (void *)S4R_CFogging_Spread, "map::CFogging::Spread", true},
    {0x0051B4C0, {0x83, 0xEC, 0x14, 0x53, 0x8B}, (void *)S4R_CFogging_Stamp, "map::CFogging::Stamp"},
    {0x0051A7D0, {0x83, 0xEC, 0x0C, 0x8B, 0x54}, (void *)S4R_CFogging_SightRing, "map::CFogging::SightRing", true},
    {0x0051A920, {0x51, 0x8B, 0x54, 0x24, 0x08}, (void *)S4R_CFogging_ObjectSightPass, "map::CFogging::ObjectSightPass", true},
    {0x0051ADE0, {0x83, 0xEC, 0x2C, 0x53, 0x55}, (void *)S4R_CFogging_ClearSectorLevels, "map::CFogging::ClearSectorLevels", true},
    {0x0051A760, {0x8B, 0x15, 0xA8, 0x29, 0x68}, (void *)S4R_CFogging_CopyLevelRows, "map::CFogging::CopyLevelRows", true},
    {0x0051ACD0, {0x55, 0x8B, 0xE9, 0x8B, 0x0D}, (void *)S4R_CFogging_CopyLevelsToGrid, "map::CFogging::CopyLevelsToGrid", true},
    {0x0051B080, {0x53, 0x56, 0x57, 0x8B, 0x3D}, (void *)S4R_CFogging_Update, "map::CFogging::Update"},
    {0x0057D720, {0x57, 0x8B, 0xF9, 0x8B, 0x47}, (void *)S4R_CMessageStack_Clear, "CMessageStack::Clear"},
    {0x0057E440, {0x53, 0x8B, 0xD9, 0x57, 0x33}, (void *)S4R_CMessageStacks_ResetPlayer, "CMessageStacks::ResetPlayer", true},
    {0x0057E410, {0x56, 0x8B, 0xF1, 0x33, 0xD2}, (void *)S4R_CMessageStacks_SetPlayerFlag, "CMessageStacks::SetPlayerFlag"},
    {0x00572D80, {0x8B, 0x49, 0x08, 0x8B, 0x54}, (void *)S4R_CClient_MatchesAddress, "CClient::MatchesAddress"},
    {0x005732F0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CClientList_Remove, "CClientList::Remove"},
    {0x00579AB0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGameHost_DropPlayer, "CGameHost::DropPlayer"},
    {0x0057A0E0, {0x6A, 0xFF, 0x68, 0x3C, 0xE7}, (void *)S4R_CGameHost_SendAsyncMessage, "CGameHost::SendAsyncMessage", true},
    {0x0057A2D0, {0x8B, 0x41, 0x14, 0x8B, 0x80}, (void *)S4R_CGameHost_Tick2, "CGameHost::Tick2"},
    {0x0057A2E0, {0x8B, 0x41, 0x14, 0x8B, 0x80}, (void *)S4R_CGameHost_Tick, "CGameHost::Tick"},
    {0x0057B360, {0x8B, 0x89, 0xC4, 0x00, 0x00}, (void *)S4R_CGameHost_IsLocalAddress, "CGameHost::IsLocalAddress"},
    {0x0057BC80, {0xA1, 0xC0, 0x65, 0x7B, 0x00}, (void *)S4R_CGameHost_SendGameResult, "CGameHost::SendGameResult"},
    {0x005746C0, {0x51, 0x8B, 0x89, 0xC4, 0x00}, (void *)S4R_CGameHost_AddressText, "CGameHost::AddressText", true},
    {0x004CA690, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)S4R_CNetGame_AddressText, "CNetGame::AddressText"},
    {0x0057CA90, {0x6A, 0xFF, 0x68, 0xF8, 0xE8}, (void *)S4R_CNetGame_SendTo, "CNetGame::SendTo"},
    {0x0044DE10, {0x8B, 0x0D, 0xC4, 0x9B, 0x62}, (void *)S4R_CHJBMgr_Enabled, "CHJBMgr::Enabled"},
    {0x0044DE60, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CHJBMgr_IsCommand, "CHJBMgr::IsCommand"},
    {0x0044DE90, {0x6A, 0xFF, 0x68, 0xA9, 0x34}, (void *)S4R_CHJBMgr_IsSecretName, "CHJBMgr::IsSecretName"},
    {0x0044DF70, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CHJBMgr_Ask, "CHJBMgr::Ask"},
    {0x0044DFD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHJBMgr_Answer, "CHJBMgr::Answer"},
    {0x0044E0B0, {0x33, 0xC0, 0xC7, 0x05, 0xC8}, (void *)S4R_CHJBMgr_Reset, "CHJBMgr::Reset"},
    {0x0044E100, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CHJBMgr_Validate, "CHJBMgr::Validate"},
    {0x0044E130, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CHJBMgr_Activate, "CHJBMgr::Activate", true},
    {0x0044E160, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CHJBMgr_CheckDataFile, "CHJBMgr::CheckDataFile", true},
    {0x0044E0D0, {0x8B, 0xC1, 0x33, 0xC9, 0xC7}, (void *)S4R_CHJBMgr_Construct, "CHJBMgr::Construct"},
    {0x0047DDF0, {0x8B, 0x44, 0x24, 0x04, 0x55}, (void *)S4R_CGameScriptManager_FireEvent0, "CGameScriptManager::FireEvent0"},
    {0x0047DE90, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, (void *)S4R_CGameScriptManager_FireEvent1, "CGameScriptManager::FireEvent1"},
    {0x0047DF60, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, (void *)S4R_CGameScriptManager_FireEvent2, "CGameScriptManager::FireEvent2"},
    {0x0047E050, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, (void *)S4R_CGameScriptManager_FireEvent3, "CGameScriptManager::FireEvent3"},
    {0x0047E160, {0x55, 0x8B, 0xEC, 0x83, 0xE4}, (void *)S4R_CGameScriptManager_FireEvent4, "CGameScriptManager::FireEvent4"},
    {0x0047DCD0, {0xDB, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CGameScriptManager_SetGlobalNumber, "CGameScriptManager::SetGlobalNumber"},
    {0x0047DD10, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CGameScriptManager_Update, "CGameScriptManager::Update", true},
    {0x0047D740, {0x53, 0x8B, 0xD9, 0x55, 0x56}, (void *)S4R_CGameScriptManager_ctor, "CGameScriptManager ctor"},
    {0x0047DB40, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CGameScriptManager_Start, "CGameScriptManager Start"},
    {0x0047D7B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGameScriptManager_DeletingDtor, "CGameScriptManager deleting dtor"},
    {0x0047DB10, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CGameScriptManager_Load, "CGameScriptManager Load", true},
    {0x0047EC40, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CGameScriptManager_LoadScript, "CGameScriptManager LoadScript"},
    {0x0047DB80, {0x6A, 0xFF, 0x68, 0x7B, 0x49}, (void *)S4R_CGameScriptManager_StartResources, "CGameScriptManager StartResources"},
    {0x0047EB70, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CGameScriptManager_LoadChunk, "CGameScriptManager LoadChunk"},
    {0x0047EBE0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CGameScriptManager_SaveChunk, "CGameScriptManager SaveChunk"},
    {0x0047D5E0, {0x55, 0x56, 0x8B, 0x31, 0x83}, (void *)S4R_SScriptHandlers_Find, "script handler list Find", true},
    {0x0047D620, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SScriptHandlers_Add, "script handler list Add"},
    {0x0047D690, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_SScriptHandlers_Remove, "script handler list Remove"},
    {0x004BA120, {0x56, 0x8B, 0xF1, 0xE8, 0x88}, (void *)S4R_Statistic_Update, "CStatistic::Update"},
    {0x004BA0B0, {0x53, 0x8B, 0x1D, 0x7C, 0x20}, (void *)S4R_Statistic_UpdateLand, "CStatistic::UpdateLand"},
    {0x004BA070, {0x53, 0x8B, 0x1D, 0x7C, 0x20}, (void *)S4R_Statistic_UpdateValues, "CStatistic::UpdateValues", true},
    {0x004B72F0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_StatValueA, "stat value A"},
    {0x004B74D0, {0x8B, 0x4C, 0x24, 0x04, 0x56}, (void *)S4R_StatValueB, "stat value B"},
    {0x004B9CE0, {0x83, 0xEC, 0x34, 0x56, 0x8B}, (void *)S4R_PlayerStat_Update, "CStatistic::PlayerStat"},
    {0x004BA040, {0x53, 0x8B, 0x1D, 0x7C, 0x20}, (void *)S4R_Statistic_UpdatePlayers, "CStatistic::UpdatePlayers"},
    {0x004B9BD0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CStatistic_SetFightingStrength, "CStatistic::SetFightingStrength"},
    {0x004840A0, {0x51, 0xA1, 0xA0, 0x92, 0x77}, (void *)game::script::S4R_LuaGetOffenceFightingStrength, "Lua GetOffenceFightingStrength"},
    {0x00484960, {0xA1, 0xA0, 0x92, 0x77, 0x00}, (void *)game::script::S4R_LuaSetFightingStrength, "Lua SetFightingStrength"},
    {0x004B2860, {0xA1, 0x80, 0x20, 0x7D, 0x00}, (void *)S4R_CLogic_Update, "CLogic::Update", true},
    {0x004B2DE0, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CLogic_SpreadLevels, "CLogic::SpreadLevels", true},
    {0x004B2A20, {0x8B, 0x0D, 0x04, 0x2A, 0xA3}, (void *)S4R_CLogic_UpdateCursor, "CLogic::UpdateCursor", true},
    {0x004B2D00, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CLogic_UpdateAmbientSound, "CLogic::UpdateAmbientSound", true},
    {0x004B2980, {0x8B, 0x4C, 0x24, 0x08, 0x85}, (void *)S4R_NeighbourX, "NeighbourX", true},
    {0x004B29B0, {0x8B, 0x4C, 0x24, 0x08, 0x83}, (void *)S4R_NeighbourY, "NeighbourY", true},
    {0x004B29E0, {0x51, 0xA1, 0xC0, 0x26, 0xA3}, (void *)S4R_RandomDirection, "RandomDirection", true},
    /* sound (CSoundManager.cpp) */
    {0x004EC7B0, {0x6A, 0xFF, 0x68, 0xDB, 0x96}, (void *)S4R_InitSoundEngine, "InitSoundEngine", true},
    {0x004ECB50, {0x6A, 0xFF, 0x68, 0x1B, 0x97}, (void *)S4R_InitSoundManager, "InitSoundManager", true},
    {0x004F3380, {0x83, 0xEC, 0x08, 0x8B, 0xC1}, (void *)S4R_CSoundManager_ctor, "CSoundManager ctor", true},
    {0x004F3410, {0x6A, 0xFF, 0x68, 0xA7, 0x9B}, (void *)S4R_CSoundManager_dtor, "CSoundManager dtor", true},
    {0x004F4690, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CSoundManager_OpenSoundFiles, "CSoundManager::OpenSoundFiles", true},
    {0x004F35B0, {0x8B, 0x41, 0x18, 0x0F, 0xAF}, (void *)S4R_CSoundManager_CalcVolume, "CSoundManager::CalcVolume"},
    {0x004F4B20, {0x53, 0x8B, 0xD9, 0x8B, 0x0D}, (void *)S4R_CSoundManager_CalcPosition, "CSoundManager::CalcPosition", true},
    {0x004F3680, {0x55, 0x8B, 0xEC, 0x53, 0x8B}, (void *)S4R_CSoundManager_PlaySoundFX, "CSoundManager::PlaySoundFX"},
    {0x004F35F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CSoundManager_PlaySoundFXAt, "CSoundManager::PlaySoundFXAt"},
    {0x004F3640, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CSoundManager_PlayGuiSound, "CSoundManager::PlayGuiSound"},
    {0x005723D0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_GuiSound, "GuiSound"},
    {0x004F37A0, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_PlaySpeech, "CSoundManager::PlaySpeech"},
    {0x004F37D0, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_SetMusicVolume, "CSoundManager::SetMusicVolume", true},
    {0x004F3840, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_SetSoundVolume, "CSoundManager::SetSoundVolume", true},
    {0x004F43D0, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_PlayMusic, "CSoundManager::PlayMusic", true},
    {0x004F38B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CSoundManager_PlayMusicDir, "CSoundManager::PlayMusicDir", true},
    {0x004F4450, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_StopMusic, "CSoundManager::StopMusic"},
    {0x004F4470, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_StopSounds, "CSoundManager::StopSounds"},
    {0x004F44D0, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_StopSample, "CSoundManager::StopSample"},
    {0x004F4B00, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_IsRunning, "CSoundManager::IsRunning"},
    {0x004F44F0, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_ChangePlaylist, "CSoundManager::ChangePlaylist", true},
    {0x004F4C60, {0x83, 0xEC, 0x18, 0xA1, 0x14}, (void *)S4R_CSoundManager_Update, "CSoundManager::Update", true},
    {0x004F38D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSoundManager_LoadDirPlaylist, "CSoundManager::LoadDirPlaylist", true},
    {0x004F3C10, {0xA1, 0x14, 0x2A, 0xA3, 0x00}, (void *)S4R_CSoundManager_LoadPlaylists, "CSoundManager::LoadPlaylists", true},
    {0x004F3C80, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CSoundManager_LoadRacePlaylists, "CSoundManager::LoadRacePlaylists", true},
    /* CGameStateHandler_Render.cpp */
    {0x004EC130, {0x6A, 0xFF, 0x68, 0x8B, 0x96}, (void *)S4R_InitGfxEngine, "InitGfxEngine", true},
    {0x004EC270, {0x6A, 0xFF, 0x68, 0xBB, 0x96}, (void *)S4R_SetupRenderConfig, "SetupRenderConfig", true},
    {0x004ED2B0, {0xA1, 0xAC, 0x26, 0xA3, 0x00}, (void *)S4R_SetWindowStyles, "SetWindowStyles", true},
    {0x004EC900, {0x6A, 0xFF, 0x68, 0xFB, 0x96}, (void *)S4R_InitGfxManager, "InitGfxManager", true},
    /* CGfxManager.cpp: CGfxManager */
{0x00583AA0, {0x6A, 0xFF, 0x68, 0x16, 0xED}, (void *)S4R_CGfxManager_ctor, "CGfxManager ctor", true},
    {0x00583C30, {0x6A, 0xFF, 0x68, 0x46, 0xED}, (void *)S4R_CGfxManager_dtor, "CGfxManager dtor", true},
    {0x00583D80, {0x56, 0x6A, 0x3A, 0x6A, 0x01}, (void *)S4R_CGfxManager_Init, "CGfxManager::Init", true},
    {0x00583F30, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_CGfxManager_SetAltLandscape, "CGfxManager::SetAltLandscape"},
    {0x00583F40, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CGfxManager_EnableGfxFile, "CGfxManager::EnableGfxFile"},
    {0x005840F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_LoadGfx, "CGfxManager::LoadGfx"},
    {0x00584990, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_LoadGil, "CGfxManager::LoadGil"},
    {0x00584C90, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_LoadDil, "CGfxManager::LoadDil"},
    {0x00584F80, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_LoadJil, "CGfxManager::LoadJil"},
    {0x00585270, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_LoadSil, "CGfxManager::LoadSil"},
    {0x00585530, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CGfxManager_LoadPalette, "CGfxManager::LoadPalette"},
    {0x00585980, {0x6A, 0xFF, 0x68, 0xFF, 0xEF}, (void *)S4R_CGfxManager_LoadPaletteIndex, "CGfxManager::LoadPaletteIndex"},
    {0x00585C80, {0x83, 0xEC, 0x08, 0x56, 0x57}, (void *)S4R_CGfxManager_DisableGfxFile, "CGfxManager::DisableGfxFile", true},
    {0x00587EA0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CGfxManager_DisableGfxFile, "CGfxManager::DisableGfxFile2"},
    {0x00585E30, {0x8B, 0x81, 0x90, 0x0C, 0x00}, (void *)S4R_GfxGetGuiImage, "GfxGetGuiImage"},
    {0x00585E80, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_GfxGetGuiImage2, "GfxGetGuiImage2"},
    {0x00585EB0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_GfxGetSettlerImage, "GfxGetSettlerImage"},
    {0x00585F20, {0x8B, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_GfxGetSettlerImage2, "GfxGetSettlerImage2"},
    {0x00585FA0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_GfxSettlerFrames, "GfxSettlerFrames"},
    {0x00585FC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_GfxSettlerFirstJob, "GfxSettlerFirstJob"},
    {0x00586030, {0x8B, 0x81, 0x64, 0x07, 0x00}, (void *)S4R_GfxSeqJob5, "GfxSeqJob5"},
    {0x00586070, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_GfxSeqJob30, "GfxSeqJob30"},
    {0x00586090, {0x8D, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_GfxBuildingJobFirst, "GfxBuildingJobFirst"},
    {0x005860C0, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_GfxObjectFrames, "GfxObjectFrames"},
    {0x005860E0, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_GfxFrames3, "GfxFrames3", true},
    {0x00586100, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_GfxFrames30, "GfxFrames30"},
    {0x00586120, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_GfxAnimalFrames, "GfxAnimalFrames"},
    {0x00586140, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_GfxBuildingFrames, "GfxBuildingFrames"},
    {0x00586160, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CGfxManager_GetJobFrameCount, "CGfxManager::GetJobFrameCount"},
    {0x00586370, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_GfxGetBuildingImage, "GfxGetBuildingImage"},
    {0x005864E0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_GfxGetObjectImage, "GfxGetObjectImage"},
    {0x00586540, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_GfxGetObjectImage3, "GfxGetObjectImage3"},
    {0x005865A0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_GfxGetObjectImage3b, "GfxGetObjectImage3b"},
    {0x00586600, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_GfxGetImage30, "GfxGetImage30"},
    {0x005866B0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_GfxGetAnimalImage, "GfxGetAnimalImage"},
    {0x00586730, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_GfxGetIconImage, "GfxGetIconImage"},
    {0x00586770, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_GfxGetResourceImage, "GfxGetResourceImage"},
    {0x00586810, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_GfxResourceFrames, "GfxResourceFrames"},
    {0x00586860, {0x8B, 0x54, 0x24, 0x08, 0x81}, (void *)S4R_GfxGetImageRect, "GfxGetImageRect"},
    {0x005869E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGfxManager_ShowError, "CGfxManager::ShowError", true},
    {0x00586B10, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CGfxManager_LoadFile, "CGfxManager::LoadFile"},
    {0x00586EB0, {0x6A, 0xFF, 0x68, 0x99, 0xF0}, (void *)S4R_GfxConcat, "GfxConcat", true},
    {0x00586FA0, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CGfxManager_MapFile, "CGfxManager::MapFile"},
    {0x005873B0, {0x53, 0x55, 0x8B, 0x2D, 0x84}, (void *)S4R_CGfxManager_PutAccessoryIcons, "CGfxManager::PutAccessoryIcons", true},
    {0x00587400, {0x81, 0xEC, 0xD4, 0x02, 0x00}, (void *)S4R_CGfxManager_PutLandscapeObjects, "CGfxManager::PutLandscapeObjects", true},
    {0x00587BE0, {0x55, 0x8B, 0xEC, 0xA1, 0x1C}, (void *)S4R_GfxReload, "GfxReload", true},
    {0x00587D60, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CGfxManager_GetJobRange, "CGfxManager::GetJobRange", true},
    /* CGameSettings.cpp: CGameSettings (CGameType.cpp) */
{0x004ED430, {0x6A, 0xFF, 0x68, 0x74, 0x97}, (void *)S4R_ShowHtml, "ShowHtml"},
    {0x004ED920, {0x6A, 0xFF, 0x68, 0x50, 0x98}, (void *)S4R_CGameSettings_ctor, "CGameSettings ctor"},
    {0x004EDAB0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CGameSettings_Reset, "CGameSettings::Reset", true},
    {0x004EDF10, {0x6A, 0xFF, 0x68, 0x16, 0x99}, (void *)S4R_CGameSettings_dtor, "CGameSettings dtor"},
    {0x004EE140, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGameSettings_CheckMap, "CGameSettings::CheckMap"},
    {0x004EE590, {0x6A, 0xFF, 0x64, 0xA1, 0x00}, (void *)S4R_CGameSettings_LoadMap, "CGameSettings::LoadMap"},
    {0x004EFDD0, {0x8B, 0x91, 0x00, 0x03, 0x00}, (void *)S4R_CGameSettings_CountHumans, "CGameSettings::CountHumans"},
    {0x004EFDF0, {0x81, 0xEC, 0x0C, 0x04, 0x00}, (void *)S4R_FileTitle, "FileTitle"},
    {0x004EFF30, {0x51, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CGameSettings_GetMapTitle, "CGameSettings::GetMapTitle"},
    {0x004EFF60, {0x8A, 0x81, 0xAC, 0x04, 0x00}, (void *)S4R_CGameSettings_SetPlayerName2, "CGameSettings::SetPlayerName2"},
    {0x004ECBC0, {0x83, 0xEC, 0x28, 0x8B, 0x44}, (void *)S4R_CheckGfxMode, "CheckGfxMode"},
    {0x004ECC90, {0x6A, 0xFF, 0x68, 0x39, 0x97}, (void *)S4R_SetGuiGfxMode, "SetGuiGfxMode"},
    {0x004C6110, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CStateGame_DrawGame, "CStateGame::DrawGame", true},
    {0x004C64B0, {0xA1, 0xA0, 0x29, 0x68, 0x00}, (void *)S4R_CStateGame_SetupMapLayers, "CStateGame::SetupMapLayers"},
    {0x00476D00, {0x8B, 0x0C, 0x8D, 0x4C, 0x8A}, (void *)S4R_GfxObjectInfo, "GfxObjectInfo", true},
    {0x00402DD0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_GfxMiniMapColor, "GfxMiniMapColor"},
    {0x00402F20, {0xA1, 0xEC, 0x1C, 0x68, 0x00}, (void *)S4R_GfxIconSelect, "GfxIconSelect"},
    {0x00402F30, {0xA1, 0xEC, 0x1C, 0x68, 0x00}, (void *)S4R_GfxIconGet, "GfxIconGet"},
    {0x00402F90, {0x8B, 0x15, 0x24, 0x41, 0x9A}, (void *)S4R_GfxOwnerId, "GfxOwnerId", true},
    /* CFile.cpp: BaseLib CFile / CFileEx */
    {0x00588EF0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CFile_Open, "CFile::Open"},
    {0x00588F20, {0x6A, 0xFF, 0x68, 0xDC, 0xF1}, (void *)S4R_CFile_OpenC, "CFile::Open(char)"},
    {0x00589000, {0x8B, 0x41, 0x2C, 0x8B, 0x4C}, (void *)S4R_CFile_Read, "CFile::Read"},
    {0x00589020, {0x8B, 0x41, 0x2C, 0x8B, 0x4C}, (void *)S4R_CFile_Write, "CFile::Write"},
    {0x00589040, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CFile_Seek, "CFile::Seek"},
    {0x00403AA0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CFile_ReturnZeroSlot0, "CFile::ReturnZeroSlot0 (slot 0; 0x403AA0; returns 0)"},
    {0x00403AB0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CFile_ReturnZeroSlot1, "CFile::ReturnZeroSlot1 (slot 1; 0x403AB0; returns 0)"},
    {0x00403AC0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CFile_NoOpSlot2, "CFile::NoOpSlot2 (virtual slot 2; 0x403AC0; ret 4 no-op)"},
    {0x00403B00, {0x8D, 0x41, 0x04, 0xC3, 0x90}, (void *)S4R_CFile_ReturnNameAddress, "CFile::ReturnNameAddress (slot 3; 0x403B00; returns the address of name)"},
    {0x00450D10, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CMushroomFarmerRole_ReturnFalse, "CMushroomFarmerRole::ReturnFalse (slot 15; 0x450D10; returns false)"},
    {0x004506B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CMushroomFarmerRole_ReregisterWalker, "CMushroomFarmerRole::ReregisterWalker (slot 3; 0x4506B0; forwards to the registration 0x526010)"},
    {0x004506C0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CMushroomFarmerRole_ReregisterWalkerSlot11, "CMushroomFarmerRole::ReregisterWalkerSlot11 (slot 11; 0x4506C0; registration of CWalking)"},
    {0x00589080, {0x8B, 0x41, 0x2C, 0x50, 0xFF}, (void *)S4R_CFile_Tell, "CFile::Tell", true},
    {0x00589090, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CFile_GetSize, "CFile::GetSize"},
    {0x005890D0, {0x8B, 0x41, 0x2C, 0x8B, 0x40}, (void *)S4R_CFile_IsEof, "CFile::IsEof"},
    {0x005890E0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CFile_Close, "CFile::Close"},
    {0x00407280, {0x6A, 0xFF, 0x68, 0xE0, 0x0B}, (void *)S4R_CFile_ctor, "CFile ctor"},
    {0x00403B40, {0x6A, 0xFF, 0x68, 0x30, 0x0A}, (void *)S4R_CFile_dtor, "CFile dtor"},
    {0x00589F50, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CFileEx_Open, "CFileEx::Open"},
    {0x00589F90, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFileEx_OpenC, "CFileEx::Open(char)"},
    {0x0058A0E0, {0x81, 0xEC, 0x18, 0x01, 0x00}, (void *)S4R_CFileEx_Read, "CFileEx::Read"},
    {0x0058A210, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_FileTrace, "FileTrace", true},
    {0x0058A270, {0x8A, 0x41, 0xE8, 0x84, 0xC0}, (void *)S4R_CFileEx_Write, "CFileEx::Write"},
    {0x0058A2B0, {0x8A, 0x41, 0x38, 0x84, 0xC0}, (void *)S4R_CFileEx_GetSize, "CFileEx::GetSize"},
    {0x0058A2D0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CFileEx_Close, "CFileEx::Close"},
    {0x0058A360, {0x8A, 0x41, 0xE9, 0x84, 0xC0}, (void *)S4R_CFileEx_Seek, "CFileEx::Seek"},
    {0x0058A4D0, {0x81, 0xEC, 0x98, 0x01, 0x00}, (void *)S4R_CFileEx_MapFile, "CFileEx::MapFile"},
    {0x0058A6A0, {0x8B, 0x41, 0xF8, 0xC3, 0x90}, (void *)S4R_CFileEx_GetData, "CFileEx::GetData"},
    {0x0058A6B0, {0x83, 0xC1, 0xB0, 0x85, 0xC9}, (void *)S4R_CFileEx_Delete, "CFileEx::Delete"},
    {0x004073F0, {0x6A, 0xFF, 0x68, 0x18, 0x0C}, (void *)S4R_CFileEx_dtor, "CFileEx dtor"},

    /* static initializers of the 219 configuration variables (CConfigManager.cpp, configvars.inc) */
#define S4R_UNPAREN(...) __VA_ARGS__
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) \
    {thunk, {S4R_UNPAREN bytes}, (void *)S4R_ConfigVarInit_##n, "init " section "." key},
#include "config/configvars.inc"
#undef CONFIG_VAR
    /* walking objects (game/movement): the constructors of the four kinds, the factory, the cell registry and
       the influence of the walkers on the cells */
    {0x00524D90, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CWalkingNormal_Construct, "CWalkingNormal::ctor"},
    {0x00524E00, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CWalkingWorker_Construct, "CWalkingWorker::ctor"},
    {0x004502B0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CHunterRole_HandleEvent, "CHunterRole::HandleEvent"},
    {0x00450460, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CHunterRole_Release, "CHunterRole::Release"},
    {0x0040D8A0, {0xA1, 0x24, 0xC7, 0x62, 0x00}, (void *)S4R_CEntityEvent_ReturnGlobal62C724, "CEntityEvent::ReturnGlobal62C724 (slot 0; 0x40D8A0; reads the global 0x62C724)"},
    {0x00474610, {0x8B, 0xD1, 0x57, 0xB9, 0x18}, (void *)S4R_CGroupMgr_ClearEntries, "CGroupMgr::ClearEntries (vtable slot 2; 0x474610)"},
    {0x00474E90, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CGroupMgr_Load, "CGroupMgr::Load (vtable slot 0; 0x474E90)"},
    {0x00474F60, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CGroupMgr_Save, "CGroupMgr::Save (vtable slot 1; 0x474F60)"},
    {0x004746B0, {0x51, 0x8B, 0x44, 0x24, 0x10}, (void *)S4R_CGroupMgr_AddWord, "CGroupMgr::AddWord (vtable slot 5; 0x4746B0)"},
    {0x004747E0, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CGroupMgr_RemoveWord, "CGroupMgr::RemoveWord (vtable slot 6; 0x4747E0)"},
    {0x00474900, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CGroupMgr_ProcessTable, "CGroupMgr::ProcessTable (vtable slot 7; 0x474900)"},
    {0x00474970, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CGroupMgr_DrainEntry, "CGroupMgr::DrainEntry (vtable slot 8; 0x474970)"},
    {0x004749D0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGroupMgr_FlagBit0, "CGroupMgr::FlagBit0 (vtable slot 9; 0x4749D0)"},
    {0x00474650, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGroupMgr_ValueAt68, "CGroupMgr::ValueAt68 (vtable slot 3; 0x474650)"},
    {0x00474680, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGroupMgr_AddressAt6C, "CGroupMgr::AddressAt6C (vtable slot 4; 0x474680)"},
    {0x0051F850, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_CTilingBlock_Build, "CTilingBlock::Build (0x51F850; thiscall; two stack arguments; ret 8)"},
    {0x0051F980, {0x83, 0xEC, 0x10, 0x8B, 0x54}, (void *)S4R_CTilingBlock_BuildFlagged, "CTilingBlock::BuildFlagged (0x51F980; thiscall; two stack arguments; ret 8)"},
    {0x0051E570, {0xA1, 0x3C, 0x9D, 0x86, 0x00}, (void *)S4R_CTiling_ReserveTiles, "CTiling::ReserveTiles (0x51E570; cdecl; one stack argument; plain ret)"},
    {0x0051F7E0, {0x8B, 0x41, 0x14, 0x33, 0xD2}, (void *)S4R_CTilingBlock_AssignIndices, "CTilingBlock::AssignIndices (0x51F7E0; thiscall; one stack argument; ret 4)"},
    {0x0051F720, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CTilingBlock_Join, "CTilingBlock::Join (0x51F720; thiscall; two stack arguments; ret 8)"},
    {0x0051FD80, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CTilingBlock_LabelComponents, "CTilingBlock::LabelComponents (0x51FD80; cdecl; no stack arguments; plain ret)"},
    {0x005200B0, {0xA1, 0x3C, 0x9D, 0x86, 0x00}, (void *)S4R_CTilingBlock_Publish, "CTilingBlock::Publish (0x5200B0; cdecl; one stack argument; plain ret)"},
    {0x00522DA0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CTiling_ClampedTable849D34, "CTiling::ClampedTable849D34 (slot 9; 0x522DA0; reads the table at 0x849D34; not below 0)"},
    {0x00522660, {0xA1, 0xF8, 0x40, 0x9A, 0x00}, (void *)S4R_CTiling_ResetTables, "CTiling::ResetTables (slot 1; 0x522660; clears the tables at 0x9A4124 and 0x9A4128 and the words at 0x9A4130)"},
    {0x005226A0, {0xA1, 0xF8, 0x40, 0x9A, 0x00}, (void *)S4R_CTiling_Tick, "CTiling::Tick (slot 2; 0x5226A0; the flag at 0x9A40F8 calls 0x51EE50, then slot 5 of the fog object)"},
    {0x0051F4F0, {0x8B, 0x0D, 0x30, 0x41, 0x9A}, (void *)S4R_CTiling_ClearGlobalWords, "CTiling::ClearGlobalWords (0x51F4F0; clears the words at 0x9A4130..0x9A4140 when 0x9A4130 is set)"},
    {0x00520270, {0x8B, 0x15, 0x34, 0x41, 0x9A}, (void *)S4R_CTiling_SetBorderFlags, "CTiling::SetBorderFlags (0x520270; bit 0 on the border of the grid at 0x9A4140)"},
    {0x0051E9F0, {0x8B, 0x44, 0x24, 0x04, 0xC7}, (void *)S4R_TileIdSet_Reset, "game::map::TileIdSet::Reset (0x51E9F0; thiscall; one stack argument; ret 4)"},
    {0x0051EA00, {0x8B, 0x01, 0x48, 0x78, 0x14}, (void *)S4R_TileIdSet_Contains, "game::map::TileIdSet::Contains (0x51EA00; thiscall; one stack argument; ret 4; bool)"},
    {0x0051FB50, {0xB8, 0xD8, 0x54, 0x83, 0x00}, (void *)S4R_CTilingBlock_ClearLists, "CTilingBlock::ClearLists (0x51FB50; cdecl; no stack arguments; plain ret)"},
    {0x0051FAC0, {0x8B, 0xD1, 0x57, 0xB9, 0x90}, (void *)S4R_TileWalkQueue_Reset, "game::map::TileWalkQueue::Reset (0x51FAC0; thiscall; no stack arguments; returns this)"},
    {0x0051FB80, {0xB9, 0x10, 0x3E, 0x90, 0x00}, (void *)S4R_TileWalkQueue_ResetInstance, "game::map::TileWalkQueue::ResetInstance (0x51FB80; cdecl; no arguments; returns the object at 0x903E10)"},
    {0x0051FB90, {0x81, 0xEC, 0x18, 0x04, 0x00}, (void *)S4R_TileWalkQueue_FloodFill, "game::map::TileWalkQueue::FloodFill (0x51FB90; cdecl; three stack arguments: set; table id; position; returns the count)"},
    {0x0051F100, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_TileLinks_AddWord, "game::map::TileLinks::AddWord (0x51F100; cdecl; two stack arguments: record index; value; plain ret)"},
    {0x0051FAE0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_TileWalkQueue_Push, "game::map::TileWalkQueue::Push (0x51FAE0; thiscall; two stack arguments; ret 8)"},
    {0x0051ED30, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_TileLinks_ReplaceEntry, "game::map::TileLinks::ReplaceEntry (0x51ED30; cdecl; three stack arguments; plain ret; bool)"},
    {0x0051F0B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_TileLinks_Create, "game::map::TileLinks::Create (0x51F0B0; cdecl; one stack argument; plain ret)"},
    {0x0051EC10, {0xE8, 0xBB, 0x01, 0x00, 0x00}, (void *)S4R_TileLinks_Release, "game::map::TileLinks::Release (0x51EC10; cdecl; one stack argument; plain ret)"},
    {0x0051F1F0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_TileLinks_ReleaseEntries, "game::map::TileLinks::ReleaseEntries (0x51F1F0; cdecl; one stack argument; plain ret)"},
    {0x0051F270, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_TileRecord_Release, "game::map::TileRecord::Release (0x51F270; cdecl; one stack argument; plain ret)"},
    {0x0051ECA0, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_TileLinks_RemoveEntry, "game::map::TileLinks::RemoveEntry (0x51ECA0; cdecl; two stack arguments; bool)"},
    {0x0051EC60, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_TileLinks_AppendEntry, "game::map::TileLinks::AppendEntry (0x51EC60; cdecl; two stack arguments; plain ret)"},
    {0x0051F1D0, {0x8B, 0x44, 0x24, 0x08, 0x50}, (void *)S4R_TileLinks_RemoveFromRecord, "game::map::TileLinks::RemoveFromRecord (0x51F1D0; cdecl; two stack arguments; plain ret)"},
    {0x0051EB10, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_TileLinks_AllocateWords, "game::map::TileLinks::AllocateWords (0x51EB10; cdecl; one stack argument: word count; eax result)"},
    {0x00522F50, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_TileRecord_FindLinkedMatch, "game::map::TileRecord::FindLinkedMatch (0x522F50; stdcall; four stack arguments; ret 0x10; bool)"},
    {0x0051EB50, {0xA1, 0x38, 0x9D, 0x86, 0x00}, (void *)S4R_TileLinks_FindFreeRun, "game::map::TileLinks::FindFreeRun (0x51EB50; cdecl; one stack argument: word count; eax result)"},
    {0x0051F520, {0xA1, 0x34, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_UpdateEdgeFlag, "CTiling::UpdateEdgeFlag (0x51F520; the flag 0x80 of the cell at x, y)"},
    {0x0051F620, {0x83, 0xEC, 0x18, 0x8B, 0x15}, (void *)S4R_CTiling_UpdateEdgeFlagsForBlocks, "CTiling::UpdateEdgeFlagsForBlocks (0x51F620; UpdateEdgeFlag over the cells of the non-zero blocks at 0x832828)"},
    {0x005225B0, {0x8B, 0x01, 0x53, 0x55, 0x56}, (void *)S4R_CTiling_Init, "CTiling::Init (vtable slot 0; 0x5225B0; thiscall; seven stack arguments; ret 0x1C)"},
    {0x0051F420, {0x56, 0x57, 0xE8, 0xC9, 0x00}, (void *)S4R_CTiling_Setup, "CTiling::Setup (0x51F420; width, cell and flag grids, neighbour offsets)"},
    {0x0051F6E0, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CTiling_ResetBlockTable, "CTiling::ResetBlockTable (0x51F6E0; fastcall; resets the 0x28008-byte table at the block in ecx)"},
    {0x00523220, {0x8B, 0x01, 0x40, 0x89, 0x01}, (void *)S4R_CTiling_AllocateSlot, "CTiling::AllocateSlot (0x523220; thiscall on the block in ecx; one byte argument; returns the slot)"},
    {0x004A2160, {0x8B, 0x44, 0x24, 0x04, 0x55}, (void *)S4R_CEffects_Entry_FillResource, "CEffects::Entry::FillResource (0x4A2160; seven arguments; resource frames)"},
    {0x004A2210, {0x8A, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_CEffects_Entry_FillSettler, "CEffects::Entry::FillSettler (0x4A2210; six arguments; settler frames)"},
    {0x004A24D0, {0x83, 0xEC, 0x10, 0x53, 0x8B}, (void *)S4R_CEffects_Entry_FillMove, "CEffects::Entry::FillMove (0x4A24D0; thiscall; three stack arguments; move vector)"},
        {0x004A3750, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CEffects_PlaceResourceEntry, "CEffects::PlaceResourceEntry"},
    {0x004A3960, {0x53, 0x56, 0x57, 0x8B, 0x5C}, (void *)S4R_CEffects_PlaceSettlerEntry, "CEffects::PlaceSettlerEntry"},
    {0x004A3870, {0x8B, 0x44, 0x24, 0x0C, 0x55}, (void *)S4R_CEffects_PlaceMoveEntry, "CEffects::PlaceMoveEntry (0x4A3870; vtable slot 7)"},
    {0x004A30D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CEffects_SetLimits, "CEffects::SetLimits (0x4A30D0; vtable slot 0; five arguments clamped to 0..0x3FF)"},
    {0x004AA680, {0x8B, 0x41, 0x04, 0xC7, 0x00}, (void *)S4R_CInputProcessor_SetBlockVtables, "CInputProcessor::SetBlockVtables (0x4AA680; 84 dword stores into the block at +4)"},
    {0x004A32D0, {0x56, 0x8B, 0xF1, 0x33, 0xC9}, (void *)S4R_CEffects_PopRing, "CEffects::PopRing (0x4A32D0; vtable slot 2)"},
    {0x004A3B50, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CEffects_SampleEntry, "CEffects::SampleEntry (0x4A3B50; vtable slot 13; five arguments)"},
    {0x004A3180, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CEffects_UpdateCells, "CEffects::UpdateCells (0x4A3180; vtable slot 1)"},
    {0x004A3AB0, {0x56, 0x57, 0x8B, 0x44, 0x24}, (void *)S4R_CEffects_SetEntryFrame, "CEffects::SetEntryFrame (0x4A3AB0; vtable slot 11)"},
    {0x005210F0, {0xB8, 0x08, 0x00, 0x02, 0x00}, (void *)S4R_CTiling_RelabelSector, "CTiling::RelabelSector (0x5210F0; cdecl)"},
    {0x00521640, {0xB8, 0x08, 0x00, 0x02, 0x00}, (void *)S4R_CTiling_RelabelEcoSector, "CTiling::RelabelEcoSector (0x521640; cdecl)"},
    {0x00520B30, {0x53, 0x55, 0x56, 0x57, 0xB9}, (void *)S4R_CTiling_RebuildSectors, "CTiling::RebuildSectors (0x520B30; cdecl)"},
    {0x00520AB0, {0xA1, 0x34, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_CountSectors, "CTiling::CountSectors (0x520AB0; cdecl)"},
    {0x0051E710, {0x53, 0x56, 0x57, 0x33, 0xFF}, (void *)S4R_CTiling_RebuildFreeList, "CTiling::RebuildFreeList (0x51E710; cdecl)"},
    {0x00520980, {0x83, 0xEC, 0x08, 0x8B, 0x4C}, (void *)S4R_CTiling_FindNeighbour, "CTiling::FindNeighbour (0x520980; cdecl; three stack arguments)"},
    {0x005202F0, {0x53, 0x56, 0x57, 0xE8, 0xE8}, (void *)S4R_CTiling_BuildBlocks, "CTiling::BuildBlocks (0x5202F0; cdecl; no arguments)"},
    {0x0051E510, {0xA1, 0x08, 0x3E, 0x8F, 0x00}, (void *)S4R_CTiling_FlushPendingRecord, "CTiling::FlushPendingRecord (0x51E510; cdecl; no arguments)"},
    {0x0051E410, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CTiling_InitRecords, "CTiling::InitRecords (0x51E410; cdecl; one stack argument; plain ret)"},
    {0x0051EDE0, {0x68, 0x04, 0x3E, 0x87, 0x00}, (void *)S4R_CTiling_InitRecordsDefault, "CTiling::InitRecordsDefault (0x51EDE0; cdecl; no arguments; push 0x873E04 then call 0x51E410)"},
    {0x004A26D0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CEffects_Entry_FillFrame, "CEffects::Entry::FillFrame (0x4A26D0; thiscall; three stack arguments; ret 0xC)"},
    {0x004A3A50, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CEffects_AddEntry, "CEffects::AddEntry (0x4A3A50; vtable slot 10; thiscall; three stack arguments; ret 0xC)"},
    {0x0051E5A0, {0x8B, 0x4C, 0x24, 0x04, 0x53}, (void *)S4R_CTiling_LinkTile, "CTiling::LinkTile (0x51E5A0; cdecl; one stack argument; plain ret)"},
    {0x0051E650, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CTiling_UnlinkTile, "CTiling::UnlinkTile (0x51E650; cdecl; one stack argument; plain ret)"},
    {0x0051E790, {0xA1, 0x60, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_AllocRecord, "CTiling::AllocRecord (0x51E790; cdecl; no arguments; returns the index or 0)"},
    {0x0051C1A0, {0x8B, 0x4C, 0x24, 0x08, 0x53}, (void *)S4R_CTiling_MarkOwnerBits, "CTiling::MarkOwnerBits (0x51C1A0; cdecl; two stack arguments; plain ret)"},
    {0x0051E880, {0x53, 0x56, 0x57, 0xE8, 0x08}, (void *)S4R_CTiling_CreateTile, "CTiling::CreateTile (0x51E880; cdecl; two stack arguments; returns the index)"},
    {0x0051E8D0, {0x53, 0x56, 0x57, 0xE8, 0xB8}, (void *)S4R_CTiling_CopyTile, "CTiling::CopyTile (0x51E8D0; cdecl; one stack argument; returns the new index)"},
    {0x0051C080, {0x8B, 0x4C, 0x24, 0x08, 0x53}, (void *)S4R_CTiling_BlockFlags, "CTiling::BlockFlags (0x51C080; cdecl; two stack arguments: x; y; plain ret)"},
    {0x0051C030, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_CTiling_BlockOwners, "CTiling::BlockOwners (0x51C030; cdecl; two stack arguments: x; y; plain ret)"},
    {0x0051C100, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CTiling_RebuildBlockTables, "CTiling::RebuildBlockTables (0x51C100; cdecl; no stack arguments; plain ret)"},
    {0x0051C270, {0x8B, 0x4C, 0x24, 0x08, 0x53}, (void *)S4R_CTiling_ClearOwnerBits, "CTiling::ClearOwnerBits (0x51C270; cdecl; two stack arguments; plain ret)"},
    {0x0051E920, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTiling_FreeRecord, "CTiling::FreeRecord (0x51E920; cdecl; one stack argument; plain ret)"},
    {0x0051E6D0, {0x53, 0x8B, 0x1D, 0x3C, 0x9D}, (void *)S4R_CTiling_RelinkTiles, "CTiling::RelinkTiles (0x51E6D0; cdecl; no stack arguments; plain ret)"},
{0x00522F20, {0xA1, 0xFC, 0x40, 0x9A, 0x00}, (void *)S4R_CTiling_ReturnGlobal9A40FC, "CTiling::ReturnGlobal9A40FC (slot 14; 0x522F20; reads the global 0x9A40FC)"},
    {0x00523170, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CTiling_ReturnZero, "CTiling::ReturnZero (slot 18; 0x523170; returns 0)"},
    {0x00522F00, {0xA1, 0x38, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_ReturnGlobalAtLeastOne, "CTiling::ReturnGlobalAtLeastOne (slot 12; 0x522F00; the global at 0x9A4138, or 1 when not positive)"},
    {0x00522F30, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CTiling_ReadGlobalTable9A4100, "CTiling::ReadGlobalTable9A4100 (slot 15; 0x522F30; one stack argument; ret 4; dword at 0x9A4100 when index below 9)"},
    {0x0051F600, {0x8B, 0x0D, 0x34, 0x41, 0x9A}, (void *)S4R_CTiling_ClearEdgeFlagsOnGrid, "CTiling::ClearEdgeFlagsOnGrid (0x51F600; cdecl; no arguments; clears 0x80 of byte 3 of each cell)"},
    {0x0051F5C0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTiling_UpdateEdgeFlagsAround, "CTiling::UpdateEdgeFlagsAround (0x51F5C0; cdecl; two stack arguments; UpdateEdgeFlag at (x, y) and six offsets from 0x5F7F68)"},
    {0x00523160, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CTiling_DoNothing, "CTiling::DoNothing (slot 17; 0x523160; one stack argument; ret 4; no-op)"},
    {0x00522F10, {0xA1, 0x38, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_ReturnGlobalDifference, "CTiling::ReturnGlobalDifference (slot 13; 0x522F10; reads 0x9A4138 minus 0x9A40FC)"},
    {0x00522DC0, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_CTiling_NegativeOrZeroTable8F3E0C,"CTiling::NegativeOrZeroTable8F3E0C (slot 10; 0x522DC0; reads the table at 0x8F3E0C)"},
    {0x0044FA70, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CHunterRole_ReregisterWalker, "CHunterRole::ReregisterWalker (slot 3; 0x44FA70; forwards to the registration 0x526010)"},
    {0x0044F9D0, {0xB8, 0x08, 0x00, 0x00, 0x00}, (void *)S4R_CHunterRole_ReturnEight, "CHunterRole::ReturnEight (slot 18; 0x44F9D0)"},
    {0x0044F9E0, {0xA1, 0x44, 0x9D, 0x62, 0x00}, (void *)S4R_CHunterRole_ReturnGlobal, "CHunterRole::ReturnGlobal (slot 0; 0x44F9E0; reads the global 0x629D44)"},
    {0x004586C0, {0x8B, 0xC1, 0xB2, 0x01, 0x33}, (void *)S4R_ISettlerRole_Construct, "ISettlerRole::Construct"},
    {0x00458710, {0x81, 0xEC, 0x08, 0x01, 0x00}, (void *)S4R_ISettlerRole_Load, "ISettlerRole::Load"},
    {0x00459020, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_ISettlerRole_SetCursor, "ISettlerRole::SetCursor"},
    {0x00459000, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_ISettlerRole_SetTargetPos, "ISettlerRole::SetTargetPos"},
    {0x00479FD0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)S4R_MovingEntity_WalkTo, "MovingEntity::WalkTo"},
    {0x00470B10, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_MovingEntity_WriteBase, "MovingEntity::WriteBase"},
    {0x00479EC0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_MovingEntity_Write, "MovingEntity::Write"},
    {0x0047A480, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_WriteObjectIds, "game::simulation::WriteObjectIds"},
    {0x00458FE0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_ISettlerRole_SetTarget, "ISettlerRole::SetTarget"},
    {0x004742F0, {0x8B, 0x54, 0x24, 0x04, 0x8D}, (void *)S4R_GoalTable_Lookup, "GoalTable::Lookup"},
    {0x00454010, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_GoalTable_SendOwnGoal, "GoalTable::SendOwnGoal"},
    {0x00454040, {0x56, 0x8B, 0xF1, 0x33, 0xC9}, (void *)S4R_GoalTable_SendIndexed, "GoalTable::SendIndexed"},
    {0x0045E190, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CThiefRole_HandleEvent, "CThiefRole::HandleEvent"},
    {0x004AF230, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CInputProcessor_RemoveId, "CInputProcessor::RemoveId (0x4AF230; the selection part)"},
    {0x004B0240, {0x51, 0x8B, 0x15, 0x0C, 0x4C}, (void *)S4R_CInputProcessor_ClearIds, "CInputProcessor::ClearIds (0x4B0240; the selection part; the building roles told)"},
    {0x004AD540, {0xA1, 0x0C, 0x4C, 0x79, 0x00}, (void *)S4R_CInputProcessor_SelectKindInSector, "CInputProcessor::SelectKindInSector (0x4AD540; the box select: settlers of a kind in a sector)"},
    {0x004AF680, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CInputProcessor_UpdateSiteScan, "CInputProcessor::UpdateSiteScan (0x4AF680; the selection state machine on +0x50)"},
    {0x004AF420, {0x83, 0xEC, 0x08, 0x53, 0x33}, (void *)S4R_CInputProcessor_ResetSelectionDisplay, "CInputProcessor::ResetSelectionDisplay (0x4AF420; the icon map chains freed; the cursor and the gfx object reset)"},
    {0x004AF560, {0x6A, 0xFF, 0x68, 0x39, 0x69}, (void *)S4R_CInputProcessor_EmptySelection, "CInputProcessor::EmptySelection (0x4AF560; reset; ids cleared; event 0x25B)"},
    {0x004AF340, {0x6A, 0xFF, 0x68, 0x22, 0x69}, (void *)S4R_CInputProcessor_NotifySelectionReset, "CInputProcessor::NotifySelectionReset (0x4AF340; reset; +0x1C cleared; events 0x260 and 0x259; returns false)"},
    {0x004AF5F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_ResetAndNotify, "CInputProcessor::ResetAndNotify (0x4AF5F0; reset; notify; event 0x25B)"},
    {0x004B02F0, {0xA1, 0x0C, 0x4C, 0x79, 0x00}, (void *)S4R_CInputProcessor_ClearSelectionIfAny, "CInputProcessor::ClearSelectionIfAny (0x4B02F0; the ids cleared when there are some)"},
    {0x004AF300, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CInputProcessor_ClearIdsAndNotify, "CInputProcessor::ClearIdsAndNotify (0x4AF300; ids cleared; CLogic words reset; notify; returns false)"},
    {0x004262C0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CInputProcessor_RecordKindIsSeven, "CInputProcessor::RecordKindIsSeven (0x4262C0; cdecl; table 0x68CFB0 of 848-byte records; the byte at +0x1DD equals 7)"},
    {0x004AFE70, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CInputProcessor_ClampToRange, "CInputProcessor::ClampToRange (0x4AFE70; cdecl; the int at the pointer clamped to lo..hi)"},
    {0x004AF330, {0xE8, 0x2B, 0x02, 0x00, 0x00}, (void *)S4R_CInputProcessor_EmptySelectionReturnFalse, "CInputProcessor::EmptySelectionReturnFalse (0x4AF330; slot 8 of the table at +4; EmptySelection then false)"},
    {0x004B0760, {0xC7, 0x41, 0x50, 0x0A, 0x00}, (void *)S4R_CInputProcessor_BeginCameraTargetMode, "CInputProcessor::BeginCameraTargetMode (0x4B0760; slot 332; the mode becomes 10; true)"},
    {0x004ACB10, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CInputProcessor_SetOrderArgument, "CInputProcessor::SetOrderArgument (0x4ACB10; slot 168; the argument's dword at +8 to +0x14; true)"},
    {0x004AAA70, {0xB0, 0x01, 0xC2, 0x04, 0x00}, (void *)S4R_CInputProcessor_ReturnTrue, "CInputProcessor::ReturnTrue (0x4AAA70; slot 12 of the table at +4; true)"},
    {0x004AE1C0, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CInputProcessor_ReturnFalse140, "CInputProcessor::ReturnFalse (0x4AE1C0; slot 140 of the table at +4; false)"},
    {0x004AE250, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CInputProcessor_ReturnFalse124, "CInputProcessor::ReturnFalse (0x4AE250; slot 124 of the table at +4; false)"},
    {0x004AD050, {0xA1, 0x28, 0x2A, 0xA3, 0x00}, (void *)S4R_CInputProcessor_ClearSelectionRefresh, "CInputProcessor::ClearSelectionRefresh (0x4AD050; slot 268 of the table at +4; CLogic words cleared; false)"},
    {0x004AF2E0, {0x8A, 0x41, 0x69, 0x84, 0xC0}, (void *)S4R_CInputProcessor_ToggleInfoDetail, "CInputProcessor::ToggleInfoDetail (0x4AF2E0; slot 296 of the table at +4; byte +0x69 toggled and copied to CLogic; false)"},
    {0x004AE1D0, {0xC7, 0x41, 0x50, 0x09, 0x00}, (void *)S4R_CInputProcessor_BeginMoveWithModifier8Mode, "CInputProcessor::BeginMoveWithModifier8Mode (0x4AE1D0; slot 148 of the table at +4; the mode becomes 9; icon layer on; true)"},
    {0x004AC030, {0x6A, 0xFF, 0x68, 0xD9, 0x65}, (void *)S4R_CInputProcessor_SendOrder13A7, "CInputProcessor::SendOrder13A7 (0x4AC030; slot 72 of the table at +4; type 0x13A7 to the session; true)"},
    {0x004AC0E0, {0x6A, 0xFF, 0x68, 0xF9, 0x65}, (void *)S4R_CInputProcessor_SendOrder13A8, "CInputProcessor::SendOrder13A8 (0x4AC0E0; slot 76 of the table at +4; type 0x13A8 to the session; true)"},
    {0x004ABDA0, {0x6A, 0xFF, 0x68, 0x79, 0x65}, (void *)S4R_CInputProcessor_SendSwitchBuildingStatus, "CInputProcessor::SendSwitchBuildingStatus (0x4ABDA0; slot 40 of the table at +4; type 0x138B to the session; true)"},
    {0x004AB670, {0x6A, 0xFF, 0x68, 0x59, 0x64}, (void *)S4R_CInputProcessor_SendWorkshopOrder, "CInputProcessor::SendWorkshopOrder (0x4AB670; type 0x13B0 to the session; false)"},
    {0x004AB730, {0x6A, 0xFF, 0x68, 0x79, 0x64}, (void *)S4R_CInputProcessor_SendStorageAcceptance, "CInputProcessor::SendStorageAcceptance (0x4AB730; type 0x13B4 to the session; false)"},
    {0x004AC1A0, {0x8B, 0x44, 0x24, 0x04, 0xC7}, (void *)S4R_CInputProcessor_BeginTradeDestinationMode, "CInputProcessor::BeginTradeDestinationMode (0x4AC1A0; slot 84 of the table at +4; the mode becomes 7; cursor shape 6; true)"},
    {0x004AAC70, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CInputProcessor_SetRecordStatistics, "CInputProcessor::SetRecordStatistics (0x4AAC70; table offset 80; CLogic byte +0x1C; statistic 0x4BA360; false)"},
    {0x004ABCA0, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_CallFirstSelectedObject, "CInputProcessor::CallFirstSelectedObject (0x4ABCA0; table offset 32; 0x41F960 on the first selected object; true)"},
    {0x004AB2F0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CInputProcessor_SetLogicCallback, "CInputProcessor::SetLogicCallback (0x4AB2F0; table offset 64; 0x426710 and CLogic callback; false)"},
    {0x004AB460, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CInputProcessor_RegisterSettlerStatisticInfo, "CInputProcessor::RegisterSettlerStatisticInfo (0x4AB460; table offset 176; 0x4572E0 on 0x794868; false)"},
    {0x004AB4A0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CInputProcessor_RegisterFreeCarrierInfo, "CInputProcessor::RegisterFreeCarrierInfo (0x4AB4A0; table offset 180; 0x457800 on 0x793F70; false)"},
    {0x004AB4E0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CInputProcessor_RegisterSettlerProductionInfo, "CInputProcessor::RegisterSettlerProductionInfo (0x4AB4E0; table offset 184; 0x457620 on 0x794108; false)"},
    {0x004AB520, {0x6A, 0xFF, 0x68, 0x39, 0x64}, (void *)S4R_CInputProcessor_SendEvent278, "CInputProcessor::SendEvent278 (0x4AB520; table offset 116; event 0x278 to the event engine; false)"},
    {0x004AB5A0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CInputProcessor_RegisterGoodsStatisticInfo, "CInputProcessor::RegisterGoodsStatisticInfo (0x4AB5A0; table offset 188; 0x4A1760 on 0x7946C0; false)"},
    {0x004AB5E0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CInputProcessor_RegisterGoodDistributionInfo, "CInputProcessor::RegisterGoodDistributionInfo (0x4AB5E0; table offset 192; global 0x7943D4 set; 0x4A18C0 on 0x794398; false)"},
    {0x004ACCB0, {0x6A, 0x00, 0x6A, 0x00, 0x68}, (void *)S4R_CInputProcessor_RegisterGroupInfo, "CInputProcessor::RegisterGroupInfo (0x4ACCB0; 0x475090 on 0x794B58; CLogic record at +0x10; false)"},
    {0x004ACCE0, {0x6A, 0x00, 0x6A, 0x00, 0x68}, (void *)S4R_CInputProcessor_RegisterMagicSpellInfo, "CInputProcessor::RegisterMagicSpellInfo (0x4ACCE0; this +0x14 = -1; 0x4750B0 on 0x7941A8; false)"},
    {0x004ACD20, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterAddSoldierInfo, "CInputProcessor::RegisterAddSoldierInfo (0x4ACD20; 0x4268D0 on 0x7940F0 with the first selected id; false)"},
    {0x004ACD70, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterAddToolInfo, "CInputProcessor::RegisterAddToolInfo (0x4ACD70; 0x4268F0 on 0x794A10 with the first selected id; false)"},
    {0x004ACDC0, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterWeaponInfo, "CInputProcessor::RegisterWeaponInfo (0x4ACDC0; 0x426910 on 0x794828 with the first selected id; false)"},
    {0x004ACE10, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterPortGoodsOutInfo, "CInputProcessor::RegisterPortGoodsOutInfo (0x4ACE10; 0x426930 on 0x793F38 with the first selected id; false)"},
    {0x004ACE60, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterPortGoodsTradeInfo, "CInputProcessor::RegisterPortGoodsTradeInfo (0x4ACE60; 0x426950 on 0x794B18 with the first selected id; false)"},
    {0x004ACEB0, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterStorageInfo, "CInputProcessor::RegisterStorageInfo (0x4ACEB0; 0x426970 on 0x794078 with the first selected id; false)"},
    {0x004ACF00, {0x83, 0xEC, 0x08, 0x55, 0x8B}, (void *)S4R_CInputProcessor_RegisterEyeCatcherInfo, "CInputProcessor::RegisterEyeCatcherInfo (0x4ACF00; icon map chains freed and counters cleared; 0x426990 on 0x7943E0; false)"},
    {0x004AD000, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_RegisterAddVehicleInfo, "CInputProcessor::RegisterAddVehicleInfo (0x4AD000; 0x426AB0 on 0x7945C0 with the first selected id; false)"},
    {0x004AB7F0, {0x6A, 0xFF, 0x68, 0x99, 0x64}, (void *)S4R_CInputProcessor_SendOrder13AA, "CInputProcessor::SendOrder13AA (0x4AB7F0; type 0x13AA to the session; false)"},
    {0x004AB8A0, {0x6A, 0xFF, 0x68, 0xB9, 0x64}, (void *)S4R_CInputProcessor_SendOrder13AB, "CInputProcessor::SendOrder13AB (0x4AB8A0; type 0x13AB to the session; false)"},
    {0x004AB950, {0x6A, 0xFF, 0x68, 0xD9, 0x64}, (void *)S4R_CInputProcessor_SendProduceOrder, "CInputProcessor::SendProduceOrder (0x4AB950; type 0x13A9 to the session; false)"},
    {0x004ABA10, {0x6A, 0xFF, 0x68, 0xF9, 0x64}, (void *)S4R_CInputProcessor_SendRecruitSpecialist, "CInputProcessor::SendRecruitSpecialist (0x4ABA10; type 0x13B7 to the session; false)"},
    {0x004AC3D0, {0x6A, 0xFF, 0x68, 0x39, 0x66}, (void *)S4R_CInputProcessor_SendTradeAmount, "CInputProcessor::SendTradeAmount (0x4AC3D0; type 0x138E to the session; true)"},
    {0x004AACA0, {0x6A, 0x01, 0x6A, 0x00, 0x68}, (void *)S4R_CInputProcessor_RegisterEconomyGameInfo, "CInputProcessor::RegisterEconomyGameInfo (0x4AACA0; 0x4BA690 on 0x7949B0; CLogic byte 1; true)"},
    {0x004AC490, {0x6A, 0xFF, 0x68, 0x59, 0x66}, (void *)S4R_CInputProcessor_SendOrder138F, "CInputProcessor::SendOrder138F (0x4AC490; type 0x138F to the session; true)"},
    {0x004AC550, {0x6A, 0xFF, 0x68, 0x79, 0x66}, (void *)S4R_CInputProcessor_SendOrder1390, "CInputProcessor::SendOrder1390 (0x4AC550; type 0x1390 to the session; true)"},
    {0x004AAC60, {0x68, 0xB4, 0x0D, 0x65, 0x00}, (void *)S4R_CInputProcessor_InternalErrorReturnFalse, "CInputProcessor::InternalErrorReturnFalse (0x4AAC60; the internal error text to OutputDebugStringA; false)"},
    {0x004AB240, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_CenterViewOnBuilding, "CInputProcessor::CenterViewOnBuilding (0x4AB240; lookup 0x426090; event 0x13 to the event engine; false)"},
    {0x004AB630, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CInputProcessor_RegisterTransportPriorityInfo, "CInputProcessor::RegisterTransportPriorityInfo (0x4AB630; 0x4A19B0 on 0x7944C8; CLogic command; false)"},
    {0x004B0670, {0x6A, 0xFF, 0x68, 0xB9, 0x69}, (void *)S4R_CInputProcessor_SendCancelWorkshopVehicle, "CInputProcessor::SendCancelWorkshopVehicle (0x4B0670; type 0x13A6 to the session; EmptySelection; true)"},
    {0x004AC600, {0x6A, 0xFF, 0x68, 0x99, 0x66}, (void *)S4R_CInputProcessor_SendOrder13BA, "CInputProcessor::SendOrder13BA (0x4AC600; type 0x13BA to the session; true)"},
    {0x004AE430, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CInputProcessor_RemoveSelectedByHealth, "CInputProcessor::RemoveSelectedByHealth (0x4AE430; settlers of a kind removed from the selection; flags 0x600 cleared; false)"},
    {0x004AE540, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder1394OrEmpty, "CInputProcessor::SendOrder1394OrEmpty (0x4AE540; type 0x1394 to the session or EmptySelection; false)"},
    {0x004AE620, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder1395OrClear, "CInputProcessor::SendOrder1395OrClear (0x4AE620; type 0x1395 to the session or ClearIds and 0x59BB90; false)"},
    {0x004AE710, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder1393AndEmpty, "CInputProcessor::SendOrder1393AndEmpty (0x4AE710; type 0x1393 to the session then EmptySelection; true)"},
    {0x004AE7E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder1391ForEach, "CInputProcessor::SendOrder1391ForEach (0x4AE7E0; type 0x1391 per selected id to the session; true)"},
    {0x004AE900, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder1392ForEach, "CInputProcessor::SendOrder1392ForEach (0x4AE900; type 0x1392 per selected id to the session; true)"},
    {0x004B0560, {0x6A, 0xFF, 0x68, 0x99, 0x69}, (void *)S4R_CInputProcessor_SendDestroyVehicles, "CInputProcessor::SendDestroyVehicles (0x4B0560; type 0x13B9 per selected id then EmptySelection; true)"},
    {0x004ADC30, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_CenterViewOnSelection, "CInputProcessor::CenterViewOnSelection (0x4ADC30; event 0x13 with the average position of the local player's selected objects; false)"},
    {0x004ABE50, {0x6A, 0xFF, 0x68, 0x99, 0x65}, (void *)S4R_CInputProcessor_SendOrder138C, "CInputProcessor::SendOrder138C (0x4ABE50; type 0x138C to the session; true)"},
    {0x004AE370, {0x6A, 0xFF, 0x68, 0x19, 0x68}, (void *)S4R_CInputProcessor_SendEvent260AndRegister, "CInputProcessor::SendEvent260AndRegister (0x4AE370; event 0x260 to the engine; 0x46C500 on 0x794058; false)"},
    {0x004ABBA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendPlaceBuilding, "CInputProcessor::SendPlaceBuilding (0x4ABBA0; 0x427610 decides; type 0x13A1 to the session; NotifySelectionReset; 0x59BB90; true)"},
    {0x004AD3C0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CInputProcessor_FindOwnEcoSectorAtCursor, "CInputProcessor::FindOwnEcoSectorAtCursor (0x4AD3C0; the local player's object nearest the cursor; 0x4CA970 projection; cdecl)"},
    {0x004AD070, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendTransportPriority, "CInputProcessor::SendTransportPriority (0x4AD070; type 0x13A5 to the session for the object at the cursor; false)"},
    {0x004AD470, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder13A3AtCursor, "CInputProcessor::SendOrder13A3AtCursor (0x4AD470; type 0x13A3 to the session for the object at the cursor; false)"},
    {0x004B0320, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_DispatchSelectedKind, "CInputProcessor::DispatchSelectedKind (0x4B0320; event 0x260; the first selected object's kind dispatch; void)"},
    {0x004ABCC0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder138AOrDispatch, "CInputProcessor::SendOrder138AOrDispatch (0x4ABCC0; type 0x138A to the session or the kind dispatch; true)"},
    {0x004AB330, {0x83, 0xEC, 0x0C, 0xA1, 0x80}, (void *)S4R_CInputProcessor_EnterBuildingPlacement, "CInputProcessor::EnterBuildingPlacement (0x4AB330; ClearIds then the icon chains freed; mode 4; cursor shape 3; true)"},
    {0x004AE260, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendDismissSpecialists, "CInputProcessor::SendDismissSpecialists (0x4AE260; type 0x139D with a copy of the selection to the session; true)"},
    {0x004ABAD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendOrder13AFAtCursor, "CInputProcessor::SendOrder13AFAtCursor (0x4ABAD0; type 0x13AF to the session for the object at the cursor; false)"},
    {0x004AD640, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_ApplySelectionAction, "CInputProcessor::ApplySelectionAction (0x4AD640; selection by action at the cursor or the settler lookup; false)"},
    {0x004AE010, {0x6A, 0xFF, 0x68, 0xD9, 0x67}, (void *)S4R_CInputProcessor_SendMoveOrder, "CInputProcessor::SendMoveOrder (0x4AE010; selection copy in a 0x1396 logic to the net game; EmptySelection for a building; true)"},
    {0x004AE1F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CInputProcessor_SendMoveOrderMode8, "CInputProcessor::SendMoveOrderMode8 (0x4AE1F0; flags 8 buffer send then the notify and 0x59BB90; true)"},
    {0x004AE230, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CInputProcessor_SendMoveOrderWithoutPosition, "CInputProcessor::SendMoveOrderWithoutPosition (0x4AE230; count -1 then the 0x1396 buffer send; its result)"},
    {0x004ACB20, {0x6A, 0xFF, 0x68, 0xF9, 0x66}, (void *)S4R_CInputProcessor_SendCastSpell, "CInputProcessor::SendCastSpell (0x4ACB20; nearest settler by hex distance; CEvn_Logic 0x13B8 to the net game; true)"},
    {0x004AAD50, {0x6A, 0xFF, 0x68, 0xB9, 0x63}, (void *)S4R_CInputProcessor_SelectNextVehicle, "CInputProcessor::SelectNextVehicle (0x4AAD50; next settler of the table row selected and sent; false)"},
    {0x004AAF40, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SelectNextBuilding, "CInputProcessor::SelectNextBuilding (0x4AAF40; next building of the table row selected; role slot 12; false)"},
    {0x004AB0C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SelectNextBuildingOrder_B0C0, "CInputProcessor::SelectNextBuilding (0x4AB0C0; the same through the 0x426040 wrapper; role slot 12; false)"},
    {0x004AACD0, {0xA1, 0x0C, 0x4C, 0x79, 0x00}, (void *)S4R_CInputProcessor_ShowWorkingArea, "CInputProcessor::ShowWorkingArea (0x4AACD0; the first selected building marks its icon tiles; icon layer on; true)"},
    {0x00426370, {0x83, 0xEC, 0x34, 0x8B, 0x44}, (void *)S4R_CInputProcessor_MarkWorkingAreaCells, "CInputProcessor::MarkWorkingAreaCells (0x426370; icon tiles of an object into the icon map; stdcall)"},
    {0x004265F0, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_CInputProcessor_FindWorkingAreaCell, "CInputProcessor::FindWorkingAreaCell (0x4265F0; tile below distance 60 with the same owner; stdcall; bool)"},
    {0x004ABF00, {0x6A, 0xFF, 0x68, 0xB9, 0x65}, (void *)S4R_CInputProcessor_SendWorkingArea, "CInputProcessor::SendWorkingArea (0x4ABF00; the found tile of the first selected id into a CEvn_Logic 0x1389; true)"},
    {0x004AC1E0, {0x6A, 0xFF, 0x68, 0x19, 0x66}, (void *)S4R_CInputProcessor_SendTradeDestination, "CInputProcessor::SendTradeDestination (0x4AC1E0; building pairs of the cursor ring with the first building; 0x43CB10 test; 0x138D logic; slot 12; notify; true)"},
    {0x004AC9C0, {0x6A, 0xFF, 0x68, 0xD9, 0x66}, (void *)S4R_CInputProcessor_BeginBoxSelection, "CInputProcessor::BeginBoxSelection (0x4AC9C0; box of two packed positions with the 0x4B0730 count; event 0x259 to the engine; true)"},
    {0x004B0770, {0x6A, 0xFF, 0x68, 0xD8, 0x69}, (void *)S4R_CInputProcessor_PickTileObjects, "CInputProcessor::PickTileObjects (0x4B0770; objects of the tile ring of the local player and the globals; mode 1; true)"},
    {0x004AC900, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CInputProcessor_SelectAtPosition, "CInputProcessor::SelectAtPosition (0x4AC900; the settler id at the position selected with its table word; DispatchSelectedKind; true)"},
    {0x004AC6D0, {0x6A, 0xFF, 0x68, 0xB9, 0x66}, (void *)S4R_CInputProcessor_SelectPickedObject, "CInputProcessor::SelectPickedObject (0x4AC6D0; the object at the position selected or removed; DispatchSelectedKind; true)"},
    {0x004ADD40, {0x83, 0xEC, 0x14, 0x8B, 0x44}, (void *)S4R_CInputProcessor_SelectGroup, "CInputProcessor::SelectGroup (0x4ADD40; kind 1 to 10 of the object at 0x62C8DC; flagged ids appended; dispatch; false)"},
    {0x004AD160, {0x6A, 0xFF, 0x68, 0x39, 0x67}, (void *)S4R_CInputProcessor_SendSupplyPriorities, "CInputProcessor::SendSupplyPriorities (0x4AD160; owner record by 0x49CC40; two arrays; remainder; CEvn_Logic 0x13A4 to CNetGame; false)"},
    {0x004ADB00, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_SendStoreGroup, "CInputProcessor::SendStoreGroup (0x4ADB00; kind 1 to 10; up to 100 selected ids in a buffer; CEvn_Logic 0x13B1 to CNetGame; false)"},
    {0x004AEA20, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CInputProcessor_FinishBoxSelection, "CInputProcessor::FinishBoxSelection (0x4AEA20; calls the update 0x4AEA30 at its address; clears the byte at +0x34)"},
    {0x004AEA30, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_CInputProcessor_ApplyBoxSelection, "CInputProcessor::ApplyBoxSelection (0x4AEA30; keyed ids of the group appended to the selection; dispatch; group cleared)"},
    {0x004AFE90, {0x83, 0xEC, 0x1C, 0xA1, 0xA8}, (void *)S4R_CInputProcessor_ScanBuildingSites, "CInputProcessor::ScanBuildingSites (0x4AFE90; drag window of the player; clamp; commit; tile loop with sparse map nodes; base is the low byte of this)"},
    {0x004AAA80, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInputProcessor_RunUpdatePump, "CInputProcessor::RunUpdatePump (0x4AAA80; update pump: gate calls then 0x4AF680 then the event loop of the state sub-object; types inferred)"},
    {0x004AF740, {0x83, 0xEC, 0x18, 0xA1, 0xA8}, (void *)S4R_CInputProcessor_UpdateSiteCursor, "CInputProcessor::UpdateSiteCursor (0x4AF740; hover cell of the cursor; icon map nodes of the cell and its six neighbours; icon of the cell shown)"},
    {0x004AEFD0, {0x83, 0xEC, 0x10, 0xA1, 0x10}, (void *)S4R_CInputProcessor_SelectSameKindAround, "CInputProcessor::SelectSameKindAround (0x4AEFD0; spiral walk around x and y adds the ids of the matching objects of the player to the selection vector)"},
    {0x004AED70, {0x6A, 0xFF, 0x68, 0xF8, 0x68}, (void *)S4R_CInputProcessor_PickObjectIdAt, "CInputProcessor::PickObjectIdAt (0x4AED70; pick of the object id at x and y for the player; SEH frame not reproduced)"},
    {0x004AEBE0, {0x6A, 0xFF, 0x68, 0xD8, 0x68}, (void *)S4R_CInputProcessor_FindCandidateAt, "CInputProcessor::FindCandidateAt (0x4AEBE0; candidate builder: screen offsets of the query point and of each object; accepted ids to a local vector; largest map y wins; SEH frame not reproduced)"},
    {0x004AD140, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CInputProcessor_RestSign, "CInputProcessor::RestSign (0x4AD140; sign of the rest: -1 when negative else +1)"},
    {0x004B0730, {0x8B, 0x0D, 0x0C, 0x4C, 0x79}, (void *)S4R_CInputProcessor_FirstSelectedValue, "CInputProcessor::FirstSelectedValue (0x4B0730; value of the first selected object through 0x4A9790; zero when the selection is empty)"},
    {0x004B0940, {0x53, 0x8B, 0xD9, 0x8B, 0x4C}, (void *)S4R_SparseMap_InsertNode, "CInputProcessor::SparseMapInsert (0x4B0940; icon map insert: sorted row by key; unsigned keys; returns the node)"},
    {0x004AABD0, {0x51, 0x8B, 0x89, 0xB0, 0x00}, (void *)S4R_CStateGame_FetchEvent, "CStateGame::FetchEvent (0x4AABD0; event fetch of the event ring into a 0x20 byte buffer; entry fields copied at their offsets)"},
    {0x0059BAB0, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_ListDispatch, "CInputProcessor event list dispatch (0x59BAB0; append then drain: table handler per type or the error entry; tag set from the entry)"},
    {0x0059B810, {0x6A, 0xFF, 0x68, 0x3B, 0x05}, (void *)S4R_ListConstruct, "CInputProcessor event list constructor (0x59B810; buckets set to minus one; tag; sentinel; owner)"},
    {0x0059B8B0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_ListClear, "CInputProcessor event list clear (0x59B8B0; frees the table; the nodes and the sentinel; records not freed)"},
    {0x0059B990, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_ListFindFree, "CInputProcessor event list free slot (0x59B990; hash probe for an entry with index minus one; -1 when full)"},
    {0x0059BB90, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_ListForward, "CInputProcessor event list forwarder (0x59BB90; stdcall; appends the first and second arguments; the caller ecx is the list)"},
    {0x004A9790, {0x8B, 0x4C, 0x24, 0x04, 0x85}, (void *)S4R_CInputProcessor_ObjectValue, "CInputProcessor object value (0x4A9790; zero for a null object; else the value through 0x4A9710 of kind; word and flags)"},
    {0x004A97C0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CInputProcessor_ObjectValueOfId, "CInputProcessor object value of an id (0x4A97C0; zero for an id of zero or less; else the value of the object of the id)"},
    {0x00475090, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CInputProcessor_ForwardFixed4749F0, "CInputProcessor fixed-object forwarder to 0x4749F0 (0x475090; cdecl; ecx is the global 0x733B00)"},
    {0x004750B0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CInputProcessor_ForwardFixed474B50, "CInputProcessor fixed-object forwarder to 0x474B50 (0x4750B0; cdecl; ecx is the global 0x733B00)"},
    {0x00426AB0, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CInputProcessor_ForwardConstant443A40, "CInputProcessor entity forwarder to 0x443A40 (0x426AB0; cdecl; constant first argument 0x7945C0; object of the id as ecx)"},
    {0x004B2080, {0x32, 0xC0, 0x53, 0x33, 0xD2}, (void *)S4R_FlagOr1C24, "flag helper (0x4B2080; thiscall; OR of nine bytes at +0x1C in al)"},
    {0x004B16D0, {0xA1, 0x24, 0x4F, 0x79, 0x00}, (void *)S4R_TableFlagOr1C24, "flag table forwarder (0x4B16D0; stdcall; table 0x794F24 element of the index as ecx to 0x4B2080)"},
    {0x004A9710, {0x83, 0x7C, 0x24, 0x04, 0x08}, (void *)S4R_CInputProcessor_InfoValue, "CInputProcessor info value (0x4A9710; a1 == 8 gives 0x10000; else a jump table on the selector: 0; 0x30000 + selector; 0x30000; (a2 + 0x200) << 8; 0x40000; 0x50000; above 11 gives 0)"},
    {0x004B1BF0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_NodeLookup4B1BF0, "node lookup (0x4B1BF0; thiscall on the container; one argument; kind 0x20 or 0x21 selects the list head; returns node+8 for the key of the object or 0)"},
    {0x00458000, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_FindOwnedObjectAtCursor458000, "owned object at the cursor (0x458000; cdecl; no arguments; returns the object index)"},
    {0x004B2370, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_Vector8InsertN, "msvc6 vector insert of count 8-byte copies of a value at pos (0x4B2370; thiscall; ret 12; in place or reallocation)"},
    {0x004B1F20, {0x6A, 0xFF, 0x68, 0xD8, 0x6A}, (void *)S4R_CollectFlagged4B1F20, "CInputProcessor flagged entries of a list (0x4B1F20; thiscall; out struct and kind; ret 8; returns out; SEH frame not reproduced)"},
    {0x004B1C50, {0x6A, 0xFF, 0x68, 0x98, 0x6A}, (void *)S4R_CollectByKey4B1C50, "collected slots of the node found by key (0x4B1C50; thiscall on the container; out and obj; ret 8; returns out; SEH frame not reproduced)"},
    {0x004B0CB0, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)S4R_CollectByTable4B0CB0, "collector by table entry (0x4B0CB0; stdcall; out and obj; ret 8; container from table 0x794F24 by the high nibble of obj+0x20; returns out)"},
    {0x004B1920, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_ScanFlagged4B1920, "scan of collected slots for a key (0x4B1920; thiscall on the caller ecx; key and flag; returns 0 or 1)"},
    {0x004B1980, {0x8B, 0x44, 0x24, 0x0C, 0x83}, (void *)S4R_ScanFlagged4B1980, "scan of collected slots for a key with out (0x4B1980; thiscall on the caller ecx; out, key and flag; returns 0 or 1)"},
    {0x004B1DC0, {0x6A, 0xFF, 0x68, 0xB8, 0x6A}, (void *)S4R_CollectTagged4B1DC0, "collected slots with tag 8 (0x4B1DC0; thiscall; out and kind; ret 8; returns out; SEH frame not reproduced)"},
    {0x004B1AE0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_RemoveNodeByKey4B1AE0, "removal of a node by key from a list (0x4B1AE0; thiscall; obj; ret 4; eax not reproduced)"},
    {0x004B1720, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_RemoveFromTable4B1720, "removal of an object from its container table (0x4B1720; stdcall; obj; ret 4)"},
    {0x004B17C0, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)S4R_ForwardSlotWord4B17C0, "slot word of an object in its table container (0x4B17C0; stdcall; index, obj, flag; ret 0xC; returns 0 for null obj)"},
    {0x004B2130, {0x68, 0x68, 0x01, 0x00, 0x00}, (void *)S4R_NewListNode4B2130, "new list node of 0x168 bytes linked to first and second (0x4B2130; stdcall; ret 8; returns the node)"},
    {0x004B1750, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)S4R_SetSlotPairByTable4B1750, "slot pair of an object in the table container at index (0x4B1750; stdcall; index, obj, slot index, value; ret 0x10)"},
    {0x004B1780, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CycleSlotPair4B1780, "cycled slot pair of an object (0x4B1780; stdcall; index, obj, flag; ret 0xC)"},
    {0x004B2160, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_VectorDwordInsertN, "msvc6 vector insert of count dwords (0x4B2160; thiscall; pos, count, value pointer; ret 0xC)"},
    {0x004B0AA0, {0x51, 0x8A, 0x44, 0x24, 0x03}, (void *)S4R_InitTables4B0AA0, "initial state of the container tables (0x4B0AA0; cdecl; one byte flag; no return value)"},
    {0x004B0AD0, {0x51, 0x8A, 0x0D, 0x18, 0x4F}, (void *)S4R_ReleaseTables4B0AD0, "release of the container table block (0x4B0AD0; cdecl; no arguments; no return value)"},
    {0x004B19E0, {0x8B, 0x54, 0x24, 0x04, 0x81}, (void *)S4R_LinkBlockNode4B19E0, "link of a block node by kind 0x20 or 0x21 (0x4B19E0; thiscall; src; ret 4; no SEH frame)"},
    {0x004B17F0, {0x8B, 0x44, 0x24, 0x04, 0xB2}, (void *)S4R_CompareObjectsGrid4B17F0, "grid comparison of two objects by id (0x4B17F0; stdcall; two ids; ret 8)"},
    {0x004B0CF0, {0x6A, 0xFF, 0x68, 0x20, 0x6A}, (void *)S4R_FindMatchedId4B0CF0, "matched id search over two collections (0x4B0CF0; stdcall; a1, a2, a3; ret 0xC; returns an id or 0; SEH frame not reproduced)"},
    {0x004AA550, {0x51, 0x53, 0x56, 0x8B, 0xF1}, (void *)S4R_ResetEventTables4AA550, "reset of the event tables and rebuild of the event list (0x4AA550; thiscall; no stack argument; ret 0; the dead write to the first stack slot is not reproduced)"},
    {0x004B1190, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_InitTables4B1190, "one-time build of the block table (0x4B1190; cdecl; no arguments; SEH frame not reproduced; kind byte set to 0)"},
    {0x004AFB20, {0x83, 0xEC, 0x2C, 0xA1, 0xA8}, (void *)S4R_CInputProcessor_TileWindowStep4AFB20, "CInputProcessor::TileWindowStep (0x4AFB20; drag step of the tile window: corners; clamps; row scan with kind check and icon nodes)"},
    {0x00441CD0, {0x55, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CountZeroSlotEntries441CD0, "count of table entries with a zero slot getter (0x441CD0; thiscall; no arguments)"},
    {0x0043DEE0, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_SumMatchedSlots43DEE0, "sum of virtual slot results of matching table entries (0x43DEE0; thiscall; one index argument; ret 4)"},
    {0x00420470, {0x8B, 0x51, 0x04, 0x85, 0xD2}, (void *)S4R_VectorCount420470, "element count of a vector object (0x420470; thiscall; no arguments; ret 0)"},
    {0x00427DD0, {0x8B, 0x54, 0x24, 0x10, 0x33}, (void *)S4R_CallSiteKind427DD0, "site kind dispatch (0x427DD0; stdcall; x, row, player, kind; ret 0x10; calls 0x428440 with 0x1F or 0x20)"},
    {0x00523020, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)S4R_RowMaskConflict523020, "row mask conflict test (0x523020; stdcall; x, y, row count, row words, mask; ret 0x14)"},
    {0x00428440, {0x83, 0xEC, 0x60, 0x53, 0x55}, (void *)S4R_SiteSearch428440, "site search (0x428440; stdcall; x y player kind state; ret 0x14; recursive)"},
    {0x004B20F0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)S4R_CopyDwordsToVector4B20F0, "copy of dwords to a vector end (0x4B20F0; thiscall on the vector; dest and src; ret 8; returns dest)"},
    {0x004B25C0, {0x57, 0x8B, 0x7C, 0x24, 0x08}, (void *)S4R_CopyBlock4B25C0, "copy of 0x58 dwords (0x4B25C0; cdecl; dst and src; no return value)"},
    {0x004B1B90, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_SetSlotPair4B1B90, "set slot pair of an object in its container (0x4B1B90; thiscall on the caller ecx; obj, index, value; ret 0xC)"},
    {0x004B1BC0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_SlotWord4B1BC0, "slot word of an object in its container (0x4B1BC0; thiscall on the container; obj, index; ret 8)"},
    {0x004A99F0, {0x6A, 0xFF, 0x68, 0x5B, 0x63}, (void *)S4R_CInputProcessor_BuildEventList, "CInputProcessor::BuildEventList (0x4A99F0; builds the event list at +8 and inserts the 148 handler entries; SEH frame not reproduced)"},
    {0x0059B920, {0x55, 0x57, 0x8B, 0xE9, 0x6A}, (void *)S4R_ListAppend, "CInputProcessor event list append (0x59B920; record and node at the tail; count plus one)"},
    {0x0059B9F0, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_ListLookup, "CInputProcessor event list lookup (0x59B9F0; hash probe under the current tag; -1 when none)"},
    {0x0059BA60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_ListInsert, "CInputProcessor event list insert (0x59BA60; hash probe for a free entry; nothing when full)"},
    {0x0041E3F0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_SUShortVector_InsertN, "util::SUShortVector::InsertN (0x41E3F0; fill insert of uint16 vectors)"},
    {0x00455660, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CSettlers_Report, "CSettlers::Report"},
    {0x0046C610, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CFerrySearch_Find, "CFerrySearch::Find"},
    {0x00452E80, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CEventHelper_Take, "CEventHelper::Take"},
    {0x00413E30, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEntityTask_Copy, "CEntityTask::Copy"},
    {0x00413EB0, {0xA1, 0x28, 0xC7, 0x62, 0x00}, (void *)S4R_CEntityTask_ReturnGlobal62C728, "CEntityTask::ReturnGlobal62C728 (slot 0; 0x413EB0; reads the global 0x62C728)"},
    {0x00472E00, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CEntityTask_Write, "CEntityTask::Write"},
    {0x004095F0, {0x8B, 0x41, 0x04, 0x8B, 0x15}, (void *)S4R_PersistenceRegistry_LowerBound, "PersistenceRegistry::LowerBound", true},
    {0x004088D0, {0x83, 0xEC, 0x08, 0x8D, 0x44}, (void *)S4R_PersistenceRegistry_ReadObject, "PersistenceRegistry::ReadObject"},
    {0x00470C70, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_ObjectBase_RegisterForLogicUpdate, "ObjectBase::RegisterForLogicUpdate"},
    {0x00470CA0, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_ObjectBase_UnregisterFromLogicUpdate, "ObjectBase::UnregisterFromLogicUpdate"},
    {0x004729F0, {0x8B, 0x41, 0x14, 0xF6, 0xC4}, (void *)S4R_ObjectBase_UnregisterUnlessHeld, "ObjectBase::UnregisterUnlessHeld"},
    {0x00462AE0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBuilding_ReleaseSettler, "CBuilding::ReleaseSettler"},
    {0x00455550, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CMapObjectMgr_ReleaseId, "CMapObjectMgr::ReleaseId"},
    {0x004632A0, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_CGarrisonSlotList_CopyDown, "CGarrisonSlotList::CopyDown"},
    {0x00449C20, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CFleeRole_Construct, "CFleeRole::Construct"},
    {0x004580B0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_CLookupResult_TakeFrom, "CLookupResult::TakeFrom"},
    {0x004B9020, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_CountEvent, "CStatistic::CountEvent", true},
    {0x004B9820, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CStatistic_CountKindTable1, "CStatistic::CountKindTable1 (0x4B9820)", true},
    {0x004B98C0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CStatistic_CountKindTable2, "CStatistic::CountKindTable2 (0x4B98C0)", true},
    {0x004B99A0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_CountKindTable3, "CStatistic::CountKindTable3 (0x4B99A0)", true},
    {0x004B9A40, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_CountKindTable4, "CStatistic::CountKindTable4 (0x4B9A40)", true},
    {0x004551D0, {0x6A, 0xFF, 0x68, 0x2E, 0x38}, (void *)S4R_CSettlers_AddSettler, "CSettlers::AddSettler"},
    {0x00455860, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CSettlers_CountSettler, "CSettlers::CountSettler"},
    {0x00455740, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CSettlers_PlaceSettler, "CSettlers::PlaceSettler"},
    {0x00455E70, {0x55, 0x8B, 0xEC, 0x64, 0xA1}, (void *)S4R_CSettlers_CreateRole, "CSettlers::CreateRole"},
    {0x00453640, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CSettler_AllocBlock, "CSettler::AllocBlock"},
    {0x004635C0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)S4R_CGarrisonPlanList_CopyDown, "CGarrisonPlanList::CopyDown"},
    {0x00462FF0, {0x83, 0xEC, 0x0C, 0x8B, 0x41}, (void *)S4R_CGarrisonSlotList_InsertN, "CGarrisonSlotList::InsertN"},
    {0x004632F0, {0x83, 0xEC, 0x0C, 0x8B, 0x51}, (void *)S4R_CGarrisonPlanList_InsertN, "CGarrisonPlanList::InsertN"},
    {0x00466350, {0xA1, 0x50, 0x8A, 0x77, 0x00}, (void *)S4R_CJobGate_Assign, "CJobGate::Assign"},
    {0x00466C10, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CJobGate_CanAdd, "CJobGate::CanAdd"},
    {0x00467020, {0x83, 0xEC, 0x0C, 0x8B, 0x51}, (void *)S4R_CJobRecordList_InsertN, "CJobRecordList::InsertN"},
    {0x004672F0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CJobRecord_CopyFrom, "CJobRecord::CopyFrom", true},
    {0x00444AA0, {0x66, 0x8B, 0x44, 0x24, 0x04}, (void *)S4R_ISettlerRole_SetWord22, "ISettlerRole::SetWord22"},
    {0x00459630, {0x83, 0xEC, 0x10, 0x8B, 0x44}, (void *)S4R_ISettlerRole_FindCellNear, "ISettlerRole::FindCellNear"},
    {0x00459750, {0x66, 0x83, 0x79, 0x20, 0x00}, (void *)S4R_ISettlerRole_CheckGoal, "ISettlerRole::CheckGoal"},
    {0x00452F40, {0x55, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_ISettlerRole_WalkCheck, "ISettlerRole::WalkCheck"},
    {0x00458CE0, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_ISettlerRole_WalkStep, "ISettlerRole::WalkStep"},
    {0x00474310, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_ISettlerRole_LookupWalkRecord, "ISettlerRole::LookupWalkRecord"},
    {0x00459790, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_ISettlerRole_ReleaseKind, "ISettlerRole::ReleaseKind"},
    {0x00459470, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_ISettlerRole_ReleaseBase, "ISettlerRole::ReleaseBase"},
    {0x00451650, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CPioneerRole_HandleEvent, "CPioneerRole::HandleEvent"},
    {0x004513E0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CPioneerRole_LogicUpdate, "CPioneerRole::LogicUpdate"},
    {0x00450E20, {0xB8, 0x0B, 0x00, 0x00, 0x00}, (void *)S4R_CPioneerRole_ReturnEleven, "CPioneerRole::ReturnEleven (slot 18; 0x450E20; returns 11)"},
    {0x00450E30, {0xA1, 0xC4, 0x9F, 0x62, 0x00}, (void *)S4R_CPioneerRole_ReturnGlobal629FC4, "CPioneerRole::ReturnGlobal629FC4 (slot 0; 0x450E30; reads the global 0x629FC4)"},
    {0x0044F3D0, {0x83, 0xEC, 0x08, 0xA1, 0x04}, (void *)S4R_CHouseWorkerRole_LogicUpdate, "CHouseWorkerRole::LogicUpdate"},
    {0x0044EEC0, {0xA1, 0xE8, 0x9C, 0x62, 0x00}, (void *)S4R_CHouseWorkerRole_TypeId, "CHouseWorkerRole::TypeId (vtable slot 0; 0x44EEC0)"},
    {0x0044E8E0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHJBRole_Slot17, "CHJBRole::Slot17 (vtable slot 17; 0x44E8E0)"},
    {0x004F70C0, {0xC7, 0x05, 0xFC, 0x27, 0x7D}, (void *)S4R_CEcoManager_ClearSingleton, "CEcoManager::ClearSingleton (0x4F70C0)"},
    {0x004FAEE0, {0xA1, 0x04, 0x28, 0x7D, 0x00}, (void *)S4R_CEcoManager_DecrementLiveCount, "CEcoManager::DecrementLiveCount (0x4FAEE0)"},
    {0x00578CF0, {0x8A, 0x81, 0xA7, 0x04, 0x00}, (void *)S4R_CGameSettings_Get4A7, "CGameSettings::Get4A7 (0x578CF0)"},
    {0x00518150, {0x8B, 0x41, 0x08, 0x8B, 0x4C}, (void *)S4R_CAIWatchTowers_InUse, "CAIWatchTowers::InUse (0x518150)"},
    {0x00518110, {0x8B, 0x41, 0x08, 0x40, 0x89}, (void *)S4R_CAIWatchTowers_AllocateIndex, "CAIWatchTowers::AllocateIndex (0x518110)"},
    {0x004B9610, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWord8, "CStatistic::PlayerWord8 (0x4B9610)"},
    {0x005149F0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CAITaskForce_TestFlagMode, "CAITaskForce::TestFlagMode (0x5149F0)"},
    {0x00514760, {0x8B, 0x51, 0x08, 0x56, 0x8B}, (void *)S4R_CAITaskForce_SetSubtype, "CAITaskForce::SetSubtype (0x514760)"},
    {0x004B9220, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWord220, "CStatistic::PlayerWord220 (0x4B9220)"},
    {0x004B94A0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWord760, "CStatistic::PlayerWord760 (0x4B94A0)"},
    {0x00515C40, {0x8B, 0x41, 0x58, 0x8B, 0x51}, (void *)S4R_CAITaskForceEx_PopTarget, "CAITaskForceEx::PopTarget (0x515C40)"},
    {0x004B98A0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_Kind1ByAttackerTotal, "CStatistic::PlayerKind1ByAttackerTotal (0x4B98A0)"},
    {0x004B9940, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_Kind1ByOwnerTotal, "CStatistic::PlayerKind1ByOwnerTotal (0x4B9940)"},
    {0x004B9B20, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_MaxDisplayStrength, "CStatistic::PlayerMaxDisplayStrength (0x4B9B20)"},
    {0x004B9A20, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_Kind24ByAttackerTotal, "CStatistic::PlayerKind24ByAttackerTotal (0x4B9A20)"},
    {0x004B9AC0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_Kind24ByOwnerTotal, "CStatistic::PlayerKind24ByOwnerTotal (0x4B9AC0)"},
    {0x004B9B90, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWord1068, "CStatistic::PlayerWord1068 (0x4B9B90)"},
    {0x005194A0, {0x33, 0xC0, 0xA3, 0xE0, 0x79}, (void *)S4R_CAStar64_ResetOpen_5194A0, "CAStar64::ResetOpen (0x5194A0)"},
    {0x005085E0, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CAIMain_SetTickValue_5085E0, "CAIMain::SetTickValue (0x5085E0)"},
    {0x0050BBC0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_SAIKindIterator_Init, "game::ai::darktribe::SAIKindIterator::Init (0x50BBC0)"},
    {0x0050BB70, {0x8B, 0xD1, 0x56, 0xBE, 0x01}, (void *)S4R_CBitCursor_Start, "game::ai::CBitCursor::Start (0x50BB70)"},
    {0x0050BB90, {0x8B, 0x41, 0x0C, 0x8B, 0x51}, (void *)S4R_CBitCursor_Advance, "game::ai::CBitCursor::Advance (0x50BB90)"},
    {0x0050C330, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CBuildingKindCursor_Begin, "game::ai::CBuildingKindCursor::Begin (0x50C330)"},
    {0x0050C370, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CBuildingKindCursor_Next, "game::ai::CBuildingKindCursor::Next (0x50C370)"},
    {0x00426090, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuildingLists_NextObject, "game::buildings::CBuildingLists::NextObject (0x426090)"},
    {0x00426040, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuildingLists_CurrentObject, "game::buildings::CBuildingLists::CurrentObject (0x426040)"},
    {0x00509650, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_FindPathCost, "game::astar::FindPathCost (0x509650)"},
    {0x0050DE60, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_WeightPolynomials_Sum, "game::astar::WeightPolynomials::Sum (0x50DE60)"},
    {0x0051D530, {0x81, 0xEC, 0x04, 0x01, 0x00}, (void *)S4R_RangeTally_Count, "game::astar::RangeTally::Count (0x51D530)"},
    {0x0051D740, {0x81, 0xEC, 0x3C, 0x01, 0x00}, (void *)S4R_RangeTally_CountLinked, "game::astar::RangeTally::CountLinked (0x51D740)"},
    {0x005108A0, {0x83, 0xEC, 0x28, 0x55, 0x56}, (void *)S4R_CAINormalSectorAI_CellTally, "game::ai::sectors::CAINormalSectorAI::CellTally (0x5108A0)"},
    {0x0050B500, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAIKeyedRecordList_PrintStub, "game::ai::sectors::CAIKeyedRecordList::PrintStub (0x50B500)"},
    {0x00516250, {0x83, 0x79, 0x04, 0x06, 0x0F}, (void *)S4R_CAITaskForceSquad_CallNotSixFlag, "game::ai::taskforce::CAITaskForceSquad::CallNotSixFlag (0x516250)"},
    {0x00515DA0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CAITaskForceSquad_PartnerTest, "game::ai::taskforce::CAITaskForceSquad::PartnerTest (0x515DA0)"},
    {0x00512530, {0x83, 0xEC, 0x10, 0x53, 0x56}, (void *)S4R_CAINormalSectorAI_CollectSectorObjects, "game::ai::sectors::CAINormalSectorAI::CollectSectorObjects (0x512530)"},
    {0x005089C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_BuildingCellSectorIs, "game::ai::BuildingCellSectorIs (0x5089C0)"},
    {0x00510C90, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CAISectorAI_NotifyChain, "sectors::CAISectorAI::NotifyChain (0x510C90)"},
    {0x00426310, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CBuilding_IsTypeGroupA, "game::simulation::CBuilding::IsTypeGroupA (0x426310)"},
    {0x0051EDF0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_TileRecord_CopyWordBlock, "game::map::TileRecord::CopyWordBlock (0x51EDF0; returns the length in eax)"},
    {0x0050E890, {0xA1, 0xC0, 0x5E, 0x80, 0x00}, (void *)S4R_CAIMain_StepCursor, "game::ai::CAIMain::StepCursor (0x50E890)"},
    {0x00509690, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CAIMain_PlayerStatValueA, "game::ai::CAIMain::PlayerStatValueA (0x509690)"},
    {0x0040E100, {0x8B, 0xD1, 0x57, 0xB9, 0x83}, (void *)S4R_CDecoObjects_ClearCells, "game::simulation::CDecoObjects::ClearCells (0x40E100)"},
    {0x0048ED40, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_SupplyKindEntry_CopyEntry, "game::ecosector::supply::SupplyKindEntry::CopyEntry (0x48ED40)"},
    {0x004262E0, {0x8B, 0x4C, 0x24, 0x04, 0x8D}, (void *)S4R_CBuilding_StateTest, "game::simulation::CBuilding::StateTest (0x4262E0)"},
    {0x00401C40, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CPile_SetCellWord, "game::simulation::CPile::SetCellWord (0x401C40)"},
    {0x0049E800, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_ByteCopy, "util::CopyBytes (0x49E800; stdcall; ret 0xC)"},
    {0x00442720, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_WordCopy, "util::CopyWords (0x442720; stdcall; ret 0xC)"},
    {0x00402D70, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CObjectList_KindOneIdOrZero, "game::simulation::CObjectList::KindOneIdOrZero (0x402D70)"},
    {0x0041A5C0, {0x8A, 0x41, 0x45, 0x8A, 0x51}, (void *)S4R_CPile_HasAvailable, "game::simulation::CPile::HasAvailable (0x41A5C0; thiscall; ret 8)"},
    {0x004687D0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CTransportShip_SetIdA8, "game::simulation::CTransportShip::SetIdA8 (0x4687D0; thiscall; ret 4)"},
    {0x004688A0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CTransportShip_SetIdAC, "game::simulation::CTransportShip::SetIdAC (0x4688A0; thiscall; ret 4)"},
    {0x0041CDA0, {0x8B, 0x41, 0x10, 0xC3, 0x90}, (void *)S4R_CTradePileRole_Field10, "game::roles::piles::CTradePileRole::Field10 (0x41CDA0; thiscall; ret 0)"},
    {0x004E7370, {0x8B, 0x41, 0x08, 0x89, 0x41}, (void *)S4R_CRingBuffer_CEvn_Logic_SaveHead, "CRingBuffer_CEvn_Logic::SaveHead (0x4E7370; thiscall; ret 0)"},
    {0x004E7380, {0x8B, 0x41, 0x10, 0x8B, 0x51}, (void *)S4R_CRingBuffer_CEvn_Logic_SavedHeadIsNotTail, "CRingBuffer_CEvn_Logic::SavedHeadIsNotTail (0x4E7380; thiscall; ret 0)"},
    {0x0048E5B0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CSupplyKindTable_Leftmost, "game::ecosector::supply::CSupplyKindTable::Leftmost (0x48E5B0; cdecl; ret 0)"},
    {0x004F0470, {0xA1, 0x00, 0xD5, 0x65, 0x00}, (void *)S4R_CMapCheck_FillTable, "CMapCheck::FillTable (0x4F0470; cdecl; ret 0)"},
    {0x004083E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)io::stream::S4R_CMemStream_Checksum, "io::stream::CMemStream::Checksum (0x4083E0; thiscall; ret 4)"},
    {0x00413240, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CTree_ResolveWord0C, "game::simulation::CTree::ResolveWord0C (0x413240; thiscall; ret 4)"},
    {0x0050ABD0, {0x8B, 0x54, 0x24, 0x04, 0x8D}, (void *)game::ai::S4R_CAIAreaTable_ClearEntry, "game::ai::CAIAreaTable::ClearEntry (0x50ABD0; thiscall; ret 4)"},
    {0x00444650, {0x53, 0x56, 0x57, 0x8B, 0xB9}, (void *)S4R_CWorkUpBuildingRole_AllIdsAmountAboveByte46, "game::roles::buildings::CWorkUpBuildingRole::AllIdsAmountAboveByte46 (0x444650; thiscall; ret 4)"},
    {0x004129A0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CStone_StepAndDraw, "CStone::StepAndDraw (slot 5; 0x4129A0)"},
    {0x004E7340, {0x8B, 0x41, 0x08, 0x8B, 0x51}, (void *)S4R_CRingBuffer_CEvn_Logic_TakeHeadEntry, "CRingBuffer_CEvn_Logic::TakeHeadEntry (0x4E7340; thiscall; ret 0)"},
    {0x004E7360, {0x8B, 0x41, 0x08, 0x8B, 0x51}, (void *)S4R_CRingBuffer_CEvn_Logic_HeadIsNotTail, "CRingBuffer_CEvn_Logic::HeadIsNotTail (0x4E7360; thiscall; ret 0)"},
    {0x004547B0, {0x8A, 0x51, 0x20, 0x56, 0x83}, (void *)S4R_CSettler_AddHealthCapped, "game::simulation::CSettler::AddHealthCapped (0x4547B0; thiscall; ret 4)"},
    {0x004F2F30, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CRandomMaps_ReturnDword0CIfFlag04, "CRandomMaps::ReturnDword0CIfFlag04 (0x4F2F30; thiscall; ret 0)"},
    {0x004F2F40, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04, "CRandomMaps::ReturnDword08Plus0xC4IfFlag04 (0x4F2F40; thiscall; ret 0)"},
    {0x004E3AE0, {0x8B, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CErrorMessages_ReadCode, "CErrorMessages::ReadCode (0x4E3AE0; fastcall; ret 0)"},
    {0x004FDFD0, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)S4R_CEcoTreeNode_FirstNullChildIndex, "game::ecosector::CEcoTreeNode::FirstNullChildIndex (0x4FDFD0; thiscall; ret 0)"},
    {0x0048C350, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CBuildingSupplyPriority_MapHeadAddress_48C350, "game::ecosector::supply::CBuildingSupplyPriority::MapHeadAddress (0x48C350; thiscall; ret 0)"},
    {0x0048C360, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CBuildingSupplyPriority_MapHeadAddress_48C360, "game::ecosector::supply::CBuildingSupplyPriority::MapHeadAddress (0x48C360; thiscall; ret 0)"},
    {0x00414250, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CWalking_SetPos, "game::movement::CWalking SetPos (pos at +0x18; thiscall; ret 4)"},
    {0x004142B0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CWalking_SetStepCount, "game::movement::CWalking SetStepCount (+0x24; thiscall; ret 4)"},
    {0x00414320, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CWalking_SetNextPos, "game::movement::CWalking SetNextPos (+0x2C; thiscall; ret 4)"},
    {0x00414310, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CWalking_SetStateFlags, "game::movement::CWalking SetStateFlags (+0x30; thiscall; ret 4)"},
    {0x0041BF20, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_IPileRole_ListWhenFlagged, "game::roles::IPileRole::ListWhenFlagged (0x41BF20; thiscall; ret 4)"},
    {0x0041BEF0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_IPileRole_UnlistWhenEmpty, "game::roles::IPileRole::UnlistWhenEmpty (0x41BEF0; thiscall; ret 4)"},
    {0x0041B1C0, {0xC7, 0x41, 0x18, 0x00, 0x00}, (void *)S4R_CPileManager_ClearCreations, "game::simulation::CPileManager::ClearCreations (0x41B1C0; thiscall; ret 0)"},
    {0x00402D90, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CObjectList_KindEightIdOrZero, "game::simulation::CObjectList::KindEightIdOrZero (0x402D90; cdecl; ret 0)"},
    {0x004B7A00, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CObjectList_SettlerWithField14Bit2000000, "game::simulation::CObjectList::SettlerWithField14Bit2000000 (0x4B7A00; cdecl; ret 0)"},
    {0x004454E0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CCarrierRole_MakeWalker, "game::roles::settlers::CCarrierRole::MakeWalker (0x4454E0; thiscall; ret 4)"},
    {0x0044FAA0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CHunterRole_MakeWalker, "game::roles::settlers::CHunterRole::MakeWalker (0x44FAA0; thiscall; ret 4)"},
    {0x004512E0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CPioneerRole_MakeWalker, "game::roles::settlers::CPioneerRole::MakeWalker (0x4512E0; thiscall; ret 4)"},
    {0x004506D0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CMushroomFarmerRole_MakeWalker, "game::roles::settlers::CMushroomFarmerRole::MakeWalker (0x4506D0; thiscall; ret 4)"},
    {0x00452100, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CPriestRole_MakeWalker, "game::roles::settlers::CPriestRole::MakeWalker (0x452100; thiscall; ret 4)"},
    {0x004504B0, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_ISettlerRole_Word22ObjectPos, "game::roles::ISettlerRole::Word22ObjectPos (0x4504B0; thiscall; ret 0)"},
    {0x00452AC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CSaboteurRole_BeginWalk, "game::roles::settlers::CSaboteurRole::BeginWalk (0x452AC0; thiscall; ret 4)"},
    {0x00433271, {0x33, 0xC0, 0x8A, 0x81, 0x80}, (void *)S4R_CMilitaryBuildingRole_ReturnField180, "game::roles::buildings::CMilitaryBuildingRole::ReturnField180 (0x433271; thiscall; ret 4)"},
    {0x0046B300, {0x57, 0x8B, 0x7C, 0x24, 0x0C}, (void *)S4R_CEntityTask_FillRange, "game::tasks::CEntityTask::FillRange (0x46B300; stdcall; ret 0xC)"},
    {0x004B7A90, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CObjectList_BuildingOfGroupWithoutField14Bit4000000, "game::simulation::CObjectList::BuildingOfGroupWithoutField14Bit4000000 (0x4B7A90; cdecl; ret 0)"},
    {0x0042B2A0, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_CBuildingSiteRole_SetSiteSlotAndSize, "game::roles::buildings::CBuildingSiteRole::SetSiteSlotAndSize (0x42B2A0; thiscall; ret 8)"},
    {0x0041BF80, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_IPileRole_RemoveWhenEmpty, "game::roles::IPileRole::RemoveWhenEmpty (0x41BF80; thiscall; ret 8)"},
    {0x0041C020, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_IPileRole_ReseatInCellList, "game::roles::IPileRole::ReseatInCellList (0x41C020; thiscall; ret 0xC)"},
    {0x0041BF50, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_IPileRole_FamilyListStep, "game::roles::IPileRole::FamilyListStep (0x41BF50; thiscall; ret 8)"},
    {0x00432F40, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CMilitaryBuildingRole_BaseStep, "game::roles::buildings::CMilitaryBuildingRole::BaseStep (0x432F40; thiscall; ret 4)"},
    {0x0046B2C0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CEntityTask_CopyRange, "game::tasks::CEntityTask::CopyRange (0x46B2C0; stdcall; ret 0xC)"},
    {0x004F1C30, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CMapGeneratorHost_SetTablePair, "CMapGeneratorHost::SetTablePair (0x4F1C30; thiscall; ret 0xC)"},
    {0x00431150, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIConfigInt_Construct, "game::ai::config::CAIConfigInt::Construct (0x431150; thiscall; ret 8)"},
    {0x00572E40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CClientList_ScalarDeleting, "CClientList::ScalarDeleting (0x572E40; thiscall; ret 4)"},
    {0x00514690, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAITaskForce_Construct, "game::ai::taskforce::CAITaskForce::Construct (0x514690; thiscall; ret 0x10)"},
    {0x00516480, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CAITaskForceSquad_Construct, "game::ai::taskforce::CAITaskForceSquad::Construct (0x516480; thiscall; ret 0xC)"},
    {0x00516A80, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CAITaskForcePriests_Construct, "game::ai::taskforce::CAITaskForcePriests::Construct (0x516A80; thiscall; ret 0xC)"},
    {0x0041F880, {0x8A, 0x41, 0x20, 0x56, 0x24}, (void *)S4R_CBuilding_AfterLoadStep, "game::simulation::CBuilding::AfterLoadStep (0x41F880; thiscall; ret 0)"},
    {0x004B91A0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_CountPlayerSlot, "game::statistics::CStatistic::CountPlayerSlot (0x4B91A0; thiscall; ret 8)"},
    {0x0040EA50, {0x8B, 0x4C, 0x24, 0x04, 0x85}, (void *)S4R_CDecoObjects_DeleteCellObject, "game::simulation::CDecoObjects::DeleteCellObject (0x40EA50; stdcall; ret 4)"},
    {0x00508F80, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CPlayerManager_Race, "game::CPlayerManager::Race (0x508F80; cdecl; ret 0)"},
    {0x00426100, {0x8B, 0x54, 0x24, 0x0C, 0x56}, (void *)S4R_CBuildingLists_PushFront, "game::buildings::CBuildingLists::PushFront (0x426100; thiscall; ret 0xC)"},
    {0x00426D90, {0x83, 0xEC, 0x0C, 0x8B, 0x54}, (void *)S4R_CBuildingLists_SiteHeightError426D90, "CBuildingLists::SiteHeightError (0x426D90; thiscall; six args; ret 0x18)"},
    {0x00427E30, {0x83, 0xEC, 0x24, 0x53, 0x55}, (void *)S4R_CBuildingLists_SiteFit427E30, "CBuildingLists::SiteFit (0x427E30; thiscall; five args; ret 0x14)"},
    {0x00427610, {0x83, 0xEC, 0x38, 0xA1, 0xA8}, (void *)S4R_CBuildingLists_FindSite427610, "CBuildingLists::FindSite427610 (0x427610; thiscall; five args x y player kind mode; ret 0x14)"},
    {0x00424750, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBuildingLists_PlaceBuilding424750, "CBuildingLists::PlaceBuilding (0x424750; thiscall; five args; ret 0x14; frame cleanups not modelled)"},
    {0x00428B90, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CBuildingLists_AddManakopterHall428B90, "CBuildingLists::AddManakopterHall (0x428B90; thiscall; two args; ret 8)"},
    {0x00426250, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_CBuildingLists_AddToCounter426250, "CBuildingLists::AddToCounter (0x426250; thiscall; four args; ret 0x10)"},
    {0x004B92C0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_Add4B92C0, "Add4B92C0 (0x4B92C0; thiscall on 0x795938; three args; ret 0xC; calls 0x4B9FC0)"},
    {0x00424AF0, {0x55, 0x8B, 0xEC, 0x64, 0xA1}, (void *)S4R_CBuildingLists_CreateRole424AF0, "CBuildingLists::CreateRole (0x424AF0; cdecl; three args; ret 0; SEH frame not modelled)"},
    {0x00428D10, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_RoleBaseConstruct428D10, "RoleBaseConstruct (0x428D10; thiscall; no args; ret 0; calls 0x429A30)"},
    {0x00429A30, {0x33, 0xC0, 0x66, 0x89, 0x41}, (void *)S4R_RoleClearFields429A30, "RoleClearFields (0x429A30; thiscall; no args; ret 0)"},
    {0x00425D50, {0x83, 0xEC, 0x28, 0x8B, 0x44}, (void *)S4R_CBuildingLists_FindManakopterSite425D50, "CBuildingLists::FindManakopterSite (0x425D50; thiscall; three args; ret 0xC; calls 0x41FBA0)"},
    {0x0041FBA0, {0x6A, 0xFF, 0x68, 0x09, 0x23}, (void *)S4R_CBuilding_RemoveFromMap41FBA0, "game::simulation::CBuilding::RemoveFromMap (0x41FBA0; thiscall; one arg; ret 4; SEH frame not modelled)"},
    {0x0041F570, {0x83, 0xEC, 0x28, 0x53, 0x55}, (void *)S4R_CBuilding_MarkFootprint41F570, "game::simulation::CBuilding::MarkFootprint (0x41F570; thiscall; ret 0; calls the object at 0x5F916C through slots 0x1C 0x0C 0x10)"},
    {0x00420250, {0x8B, 0x41, 0x04, 0x8B, 0x51}, (void *)S4R_FootprintBlockInit420250, "game::simulation::CBuilding footprint walk block init (0x420250; thiscall; no args; ret 0)"},
    {0x0041FE40, {0x83, 0xEC, 0x48, 0x53, 0x55}, (void *)S4R_CBuilding_FootprintWalk41FE40, "game::simulation::CBuilding footprint walk (0x41FE40; thiscall; ret 0)"},
    {0x0046C350, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CInputProcessor_RemoveAndKill46C350, "game::CInputProcessor remove and kill object (0x46C350; stdcall; ret 4)"},
    {0x004FD060, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CEcoTripleList_Insert4FD060, "game::ecosector::CEcoTripleList::Insert duplicate (0x4FD060; thiscall; ret 0xC)"},
    {0x0043CB10, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_ObjectPairOwnerCheck43CB10, "game::objects object pair owner check (0x43CB10; thiscall; ret 4)"},
    {0x00588820, {0x51, 0x8B, 0x54, 0x24, 0x08}, (void *)S4R_BlockPool_Init588820, "util::BlockPool init (0x588820; thiscall; ret 0xC)"},
    {0x004036E0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_BlockPool_InitWrapper4036E0, "util::BlockPool init wrapper (0x4036E0; thiscall; ret 8)"},
    {0x004268D0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward4268D0), "game::objects sub-object forward (004268D0 -> 0x41E0B0; cdecl; ret 0)"},
    {0x004268F0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward4268F0), "game::objects sub-object forward (004268F0 -> 0x436E20; cdecl; ret 0)"},
    {0x00426910, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward426910), "game::objects sub-object forward (00426910 -> 0x436FF0; cdecl; ret 0)"},
    {0x00426930, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward426930), "game::objects sub-object forward (00426930 -> 0x43D720; cdecl; ret 0)"},
    {0x00426950, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward426950), "game::objects sub-object forward (00426950 -> 0x43D5E0; cdecl; ret 0)"},
    {0x00426970, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)(S4R_ObjectForward426970), "game::objects sub-object forward (00426970 -> 0x43A630; cdecl; ret 0)"},
    {0x0049C8A0, {0x81, 0xEC, 0xA8, 0x00, 0x00}, (void *)S4R_CEcoSector_CleanUpBuildingNeed49C8A0, "game::ecosector::CEcoSector building need cleanup (0x49C8A0; thiscall; ret 4)"},
    {0x00426150, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_CBuildingLists_TakeOut, "game::buildings::CBuildingLists::TakeOut (0x426150; thiscall; ret 0xC)"},
    {0x00599CB0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CConfigManager_ScalarDeleting, "config::CConfigManager::ScalarDeleting (0x599CB0; thiscall; ret 4)"},
    {0x00403B20, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CFile_ScalarDeleting, "io::CFile::ScalarDeleting (0x403B20; thiscall; ret 4)"},
    {0x00572CC0, {0x56, 0x8B, 0xF1, 0xE8, 0xA8}, (void *)S4R_CClient_ScalarDeleting, "game::net::CClient::ScalarDeleting (0x572CC0; thiscall; ret 4)"},
    {0x00572E60, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CClientList_DestructBody, "game::net::CClientList::DestructBody (0x572E60; thiscall; ret 0)"},
    {0x005891F0, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)io::S4R_PackedBlock, "io::PackedEncoder::Block wrapper (0x5891F0; cdecl; ret 0)"},
    {0x00418530, {0x8A, 0x0D, 0xCC, 0xCD, 0x68}, (void *)S4R_FreeAnimalBlock, "game::animals::FreeBlock (0x418530; cdecl; ret 0)"},
    {0x004C1EB0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_SaveLoader_CopyWide, "game::savegame::CopyWide (0x4C1EB0; cdecl; three stack arguments; ret 0; returns dst)"},
    {0x004B9780, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_AddToSlotTable3, "game::statistics::CStatistic::AddToSlotTable3 (0x4B9780; thiscall; three stack arguments; ret 0xC)"},
    {0x004B8F80, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStatistic_AddToSlot, "game::statistics::CStatistic::AddToSlot (0x4B8F80; thiscall; three stack arguments; ret 0xC)"},
    {0x00434B50, {0x51, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CMineRole_DtorBody, "game::roles::buildings::CMineRole::DtorBody (0x434B50; thiscall; ret 0)"},
    {0x0049C370, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEcoSector_StepMode, "game::ecosector::CEcoSector::StepMode (0x49C370; thiscall; two stack arguments; ret 8; eax result)"},
    {0x0049C310, {0xA1, 0xE0, 0xFF, 0x64, 0x00}, (void *)S4R_CEcoSector_KeyValueStep, "game::ecosector::CEcoSector::KeyValueStep (0x49C310; thiscall; two stack arguments; ret 8; eax result)"},
    {0x0049BF00, {0xA1, 0xB0, 0xFF, 0x64, 0x00}, (void *)S4R_CEcoSector_KeyedSectorByte, "game::ecosector::CEcoSector::KeyedSectorByte (0x49BF00; thiscall; two stack arguments; ret 8; eax result)"},
    {0x0049C2C0, {0xA1, 0xE0, 0xFF, 0x64, 0x00}, (void *)S4R_CEcoSector_KeyValueByte, "game::ecosector::CEcoSector::KeyValueByte (0x49C2C0; thiscall; one stack argument; ret 4; eax result)"},
    {0x0049E210, {0x51, 0x53, 0x55, 0x8B, 0xE9}, (void *)S4R_CEcoSector_ReleaseV198Entries, "game::ecosector::CEcoSector::ReleaseV198Entries (0x49E210; thiscall; ret 0)"},
    {0x0040D540, {0xA1, 0xF0, 0x68, 0x62, 0x00}, (void *)S4R_CDecoObject_LookupTableKeyFirst, "game::simulation::CDecoObject::LookupTableKeyFirst (0x40D540; cdecl; one stack argument; ret 0; eax result)"},
    {0x0040D580, {0xA1, 0xF0, 0x68, 0x62, 0x00}, (void *)S4R_CDecoObject_LookupTableKeySecond, "game::simulation::CDecoObject::LookupTableKeySecond (0x40D580; cdecl; one stack argument; ret 0; eax result)"},
    {0x0047DA20, {0x8B, 0x51, 0x14, 0x85, 0xD2}, (void *)S4R_CGameScriptManager_RunBuffer, "game::script::CGameScriptManager::RunBuffer (0x47DA20; thiscall; ret 0)"},
    {0x0047DA40, {0x56, 0x8B, 0x71, 0x0C, 0x57}, (void *)S4R_CGameScriptManager_RegisterFunctions, "game::script::CGameScriptManager::RegisterFunctions (0x47DA40; thiscall; ret 0)"},
    {0x0047D910, {0x56, 0x57, 0x8D, 0x51, 0x1C}, (void *)S4R_CGameScriptManager_ClearHandlers, "game::script::CGameScriptManager::ClearHandlers (0x47D910; thiscall; ret 0)"},
    {0x0047D6C0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_SScriptHandlers_Load, "game::script::SScriptHandlers::Load (0x47D6C0; thiscall; one stack argument; ret 4)"},
    {0x0047D700, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_SScriptHandlers_Save, "game::script::SScriptHandlers::Save (0x47D700; thiscall; one stack argument; ret 4)"},
    {0x004D3160, {0xA1, 0xF8, 0x8D, 0x7B, 0x00}, (void *)S4R_CGameHost_AILevel, "game::net::CGameHost::AILevel (0x4D3160; cdecl; no arguments; ret 0; eax result)"},
    {0x00413D40, {0x53, 0x56, 0x57, 0x8B, 0x79}, (void *)S4R_CAnimal_AppendTask, "game::animals::CAnimal::AppendTask (0x413D40; thiscall; one stack argument; ret 4)"},
    {0x0042CEA0, {0x8A, 0x81, 0xB9, 0x01, 0x00}, (void *)S4R_CBuildingSiteRole_ReleaseSectorByFlag9, "game::roles::buildings::CBuildingSiteRole::ReleaseSectorByFlag9 (0x42CEA0; thiscall; one stack argument; ret 4)"},
    {0x0042CDE0, {0x8A, 0x81, 0xBB, 0x01, 0x00}, (void *)S4R_CBuildingSiteRole_ReleaseFlaggedSector, "game::roles::buildings::CBuildingSiteRole::ReleaseFlaggedSector (0x42CDE0; thiscall; one stack argument; ret 4)"},
    {0x0042CDA0, {0x8A, 0x81, 0xBB, 0x01, 0x00}, (void *)S4R_CBuildingSiteRole_ReleaseSectorIfIdle, "game::roles::buildings::CBuildingSiteRole::ReleaseSectorIfIdle (0x42CDA0; thiscall; one stack argument; ret 4)"},
    {0x0046EC00, {0x66, 0x8B, 0x44, 0x24, 0x04}, (void *)S4R_IFlyingEntity_SetTarget, "game::simulation::IFlyingEntity::SetTarget (0x46EC00; thiscall; two stack arguments; ret 8)"},
    {0x004F7AF0, {0x51, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CEcoListItem_ReleaseVectors, "game::ecosector::CEcoListItem::ReleaseVectors (0x4F7AF0; thiscall; ret 0)"},
    {0x00411FF0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPlant_AdvanceFrames, "game::simulation::CPlant::AdvanceFrames (0x411FF0; thiscall; ret 4; virtual slot 9)"},
    {0x0041A980, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_SetWord52OrRelease, "game::simulation::CPile::SetWord52OrRelease (0x41A980; thiscall; ret 8; virtual slot 17)"},
    {0x0041A840, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_HandleRoleEvent, "game::simulation::CPile::HandleRoleEvent (0x41A840; thiscall; ret 4; virtual slot 27)"},
    {0x0041A230, {0x56, 0x8B, 0xF1, 0x57, 0xB9}, (void *)S4R_CPile_StepAndDraw, "CPile::StepAndDraw (slot 5; 0x41A230)"},
    {0x0044FFB0, {0x8A, 0x41, 0x04, 0x56, 0x3C}, (void *)S4R_CHunterRole_ReduceFrame, "game::roles::settlers::CHunterRole::ReduceFrame (0x44FFB0; thiscall; ret 4; virtual slot 8)"},
    {0x0051F230, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_TileLinks_AddEntries, "game::map::TileLinks::AddEntries (0x51F230; cdecl; one stack argument; plain ret)"},
    {0x0053EF00, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_InGameInfoDialog_UpdateTexts, "game::states::InGameInfoDialog::UpdateTexts (0x53EF00; cdecl; no arguments; plain ret)"},
    {0x0044F9F0, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CHunterRole_ScalarDtor, "game::roles::settlers::CHunterRole::ScalarDtor (0x44F9F0; thiscall; ret 4)"},
    {0x004B2710, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CLogic_ScalarDtor, "game::simulation::CLogic::ScalarDtor (0x4B2710; thiscall; ret 4)"},
    {0x004039D0, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CMapFile_ScalarDtor, "io::CMapFile::ScalarDtor (0x4039D0; thiscall; ret 4)"},
    {0x004653A0, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_BlockPool_FreeShipPool_4653A0, "util::BlockPool::FreeShipPool (0x4653A0; cdecl; ret 0)"},
    {0x004609F0, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_BlockPool_FreeShipPool_4609F0, "util::BlockPool::FreeShipPool (0x4609F0; cdecl; ret 0)"},
    {0x005057D0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAIAgentEvalDefence_SetOwner, "game::ai::agents::CAIAgentEvalDefence::SetOwner (0x5057D0; thiscall; ret 4)"},
    {0x00506920, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAIAgentGlobalSuicideMission_SetOwner, "game::ai::agents::CAIAgentGlobalSuicideMission::SetOwner (0x506920; thiscall; ret 4)"},
    {0x004F8A10, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot21, "game::ecosector::CEcoManager::Slot21 (0x4F8A10; thiscall; ret 8)"},
    {0x0050A1A0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CAIEventQueue_CopyItems, "game::ai::CAIEventQueue::CopyItems (0x50A1A0; stdcall; ret 0xC)"},
    {0x0050A1F0, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)S4R_CAIEventQueue_FillItems, "game::ai::CAIEventQueue::FillItems (0x50A1F0; stdcall; ret 0xC)"},
    {0x00487DE0, {0x8B, 0x0D, 0xEC, 0x92, 0x77}, (void *)S4R_ScriptRegFunc, "game::script::ScriptRegFunc (0x487DE0, registers through the current manager)"},
    {0x00487F30, {0x80, 0x39, 0x00, 0x74, 0x05}, (void *)S4R_AlertSlots_SlotFill, "game::AlertSlots::Slot::Fill (0x487F30)"},
    {0x005180C0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIWatchTowers_NextUsed, "CAIWatchTowers::NextUsed (0x5180C0)"},
    {0x00514FC0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_SAIOwnerIterator_Begin, "game::ai::SAIOwnerIterator::Begin (0x514FC0)"},
    {0x00508EE0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAIMain_PlayerKindCount, "CAIMain::PlayerKindCount (0x508EE0)"},
    {0x00463600, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CGarrisonSlot_CopyElement, "game::garrison::CGarrisonSlot::CopyElement (0x463600)"},
    {0x0043CA40, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_BlockPool_FreeBlock, "util::BlockPool::FreeBlock (0x43CA40)"},
    {0x0045E820, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CTowerSoldier_Construct, "game::roles::settlers::CTowerSoldier::Construct (0x45E820)"},
    {0x004202D0, {0xE8, 0xBB, 0xFF, 0xFF, 0xFF}, (void *)S4R_CBuilding_CellRecordHighWord, "game::simulation::CBuilding::CellRecordHighWord (0x4202D0)"},
    {0x005154F0, {0x8B, 0x44, 0x24, 0x04, 0xC7}, (void *)S4R_CAITaskForce_LinkGlobal, "game::ai::taskforce::CAITaskForce::LinkGlobal (0x5154F0)"},
    {0x00514970, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_CAITaskForce_LinkPartner, "game::ai::taskforce::CAITaskForce::LinkPartner (0x514970)"},
    {0x00463630, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CGarrisonPlan_CopyElement, "game::garrison::CGarrisonPlan::CopyElement (0x463630)"},
    {0x00508590, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CAIMain_StartPartGlobals_508590, "game::ai::CAIMain::StartPartGlobals (0x508590)"},
    {0x004BCA30, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGameState_ScalarDtor, "game::states::CGameState::ScalarDtor (0x4BCA30)"},
    {0x004E3E90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_ExtraCD_DeletingDestructor, "addons::CExtraCD::DeletingDestructor (0x4E3E90)"},
    {0x004F7190, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CEcoManager_TableByteB5A, "game::ecosector::CEcoManager::TableByteB5A (0x4F7190)"},
    {0x0050BC00, {0x8B, 0x41, 0x04, 0x56, 0xBA}, (void *)S4R_SAIKindIterator_Next, "game::ai::darktribe::SAIKindIterator::Next (0x50BC00)"},
    {0x00405180, {0x8B, 0x41, 0x04, 0x8B, 0x08}, (void *)S4R_MapTree_First, "io::MapTree::First (0x405180; thiscall; ret 4)"},
    {0x00404750, {0x51, 0x8B, 0x54, 0x24, 0x0C}, (void *)S4R_CMapFile_FindSaveChunk, "io::CMapFile::FindSaveChunk (0x404750; thiscall; two stack arguments; ret 8; eax result)"},
    {0x00485460, {0xE8, 0x4B, 0xFC, 0xFF, 0xFF}, (void *)CGameScriptManager::ScriptIdle, "game::script::CGameScriptManager::ScriptIdle (0x485460; cdecl; ret 0)"},
    {0x0050BBE0, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_SAIKindIterator_First, "game::ai::darktribe::SAIKindIterator::First (0x50BBE0; thiscall; ret 0)"},
    {0x005155A0, {0xA1, 0x78, 0x70, 0x80, 0x00}, (void *)S4R_CAITaskForce_CheckGlobalCount, "game::ai::taskforce::CAITaskForce::CheckGlobalCount (0x5155A0)"},
    {0x004B9240, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_SettlerEventsClass0, "game::statistics::CStatistic::PlayerSettlerEventsClass0 (0x4B9240)"},
    {0x004B92A0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_SettlerEventsOther, "game::statistics::CStatistic::PlayerSettlerEventsOther (0x4B92A0)"},
    {0x004B9BB0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWordBC8, "game::statistics::CStatistic::PlayerWordBC8 (0x4B9BB0)"},
    {0x004B9980, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_PlayerWordE40, "game::statistics::CStatistic::PlayerWordE40 (0x4B9980)"},
    {0x004B9B00, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_StrengthBase, "game::statistics::CStatistic::PlayerStrengthBase (0x4B9B00)"},
    {0x004B7760, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CStatistic_AddToValueA, "game::statistics::CStatistic::AddToValueA (0x4B7760)"},
    {0x004B77A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CStatistic_SubtractFromValueA, "game::statistics::CStatistic::SubtractFromValueA (0x4B77A0)"},
    {0x004B7430, {0x56, 0x8B, 0x35, 0x70, 0x57}, (void *)S4R_CStatistic_AddClampedAmount, "game::statistics::CStatistic::AddClampedAmount (0x4B7430)"},
    {0x00413410, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CAnimal_DtorBody, "game::animals::CAnimal::DtorBody (0x413410)"},
    {0x0046F440, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_FlyingEntityBuckets_Remove, "game::simulation::FlyingEntityBuckets::Remove (0x46F440)"},
    {0x0046F540, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_FlyingEntityBuckets_RemoveCounted, "game::simulation::FlyingEntityBuckets::RemoveCounted (0x46F540)"},
    {0x00451250, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CPioneerRole_ReregisterAndPopQueue, "game::roles::settlers::CPioneerRole::ReregisterAndPopQueue (0x451250)"},
    {0x004F7130, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CEcoManager_TableEntry, "game::ecosector::CEcoManager::TableEntry (0x4F7130)"},
    {0x004074E0, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CFileEx_ScalarDeleting, "io::CFileEx scalar deleting destructor (0x4074E0)"},
    {0x004133F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAnimal_ScalarDeleting, "game::animals::CAnimal scalar deleting destructor (0x4133F0)"},
    {0x005154E0, {0xA1, 0x70, 0x70, 0x80, 0x00}, (void *)S4R_CAITaskForce_TotalNumberOfTaskForces, "CAITaskForce::TotalNumberOfTaskForces (0x5154E0)"},
    {0x004A3530, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CEffects_ReturnZero, "CEffects::ReturnZero (0x4A3530; a stub, returns 0)"},
    {0x0044F720, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CHouseWorkerRole_HandleEvent, "CHouseWorkerRole::HandleEvent"},
    {0x0044F6F0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHouseWorkerRole_PopAndUpdate, "CHouseWorkerRole::PopAndUpdate"},
    {0x0044F010, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CHouseWorkerRole_UnregisterWalk, "CHouseWorkerRole::UnregisterWalk"},
    {0x0044F020, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHouseWorkerRole_ClearWalk, "CHouseWorkerRole::ClearWalk"},
    {0x0044F040, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CHouseWorkerRole_MakeWalker, "CHouseWorkerRole::MakeWalker"},
    {0x0044EEB0, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CHouseWorkerRole_Kind, "CHouseWorkerRole::Kind"},
    {0x0044F070, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CHouseWorkerRole_TickStep, "CHouseWorkerRole::TickStep"},
    {0x0044F300, {0x56, 0x8B, 0xF1, 0x0F, 0xBE}, (void *)S4R_CHouseWorkerRole_WalkAdvance, "CHouseWorkerRole::WalkAdvance"},
    {0x004450E0, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, (void *)S4R_CCarrierRole_Construct, "CCarrierRole::Construct"},
    {0x00445DC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CCarrierRole_QueueStep, "CCarrierRole::QueueStep"},
    {0x00445140, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CCarrierRole_ReturnOne, "CCarrierRole::ReturnOne (slot 18; 0x445140)"},
    {0x00445150, {0xA1, 0xBC, 0x94, 0x62, 0x00}, (void *)S4R_CCarrierRole_ReturnGlobal, "CCarrierRole::ReturnGlobal (slot 0; 0x445150)"},
    {0x004466B0, {0x33, 0xC0, 0x8A, 0x41, 0x2D}, (void *)S4R_CCarrierRole_ReturnByte2D, "CCarrierRole::ReturnByte2D (slot 28; 0x4466B0; returns the byte at +0x2D)"},
    {0x00446730, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CCarrierRole_SetSettlerTarget, "CCarrierRole::SetSettlerTarget (0x446730; thiscall; ret 4; called by catapult mixin slot 4)"},
    {0x004466C0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CCarrierRole_CarryOrRelease, "CCarrierRole::CarryOrRelease (0x4466C0; thiscall; ret 0xC)"},
    {0x00464250, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_CCatapultMixin_Slot4, "game::simulation::CCatapultMixin::Slot4 (0x464250; mixin slot 4; thiscall; ret 4)"},
    {0x004640D0, {0x8A, 0x41, 0x20, 0x83, 0xEC}, (void *)S4R_CVehicle_FindOwnedNeighbour, "game::simulation::CVehicle::FindOwnedNeighbour (0x4640D0; thiscall; ret 0; neighbour search by owner reference)"},
    {0x0046D560, {0x81, 0xC1, 0x58, 0xFF, 0xFF}, (void *)S4R_CWarShipMixin_Slot4, "game::simulation::CWarShipMixin::Slot4 (0x46D560; mixin slot 4; thiscall; ret 4; steps the owner, this-0xA8)"},
    {0x00454810, {0x8A, 0x51, 0x20, 0x83, 0xE2}, (void *)S4R_CSettler_HealthCap, "game::simulation::CSettler::HealthCap (0x454810; thiscall; ret 0; slot 11)"},
    {0x0045FC90, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CCart_SearchFreeCellSecondRing, "game::simulation::CCart::SearchFreeCellSecondRing (0x45FC90; thiscall; ret 8; slot 57)"},
    {0x0046D340, {0x56, 0x57, 0x8B, 0xF1, 0x6A}, (void *)S4R_CWarShip_Slot47, "game::simulation::CWarShip::Slot47 (0x46D340; thiscall; ret 0)"},
    {0x00463DD0, {0xC7, 0x81, 0xCC, 0x00, 0x00}, (void *)S4R_CCatapult_ClearIndex, "game::simulation::CCatapult::ClearIndex (slot 31; 0x463DD0; thiscall; ret 4; clears +0xCC)"},
    {0x00463DE0, {0xC7, 0x81, 0xCC, 0x00, 0x00}, (void *)S4R_CCatapult_ClearIndexWithArgs, "game::simulation::CCatapult::ClearIndexWithArgs (slot 34; 0x463DE0; thiscall; ret 8; clears +0xCC)"},
    {0x00463800, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CCatapult_ConstantFour, "game::simulation::CCatapult::ConstantFour (slot 57; 0x463800; thiscall; ret 0; returns 4)"},
    {0x00463B30, {0x51, 0x56, 0x8B, 0xF1, 0x8A}, (void *)S4R_CCatapult_LoadFromNeighbourPile, "game::simulation::CCatapult::LoadFromNeighbourPile (0x463B30; thiscall; ret 0; takes a load from the owner's pile)"},
    {0x00463E20, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCatapult_ConvertEventIntoGoal, "game::simulation::CCatapult::ConvertEventIntoGoal (slot 27; 0x463E20; thiscall; one argument; ret 4; base 0x46E230 unless the position test is true)"},
    {0x00464460, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCatapult_Slot56, "game::simulation::CCatapult::Slot56 (slot 56; 0x464460; thiscall; one argument; ret 4; calls CCart::HandleObjectReached 0x46E100)"},
    {0x0046D850, {0xA1, 0x10, 0xC5, 0x62, 0x00}, (void *)S4R_CRomanWarShip_ReturnKindWord, "simulation::CRomanWarShip::ReturnKindWord (0x46D850)"},
    {0x0046D2C0, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CWarShip_Slot36, "game::simulation::CWarShip::Slot36 (slot 36; 0x46D2C0; thiscall; no arguments; ret 0; per-tick routine with 0x46D630, 0x467C70, 0x467D00 and 0x47BC10)"},
    {0x0046D1B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CWarShip_Slot27, "game::simulation::CWarShip::Slot27 (slot 27; 0x46D1B0; thiscall; ret 4; object check, then 0x46D570 and 0x46A8F0)"},
    {0x0046D290, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CWarShip_StepAndDraw, "CWarShip::StepAndDraw (slot 5; 0x46D290)"},
    {0x0046CF20, {0xA1, 0x0C, 0xC5, 0x62, 0x00}, (void *)S4R_CWarShip_GlobalWord62C50C, "game::simulation::CWarShip::GlobalWord62C50C (slot 0; 0x46CF20; thiscall; ret 0; returns the dword at 0x62C50C)"},
    {0x0046CF60, {0xC7, 0x01, 0x50, 0xB2, 0x5C}, (void *)S4R_CWarShip_DtorBody, "game::simulation::CWarShip::DtorBody (0x46CF60; thiscall; no arguments; ret 0; stores the vtables, then the CShip dtor 0x467500)"},
    {0x0046CF40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWarShip_DeletingDestructor, "game::simulation::CWarShip::DeletingDestructor (slot 2; 0x46CF40; thiscall; one argument; ret 4; base body 0x46CF60 and 0x46D170)"},
    {0x0046CF30, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CWarShip_ClassConstant, "game::simulation::CWarShip::ClassConstant (slot 55; 0x46CF30; thiscall; ret 0; returns 4)"},
    {0x00463DF0, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CCatapult_Slot33, "game::simulation::CCatapult::Slot33 (slot 33; 0x463DF0; thiscall; ret 8; adds the class constant times a byte to +0x6B; clears +0xCC)"},
    {0x00463F60, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CCatapult_Slot36, "game::simulation::CCatapult::Slot36 (slot 36; 0x463F60; thiscall; ret 0; per-tick routine; calls 0x47BC10 on the mixin)"},
    {0x0046E780, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CCatapult_AccumulateStep, "game::simulation::CCatapult::AccumulateStep (0x46E780; thiscall; ret 4; adds the byte 0x732BB0 to +0x21 below a record bound)"},
    {0x0046E6F0, {0x51, 0x8B, 0x41, 0x18, 0x53}, (void *)S4R_CVehicle_FindNearbyWord0C17, "game::simulation::CVehicle::FindNearbyWord0C17 (0x46E6F0; thiscall; ret 0; scan of 465 neighbours for a word +0x0C of 0x17)"},
    {0x00463B00, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, (void *)S4R_CCatapult_StepAndDraw, "CCatapult::StepAndDraw (slot 5; 0x463B00)"},
    {0x004639F0, {0x56, 0x8B, 0x71, 0x60, 0x85}, (void *)S4R_CCatapult_LevelTableEntry, "game::simulation::CCatapult::LevelTableEntry (0x4639F0; thiscall; ret 0; table 0x62C1DC; uses 0x4B72F0)"},
    {0x00463AA0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CCatapult_RatioTableEntry, "game::simulation::CCatapult::RatioTableEntry (0x463AA0; thiscall; ret 0; table 0x62C1F0 by a ratio of slot 10)"},
    {0x00463FE0, {0x56, 0x57, 0x8B, 0xF1, 0x6A}, (void *)S4R_CCatapult_Slot47, "game::simulation::CCatapult::Slot47 (slot 47; 0x463FE0; thiscall; ret 0; ApplyRecord(null), mixin slot 0, then slot 36)"},
    {0x00463910, {0x56, 0x8B, 0xF1, 0x8B, 0x96}, (void *)S4R_CCatapult_Slot3, "game::simulation::CCatapult::Slot3 (slot 3; 0x463910; thiscall; ret 0; mixin slot 0 then SetTypeRecordAndRegister)"},
    {0x004643B0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CCatapult_FindNeighbourCell, "game::simulation::CCatapult::FindNeighbourCell (slot 35; 0x4643B0; thiscall; ret 8; ring walk for a free cell)"},
    {0x00463810, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CCatapult_DeletingDestructor, "game::simulation::CCatapult::DeletingDestructor (slot 2; 0x463810; thiscall; ret 4; returns this)"},
    {0x004466A0, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_CCarrierRole_SetByte2D, "CCarrierRole::SetByte2D (slot 29; 0x4466A0; stores the argument at +0x2D; returns true)"},
    {0x00445440, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CCarrierRole_ReregisterWalker, "CCarrierRole::ReregisterWalker (slot 3; 0x445440; forwards to the registration 0x526010)"},
    {0x004193F0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_NoOpSlot10, "IPileRole::NoOpSlot10 (virtual slot 10; 0x4193F0; ret 4 no-op)"},
    {0x0041C000, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_NoOpSlot16, "IPileRole::NoOpSlot16 (virtual slot 16; 0x41C000; ret 4 no-op)"},
    {0x0041BFC0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_NoOpSlot12, "IPileRole::NoOpSlot12 (virtual slot 12; 0x41BFC0; ret 8 no-op)"},
    {0x0041C010, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_NoOpSlot17, "IPileRole::NoOpSlot17 (virtual slot 17; 0x41C010; ret 4 no-op)"},
    {0x00412A00, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CStone_LogicUpdate, "CStone::LogicUpdate (virtual slot 25; 0x412A00; bare ret no-op)"},
    {0x00412060, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CPlant_NoOpSlot8, "CPlant::NoOpSlot8 (virtual slot 8; 0x412060; ret 4 no-op)"},
    {0x00412720, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CStone_NoOpSlot8, "CStone::NoOpSlot8 (virtual slot 8; 0x412720; ret 4 no-op)"},
    {0x00412710, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CStone_NoOpSlot29, "CStone::NoOpSlot29 (virtual slot 29; 0x412710; bare ret no-op)"},
    {0x004193C0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_NoOpSlot11, "IPileRole::NoOpSlot11 (virtual slot 11; 0x4193C0; ret 8 no-op)"},
    {0x0041BFD0, {0x32, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_IPileRole_Slot13Query, "IPileRole::Slot13Query (virtual slot 13; 0x41BFD0; xor al, al; ret 8 returns false)"},
    {0x0041A9E0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CPile_ReturnWord52WhenZero, "CPile::ReturnWord52WhenZero (virtual slot 18; 0x41A9E0; word at +0x52 when arg is 0, else 0)"},
    {0x004125E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CShadowHerb_NoOpSlot8, "CShadowHerb::NoOpSlot8 (virtual slot 8; 0x4125E0; ret 4 no-op)"},
    {0x00431A90, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CManakopterHallRole_NoOp22, "CManakopterHallRole::NoOp22 (virtual slot 22; 0x431A90; ret 8 no-op)"},
    {0x00435430, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CMineRole_StepAndDraw, "CMineRole::StepAndDraw (slot 5; 0x435430)"},
    {0x00435880, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CMineRole_NoOp23, "CMineRole::NoOp23 (virtual slot 23; 0x435880; ret 8 no-op)"},
    {0x0044FA80, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHunterRole_ReregisterWalkerClearMark, "CHunterRole::ReregisterWalkerClearMark (slot 11; 0x44FA80; registration, then byte2C = 0)"},
    {0x004512B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CPioneerRole_PrepareWalk, "CPioneerRole::PrepareWalk (slot 11; 0x4512B0; word12 = settler id, field14 flags, registration)"},
    {0x00445880, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCarrierRole_LogicUpdate, "CCarrierRole::LogicUpdate"},
    {0x00445E80, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CCarrierRole_Release16, "CCarrierRole::Release16"},
    {0x00418F90, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CLandAnimal_ScanPlayers, "CLandAnimal::ScanPlayers", true},
    {0x00419110, {0x8B, 0x41, 0x70, 0x8B, 0x00}, (void *)S4R_CLandAnimal_StateLookup, "CLandAnimal::StateLookup", true},
    {0x004190D0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CLandAnimal_CellFree, "CLandAnimal::CellFree", true},
    {0x004190A0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CLandAnimal_CellFreeAndState, "CLandAnimal::CellFreeAndState", true},
    {0x004191C0, {0x8B, 0x15, 0xA8, 0x29, 0x68}, (void *)S4R_CLandAnimal_NeighbourHasObject, "CLandAnimal::NeighbourHasObject", true},
    {0x00419010, {0x8B, 0x41, 0x18, 0x53, 0x56}, (void *)S4R_CLandAnimal_TargetDirection, "CLandAnimal::TargetDirection", true},
    {0x004187D0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CLandAnimal_Feasible, "CLandAnimal::Feasible", true},
    {0x004187B0, {0x8B, 0x41, 0x18, 0x8B, 0xD0}, (void *)S4R_CLandAnimal_FeasibleHere, "CLandAnimal::FeasibleHere", true},
    {0x00418860, {0x83, 0xEC, 0x28, 0x53, 0x55}, (void *)S4R_CLandAnimal_ChooseFeasible, "CLandAnimal::ChooseFeasible", true},
    {0x00418A70, {0x83, 0xEC, 0x1C, 0x56, 0x8B}, (void *)S4R_CLandAnimal_ChooseNearDirection, "CLandAnimal::ChooseNearDirection", true},
    {0x00418BD0, {0x83, 0xEC, 0x4C, 0x53, 0x55}, (void *)S4R_CLandAnimal_TargetSearch, "CLandAnimal::TargetSearch", true},
    {0x00418B90, {0xC7, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_SearchListClear, "CLandAnimal::SearchListClear", true},
    {0x00418BA0, {0x8B, 0xC1, 0xBA, 0x01, 0x00}, (void *)S4R_SearchListAdd, "CLandAnimal::SearchListAdd", true},
    {0x00418570, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CLandAnimal_Lifecycle, "CLandAnimal::Lifecycle"},
    {0x00417FD0, {0xA1, 0xA0, 0x76, 0x62, 0x00}, (void *)S4R_CLandAnimal_GetClassWord, "CLandAnimal::GetClassWord"},
    {0x00417FE0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CLandAnimal_ScalarDeleting, "CLandAnimal::ScalarDeleting"},
    {0x00418000, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CLandAnimal_Destruct, "CLandAnimal::Destruct", true},
    {0x00419220, {0x83, 0x79, 0x60, 0x05, 0x74}, (void *)S4R_CLandAnimal_ResetFlagsToState4, "CLandAnimal::ResetFlagsToState4"},
    {0x00419260, {0xB8, 0x18, 0x00, 0x00, 0x00}, (void *)S4R_CLandAnimal_GetRecordSize, "CLandAnimal::GetRecordSize"},
    {0x00413C10, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAnimal_SetState1, "CAnimal::SetState1", true},
    {0x00413D90, {0x56, 0x8B, 0xF1, 0x56, 0xE8}, (void *)S4R_CAnimal_CallObjectUpdateAndGetFlags, "CAnimal::CallObjectUpdateAndGetFlags"},
    {0x00413BB0, {0x81, 0x49, 0x14, 0x00, 0x00}, (void *)S4R_CAnimal_SetFlagBit31, "CAnimal::SetFlagBit31"},
    {0x004133C0, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CAnimal_ReturnFalse, "CAnimal::ReturnFalse"},
    {0x004133D0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnimal_NoOpSlot8, "CAnimal::NoOpSlot8 (slot 8; 0x4133D0)"},
    {0x004133E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnimal_NoOpSlot9, "CAnimal::NoOpSlot9 (slot 9; 0x4133E0)"},
    {0x00413710, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CAnimal_StepAndDraw, "CAnimal::StepAndDraw (slot 5; 0x413710)"},
    {0x00413780, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CAnimal_UpdateByState, "CAnimal::UpdateByState"},
    {0x004138E0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CAnimal_LogicUpdate, "CAnimal::LogicUpdate"},
    {0x0040C510, {0xA1, 0xF0, 0x29, 0x68, 0x00}, (void *)S4R_ObjectBase_StampValue, "ObjectBase::StampValue"},
    {0x00472550, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_ObjectBase_ScalarDeleting, "ObjectBase::ScalarDeleting"},
    {0x00488090, {0x6A, 0xFF, 0x68, 0x0B, 0x4D}, (void *)S4R_CBuildingSupplyPriority_Construct, "CBuildingSupplyPriority::Construct", true},
    {0x00472570, {0x6A, 0xFF, 0x68, 0xFB, 0x45}, (void *)S4R_ObjectBase_Destruct, "ObjectBase::Destruct"},
    {0x00472720, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_ObjectBase_Save, "ObjectBase::Save"},
    {0x00472840, {0x8B, 0x41, 0x14, 0x80, 0xE4}, (void *)S4R_ObjectBase_ClearFlagBits9And10, "ObjectBase::ClearFlagBits9And10"},
    {0x0040D6D0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp, "ObjectBase::NoOp"},
    {0x00472890, {0x8A, 0x41, 0x21, 0x8B, 0x54}, (void *)S4R_ObjectBase_AddHealth, "ObjectBase::AddHealth"},
    {0x00472910, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)S4R_ObjectBase_NotifyWithValue, "ObjectBase::NotifyWithValue"},
    {0x004728D0, {0x8B, 0x54, 0x24, 0x04, 0x85}, (void *)S4R_ObjectBase_SubHealth, "ObjectBase::SubHealth"},
    {0x0040D6E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp4, "ObjectBase::NoOp4"},
    {0x00472A60, {0x33, 0xC0, 0x8A, 0x41, 0x21}, (void *)S4R_ObjectBase_GetHealth, "ObjectBase::GetHealth"},
    {0x00472A50, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ObjectBase_ReturnZero, "ObjectBase::ReturnZero"},
    {0x00472950, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp8, "ObjectBase::NoOp8"},
    {0x00472960, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectBase_SetPosAndRegister, "ObjectBase::SetPosAndRegister"},
    {0x004729B0, {0x8B, 0x41, 0x14, 0x51, 0x80}, (void *)S4R_ObjectBase_UnregisterAndHold, "ObjectBase::UnregisterAndHold"},
    {0x00472610, {0x6A, 0xFF, 0x68, 0x1B, 0x46}, (void *)S4R_ObjectBase_Load, "ObjectBase::Load"},
    {0x00472850, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_ObjectBase_ReplaceAiMember, "ObjectBase::ReplaceAiMember"},
    {0x00472A30, {0x8B, 0xC1, 0x56, 0x8B, 0x0D}, (void *)S4R_ObjectBase_ReleaseIdInManager, "ObjectBase::ReleaseIdInManager"},
    {0x0040D6F0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ObjectBase_ReturnZero15, "ObjectBase::ReturnZero15"},
    {0x00472A00, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp4b, "ObjectBase::NoOp4b"},
    {0x00472A10, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp8b, "ObjectBase::NoOp8b"},
    {0x00472A20, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ObjectBase_ReturnZero4, "ObjectBase::ReturnZero4"},
    {0x00472A70, {0xF7, 0x41, 0x14, 0x00, 0x00}, (void *)S4R_ObjectBase_RegisterIfFlag25, "ObjectBase::RegisterIfFlag25"},
    {0x00472540, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectBase_NoOp4c, "ObjectBase::NoOp4c"},
    {0x0040D700, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ObjectBase_ReturnZero21, "ObjectBase::ReturnZero21"},
    {0x0040D710, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ObjectBase_ReturnZero22, "ObjectBase::ReturnZero22"},
    {0x0040D720, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ObjectBase_ReturnZero23, "ObjectBase::ReturnZero23"},
    {0x0040D730, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ObjectBase_ReturnZero24, "ObjectBase::ReturnZero24"},
    {0x00413A50, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, (void *)S4R_CAnimal_Move, "CAnimal::Move", true},
    {0x00413B20, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAnimal_MoveTo, "CAnimal::MoveTo", true},
    {0x00413B60, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_CAnimal_SetState2AndMoveTo, "CAnimal::SetState2AndMoveTo", true},
    {0x00413B80, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_CAnimal_SetPendingAndTask, "CAnimal::SetPendingAndTask", true},
    {0x0047A030, {0xC6, 0x41, 0x45, 0xFF, 0xC3}, (void *)S4R_MovingEntity_ClearByte45, "MovingEntity::ClearByte45"},
    {0x0047A040, {0x8B, 0x49, 0x54, 0x8B, 0x54}, (void *)S4R_MovingEntity_WalkerSlot6, "MovingEntity::WalkerSlot6 (0x47A040)"},
    {0x00479FF0, {0x8A, 0x41, 0x45, 0x8B, 0x54}, (void *)S4R_MovingEntity_ReduceStepRemaining, "MovingEntity::ReduceStepRemaining (0x479FF0)"},
    {0x004688C0, {0x56, 0x8B, 0xF1, 0x57, 0x6A}, (void *)S4R_CTransportShip_ClearSecondaryIdAndDispatch, "CTransportShip::ClearSecondaryIdAndDispatch (0x4688C0)"},
    {0x00479CB0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_MovingEntity_ScalarDeleting, "MovingEntity::ScalarDeleting"},
    {0x0040DB30, {0xA1, 0xD0, 0x6A, 0x62, 0x00}, (void *)S4R_CDecoObject_ClassWord, "CDecoObject::ClassWord"},
    {0x0040DB00, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CDecoObject_ReturnOneArg, "CDecoObject::ReturnOneArg"},
    {0x0040DB10, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDecoObject_NoOpArg, "CDecoObject::NoOpArg"},
    {0x0040DB20, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CDecoObject_ReturnOne, "CDecoObject::ReturnOne"},
    {0x0040DAF0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CDecoObject_LogicUpdate, "CDecoObject::LogicUpdate"},
    {0x0040DB40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDecoObject_ScalarDeleting, "CDecoObject::ScalarDeleting"},
    {0x0040DB60, {0xC7, 0x01, 0xA4, 0x25, 0x5C}, (void *)S4R_CDecoObject_Destruct, "CDecoObject::Destruct", true},
    {0x0040D800, {0x6A, 0xFF, 0x68, 0x58, 0x17}, (void *)S4R_CDecoObject_DestructInterface, "CDecoObject::DestructInterface"},
    {0x0040DCD0, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CDecoObjects_AllocBlock, "CDecoObjects::AllocBlock"},
    {0x0040DD40, {0x8A, 0x0D, 0x4C, 0x2A, 0x68}, (void *)S4R_CDecoObjects_FreeBlock, "CDecoObjects::FreeBlock"},
    {0x0040DD80, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CDecoObject_StepAndDraw, "CDecoObject::StepAndDraw (slot 5; 0x40DD80)"},
    {0x0040DA00, {0x8A, 0x44, 0x24, 0x04, 0x56},(void *)S4R_CDecoObject_LookupWord0C, "CDecoObject::LookupWord0C"},
    /* the EH unwinding frame of the original (handler 0x5B1798, calls DestructInterface 0x40D800 if a call after the base
       constructor throws) is not reproduced; the helpers are 0x586030 and 0x5860C0 (rebuilt, verified) and 0x40D640 (original) */
    {0x0040DA30, {0x6A, 0xFF, 0x68, 0x98, 0x17}, (void *)S4R_CDecoObject_ConstructDeco, "CDecoObject::CDecoObject (ConstructDeco)"},
    {0x0040DB70, {0x6A, 0xFF, 0x68, 0xB8, 0x17},(void *)S4R_CDecoObject_Load, "CDecoObject::Load"},
    {0x0040D910, {0x6A, 0xFF, 0x68, 0x78, 0x17}, (void *)S4R_CDecoObject_InterfaceLoad, "CDecoObject::InterfaceLoad"},
    {0x0040D770, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDecoObject_InterfaceConstruct, "CDecoObject::InterfaceConstruct"},
    {0x0040D750, {0x56, 0x8B, 0xF1, 0xE8, 0xA8},(void *)S4R_CDecoObject_InterfaceScalarDeleting, "CDecoObject::InterfaceScalarDeleting"},
    {0x0040D9A0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDecoObject_SaveInterface, "CDecoObject::SaveInterface"},
    {0x0040DC20, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDecoObject_Save, "CDecoObject::Save"},
    {0x00479CD0, {0x6A, 0xFF, 0x68, 0xE8, 0x48}, (void *)S4R_MovingEntity_Destruct, "MovingEntity::Destruct"},
    {0x00479FB0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_MovingEntity_SetTaskList, "MovingEntity::SetTaskList"},
    {0x0040D740, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_MovingEntity_NoOp4d, "MovingEntity::NoOp4d"},
    {0x00471340, {0x8B, 0x51, 0x38, 0x56, 0x8B}, (void *)S4R_MovingEntity_ClearEvents, "game::simulation::MovingEntity::ClearEvents (slot 26)"},
    {0x00408740, {0x8B, 0x01, 0x56, 0xFF, 0x10}, (void *)S4R_ObjectBase_WriteStamp, "game::simulation::ObjectBase::WriteStamp"},
    {0x0044EED0, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CHouseWorkerRole_ScalarDeleting, "CHouseWorkerRole::ScalarDeleting"},
    {0x00524F00, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CWalkingCatapult_Construct, "CWalkingCatapult::ctor"},
    {0x005237A0, {0x6A, 0xFF, 0x68, 0x28, 0xAD}, (void *)S4R_CWalkingBase_DestroyBase, "CWalkingBase::DestroyBase"},
    {0x00523820, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, (void *)S4R_CWalkingBase_DeletingDestructor, "CWalkingBase::DeletingDestructor"},
{0x00523800, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CWalking_AbstractDeletingDestructor, "CWalking::AbstractDeletingDestructor"},
{0x00524DD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWalkingNormal_DeletingDestructor, "CWalkingNormal::DeletingDestructor"},
{0x00524E50, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWalkingWorker_DeletingDestructor, "CWalkingWorker::DeletingDestructor"},
{0x00524F50, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWalkingCatapult_DeletingDestructor, "CWalkingCatapult::DeletingDestructor"},
{0x00525410, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWalkingShip_DeletingDestructor, "CWalkingShip::DeletingDestructor"},
    {0x00523840, {0x8B, 0x41, 0x18, 0x33, 0xD2}, (void *)S4R_CWalkingBase_Detach, "CWalkingBase::Detach"},
    {0x005238E0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CWalkingBase_AttachTo, "CWalkingBase::AttachTo", true},
{0x00523A20, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CWalkingBase_SetPosition, "CWalkingBase::SetPosition"},
{0x00523B20, {0x83, 0xEC, 0x14, 0x8B, 0x44}, (void *)S4R_CWalkingBase_SpreadJob, "CWalkingBase::SpreadJob"},
{0x00523C90, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CWalkingBase_GoalCheck, "CWalkingBase::GoalCheck"},
{0x00523EA0, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CWalkingBase_Walk, "CWalkingBase::Walk"},
{0x00524700, {0x83, 0xEC, 0x68, 0x8B, 0x44}, (void *)S4R_CWalkingBase_Scan, "CWalkingBase::Scan"},
{0x00525A00, {0x53, 0x56, 0x8B, 0x35, 0xE0}, (void *)S4R_CWalkingBase_Dump, "CWalkingBase::Dump"},
{0x00523A00, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CWalkingBase_Search, "CWalkingBase::Search"},
{0x00524EE0, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CWalkingWorker_Search, "CWalkingWorker::Search"},
{0x00523AA0, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CWalkingBase_SetFlagsAndAttach, "CWalkingBase::SetFlagsAndAttach"},
{0x00523AD0, {0x8B, 0x91, 0xBC, 0x00, 0x00}, (void *)S4R_CWalkingBase_SetCurrent, "CWalkingBase::SetCurrent"},
{0x00523940, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingBase_CellFlagClear, "CWalkingBase::CellFlagClear"},
{0x00523960, {0x8B, 0x4C, 0x24, 0x04, 0xA1}, (void *)S4R_CWalkingBase_CellClosed, "CWalkingBase::CellClosed"},
{0x005239A0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingBase_RecordValue, "CWalkingBase::RecordValue"},
{0x005239D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingBase_RecordIndex, "CWalkingBase::RecordIndex"},
{0x005239F0, {0x8B, 0x41, 0x34, 0x83, 0xE0}, (void *)S4R_CWalkingBase_ArgLowNibble, "CWalkingBase::ArgLowNibble", true},
{0x00524CC0, {0x8B, 0x41, 0x08, 0x83, 0xF8}, (void *)S4R_CWalkingBase_PendingNextPos, "CWalkingBase::PendingNextPos"},
{0x00524BD0, {0x8B, 0xC1, 0x56, 0x8B, 0x48}, (void *)S4R_CWalkingBase_Priority, "CWalkingBase::Priority"},
{0x00524D00, {0x83, 0xEC, 0x58, 0x53, 0x55}, (void *)S4R_CWalkingBase_NextStep, "CWalkingBase::NextStep"},
{0x00524DC0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CWalkingNormal_Kind, "CWalkingNormal::Kind"},
{0x00524E40, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CWalkingWorker_Kind, "CWalkingWorker::Kind"},
{0x00524E80, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingWorker_CellFlagClear, "CWalkingWorker::CellFlagClear"},
{0x00524EC0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingWorker_RecordValue, "CWalkingWorker::RecordValue"},
{0x00524F40, {0xB8, 0x03, 0x00, 0x00, 0x00}, (void *)S4R_CWalkingCatapult_Kind, "CWalkingCatapult::Kind"},
{0x00525170, {0x83, 0xEC, 0x0C, 0xA1, 0xA8}, (void *)S4R_CWalkingCatapult_Scan, "CWalkingCatapult::Scan"},
{0x00525090, {0x83, 0xEC, 0x10, 0x8B, 0x44}, (void *)S4R_CWalkingCatapult_Search, "CWalkingCatapult::Search"},
{0x005254D0, {0x83, 0xEC, 0x38, 0x8B, 0x44}, (void *)S4R_CWalkingShip_Scan, "CWalkingShip::Scan"},
{0x00526710, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_ShipCoastMap_FillRow, "CShipCoastMap::FillRow", true},
{0x00526750, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_ShipCoastMap_FillColumn, "CShipCoastMap::FillColumn", true},
{0x00526790, {0x81, 0xEC, 0x0C, 0x01, 0x00}, (void *)S4R_ShipCoastMap_Build, "CShipCoastMap::Build", true},
{0x00526550, {0x57, 0xB9, 0x00, 0x42, 0x00}, (void *)S4R_ShipRegistry_ClearTable, "CShipRegistry::ClearTable", true},
{0x00526570, {0xC7, 0x05, 0xB8, 0x94, 0xA0}, (void *)S4R_ShipRegistry_ClearFlagB8, "CShipRegistry::ClearFlagB8", true},
{0x00526AD0, {0x33, 0xC0, 0xA3, 0xC4, 0x94}, (void *)S4R_ShipRegistry_ResetWords, "CShipRegistry::ResetWords", true},
{0x00526AA0, {0x55, 0x8B, 0xEC, 0xE8, 0x28}, (void *)S4R_ShipRegistry_Init, "CShipRegistry::Init", true},
{0x00526C80, {0x8B, 0xC1, 0xFF, 0x05, 0xBC}, (void *)S4R_ShipRegistry_IncCounter, "CShipRegistry::IncCounter"},
{0x00526C90, {0xFF, 0x0D, 0xBC, 0x94, 0xA0}, (void *)S4R_ShipRegistry_DecCounter, "CShipRegistry::DecCounter"},
{0x00526CD0, {0xA1, 0xC0, 0x94, 0xA0, 0x00}, (void *)S4R_ShipRegistry_CleanUp, "CShipRegistry::CleanUp"},
{0x00526CA0, {0xE8, 0x2B, 0x00, 0x00, 0x00}, (void *)S4R_ShipRegistry_Begin, "CShipRegistry::Begin"},
{0x005265A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_ShipRegistry_FindFreeSlot, "CShipRegistryLeaves::FindFreeSlot"},
{0x00526660, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_ShipRegistry_RemoveCell, "CShipRegistryLeaves::RemoveCell", true},
{0x00526580, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ShipRegistry_RegisterCell, "CShipRegistryLeaves::RegisterCell", true},
{0x005264B0, {0x8B, 0x01, 0x8B, 0x54, 0x24}, (void *)S4R_ShipRegistry_ListAppend, "CShipRegistryLeaves::ListAppend", true},
{0x005264D0, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_ShipRegistry_CollectNear, "CShipRegistryLeaves::CollectNear", true},
{0x005261B0, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_ShipRegistry_MinDistanceCode, "CShipRegistryLeaves::MinDistanceCode", true},
{0x00526260, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_ShipRegistry_CollectAround, "CShipRegistryLeaves::CollectAround", true},
{0x00526AE0, {0x8B, 0x44, 0x24, 0x04, 0x55}, (void *)S4R_ShipMark_MarkCell, "CShipMark::MarkCell", true},
{0x00526BB0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_ShipCoast_Recompute, "CShipCoast::Recompute", true},
{0x00526D90, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ShipSearch_RemoveAndRecompute, "CShipSearch::RemoveAndRecompute"},
{0x00526CF0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ShipSearch_RegisterAndMark, "CShipSearch::RegisterAndMark"},
{0x00526DC0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_ShipSearch_RemoveAndRegister, "CShipSearch::RemoveAndRegister"},
{0x00525490, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CWalkingShip_Search, "CWalkingShip::Search"},
{0x00524F80, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingCatapult_CellFlagClear, "CWalkingCatapult::CellFlagClear"},
{0x00524FA0, {0x8B, 0x4C, 0x24, 0x04, 0x53}, (void *)S4R_CWalkingCatapult_CellClosed, "CWalkingCatapult::CellClosed"},
{0x00525040, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingCatapult_RecordValue, "CWalkingCatapult::RecordValue"},
{0x00525070, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingCatapult_RecordIndex, "CWalkingCatapult::RecordIndex"},
{0x00525400, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CWalkingShip_Kind, "CWalkingShip::Kind"},
{0x00525440, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingShip_CellFlagClear, "CWalkingShip::CellFlagClear"},
{0x00525470, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CWalkingShip_CellClosed, "CWalkingShip::CellClosed"},
{0x00524BC0, {0x8B, 0x41, 0x10, 0xC3, 0x90}, (void *)S4R_CWalkingBase_Goal, "CWalkingBase::Goal"},
    {0x004157E0, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CAnimalManager_Clear, "CAnimalManager::Clear"},
    {0x00413F90, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CAnimalQuotas_ReleaseRandom, "CAnimalQuotas::ReleaseRandom", true},
    {0x00413F40, {0x56, 0x8B, 0xF1, 0x6A, 0x08}, (void *)S4R_CAnimalQuotas_Construct, "CAnimalQuotas::Construct", true},
    {0x004141E0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAnimalQuotas_SetLimit1, "CAnimalQuotas::SetLimit1", true},
    {0x00414260, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAnimalQuotas_SetLimit2, "CAnimalQuotas::SetLimit2", true},
    {0x004142C0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAnimalQuotas_SetLimit3, "CAnimalQuotas::SetLimit3", true},
    {0x00410860, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_DwordVector_InsertN, "util::DwordVector::InsertN"},
    {0x0042F6E0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_DwordVector_InsertN_42F6E0, "util::DwordVector::InsertN (0x42F6E0)"},
    {0x00417E80, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_CopyDwords, "util::CopyDwords"},
    {0x00415300, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_FindKind, "animals::FindKind", true},
    {0x004152E0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_KindFlag, "animals::KindFlag"},
    {0x00416110, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_IsCell10, "animals::IsCell10"},
    {0x004160A0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_HasNeighbourCell10, "animals::HasNeighbourCell10"},
    {0x0040EA80, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_IsAnimalTypeId, "animals::IsAnimalTypeId"},
    {0x00416390, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CAnimalManager_LoadAnimalData, "CAnimalManager::LoadAnimalData", true},
    {0x004F31C0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_KindName, "animals::KindName", true},
    {0x0050E010, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_MatchesCell, "animals::MatchesCell", true},
    {0x004177F0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAnimalManager_HasNearCell, "CAnimalManager::HasNearCell", true},
    {0x004159E0, {0x83, 0xEC, 0x10, 0x8B, 0x15}, (void *)S4R_CAnimalManager_PlaceRandomInBlock, "CAnimalManager::PlaceRandomInBlock"},
    {0x00417240, {0x6A, 0xFF, 0x68, 0x0B, 0x1E}, (void *)S4R_CreateAnimal, "animals::CreateAnimal", true},
    {0x00418910, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAnimal_SetKind, "CAnimal::SetKind", true},
    {0x00415890, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CAnimalManager_PlaceAnimal, "CAnimalManager::PlaceAnimal"},
    {0x00415D50, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAnimalManager_PlaceNearObjects, "CAnimalManager::PlaceNearObjects"},
    {0x00415E80, {0x56, 0x8B, 0xF1, 0x8B, 0x96}, (void *)S4R_CAnimalManager_Update, "CAnimalManager::Update", true},
    {0x00417070, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAnimalManager_Spawn, "CAnimalManager::Spawn", true},
    {0x004172D0, {0x8B, 0x15, 0x08, 0x2A, 0xA3}, (void *)S4R_CAnimalManager_ViewSpawnCells, "CAnimalManager::ViewSpawnCells", true},
    {0x00417590, {0x83, 0xEC, 0x18, 0x8B, 0x15}, (void *)S4R_CAnimalManager_ViewSpawnBlock, "CAnimalManager::ViewSpawnBlock", true},
    {0x004173C0, {0x83, 0xEC, 0x14, 0x8B, 0x44}, (void *)S4R_CAnimalManager_SpawnKindAt, "CAnimalManager::SpawnKindAt", true},
    {0x00415910, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CAnimalManager_PlaceKind, "CAnimalManager::PlaceKind", true},
    {0x00415970, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAnimalManager_Remove, "CAnimalManager::Remove", true},
    {0x00419240, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CLandAnimal_RemoveFromManager, "CLandAnimal::RemoveFromManager"},
    {0x00413950, {0x8B, 0x41, 0x5C, 0x83, 0xC0}, (void *)S4R_CAnimal_SetRecord, "CAnimal::SetRecord"},
    {0x00413BC0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAnimal_SetPending, "CAnimal::SetPending", true},
    {0x00413C60, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAnimal_SetState2, "CAnimal::SetState2", true},
    {0x00413CA0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAnimal_SetState3, "CAnimal::SetState3", true},
    {0x00413CE0, {0x56, 0x8B, 0xF1, 0x6A, 0x01}, (void *)S4R_CAnimal_SetState4, "CAnimal::SetState4", true},
    {0x00413D10, {0x8A, 0x41, 0x78, 0x84, 0xC0}, (void *)S4R_CAnimal_SetState5, "CAnimal::SetState5", true},
    {0x00415340, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAnimalManager_Initialise, "CAnimalManager::Initialise"},
    {0x00475FE0, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CObjectList_Register, "CObjectList::Register", true},
    {0x00475F50, {0xA1, 0x78, 0xC9, 0x62, 0x00}, (void *)S4R_CObjectList_AllocId, "CObjectList::AllocId"},
    {0x004763F0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CObjectList_Delete, "CObjectList::Delete"},
    {0x004533C0, {0x8B, 0x41, 0x04, 0x40, 0x89}, (void *)S4R_CRandom_Next, "util::CRandom::Next"},
    {0x0046F3D0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_FlyingEntityOfId, "game::FlyingEntityOfId"},
    {0x0045B000, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ReleaseObjectInCell, "game::ReleaseObjectInCell"},
    {0x00476940, {0x83, 0xEC, 0x34, 0x53, 0x8B}, (void *)S4R_CMapObjectMgr_UnregisterFromLogicUpdate, "CMapObjectMgr::UnregisterFromLogicUpdate"},
    {0x00477A30, {0x83, 0xEC, 0x30, 0x53, 0x8B}, (void *)S4R_DequeErase, "msvc6::DequeErase"},
    {0x004781F0, {0x8B, 0x41, 0x08, 0x8B, 0x54}, (void *)S4R_DequeAdd, "msvc6::DequeAdd"},
    {0x004781C0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_DequeIteratorInit, "msvc6::DequeIterator::Init (0x4781C0)"},
    {0x00478120, {0x8B, 0xC1, 0x33, 0xC9, 0x89}, (void *)S4R_DequeIteratorClear, "msvc6::DequeIterator::Clear (0x478120)"},
    {0x00478260, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_DequeCopyRange, "msvc6::DequeCopyRange (0x478260)"},
    {0x00476070, {0x83, 0xEC, 0x14, 0x8B, 0x44}, (void *)S4R_CMapObjectMgr_Kill, "CMapObjectMgr::Kill"},
    {0x00470CD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_ObjectBase_ConvertEventIntoGoal, "ObjectBase::ConvertEventIntoGoal"},
    {0x004203B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBuilding_LogicUpdate, "CBuilding::LogicUpdate"},
    {0x0041EDA0, {0xA1, 0x80, 0x81, 0x62, 0x00}, (void *)S4R_CBuilding_ReturnGlobal628180, "CBuilding::ReturnGlobal628180 (slot 0; 0x41EDA0; reads the global 0x628180)"},
    {0x00420400, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CBuilding_ReturnWord46WhenZero, "CBuilding::ReturnWord46WhenZero (slot 18; 0x420400; returns the word at +0x46 when the flag is zero; otherwise 0)"},
    {0x00420290, {0x8B, 0x49, 0x4C, 0x8B, 0xC1}, (void *)S4R_CBuilding_CellOfPoint4C, "CBuilding::CellOfPoint4C (0x420290; the cell index of the point at +0x4C; ret 0)"},
    {0x00420390, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CBuilding_NotifyListWhere, "CBuilding::NotifyListWhere (slot 30; 0x420390; forwards the value and the object to the list walk 0x47A270 with the list at +0x5C)"},
    {0x00420420, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CBuilding_SubHealthByRole, "CBuilding::SubHealthByRole (slot 8; 0x420420; the role slot 27 count of the damage lowers the health at +0x21)"},
    {0x0041F160, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBuilding_Save, "CBuilding::Save (slot 1; 0x41F160; base save then object list then fields then role slot 28 byte and role dump)"},
    {0x0041F270, {0x56, 0x8B, 0xF1, 0xE8, 0xC8}, (void *)S4R_CBuilding_Refresh, "CBuilding::Refresh (slot 3; 0x41F270; clears flag bits 9 and 10; re-registers; role slot 7; and 0x42A690 when the role's object is set)"},
    {0x00470E50, {0x83, 0xEC, 0x10, 0x33, 0xC0}, (void *)S4R_CBuilding_RecordOnScreenValue, "CBuilding::RecordOnScreenValue (0x470E50; name guessed; appends the visible building value to the screen vector at 0x794BF0)"},
    {0x00471130, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CBuilding_PostEvent, "CBuilding::PostEvent (vtable slot 20; 0x471130; name guessed; traces the event and appends it to the event vector at +0x34)"},
    {0x0041F2B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBuilding_RemoveFromWorld, "CBuilding::RemoveFromWorld (vtable slot 4; 0x41F2B0; name guessed)"},
    {0x0041F8E0, {0xA0, 0x02, 0x4C, 0x79, 0x00}, (void *)S4R_CBuilding_StepAndDraw, "CBuilding::StepAndDraw (slot 5; 0x41F8E0)"},
    {0x00514FE0, {0x8B, 0x41, 0x04, 0x85, 0xC0}, (void *)msvc6::S4R_MsvcNodeCursor_SeekNonEmpty, "msvc6::MsvcNodeCursor::SeekNonEmpty (guess: owner not known; 0x514FE0; seeks the first node with a positive count and returns bool)"},
    {0x0058AAB0, {0x8B, 0x51, 0x08, 0x56, 0x8B}, (void *)S4R_TextLineReader_NextChar, "TextLineReader::NextChar (guess: owner not known; 0x58AAB0; folds CR and CRLF into LF and counts lines and columns)"},
    {0x0057FF80, {0x81, 0xEC, 0x20, 0x04, 0x00}, (void *)S4R_CSimpleNet_SendPacket, "CSimpleNet::SendPacket (vtable slot 8; 0x57FF80; name guessed; packs a record into 0xA31C28, queues it when flagged, and sends it through slot 18)"},
    {0x0057FC00, {0x83, 0xEC, 0x18, 0x8B, 0x44}, (void *)S4R_CSimpleNet_ReceivePacket, "CSimpleNet::ReceivePacket (vtable slot 7; 0x57FC00; name guessed)"},
    {0x0057FE70, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CSimpleNet_RemoveAcknowledged, "CSimpleNet::RemoveAcknowledged (vtable slot 20; 0x57FE70; name guessed)"},
    {0x0057FEE0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSimpleNet_RemoveMessagesForAddress, "CSimpleNet::RemoveMessagesForAddress (vtable slot 13; 0x57FEE0; name guessed)"},
    {0x0057ED90, {0x8B, 0x81, 0x98, 0x01, 0x00}, (void *)S4R_CSimpleNet_ReturnDword198, "CSimpleNet::ReturnDword198 (vtable slot 12; 0x57ED90; name guessed)"},
    {0x0057EE70, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CSimpleNet_SetDwordB4, "CSimpleNet::SetDwordB4 (vtable slot 17; 0x57EE70; name guessed)"},
    {0x0057EDA0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CSimpleNet_ClearResendList, "CSimpleNet::ClearResendList (vtable slot 14; 0x57EDA0; name from its trace text)"},
    {0x005805B0, {0x8B, 0x41, 0x0C, 0x56, 0x8B}, (void *)S4R_CSimpleNet_IsListedOrCurrent, "CSimpleNet::IsListedOrCurrent (vtable slot 15; 0x5805B0; name guessed)"},
    {0x005804C0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CSimpleNet_SendRecordTo, "CSimpleNet::SendRecordTo (vtable slot 19; 0x5804C0; name guessed)"},
    {0x00580210, {0x83, 0xEC, 0x14, 0x8B, 0x44}, (void *)S4R_CSimpleNet_SendBroadcastOverNodes, "CSimpleNet::SendBroadcastOverNodes (vtable slot 18; 0x580210; name from its Broadcast trace texts)"},
    {0x0057FB00, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CSimpleNet_SelectSockets, "CSimpleNet::SelectSockets (vtable slot 6; 0x57FB00; builds a select fd set from the socket list and polls it with a zero timeout)"},
    {0x00580170, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CSimpleNet_PollNodes, "CSimpleNet::PollNodes (vtable slot 5; 0x580170; polls the timed node list and logs each expired node)"},
    {0x0057EE00, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSimpleNet_ConvertAddressString, "CSimpleNet::ConvertAddressString (vtable slot 16; 0x57EE00; inet_addr of the string argument, then releases the string buffer)"},
    {0x00580590, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CSimpleNet_StoreAddressAndConvert, "CSimpleNet::StoreAddressAndConvert (vtable slot 11; 0x580590; stores the argument at 0xA31C24 and returns the Winsock inet_ntoa result)"},
    {0x0057EC20, {0x51, 0x8A, 0x81, 0xD0, 0x00}, (void *)S4R_CSimpleNet_CopyBufferTo, "CSimpleNet::CopyBufferTo (vtable slot 2; 0x57EC20; copies the string at +0xD0 into the output string)"},
    {0x0057FA30, {0x51, 0x8A, 0x44, 0x24, 0x08}, (void *)S4R_CSimpleNet_CopyEmbeddedTextTo, "CSimpleNet::CopyEmbeddedTextTo (vtable slot 3; 0x57FA30; constructs the output string from the text at +0x14)"},
    {0x0057EE80, {0x6A, 0xFF, 0x68, 0x69, 0xEA}, (void *)S4R_CSimpleNet_SetMessage, "CSimpleNet::SetMessage (vtable slot 21; 0x57EE80; stores the text as the message at +0xD0 and the flag at +0xCC)"},
    {0x0057F050, {0x6A, 0xFF, 0x68, 0x89, 0xEA}, (void *)S4R_CSimpleNet_SetMessageLiteral, "CSimpleNet::SetMessageLiteral (vtable slot 22; 0x57F050; sets the message at +0xD0 to the empty string at 0x6829C4 and clears the flag at +0xCC)"},
    {0x0057F3E0, {0x81, 0xEC, 0x90, 0x01, 0x00}, (void *)S4R_CSimpleNet_StartWinsock, "CSimpleNet::StartWinsock (vtable slot 23; 0x57F3E0; WSAStartup(0x101) and an error message through slot 21 for the codes 10036, 10067, 10091 and 10092)"},
    {0x004966A0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)msvc6::S4R_MsvcPairIterBool_Init, "msvc6::MsvcPairIterBool::Init (guess: the pair constructor behind the map insert 0x496450; 0x4966A0; copies the dword and the byte; returns this)"},
    {0x004203D0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CBuilding_SetWord46WhenZero, "CBuilding::SetWord46WhenZero (slot 17; 0x4203D0; stores the low word of the value at +0x46 if the flag is zero; sets bit 0x20 of +0x14 if the value is above zero; else clears it)"},
    {0x00420380, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CBuilding_NotifyIds, "CBuilding::NotifyIds (slot 31; 0x420380; the object list at +0x5C gets NotifyEach with the value)"},
    {0x00420360, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CBuilding_RemoveIdAndNotifyRole, "CBuilding::RemoveIdAndNotifyRole (slot 16; 0x420360; removes the value from the list at +0x5C and calls slot 31 of the role at +0x58 with this and the value)"},
    {0x0041ED90, {0x8B, 0xC1, 0x50, 0x8B, 0x48}, (void *)S4R_CBuilding_RoleBaseStep, "CBuilding::RoleBaseStep (slot 28; 0x41ED90; calls slot 4 of the role at +0x58 (its base step) with this and returns its result)"},
    {0x0041EDB0, {0x8B, 0xC1, 0x56, 0x8B, 0x74}, (void *)S4R_CBuilding_HandleEventInRole, "CBuilding::HandleEventInRole (slot 27; 0x41EDB0; calls slot 23 of the role at +0x58 with this and the event and returns its result)"},
    {0x0047A0E0, {0x53, 0x8B, 0xD9, 0x56, 0x57}, (void *)S4R_ObjectIdList_AppendIdAndNotify, "ObjectIdList::AppendIdAndNotify (0x47A0E0; appends a node with the id at the tail and calls slot 17 of CObjectList[id] with 0 and the value)"},
    {0x00420340, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CBuilding_AppendIdNode, "CBuilding::AppendIdNode (slot 29; 0x420340; appends the id to the list at +0x5C with the building word +8 as the value)"},
    {0x004202B0, {0x8B, 0x49, 0x48, 0x8B, 0xC1}, (void *)S4R_CBuilding_FootprintCellIndex, "CBuilding::FootprintCellIndex (0x4202B0; cell index of the footprint point +0x48)"},
    {0x00419D10, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, (void *)S4R_CPile_LogicUpdate, "CPile::LogicUpdate"},
    {0x00454510, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CSettler_LogicUpdate, "CSettler::LogicUpdate"},
    {0x00476470, {0x81, 0xEC, 0xA4, 0x08, 0x00}, (void *)S4R_CMapObjectMgr_LogicUpdate, "CMapObjectMgr::LogicUpdate"},
    {0x0058A740, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_Adler32, "util::Adler32"},
    {0x004767E0, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CMapObjectMgr_RegisterForLogicUpdate, "CMapObjectMgr::RegisterForLogicUpdate"},
    {0x00477F00, {0x83, 0xEC, 0x0C, 0x53, 0x56}, (void *)S4R_DequeBuyFront, "msvc6::DequeRecord::BuyFront"},
    {0x00462CA0, {0x51, 0x53, 0x56, 0x57, 0x33}, (void *)S4R_ReleaseFlaggedRecords, "game::ReleaseFlaggedRecords (0x462CA0)", true},
    {0x00477D70, {0x8B, 0xC1, 0x8B, 0x48, 0x08}, (void *)S4R_DequeIncrement, "msvc6::DequeIncrement"},
    {0x00478A40, {0x8B, 0xC1, 0x8B, 0x48, 0x08}, (void *)S4R_DequeDecrement, "msvc6::DequeDecrement"},
    {0x004780A0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_DequePopFront, "msvc6::DequePopFront"},
    {0x00478130, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_DequePopBack, "msvc6::DequePopBack"},
    {0x004184C0, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_AllocAnimalBlock, "animals::AllocBlock"},
    {0x005888A0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_BlockPool_Refill, "util::BlockPool::Refill"},
    {0x004724C0, {0x6A, 0xFF, 0x68, 0xDB, 0x45}, (void *)S4R_ObjectBase_Construct, "game::ObjectBase::Construct"},
    {0x00479C50, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_MovingEntity_Construct, "game::MovingEntity::Construct"},
    {0x00413310, {0x6A, 0xFF, 0x68, 0x63, 0x1C}, (void *)S4R_CAnimal_Construct, "animals::CAnimal::Construct", true},
    {0x00417F30, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_CLandAnimal_Construct, "animals::CLandAnimal::Construct", true},
    {0x00586050, {0x8B, 0x81, 0x7C, 0x07, 0x00}, (void *)S4R_KindTableCount, "animals::KindTableCount", true},
    {0x00416D10, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_AddKindTasks, "animals::AddKindTasks"},
    {0x005888E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_BlockPool_Mark, "util::BlockPool::Mark"},
    {0x00588910, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_BlockPool_Unmark, "util::BlockPool::Unmark"},
    {0x004141F0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAnimalQuotas_CountRandomKind, "CAnimalQuotas::CountRandomKind"},
    {0x004177B0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CellIsFree, "animals::CellIsFree"},
    {0x00417760, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CountCellGroups, "animals::CountCellGroups", true},
    {0x00414270, {0xA1, 0x28, 0x2A, 0xA3, 0x00}, (void *)S4R_CAnimalQuotas_CountKind14, "CAnimalQuotas::CountKind14"},
    {0x004142D0, {0xA1, 0x28, 0x2A, 0xA3, 0x00}, (void *)S4R_CAnimalQuotas_CountKind15, "CAnimalQuotas::CountKind15"},
    {0x00414330, {0xA1, 0x28, 0x2A, 0xA3, 0x00}, (void *)S4R_CAnimalQuotas_CountKind17, "CAnimalQuotas::CountKind17"},
    {0x005253C0, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CWalkingShip_Construct, "CWalkingShip::ctor"},
    {0x005257F0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CWalking_Create, "CWalking::Create"},
    {0x00525DA0, {0x57, 0x8B, 0x7C, 0x24, 0x08}, (void *)S4R_CWalking_Register, "CWalking::Register"},
    {0x00525ED0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CWalking_Unregister, "CWalking::Unregister"},
    {0x00526040, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_CWalking_UnregisterIfListed, "CWalking::UnregisterIfListed"},
    {0x00526010, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CWalking_Reregister, "CWalking::Reregister"},
    {0x00526060, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CWalking_UpdateRegistration, "CWalking::UpdateRegistration"},
    {0x0051BE00, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CWalkingCells_Add, "CWalkingCells::Add", true},
{0x0051BBE0, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_HexDirection, "HexDirection"},
{0x0051BAC0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_HexSector, "HexSector"},
    /* CBuildingSupplyPriority kind initializers (CBuildingSupplyPriority.cpp) */
    {0x004892A0, {0x6A, 0xFF, 0x68, 0x90, 0x4E}, (void *)S4R_CBuildingSupplyPriority_InitRomans, "CBuildingSupplyPriority Romans init"},
    {0x00489970, {0x6A, 0xFF, 0x68, 0x88, 0x4F}, (void *)S4R_CBuildingSupplyPriority_InitVikings, "CBuildingSupplyPriority Vikings init"},
    {0x0048A290, {0x6A, 0xFF, 0x68, 0x70, 0x50}, (void *)S4R_CBuildingSupplyPriority_InitMayans, "CBuildingSupplyPriority Mayans init"},
    {0x0048AAF0, {0x6A, 0xFF, 0x68, 0x50, 0x51}, (void *)S4R_CBuildingSupplyPriority_InitTrojans, "CBuildingSupplyPriority Trojans init"},
    {0x0048C6F0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CSupplyKindMap_Destroy, "CSupplyKindMap::Destroy"},
    {0x00488B30, {0x6A, 0xFF, 0x68, 0xD8, 0x4D}, (void *)S4R_CBuildingSupplyPriority_InitCommon, "CBuildingSupplyPriority::InitCommon"},
    {0x0048C370, {0x6A, 0xFF, 0x68, 0x70, 0x51}, (void *)S4R_CSupplyKindTable_At, "CSupplyKindTable::At"},
    {0x0048C520, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CSupplyKindMap_ConstructUnique, "CSupplyKindMap::ConstructUnique"},
    {0x0048C5D0, {0x83, 0xEC, 0x28, 0x8B, 0x44}, (void *)S4R_CSupplyKindMap_At, "CSupplyKindMap::At"},
    {0x0048C8C0, {0x51, 0x53, 0x8B, 0xD9, 0x8B}, (void *)S4R_CSupplyKindTable_Insert, "CSupplyKindTable::Insert"},
    {0x0048C9C0, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_SupplyKindTableEntry_Construct, "SupplyKindTableEntry::Construct"},
    {0x0048CB60, {0x51, 0x53, 0x8B, 0xD9, 0x8B}, (void *)S4R_CSupplyKindMap_Insert, "CSupplyKindMap::Insert"},
    {0x0048CC50, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CSupplyKindMap_Construct, "CSupplyKindMap::Construct"},
    {0x0048CC80, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CSupplyKindMap_Assign, "CSupplyKindMap::Assign"},
    {0x0048CEE0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_SupplyKindEntry_Construct, "SupplyKindEntry::Construct"},
    {0x0050AFC0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CAIMain_Update, "CAIMain::Update"},
    {0x0050B020, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CAIMain_PlayerAdded, "CAIMain::PlayerAdded"},
    {0x0050B050, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CAIMain_PlayerRemoved, "CAIMain::PlayerRemoved"},
    {0x0050AE30, {0x6A, 0xFF, 0x68, 0x46, 0xA6}, (void *)S4R_CAIMain_Ctor, "CAIMain constructor"},
    {0x0050ADE0, {0x6A, 0xFF, 0x68, 0x1B, 0xA6}, (void *)S4R_CAIMain_DtorBody, "CAIMain destructor body"},
    {0x0050AED0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAIMain_Start, "CAIMain::Start"},
    {0x0050AF40, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CAIMain_Stop, "CAIMain::Stop"},
    {0x0050AF30, {0x8A, 0x41, 0x04, 0xC3, 0x90}, (void *)S4R_CAIMain_IsActive, "CAIMain::IsActive"},
    {0x0050AF80, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAIMain_CreatePlayer, "CAIMain::CreatePlayer", true},
    {0x0050B0A0, {0x56, 0x57, 0x8B, 0xF9, 0xBE}, (void *)S4R_CAIMain_RemoveAllPlayers, "CAIMain::RemoveAllPlayers"},
    {0x0050B0C0, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CAIMain_HasPlayer, "CAIMain::HasPlayer"},
    {0x0050B0F0, {0x8B, 0x15, 0x88, 0xD5, 0x65}, (void *)S4R_CAIMain_Event, "CAIMain::Event"},
    {0x0050B3C0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CAIMain_ForwardPlayerRecordField, "CAIMain::ForwardPlayerRecordField (slot 12)"},
    {0x0050B3F0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CAIMain_GlobalForKind, "CAIMain::GlobalForKind (slot 13)"},
    {0x0050B470, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAIMain_NoOpSlot14, "CAIMain::NoOpSlot14 (slot 14)"},
    {0x0050B240, {0x8B, 0x4C, 0x24, 0x04, 0x56}, (void *)S4R_CAIMain_Load, "CAIMain::Load"},
    {0x0050B320, {0x55, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAIMain_Save, "CAIMain::Save"},
    {0x005030A0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_CAIAgent_Ctor, "agents::CAIAgent constructor"},
    {0x005030D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgent_DeletingDtor, "agents::CAIAgent deleting destructor"},
    {0x00512C30, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgent_DeletingDtor, "agents::CAIAgent::DeletingDtor (0x512C30)"},
    {0x005030F0, {0x8B, 0xC1, 0x8B, 0x48, 0x14}, (void *)S4R_CAIAgent_DtorBody, "agents::CAIAgent destructor body"},
    {0x00501B50, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAIAgent_Virtual2, "agents::CAIAgent::Virtual2 (slot 2)"},
    {0x00503110, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgent_Load, "agents::CAIAgent::Load"},
    {0x00503160, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgent_Save, "agents::CAIAgent::Save"},
    {0x005032E0, {0x8B, 0x44, 0x24, 0x04, 0x39}, (void *)S4R_CAIScheduler_Detach, "agents::CAIScheduler::Detach"},
    {0x00503300, {0x8B, 0x44, 0x24, 0x04, 0x57}, (void *)S4R_CAIScheduler_Unlink, "agents::CAIScheduler::Unlink"},
    {0x00503280, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CAIScheduler_InsertSorted, "agents::CAIScheduler::InsertSorted"},
    {0x00503370, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAIScheduler_SetKey, "agents::CAIScheduler::SetKey"},
    {0x005033A0, {0x83, 0xEC, 0x08, 0x8B, 0xD1}, (void *)S4R_CAIScheduler_Tick, "agents::CAIScheduler::Tick (0x5033A0)"},
    {0x005031D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIScheduler_ScalarDtor, "agents::CAIScheduler::ScalarDtor (0x5031D0)"},
    {0x005031F0, {0x6A, 0xFF, 0x68, 0x78, 0xA4}, (void *)S4R_CAIScheduler_DtorBody, "agents::CAIScheduler::DtorBody (0x5031F0)"},
    {0x00503350, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAIScheduler_ClearChildren, "agents::CAIScheduler::ClearChildren (0x503350)"},
    /* the evaluation agents (CAIAgentEvaluation, CAIAgentEvalDefence, CAIAgentEvalOffence) */
    {0x00505440, {0x56, 0x8B, 0xF1, 0x68, 0x34}, (void *)S4R_CAIAgentEvaluation_Ctor, "agents::CAIAgentEvaluation constructor", true},
    {0x00505470, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentEvaluation_DeletingDtor, "agents::CAIAgentEvaluation deleting destructor"},
    {0x00505490, {0xE9, 0x5B, 0xDC, 0xFF, 0xFF}, (void *)S4R_CAIAgentEvaluation_DtorBody, "agents::CAIAgentEvaluation destructor body"},
    {0x005054A0, {0x56, 0x8B, 0xF1, 0x8B, 0x56}, (void *)S4R_CAIAgentEvaluation_Tick, "agents::CAIAgentEvaluation::Tick (slot 1)"},
    {0x005056C0, {0x56, 0x8B, 0xF1, 0x68, 0x3C}, (void *)S4R_CAIAgentEvalDefence_Ctor, "agents::CAIAgentEvalDefence constructor"},
    {0x005056E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentEvalDefence_DeletingDtor, "agents::CAIAgentEvalDefence deleting destructor"},
    {0x00505700, {0xE9, 0xEB, 0xD9, 0xFF, 0xFF}, (void *)S4R_CAIAgentEvalDefence_DtorBody, "agents::CAIAgentEvalDefence destructor body"},
    {0x00505710, {0x8B, 0x49, 0x24, 0xE8, 0x98}, (void *)S4R_CAIAgentEvalDefence_Tick, "agents::CAIAgentEvalDefence::Tick (slot 1)"},
    {0x00505720, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentEvalDefence_Load, "agents::CAIAgentEvalDefence::Load (slot 3)"},
    {0x00505770, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentEvalDefence_Save, "agents::CAIAgentEvalDefence::Save (slot 4)"},
    {0x00512C60, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentEvalOffence_DeletingDtor, "agents::CAIAgentEvalOffence deleting destructor"},
    {0x00512C80, {0xE9, 0x6B, 0x04, 0xFF, 0xFF}, (void *)S4R_CAIAgentEvalOffence_DtorBody, "agents::CAIAgentEvalOffence destructor body"},
    {0x005057C0, {0x8B, 0x49, 0x24, 0xE8, 0x68}, (void *)S4R_CAIAgentEvalOffence_Tick, "agents::CAIAgentEvalOffence::Tick (slot 1)"},
    /* the attack agents (CAIAgentAttack, CAIAgentIntruderCombat, CAIAgentSquads, CAIAgentGlobalSuicideMission,
       agents::CAIAgentSuicideMissions, agents::CAIAgentThieves, agents::CAIAgentTowerOccupation): the lifecycle, and the save and load of
       Attack and GlobalSuicideMission. The three constructors inline in the owner's (0x512650) are not hooked */
    {0x00503540, {0x6A, 0xFF, 0x68, 0x98, 0xA4}, (void *)S4R_CAIAgentAttack_Ctor, "agents::CAIAgentAttack constructor"},
    {0x005035A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentAttack_DeletingDtor, "agents::CAIAgentAttack deleting destructor"},
    {0x005035C0, {0xE9, 0x2B, 0xFB, 0xFF, 0xFF}, (void *)S4R_CAIAgentAttack_DtorBody, "agents::CAIAgentAttack destructor body"},
    {0x005035D0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAIAgentAttack_Load, "agents::CAIAgentAttack::Load (slot 3)"},
    {0x00503680, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentAttack_Save, "agents::CAIAgentAttack::Save (slot 4)"},
    {0x005037D0, {0x33, 0xC0, 0x89, 0x41, 0x28}, (void *)S4R_CAIAgentAttack_Init, "agents::CAIAgentAttack::Init", true},
    {0x00503820, {0x33, 0xC0, 0x89, 0x41, 0x3C}, (void *)S4R_CAIAgentAttack_Reset, "agents::CAIAgentAttack::Reset", true},
    /* the attack tick and its helpers (CAIAgentAttack.cpp, CAIAgentAttack_Search.cpp, CAIAgentAttack_Nodes.cpp) */
    {0x00504020, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CAIAgentAttack_Tick, "agents::CAIAgentAttack::Tick (slot 1)"},
    {0x00503730, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAIAgentAttack_SetCounters, "agents::CAIAgentAttack::SetCounters", true},
    {0x00503750, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CAIAgentAttack_StartAttack, "agents::CAIAgentAttack::StartAttack"},
    {0x00503840, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAIAgentAttack_SetTarget, "agents::CAIAgentAttack::SetTarget", true},
    {0x005038E0, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CAIAgentAttack_FindTarget, "agents::CAIAgentAttack::FindTarget"},
    {0x00503A90, {0x53, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CAIAgentAttack_CheckTarget, "agents::CAIAgentAttack::CheckTarget"},
    {0x00503CF0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentAttack_CountMode3Nodes, "agents::CAIAgentAttack::CountMode3Nodes"},
    {0x00503D50, {0x83, 0xEC, 0x08, 0x56, 0x57}, (void *)S4R_CAIAgentAttack_RemoveNodesOfMode, "agents::CAIAgentAttack::RemoveNodesOfMode"},
    {0x00503DB0, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CAIAgentAttack_NotifyMode3Nodes, "agents::CAIAgentAttack::NotifyMode3Nodes"},
    {0x00503E60, {0x83, 0xEC, 0x08, 0x8D, 0x44}, (void *)S4R_CAIAgentAttack_FindNodeNear, "agents::CAIAgentAttack::FindNodeNear", true},
    {0x00503EE0, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CAIAgentAttack_ProcessNodes, "agents::CAIAgentAttack::ProcessNodes"},
    {0x00505A60, {0x56, 0x8B, 0xF1, 0x68, 0x78}, (void *)S4R_CAIAgentIntruderCombat_Ctor, "agents::CAIAgentIntruderCombat constructor"},
    {0x00505A80, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentIntruderCombat_DeletingDtor, "agents::CAIAgentIntruderCombat deleting destructor"},
    {0x00505AA0, {0xE9, 0x4B, 0xD6, 0xFF, 0xFF}, (void *)S4R_CAIAgentIntruderCombat_DtorBody, "agents::CAIAgentIntruderCombat destructor body"},
    {0x00505AB0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CAIAgentIntruderCombat_Tick, "agents::CAIAgentIntruderCombat::Tick (slot 1)"},
    {0x00505BE0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentIntruderCombat_SendToFreePlace, "agents::CAIAgentIntruderCombat::SendToFreePlace", true},
    {0x00505C70, {0x8B, 0x51, 0x28, 0x42, 0x8B}, (void *)S4R_CAIAgentIntruderCombat_NextScan, "agents::CAIAgentIntruderCombat::NextScan", true},
    {0x00505CA0, {0x83, 0xEC, 0x40, 0x8B, 0x41}, (void *)S4R_CAIAgentIntruderCombat_ScanKind, "agents::CAIAgentIntruderCombat::ScanKind", true},
    {0x00506DD0, {0x56, 0x8B, 0xF1, 0x68, 0x50}, (void *)S4R_CAIAgentSquads_Ctor, "agents::CAIAgentSquads constructor"},
    {0x00506DF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentSquads_DeletingDtor, "agents::CAIAgentSquads deleting destructor"},
    {0x00506E10, {0xE9, 0xDB, 0xC2, 0xFF, 0xFF}, (void *)S4R_CAIAgentSquads_DtorBody, "agents::CAIAgentSquads destructor body"},
    {0x00506F80, {0x81, 0xEC, 0x10, 0x04, 0x00}, (void *)S4R_CAIAgentSquads_Tick, "agents::CAIAgentSquads::Tick (slot 1)"},
    {0x00506E20, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAIAgentSquads_AttachMembers, "agents::CAIAgentSquads::AttachMembers", true},
    {0x00506F00, {0x8B, 0x41, 0x24, 0x8B, 0x4C}, (void *)S4R_CAIAgentSquads_LinkNodes, "agents::CAIAgentSquads::LinkNodes", true},
    {0x0050B6A0, {0x53, 0x8B, 0xD9, 0x57, 0xBF}, (void *)S4R_SAISquadList_Refresh, "agents::SAISquadList::Refresh"},
    {0x0050B700, {0x8B, 0x81, 0x88, 0x01, 0x00}, (void *)S4R_SAISquadList_RefreshIfStale, "agents::SAISquadList::RefreshIfStale (0x50B700)"},
    {0x0050B960, {0x8B, 0x11, 0x33, 0xC0, 0x56}, (void *)S4R_SAISquadTable_Find, "agents::SAISquadTable::Find", true},
    {0x0050B990, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_SAISquadTable_Add, "agents::SAISquadTable::Add", true},
    {0x0050BA20, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_SAISquadTable_SetFlag, "agents::SAISquadTable::SetFlag", true},
    {0x0050BA50, {0x8B, 0x11, 0x8B, 0x44, 0x24}, (void *)S4R_SAISquadTable_FirstUnflagged, "agents::SAISquadTable::FirstUnflagged", true},
    {0x0050CAC0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentGlobalSuicideMission_DeletingDtor, "agents::CAIAgentGlobalSuicideMission deleting destructor"},
    {0x0050CAE0, {0xE9, 0x0B, 0x66, 0xFF, 0xFF}, (void *)S4R_CAIAgentGlobalSuicideMission_DtorBody, "agents::CAIAgentGlobalSuicideMission destructor body"},
    {0x00506BE0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentGlobalSuicideMission_Load, "agents::CAIAgentGlobalSuicideMission::Load (slot 3)"},
    {0x00506C20, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentGlobalSuicideMission_Save, "agents::CAIAgentGlobalSuicideMission::Save (slot 4)"},
    {0x00506A00, {0x83, 0xEC, 0x18, 0x53, 0x8B}, (void *)S4R_CAIAgentGlobalSuicideMission_Tick, "agents::CAIAgentGlobalSuicideMission::Tick (slot 1)"},
    {0x00506930, {0x83, 0xEC, 0x0C, 0xA1, 0x48}, (void *)S4R_CAIAgentGlobalSuicideMission_FindTarget, "agents::CAIAgentGlobalSuicideMission::FindTarget", true},
    {0x005080F0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_RecordLow, "game::ai::MapCellRecordLow (0x5080F0)"},
    {0x00508110, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_RecordLowFromB, "game::ai::MapCellRecordLowFromB (0x508110)"},
    {0x00508140, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_RecordHigh, "game::ai::MapCellRecordHigh (0x508140)"},
    {0x00508160, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_FlagBit0, "game::ai::MapCellFlagBit0 (0x508160)"},
    {0x005080D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_RecordNibble, "game::ai::MapCellRecordNibble (0x5080D0)"},
    {0x005080A0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_AIMapCell_Distance_5080A0, "game::ai::MapCellDistance (0x5080A0)"},
    {0x00508180, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_AIMapCell_IsRock, "game::ai::MapCellIsRock (0x508180)"},
    {0x00512BA0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentSuicideMissions_DeletingDtor, "agents::CAIAgentSuicideMissions deleting destructor"},
    {0x00512BC0, {0xE9, 0x2B, 0x05, 0xFF, 0xFF}, (void *)S4R_CAIAgentSuicideMissions_DtorBody, "agents::CAIAgentSuicideMissions destructor body"},
    {0x00512C90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentThieves_DeletingDtor, "agents::CAIAgentThieves deleting destructor"},
    {0x00512CB0, {0xE9, 0x3B, 0x04, 0xFF, 0xFF}, (void *)S4R_CAIAgentThieves_DtorBody, "agents::CAIAgentThieves destructor body"},
    {0x00512B70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentTowerOccupation_DeletingDtor, "agents::CAIAgentTowerOccupation deleting destructor"},
    {0x00512B90, {0xE9, 0x5B, 0x05, 0xFF, 0xFF}, (void *)S4R_CAIAgentTowerOccupation_DtorBody, "agents::CAIAgentTowerOccupation destructor body"},
    {0x00506460, {0x53, 0x55, 0x8B, 0xE9, 0x33}, (void *)S4R_CAIAgentTowerOccupation_Tick, "agents::CAIAgentTowerOccupation::Tick (slot 1)"},
    {0x005064D0, {0x53, 0x8B, 0xD9, 0x8B, 0x43}, (void *)S4R_CAIAgentSuicideMissions_Tick, "agents::CAIAgentSuicideMissions::Tick (slot 1)"},
    {0x00506440, {0x33, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_CAIAgentThieves_Tick, "agents::CAIAgentThieves::Tick (slot 1)"},
    /* the Dark Tribe's agents (CAIAgentDarkTribe*.cpp), milestone 1: the lifecycle of the eight classes; the constructors of
       the seven small ones are inline in 0x511040 (original), so only the destructors and bodies are hooked there */
    {0x00501B00, {0x6A, 0xFF, 0x68, 0x58, 0xA4}, (void *)S4R_CAIAgentDarkTribeAttack_Ctor, "darktribe::CAIAgentDarkTribeAttack constructor"},
    {0x00501B70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeAttack_DeletingDtor, "darktribe::CAIAgentDarkTribeAttack deleting destructor"},
    {0x00501B90, {0xE9, 0x5B, 0x15, 0x00, 0x00}, (void *)S4R_CAIAgentDarkTribeAttack_DtorBody, "darktribe::CAIAgentDarkTribeAttack destructor body"},
    {0x00501BA0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAIAgentDarkTribeAttack_Load, "darktribe::CAIAgentDarkTribeAttack::Load (slot 3)"},
    {0x00501C50, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentDarkTribeAttack_Save, "darktribe::CAIAgentDarkTribeAttack::Save (slot 4)"},
    {0x00501CE0, {0x51, 0x8B, 0x41, 0x24, 0x33}, (void *)S4R_CAIAgentDarkTribeAttack_Init, "darktribe::CAIAgentDarkTribeAttack::Init"},
    {0x005113C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeDarkGardeners_DeletingDtor, "darktribe::CAIAgentDarkTribeDarkGardeners deleting destructor"},
    {0x005113E0, {0xE9, 0x0B, 0x1D, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeDarkGardeners_DtorBody, "darktribe::CAIAgentDarkTribeDarkGardeners destructor body"},
    {0x005113F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeMushroomFarms_DeletingDtor, "darktribe::CAIAgentDarkTribeMushroomFarms deleting destructor"},
    {0x00511410, {0xE9, 0xDB, 0x1C, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeMushroomFarms_DtorBody, "darktribe::CAIAgentDarkTribeMushroomFarms destructor body"},
    {0x00511420, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeRecruitment_DeletingDtor, "darktribe::CAIAgentDarkTribeRecruitment deleting destructor"},
    {0x00511440, {0xE9, 0xAB, 0x1C, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeRecruitment_DtorBody, "darktribe::CAIAgentDarkTribeRecruitment destructor body"},
    {0x00511450, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeShamans_DeletingDtor, "darktribe::CAIAgentDarkTribeShamans deleting destructor"},
    {0x00511470, {0xE9, 0x7B, 0x1C, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeShamans_DtorBody, "darktribe::CAIAgentDarkTribeShamans destructor body"},
    {0x00511490, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeManakopters_DeletingDtor, "darktribe::CAIAgentDarkTribeManakopters deleting destructor"},
    {0x005114B0, {0xE9, 0x3B, 0x1C, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeManakopters_DtorBody, "darktribe::CAIAgentDarkTribeManakopters destructor body"},
    {0x005114C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeSquadManager_DeletingDtor, "darktribe::CAIAgentDarkTribeSquadManager deleting destructor"},
    {0x005114E0, {0xE9, 0x0B, 0x1C, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeSquadManager_DtorBody, "darktribe::CAIAgentDarkTribeSquadManager destructor body"},
    {0x005114F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentDarkTribeManakopterHalls_DeletingDtor, "darktribe::CAIAgentDarkTribeManakopterHalls deleting destructor"},
    {0x00511510, {0xE9, 0xDB, 0x1B, 0xFF, 0xFF}, (void *)S4R_CAIAgentDarkTribeManakopterHalls_DtorBody, "darktribe::CAIAgentDarkTribeManakopterHalls destructor body"},
    {0x00505320, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentDarkTribeManakopterHalls_Load, "darktribe::CAIAgentDarkTribeManakopterHalls::Load (slot 3)"},
    {0x00505370, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIAgentDarkTribeManakopterHalls_Save, "darktribe::CAIAgentDarkTribeManakopterHalls::Save (slot 4)"},
    /* the Dark Tribe's ticks (milestone 2): the recruitment, the squad manager (its helpers), the shamans, the dark gardeners,
       the mushroom farms, the manakopter halls and the manakopters' stub; the bytes are from pefile */
    {0x00504640, {0x83, 0xEC, 0x24, 0x8B, 0x41}, (void *)S4R_CAIAgentDarkTribeRecruitment_Tick, "darktribe::CAIAgentDarkTribeRecruitment::Tick (slot 1)"},
    {0x005048E0, {0x8B, 0x44, 0x24, 0x08, 0x3D}, (void *)S4R_CAIAgentDarkTribeRecruitment_Scale, "darktribe::CAIAgentDarkTribeRecruitment::Scale (cdecl)", true},
    {0x00504B80, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CAIAgentDarkTribeSquadManager_Tick, "darktribe::CAIAgentDarkTribeSquadManager::Tick (slot 1)"},
    {0x005049A0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAIAgentDarkTribeSquadManager_AttachMembers, "darktribe::CAIAgentDarkTribeSquadManager::AttachMembers", true},
    {0x00504A80, {0x8B, 0x41, 0x24, 0x8B, 0x4C}, (void *)S4R_CAIAgentDarkTribeSquadManager_LinkNodes, "darktribe::CAIAgentDarkTribeSquadManager::LinkNodes", true},
    {0x00504B00, {0x8B, 0x41, 0x24, 0x8B, 0x4C}, (void *)S4R_CAIAgentDarkTribeSquadManager_MarkObjects, "darktribe::CAIAgentDarkTribeSquadManager::MarkObjects", true},
    {0x00504E10, {0x83, 0xEC, 0x0C, 0x55, 0x8B}, (void *)S4R_CAIAgentDarkTribeShamans_Tick, "darktribe::CAIAgentDarkTribeShamans::Tick (slot 1)"},
    {0x00504F40, {0x83, 0xEC, 0x18, 0x53, 0x8B}, (void *)S4R_CAIAgentDarkTribeDarkGardeners_Tick, "darktribe::CAIAgentDarkTribeDarkGardeners::Tick (slot 1)"},
    {0x00505130, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CAIAgentDarkTribeMushroomFarms_Tick, "darktribe::CAIAgentDarkTribeMushroomFarms::Tick (slot 1)"},
    {0x00505250, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CAIAgentDarkTribeManakopterHalls_Tick, "darktribe::CAIAgentDarkTribeManakopterHalls::Tick (slot 1)"},
    {0x00511480, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CAIAgentDarkTribeManakopters_Tick, "darktribe::CAIAgentDarkTribeManakopters::Tick (slot 1, stub)"},
    /* the Dark Tribe attack agent (milestone 3): its tick (the state machine) and the helpers rebuilt in CAIAgentDarkTribeAttack_Helpers.cpp */
    {0x00502BC0, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CAIAgentDarkTribeAttack_Tick, "darktribe::CAIAgentDarkTribeAttack::Tick (slot 1)"},
    {0x00501D50, {0x8B, 0x41, 0x24, 0x8B, 0x80}, (void *)S4R_CAIAgentDarkTribeAttack_HasCountedNode, "darktribe::CAIAgentDarkTribeAttack::HasCountedNode"},
    {0x00501D80, {0x8B, 0x41, 0x24, 0x56, 0x8B}, (void *)S4R_CAIAgentDarkTribeAttack_HasKindNode, "darktribe::CAIAgentDarkTribeAttack::HasKindNode"},
    {0x00501DC0, {0x8B, 0x41, 0x24, 0x6A, 0x0F}, (void *)S4R_CAIAgentDarkTribeAttack_Locate, "darktribe::CAIAgentDarkTribeAttack::Locate", true},
    {0x00501DE0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_NodesReady, "darktribe::CAIAgentDarkTribeAttack::NodesReady"},
    {0x00501E40, {0x83, 0xEC, 0x10, 0x53, 0x56}, (void *)S4R_CAIAgentDarkTribeAttack_BucketsReady, "darktribe::CAIAgentDarkTribeAttack::BucketsReady"},
    {0x00501EF0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_OrderMode, "darktribe::CAIAgentDarkTribeAttack::OrderMode"},
    {0x00501F60, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CAIAgentDarkTribeAttack_OrderLinked, "darktribe::CAIAgentDarkTribeAttack::OrderLinked"},
    {0x00501FE0, {0x83, 0xEC, 0x08, 0x57, 0x8B}, (void *)S4R_CAIAgentDarkTribeAttack_OrderNine, "darktribe::CAIAgentDarkTribeAttack::OrderNine"},
    {0x00502070, {0x8B, 0x41, 0x34, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_OrderFlagged, "darktribe::CAIAgentDarkTribeAttack::OrderFlagged"},
    {0x005025A0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_CountMode8, "darktribe::CAIAgentDarkTribeAttack::CountMode8"},
    {0x00502620, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_CountFlagged, "darktribe::CAIAgentDarkTribeAttack::CountFlagged"},
    {0x00502680, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_FlaggedAreTen, "darktribe::CAIAgentDarkTribeAttack::FlaggedAreTen"},
    {0x005026D0, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_SetFlagByMode, "darktribe::CAIAgentDarkTribeAttack::SetFlagByMode"},
    {0x00502740, {0x8B, 0x41, 0x24, 0x83, 0xEC}, (void *)S4R_CAIAgentDarkTribeAttack_ClearFlags, "darktribe::CAIAgentDarkTribeAttack::ClearFlags"},
    {0x005027A0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CAIAgentDarkTribeAttack_SetCandidate, "darktribe::CAIAgentDarkTribeAttack::SetCandidate"},
    /* CSettler (CSettler.cpp) */
    {0x00453490, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CSettler_ConstructForLoad, "game::simulation::CSettler::ConstructForLoad"},
    {0x00453440, {0xA1, 0x44, 0xA0, 0x62, 0x00}, (void *)S4R_CSettler_ReturnGlobal62A044, "game::simulation::CSettler::ReturnGlobal62A044 (slot 0; 0x453440; reads the global 0x62A044)"},
    {0x004534D0, {0x6A, 0xFF, 0x68, 0xCB, 0x36}, (void *)S4R_CSettler_Create, "game::simulation::CSettler::Create"},
    {0x00453180, {0x6A, 0xFF, 0x68, 0xA3, 0x36}, (void *)S4R_CSettler_CreateAndPlace, "game::simulation::CSettler::CreateAndPlace"},
    {0x004535E0, {0x6A, 0xFF, 0x68, 0xE8, 0x36}, (void *)S4R_CSettler_Destruct, "game::simulation::CSettler::Destruct", true},
    {0x00453470, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CSettler_ScalarDeleting, "game::simulation::CSettler::ScalarDeleting"},
    {0x004536B0, {0x8A, 0x0D, 0x64, 0xC4, 0x72}, (void *)S4R_CSettler_FreeBlock, "game::simulation::CSettler::FreeBlock"},
    {0x00454790, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CSettler_TakeDamage, "game::simulation::CSettler::TakeDamage (slot 8)"},
    {0x00453AF0, {0x6A, 0xFF, 0x68, 0x40, 0x37}, (void *)S4R_CSettler_AssignFleeRole, "game::simulation::CSettler::AssignFleeRole"},
    {0x00459260, {0x83, 0xEC, 0x1C, 0x53, 0x56}, (void *)S4R_ISettlerRole_StartWalkTasks, "game::roles::ISettlerRole::StartWalkTasks"},
    {0x0043C630, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_DispatchTaskKindA, "game::tasks::DispatchTaskKindA (0x43C630)"},
    {0x0043C670, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_DispatchTaskKindB, "game::tasks::DispatchTaskKindB (0x43C670)"},
    {0x0043CF50, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_KeyPairList_Contains, "game::tasks::KeyPairContains (0x43CF50)", true},
    {0x0043D230, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_KeyPairList_Remove, "game::tasks::KeyPairRemove (0x43D230)"},
    {0x0043CFC0, {0x83, 0xEC, 0x0C, 0x53, 0x8B}, (void *)S4R_KeyPairList_Add, "game::tasks::KeyPairAdd (0x43CFC0)"},
    {0x0043C6B0, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_KeyPairList_RemoveKind, "game::tasks::RemoveKindPair (0x43C6B0)", true},
    {0x0046E0D0, {0x56, 0x8B, 0xF1, 0x8B, 0x86}, (void *)S4R_NotifyOwnerObject, "game::simulation::NotifyOwnerObject (0x46E0D0)"},
    {0x004BB900, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_FindNearestObject, "game::simulation::FindNearestObject (0x4BB900)"},
    {0x00440920, {0x6A, 0xFF, 0x68, 0x88, 0x30}, (void *)S4R_ArmTask, "game::tasks::ArmTask (0x440920)"},
    {0x0046C480, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_UnlinkFromBucket, "game::simulation::UnlinkFromBucket (0x46C480)"},
    {0x0046C430, {0x8B, 0x54, 0x24, 0x0C, 0x56}, (void *)S4R_InsertIntoBucket, "game::simulation::InsertIntoBucket (0x46C430)"},
    {0x004699D0, {0xF7, 0x41, 0x14, 0x00, 0x00}, (void *)S4R_CVehicle_RegisterIfFlag25, "game::simulation::CVehicle::RegisterIfFlag25 (slot 19)"},
    {0x00469AF0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CVehicle_RelinkRoleAndNotify, "game::simulation::CVehicle::RelinkRoleAndNotify (slot 40)"},
    {0x00469230, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CVehicle_DeletingDestructor, "game::simulation::CVehicle::DeletingDestructor (slot 2)"},
    {0x00469980, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, (void *)S4R_CVehicle_SetTypeRecordAndRegister, "game::simulation::CVehicle::SetTypeRecordAndRegister (slot 3)"},
    {0x0046A1C0, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, (void *)S4R_CVehicle_LogicUpdate, "game::simulation::CVehicle::LogicUpdate (slot 25)"},
    {0x0041B4D0, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_LoadObjectByKind, "game::persistence::LoadObjectByKind (0x41B4D0)", true},
    {0x0041A790, {0x6A, 0xFF, 0x68, 0xA8, 0x1F},(void *)S4R_ReleaseTaskLists, "game::tasks::ReleaseTaskLists (0x41A790)"},
    {0x0041BB60, {0x33, 0xC0, 0x8A, 0x41, 0x20}, (void *)S4R_VisitEntriesSlot20, "game::tasks::VisitEntriesSlot20 (0x41BB60)"},
    {0x0041BBA0, {0x53, 0x8B, 0xD9, 0x33, 0xC0}, (void *)S4R_VisitEntriesSlot17, "game::tasks::VisitEntriesSlot17 (0x41BBA0)"},
    {0x0041BBF0, {0x8B, 0xD1, 0x57, 0xB9, 0x08}, (void *)S4R_ClearEntries, "game::tasks::ClearEntries (0x41BBF0)"},
    {0x0041A690, {0x8B, 0x44, 0x24, 0x08, 0x56},(void *)S4R_AddToCellList, "game::map::AddToCellList (0x41A690)"},
    {0x0041A6F0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_RemoveFromCellList, "game::map::RemoveFromCellList (0x41A6F0)"},
    {0x0041AA50, {0x8B, 0x41, 0x14, 0xC1, 0xE8}, (void *)S4R_RemoveIfListed, "game::map::RemoveIfListed (0x41AA50)"},
    {0x0049A9C0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CellListInsertHead, "game::map::CellListInsertHead (0x49A9C0)"},
    {0x0049AA20, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CellListRemove, "game::map::CellListRemove (0x49AA20)", true},
    {0x0043FF80, {0x8B, 0x44, 0x24, 0x04, 0x6A},(void *)S4R_KeyPairRemoveKindOne, "game::tasks::KeyPairRemoveKindOne (0x43FF80)", true},
    {0x00469C70, {0x64, 0xA1, 0x00, 0x00, 0x00},(void *)S4R_ReleaseObjectTasks, "game::tasks::ReleaseObjectTasks (0x469C70)"},
    {0x0046C3A0, {0x8B, 0x44, 0x24, 0x04, 0x53},(void *)S4R_RemoveFromOwnerBucket, "game::simulation::RemoveFromOwnerBucket (0x46C3A0)", true},
    {0x004B96D0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_SubtractStatTable5, "game::simulation::SubtractStatTable5 (0x4B96D0)", true},
    {0x0047A160, {0x53, 0x8B, 0xD9, 0x56, 0x57}, (void *)S4R_NotifyObjectIdsAndClear, "game::simulation::NotifyObjectIdsAndClear (0x47A160)"},
    {0x00468BD0, {0x8B, 0x81, 0xB8, 0x00, 0x00}, (void *)S4R_ObjectByteFields_GetDwordB8, "game::simulation::GetDwordB8 (0x468BD0)"},
    {0x00468BC0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_ObjectByteFields_SetDwordB8, "game::simulation::SetDwordB8 (0x468BC0)"},
    {0x0043F7C0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectTaskArm_A, "game::tasks::ArmObjectTaskA (0x43F7C0)", true},
    {0x0043F810, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectTaskArm_B, "game::tasks::ArmObjectTaskB (0x43F810)", true},
    {0x0043FEE0, {0x55, 0x8B, 0x6C, 0x24, 0x08}, (void *)S4R_ObjectTaskHandler_KindOne, "game::tasks::HandleKindOne (0x43FEE0)", true},
    {0x00449340, {0x8B, 0x41, 0x40, 0xC3, 0x90}, (void *)S4R_TaskOwnerFields_GetDwordAt40, "game::tasks::GetDwordAt40 (0x449340)"},
    {0x00449350, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_TaskOwnerFields_SetByteAt2E, "game::tasks::SetByteAt2E (0x449350)", true},
    {0x00449360, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_TaskOwnerFields_SetByteAt2F, "game::tasks::SetByteAt2F (0x449360)", true},
    {0x00448DC0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_TaskOwnerFields_SetPtrAt34, "game::tasks::SetPtrAt34 (0x448DC0)"},
    {0x004492D0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_TaskOwnerFields_SetOwnerValue, "game::tasks::SetOwnerValue (0x4492D0)"},
    {0x00440200, {0x8B, 0x44, 0x24, 0x04, 0xB2}, (void *)S4R_ObjectTaskArm_OwnerA, "game::tasks::ArmOwnerValueA (0x440200)", true},
    {0x00440240, {0x8B, 0x44, 0x24, 0x04, 0xB2}, (void *)S4R_ObjectTaskArm_OwnerB, "game::tasks::ArmOwnerValueB (0x440240)", true},
    {0x00440BC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectTaskArm_PendingA, "game::tasks::ArmPendingA (0x440BC0)", true},
    {0x00440C10, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectTaskArm_PendingB, "game::tasks::ArmPendingB (0x440C10)", true},
    {0x004401A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_ObjectTaskArm_CellObjectIdOf, "game::tasks::CellObjectIdOf (0x4401A0)"},
    {0x00440850, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_ObjectTaskHandler_KindTwo, "game::tasks::HandleKindTwo (0x440850)", true},
    {0x004410C0, {0x55, 0x8B, 0x6C, 0x24, 0x08}, (void *)S4R_ObjectTaskHandler_KindThree, "game::tasks::HandleKindThree (0x4410C0)", true},
    {0x0043FF70, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectTaskNoOp_KindOneB, "game::tasks::TaskKindOneB (0x43FF70)", true},
    {0x004408E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectTaskNoOp_KindTwoB, "game::tasks::TaskKindTwoB (0x4408E0)", true},
    {0x00441130, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_ObjectTaskNoOp_KindThreeB, "game::tasks::TaskKindThreeB (0x441130)", true},
    {0x004408F0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectTaskRelease_ClearPairTwo, "game::tasks::ClearTaskPairTwo (0x4408F0)", true},
    {0x00441140, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_ObjectTaskRelease_RemovePairThree, "game::tasks::RemoveTaskPairThree (0x441140)", true},
    {0x00440B30, {0x8B, 0x81, 0x90, 0x02, 0x00}, (void *)S4R_ObjectTaskArm_PendingOrCellIdFour, "game::tasks::PendingOrCellIdFour (0x440B30)"},
    {0x00440B10, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_ObjectTaskArm_HasPendingOrCellIdFour, "game::tasks::HasPendingOrCellIdFour (0x440B10)"},
    {0x0043D330, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_KeyPairCount, "game::tasks::KeyPairCount (0x43D330)"},
    {0x00462C80, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_ObjectFlag13D_Set, "game::simulation::SetFlag13D (0x462C80)", true},
    {0x00462C90, {0xC6, 0x81, 0x3D, 0x01, 0x00}, (void *)S4R_ObjectFlag13D_Clear, "game::simulation::ClearFlag13D (0x462C90)"},
    {0x00455720, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CSettlers_Lookup, "CSettlers::Lookup"},
    {0x00468BE0, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_ObjectByteFields_SetByteB4, "game::simulation::SetByteB4 (0x468BE0)"},
    {0x00468BF0, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_ObjectByteFields_SetByteB5, "game::simulation::SetByteB5 (0x468BF0)"},
    {0x0046AAD0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CVehicle_TakeDamage, "game::simulation::CVehicle::TakeDamage (slot 8)"},
    {0x00467D30, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CVehicle_HealthFrame, "game::simulation::CVehicle::HealthFrame"},
    {0x00467D00, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CVehicle_AddHealthStep, "game::simulation::CVehicle::AddHealthStep (0x467D00)"},
    {0x00467C70, {0x51, 0x8B, 0x41, 0x18, 0x53}, (void *)S4R_CVehicle_FindNearbyMarkedObject, "game::simulation::CVehicle::FindNearbyMarkedObject (0x467C70)"},
    {0x00467730, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CShip_StepTimerAndWalker, "game::simulation::CShip::StepTimerAndWalker (slot 36)"},
    {0x0046A020, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CVehicle_AdvanceMotion, "game::simulation::CVehicle::AdvanceMotion"},
    {0x00469250, {0x6A, 0xFF, 0x68, 0x96, 0x40}, (void *)S4R_CVehicle_DestroyBase, "game::simulation::CVehicle::DestroyBase"},
    {0x0046AA00, {0x8A, 0x41, 0x67, 0x3C, 0x11}, (void *)S4R_CVehicle_TestKindAndFlag2000000, "game::simulation::CVehicle::TestKindAndFlag2000000"},
    {0x0046AA80, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CVehicle_GetFlags6E, "game::simulation::CVehicle::GetFlags6E"},
    {0x004637C0, {0x8B, 0x41, 0x14, 0x80, 0xCC}, (void *)S4R_CVehicle_SetField14Bit2000, "game::simulation::CVehicle::SetField14Bit2000 (slot 43)"},
    {0x004637D0, {0x8B, 0x41, 0x14, 0x80, 0xE4}, (void *)S4R_CVehicle_ClearField14Bit2000, "game::simulation::CVehicle::ClearField14Bit2000 (slot 44)"},
    {0x0046AA20, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CVehicle_AppendOwnIdNode, "game::simulation::CVehicle::AppendOwnIdNode (slot 41)"},
    {0x0046AA60, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_CVehicle_NotifyListSlot20, "game::simulation::CVehicle::NotifyListSlot20 (slot 42)"},
    {0x00469DC0, {0x8A, 0x41, 0x20, 0x56, 0x83}, (void *)S4R_CVehicle_DrawSprite, "game::simulation::CVehicle::DrawSprite (slot 46)"},
    {0x00469E30, {0x33, 0xC0, 0x8A, 0x41, 0x6B}, (void *)S4R_CVehicle_ReadByte6B, "game::simulation::CVehicle::ReadByte6B (slot 52)"},
    {0x00469E20, {0x8A, 0x51, 0x6B, 0x32, 0xC0}, (void *)S4R_CVehicle_HasByte6B, "game::simulation::CVehicle::HasByte6B (slot 51)"},
    {0x00469E40, {0x33, 0xC0, 0x8A, 0x41, 0x6B}, (void *)S4R_CVehicle_DecrementByte6B, "game::simulation::CVehicle::DecrementByte6B (slot 53)"},
    {0x00469E50, {0x8B, 0x54, 0x24, 0x04, 0x85}, (void *)S4R_CVehicle_AddByte6B, "game::simulation::CVehicle::AddByte6B (slot 39)"},
    {0x00469220, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot37, "game::simulation::CVehicle::NoOpSlot37 (slot 37)"},
    {0x004674B0, {0x8B, 0x41, 0x18, 0xC2, 0x08}, (void *)S4R_CVehicle_GetPositionPacked, "game::simulation::CVehicle::GetPositionPacked (slot 35)"},
    {0x00469D70, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot32, "game::simulation::CVehicle::NoOpSlot32 (slot 32)"},
    {0x00469E80, {0x8B, 0x41, 0x60, 0x8B, 0x50}, (void *)S4R_CVehicle_SetField70, "game::simulation::CVehicle::SetField70 (0x469E80; thiscall; one stack argument; ret 4)"},
    {0x00469A90, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CVehicle_IsCounterPending, "game::simulation::CVehicle::IsCounterPending (0x469A90; thiscall; one stack argument; ret 4)"},
    {0x00469AC0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CVehicle_DecrementCounter, "game::simulation::CVehicle::DecrementCounter (0x469AC0; thiscall; one stack argument; ret 4)"},
    {0x004699F0, {0x8B, 0x41, 0x14, 0x56, 0x25}, (void *)S4R_CVehicle_ResetCounters, "game::simulation::CVehicle::ResetCounters (0x4699F0; thiscall; no arguments; ret 0)"},
    {0x00469D80, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot30, "game::simulation::CVehicle::NoOpSlot30 (slot 30)"},
    {0x00469D90, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot31, "game::simulation::CVehicle::NoOpSlot31 (slot 31)"},
    {0x00469DA0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot33, "game::simulation::CVehicle::NoOpSlot33 (slot 33)"},
    {0x00469DB0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CVehicle_NoOpSlot34, "game::simulation::CVehicle::NoOpSlot34 (slot 34)"},
    {0x0046AA90, {0x66, 0x8B, 0x44, 0x24, 0x04}, (void *)S4R_CVehicle_SetFlags6E, "game::simulation::CVehicle::SetFlags6E"},
    {0x0046AAB0, {0x8B, 0x44, 0x24, 0x04, 0xF7}, (void *)S4R_CVehicle_ClearFlags6E, "game::simulation::CVehicle::ClearFlags6E"},
    {0x0046A250, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CVehicle_SetGfxJob, "game::simulation::CVehicle::SetGfxJob"},
    {0x0046A0E0, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CVehicle_TurnToHeading, "game::simulation::CVehicle::TurnToHeading"},
    {0x0046A160, {0x8A, 0x51, 0x65, 0x53, 0x8B}, (void *)S4R_CVehicle_AdvanceTurn, "game::simulation::CVehicle::AdvanceTurn"},
    {0x0046A280, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CVehicle_TurnTowardObject, "game::simulation::CVehicle::TurnTowardObject"},
    {0x0046A3B0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CVehicle_ApplyRecord, "game::simulation::CVehicle::ApplyRecord"},
    {0x004677B0, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CShip_ApplyCurrentRecord, "game::simulation::CShip::ApplyCurrentRecord"},
    {0x0046A420, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CVehicle_StepRecordRing, "game::simulation::CVehicle::StepRecordRing"},
    {0x0046A310, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CVehicle_AdvanceWalkResult, "game::simulation::CVehicle::AdvanceWalkResult"},
    {0x0046A950, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CVehicle_StepWalk, "game::simulation::CVehicle::StepWalk"},
    {0x0046A990, {0x51, 0x56, 0x33, 0xD2, 0x66}, (void *)S4R_CVehicle_UpdateProgress, "game::simulation::CVehicle::UpdateProgress"},
    {0x004641E0, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_CCatapultMixin_Slot1, "game::simulation::CCatapultMixin::Slot1 (0x4641E0; mixin slot 1; thiscall; ret 4)"},
    {0x00464190, {0x56, 0x8B, 0xF1, 0x8B, 0x0D}, (void *)S4R_CCatapultMixin_Slot2, "game::simulation::CCatapultMixin::Slot2 (0x464190; mixin slot 2; thiscall; ret 4)"},
    {0x00464210, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CCatapultMixin_Slot3, "game::simulation::CCatapultMixin::Slot3 (0x464210; mixin slot 3; thiscall; ret 0xC)"},
    {0x0046D4F0, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_CWarShipMixin_Slot1, "game::simulation::CWarShipMixin::Slot1 (0x46D4F0; mixin slot 1; thiscall; ret 4)"},
    {0x0046D4C0, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_CWarShipMixin_Slot2, "game::simulation::CWarShipMixin::Slot2 (0x46D4C0; mixin slot 2; thiscall; ret 4)"},
    {0x0046D520, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CWarShipMixin_Slot3, "game::simulation::CWarShipMixin::Slot3 (0x46D520; mixin slot 3; thiscall; ret 0xC)"},
    {0x00468E20, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, (void *)S4R_CTransportShip_StepAndDraw, "CTransportShip::StepAndDraw (slot 5; 0x468E20)"},
    {0x00466E00, {0x56, 0x8B, 0xF1, 0xE8, 0xF8}, (void *)S4R_CFerryShip_StepAndDraw, "CFerryShip::StepAndDraw (slot 5; 0x466E00)"},
    {0x00467600, {0xA0, 0x02, 0x4C, 0x79, 0x00}, (void *)S4R_CShip_StepAndDraw, "CShip::StepAndDraw (slot 5; 0x467600)"},
    {0x004674E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CShip_DeletingDtor, "game::simulation::CShip deleting dtor"},
    {0x00467500, {0xC7, 0x01, 0xE4, 0xA4, 0x5C}, (void *)S4R_CShip_Dtor, "game::simulation::CShip dtor"},
    {0x00467510, {0x6A, 0xFF, 0x68, 0xE8, 0x3F}, (void *)S4R_CShip_ConstructForLoad, "game::simulation::CShip::ConstructForLoad"},
    {0x004675A0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CShip_Write, "game::simulation::CShip::Write"},
    {0x004674C0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CShip_NoOp37, "game::simulation::CShip::NoOp37 (slot 37)"},
    {0x004674D0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CShip_NoOp38, "game::simulation::CShip::NoOp38 (slot 38)"},
    {0x0046A8F0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CShip_HandleEvent, "game::simulation::CShip::HandleEvent (slot 27)"},
    {0x00467BC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CShip_RegisterCellAndSetId, "game::simulation::CShip::RegisterCellAndSetId (slot 49)"},
    {0x00467C00, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CShip_UnregisterCellAndClearId, "game::simulation::CShip::UnregisterCellAndClearId (slot 50)"},
    {0x004678C0, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, (void *)S4R_CShip_MoveToNeighbour, "game::simulation::CShip::MoveToNeighbour (slot 54)"},
    {0x00467ED0, {0xA1, 0x0C, 0xC3, 0x62, 0x00}, (void *)S4R_CTransportShip_ReadGlobal62C30C, "game::simulation::CTransportShip::ReadGlobal62C30C (slot 0)"},
    {0x00467EE0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTransportShip_DeletingDestructor, "game::simulation::CTransportShip::DeletingDestructor (slot 2)"},
    {0x004682C0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CTransportShip_Write, "game::simulation::CTransportShip::Write (slot 1)"},
    {0x00468CF0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTransportShip_HandleEvent, "game::simulation::CTransportShip::HandleEvent (slot 27)"},
    {0x00468D40, {0x56, 0x8B, 0xF1, 0xE8, 0x68},(void *)S4R_CTransportShip_ApplyCurrentRecordAndCopyKind, "game::simulation::CTransportShip::ApplyCurrentRecordAndCopyKind (slot 47)"},
    {0x00468C00, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CTransportShip_StepTimerAndWalker, "game::simulation::CTransportShip::StepTimerAndWalker (slot 36)"},
    {0x00468930, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CTransportShip_DispatchPendingTasks, "game::simulation::CTransportShip::DispatchPendingTasks"},
    {0x00469610, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CVehicle_Write, "game::simulation::CVehicle::Write"},
    {0x0046FE90, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CManakopter_TakeDamage, "game::simulation::CManakopter::TakeDamage (slot 8)"},
    {0x0046F830, {0xA1, 0x50, 0xC6, 0x62, 0x00}, (void *)S4R_CManakopter_TypeId, "game::simulation::CManakopter::TypeId (slot 0)"},
    {0x00470590, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CManakopter_ReturnZero, "game::simulation::CManakopter::ReturnZero (slot 5)"},
    {0x0046EC40, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CManakopter_Slot16, "game::simulation::CManakopter::Slot16 (slot 16)"},
    {0x0046EC20, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CManakopter_AddToWalkerList, "game::simulation::CManakopter::AddToWalkerList (0x46EC20; appends the id to the walker list)"},
    {0x0046EC70, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CManakopter_RemoveFromWalkerList, "game::simulation::CManakopter::RemoveFromWalkerList (0x46EC70; removes the id from the walker list)"},
    {0x00470570, {0x66, 0x8B, 0x41, 0x50, 0x8B}, (void *)S4R_CManakopter_Slot28, "game::simulation::CManakopter::Slot28 (slot 28, 0x470570)"},
    {0x0046EC60, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CManakopter_NotifyWalkers, "game::simulation::CManakopter::NotifyWalkers (slot 29, 0x46EC60)"},
    {0x0046F840, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CManakopter_DeletingDestructor, "game::simulation::CManakopter::DeletingDestructor (slot 2, 0x46F840)"},
    {0x0046E960, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CManakopter_Slot30, "game::simulation::CManakopter::Slot30 (slot 30, 0x46E960)"},
    {0x0047A2F0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_ObjectIdList_RemoveId, "game::simulation::ObjectIdList::RemoveId"},
    {0x0047A140, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ObjectIdList_RemoveIdAndNotify, "game::simulation::ObjectIdList::RemoveIdAndNotify"},
    {0x0047A240, {0x56, 0x57, 0x8B, 0x79, 0x04}, (void *)S4R_ObjectIdList_NotifyEach, "game::simulation::ObjectIdList::NotifyEach"},
    {0x00465990, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CFerryShip_NotifyUnflagged, "game::simulation::CFerryShip::NotifyUnflagged (slot 48; 0x465990)"},
    {0x00466F70, {0x57, 0x8B, 0xF9, 0x8B, 0x87}, (void *)S4R_CFerryShip_ReportFlaggedEntries, "game::simulation::CFerryShip::ReportFlaggedEntries (slot 45; 0x466F70)"},
    {0x00466030, {0x83, 0xEC, 0x10, 0x56, 0x8B}, (void *)S4R_CFerryShip_SearchNeighbourCells, "game::simulation::CFerryShip::SearchNeighbourCells (0x466030; called by slot 35)"},
    {0x00466B70, {0x83, 0xEC, 0x08, 0x8D, 0x44}, (void *)S4R_CFerryShip_PickNearbyCell, "game::simulation::CFerryShip::PickNearbyCell (slot 35; 0x466B70)"},
    {0x00461220, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CCart_TakeDamage, "game::simulation::CCart::TakeDamage (slot 8)"},
    {0x00460DF0, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CCart_Step, "game::simulation::CCart::Step (slot 36)"},
    {0x00460C30, {0xA0, 0x02, 0x4C, 0x79, 0x00}, (void *)S4R_CCart_StepAndDraw, "CCart::StepAndDraw (slot 5; 0x460C30)"},
    {0x0046E5E0, {0xA0, 0x02, 0x4C, 0x79, 0x00}, (void *)S4R_CWheeler_StepAndDraw, "CWheeler::StepAndDraw (slot 5; 0x46E5E0)"},
    {0x0046DF60, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWheeler_DeletingDestructor, "game::simulation::CWheeler::DeletingDestructor (slot 2)"},
    {0x0046E030, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWheeler_Write, "game::simulation::CWheeler::Write (slot 1)"},
    {0x0046DF80, {0x6A, 0xFF, 0x68, 0x88, 0x43}, (void *)S4R_CWheeler_ConstructForLoad, "game::simulation::CWheeler::ConstructForLoad"},
    {0x004637E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CWheeler_Slot37, "game::simulation::CWheeler::Slot37 (slot 37, 0x4637E0)"},
    {0x004637F0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CWheeler_Slot55, "game::simulation::CWheeler::Slot55 (slot 55, 0x4637F0)"},
    {0x00462C00, {0x8B, 0x41, 0x14, 0xF6, 0xC4}, (void *)S4R_CCart_ClearStateFlags, "game::simulation::CCart::ClearStateFlags (slot 44)"},
    {0x00462B60, {0x51, 0x53, 0x56, 0x8B, 0xF1}, (void *)S4R_CCart_UpdateStateFlags, "game::simulation::CCart::UpdateStateFlags (slot 43)"},
    {0x00460D70, {0x51, 0x8A, 0x41, 0x20, 0x8B}, (void *)S4R_CCart_DrawSprite, "game::simulation::CCart::DrawSprite (slot 46)"},
    {0x0046AA40, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CCart_NotifyObjectReleased, "game::simulation::CCart::NotifyObjectReleased (0x46AA40)"},
    {0x00460A30, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CCart_ApplyCurrentRecord, "game::simulation::CCart::ApplyCurrentRecord (slot 47)"},
    {0x004615C0, {0x8A, 0x81, 0xD4, 0x00, 0x00}, (void *)S4R_CCart_CountersWithinLimits, "game::simulation::CCart::CountersWithinLimits (0x4615C0)"},
    {0x00461FF0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CCart_ReleaseGarrisonSlotAndNotify, "game::simulation::CCart::ReleaseGarrisonSlotAndNotify (0x461FF0)"},
    {0x00462140, {0x6A, 0xFF, 0x68, 0x88, 0x3D}, (void *)S4R_CCart_ReleaseGarrison, "game::simulation::CCart::ReleaseGarrison", true},
    {0x004625E0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CCart_DepositGarrisonPlans, "game::simulation::CCart::DepositGarrisonPlans", true},
    {0x00461600, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CCart_ReleaseGarrisonAndPlans, "game::simulation::CCart::ReleaseGarrisonAndPlans (wrapper)"},
    {0x00460AF0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CCart_ReleaseCargo, "game::simulation::CCart::ReleaseCargo", true},
    {0x00461620, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CCart_CountGoods, "game::simulation::CCart::CountGoods"},
    {0x00461650, {0x53, 0x55, 0x8B, 0xE9, 0x56}, (void *)S4R_CCart_AddGoods, "game::simulation::CCart::AddGoods"},
    {0x00461730, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CCart_RemoveGoods, "game::simulation::CCart::RemoveGoods"},
    {0x004617A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CCart_CanAcceptGoods, "game::simulation::CCart::CanAcceptGoods"},
    {0x004617E0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CCart_CountRoomFor, "game::simulation::CCart::CountRoomFor"},
    {0x00461820, {0x33, 0xC0, 0x81, 0xC1, 0xE0}, (void *)S4R_CCart_EmptyGoodsCapacity, "game::simulation::CCart::EmptyGoodsCapacity"},
    {0x00461840, {0x56, 0x33, 0xD2, 0x8D, 0x81}, (void *)S4R_CCart_AllGoodsSlotsFull, "game::simulation::CCart::AllGoodsSlotsFull"},
    {0x00461870, {0x53, 0x56, 0x32, 0xDB, 0x57}, (void *)S4R_CCart_HasWork, "game::simulation::CCart::HasWork"},
    {0x004623A0, {0x83, 0xEC, 0x08, 0x55, 0x57}, (void *)S4R_CCart_ServeGarrisonPlans, "game::simulation::CCart::ServeGarrisonPlans"},
    {0x00462480, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CCart_CreditGarrisonPlan, "game::simulation::CCart::CreditGarrisonPlan (slot 30)"},
    {0x00462560, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CCart_TakeGarrisonPlanAmount, "game::simulation::CCart::TakeGarrisonPlanAmount (slot 34)"},
    {0x004624E0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CCart_AddGarrisonPlanRequest, "game::simulation::CCart::AddGarrisonPlanRequest (slot 33)"},
    {0x00461F50, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CCart_HasGarrisonSlotKind2F, "game::simulation::CCart::HasGarrisonSlotKind2F"},
    {0x00461FA0, {0x53, 0x8B, 0x99, 0xB4, 0x00}, (void *)S4R_CCart_HasGarrisonSlotKind1, "game::simulation::CCart::HasGarrisonSlotKind1"},
    {0x004620D0, {0x53, 0x56, 0x8B, 0xB1, 0xB4}, (void *)S4R_CCart_HasRemovableGarrisonSlot, "game::simulation::CCart::HasRemovableGarrisonSlot"},
    {0x00462010, {0x51, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CCart_ReleaseGarrisonSlot, "game::simulation::CCart::ReleaseGarrisonSlot"},
    {0x00461DF0, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CCart_LockGarrisonSlot, "game::simulation::CCart::LockGarrisonSlot"},
    {0x00462C20, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CCart_MoveTo, "game::simulation::CCart::MoveTo"},
    {0x0046E530, {0x8B, 0x54, 0x24, 0x04, 0x66}, (void *)S4R_CCart_MarkCellAndNeighbours, "game::simulation::CCart::MarkCellAndNeighbours (slot 49)"},
    {0x0046E590, {0x8B, 0x4C, 0x24, 0x04, 0x56}, (void *)S4R_CCart_ClearCellAndNeighbours, "game::simulation::CCart::ClearCellAndNeighbours (slot 50)"},
    {0x0045FBD0, {0x8B, 0x41, 0x14, 0x83, 0xEC}, (void *)S4R_CCart_SearchFreeCell, "game::simulation::CCart::SearchFreeCell (slot 35; 0x45FBD0)"},
    {0x0046E400, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CCart_ApplyDirection, "game::simulation::CCart::ApplyDirection (slot 54; 0x46E400)"},
    {0x0046E100, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CCart_HandleObjectReached, "game::simulation::CCart::HandleObjectReached (slot 56; 0x46E100)"},
    {0x004F5620, {0x8B, 0x41, 0x04, 0x85, 0xC0}, (void *)S4R_CStringEngineEx_Lookup, "CStringEngineEx::Lookup (slot 1; 0x4F5620)"},
    {0x004F5030, {0x57, 0x8B, 0xF9, 0x8B, 0x47}, (void *)S4R_CStringEngineEx_DtorBody, "CStringEngineEx::DtorBody (0x4F5030)"},
    {0x004F5010, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStringEngineEx_DeletingDestructor, "CStringEngineEx::DeletingDestructor (slot 0; 0x4F5010)"},
    {0x004F4FF0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CStringEngine_DeletingDestructor, "CStringEngine::DeletingDestructor (slot 0; 0x4F4FF0)"},
    {0x004F68E0, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CTrace_DeletingDestructor, "CTrace::DeletingDestructor (slot 0; 0x4F68E0)"},
    {0x004F6930, {0x8B, 0x15, 0xEC, 0x27, 0x7D}, (void *)S4R_CTrace_LinkAtHead, "CTrace::LinkAtHead (0x4F6930)"},
    {0x0046AC80, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CStdCargoCounter_Reset, "CStdCargoCounter::Reset (0x46AC80)"},
    {0x0046ABF0, {0x8B, 0x41, 0x04, 0x40, 0x89}, (void *)S4R_CStdCargoCounter_Count, "CStdCargoCounter::Count (0x46ABF0)"},
    {0x004BCA10, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CGameState_Run, "game::states::CGameState::Run (slot 1; 0x4BCA10)"},
    {0x004BCA20, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CGameState_HandleEvent, "game::states::CGameState::HandleEvent (slot 2; 0x4BCA20)"},
    {0x00468550, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTransportShip_SumCountsForKey, "game::simulation::CTransportShip::SumCountsForKey"},
    {0x00468610, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CTransportShip_ConsumeCountForKey, "game::simulation::CTransportShip::ConsumeCountForKey"},
    {0x00468780, {0x32, 0xC0, 0x33, 0xD2, 0x81}, (void *)S4R_CTransportShip_HasAnyCount, "game::simulation::CTransportShip::HasAnyCount"},
    {0x00468A60, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)S4R_CTransportShip_DrainAllKeys, "game::simulation::CTransportShip::DrainAllKeys"},
    {0x00468A40, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CTransportShip_DrainIfAnyCount, "game::simulation::CTransportShip::DrainIfAnyCount"},
    {0x00468D60, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CTransportShip_SendCargoEvent, "game::simulation::CTransportShip::SendCargoEvent (slot 37)"},
    {0x004687F0, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CTransportShip_RunSecondaryDispatch, "game::simulation::CTransportShip::RunSecondaryDispatch"},
    {0x00462C50, {0x56, 0x8B, 0xF1, 0xE8, 0xA8}, (void *)S4R_CCart_TestKindAndNoDirectDamage, "game::simulation::CCart::TestKindAndNoDirectDamage"},
    {0x004611C0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CCart_HandleEvent, "game::simulation::CCart::HandleEvent"},
    {0x00461910, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CCart_SetObjectIdA, "game::simulation::CCart::SetObjectIdA"},
    {0x0046E7B0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CCart_SetValueA8, "game::simulation::CCart::SetValueA8 (slot 17)"},
    {0x0046E7E0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CCart_GetValueA8, "game::simulation::CCart::GetValueA8 (slot 18)"},
    {0x0045FA60, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, (void *)S4R_CCart_DeletingDestructor, "game::simulation::CCart::DeletingDestructor (slot 2)"},
    {0x0045FA20, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CCart_NoOp45, "game::simulation::CCart::NoOp45 (slot 45)"},
    {0x0045FA30, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CCart_NoOp48, "game::simulation::CCart::NoOp48 (slot 48)"},
    {0x0045FA40, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CCart_NoOp38, "game::simulation::CCart::NoOp38 (slot 38)"},
    {0x0045FA50, {0xA1, 0x14, 0xC1, 0x62, 0x00}, (void *)S4R_CCart_ReadGlobal62C114, "game::simulation::CCart::ReadGlobal62C114 (slot 0)"},
    {0x00461920, {0x8B, 0x81, 0x30, 0x01, 0x00}, (void *)S4R_CCart_GetObjectIdA, "game::simulation::CCart::GetObjectIdA", true},
    {0x00461A00, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CCart_SetObjectIdB, "game::simulation::CCart::SetObjectIdB", true},
    {0x00461A10, {0x8B, 0x81, 0x34, 0x01, 0x00}, (void *)S4R_CCart_GetObjectIdB, "game::simulation::CCart::GetObjectIdB", true},
    {0x00461B80, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CCart_SetPending138, "game::simulation::CCart::SetPending138"},
    {0x00461BB0, {0x8B, 0x81, 0x38, 0x01, 0x00}, (void *)S4R_CCart_GetPending138, "game::simulation::CCart::GetPending138"},
    {0x00461BC0, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_CCart_SetFlag128, "game::simulation::CCart::SetFlag128", true},
    {0x00461BD0, {0x8A, 0x44, 0x24, 0x04, 0x88}, (void *)S4R_CCart_SetFlag12A, "game::simulation::CCart::SetFlag12A", true},
    {0x00460AD0, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CCart_ReleaseIfWork, "game::simulation::CCart::ReleaseIfWork", true},
    {0x00460B60, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CCart_RefreshSectorLink, "game::simulation::CCart::RefreshSectorLink"},
    {0x00462970, {0x56, 0x8B, 0xF1, 0x8B, 0x86}, (void *)S4R_CCart_ReleaseAndNotifyBuilding, "game::simulation::CCart::ReleaseAndNotifyBuilding (0x462970)"},
    {0x00461A20, {0x56, 0x8B, 0xF1, 0x57, 0x6A}, (void *)S4R_CCart_ReleaseObjectB, "game::simulation::CCart::ReleaseObjectB"},
    {0x00461A80, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CCart_NotifyBuildings, "game::simulation::CCart::NotifyBuildings"},
    {0x00461B30, {0x57, 0x8B, 0xF9, 0x8B, 0x87}, (void *)S4R_CCart_ApplyObjectA, "game::simulation::CCart::ApplyObjectA"},
    {0x00461930, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CCart_Notify, "game::simulation::CCart::Notify"},
    {0x0046AB60, {0x6A, 0xFF, 0x68, 0x08, 0x41}, (void *)S4R_CCart_PostPositionEvent, "game::simulation::CCart::PostPositionEvent"},
    {0x00460900, {0xD9, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_OStream_OutFloatBits, "msvc6::OStream::OutFloatBits"},
    /* CBuilding (CBuilding.cpp) and the building pool of CBuildingLists (CBuildingLists.cpp) */
    {0x0041EBB0, {0x6A, 0xFF, 0x68, 0x3E, 0x22}, (void *)S4R_CBuilding_Construct, "game::simulation::CBuilding::Construct"},
    {0x0041EFF0, {0x6A, 0xFF, 0x68, 0x96, 0x22}, (void *)S4R_CBuilding_ConstructForLoad, "game::simulation::CBuilding::ConstructForLoad"},
    {0x0041EE60, {0x6A, 0xFF, 0x68, 0x63, 0x22}, (void *)S4R_CBuilding_Destruct, "game::simulation::CBuilding::Destruct", true},
    {0x0041EDF0, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CBuilding_ScalarDeleting, "game::simulation::CBuilding::ScalarDeleting"},
    {0x0041EF40, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CBuildingLists_AllocBlock, "game::buildings::CBuildingLists::AllocBlock"},
    {0x0041EFB0, {0x8A, 0x0D, 0x94, 0x4F, 0x6E}, (void *)S4R_CBuildingLists_FreeBlock, "game::buildings::CBuildingLists::FreeBlock"},
    /* CInfoRecord (game/info/CInfoRecord.cpp): the shared Reset of the info records (virtual slot 0 of 32 record classes) */
    {0x004A95A0, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, (void *)S4R_CInfoRecord_Reset, "game::info::CInfoRecord::Reset"},
    /* info records of the group A (game/info/C*.cpp): slot 1 size functions and constructors, see the headers */
    {0x004A8CA0, {0xC7, 0x05, 0xDC, 0x40, 0x79}, (void *)S4R_CInfoExchangeEx_Construct, "game::info::CInfoExchangeEx::Construct"},
    {0x004A8CC0, {0xB8, 0x08, 0x00, 0x00, 0x00}, (void *)S4R_CInfoExchangeEx_GetSize, "game::info::CInfoExchangeEx::GetSize"},
    {0x004A8CE0, {0xC7, 0x05, 0xE4, 0x40, 0x79}, (void *)S4R_CInfoExchangeInt_Construct, "game::info::CInfoExchangeInt::Construct"},
    {0x004A8D00, {0xB8, 0x0C, 0x00, 0x00, 0x00}, (void *)S4R_CInfoExchangeInt_GetSize, "game::info::CInfoExchangeInt::GetSize"},
    {0x004A8D20, {0xC7, 0x05, 0x4C, 0x46, 0x79}, (void *)S4R_CBuildingInfoEx_Construct, "game::info::CBuildingInfoEx::Construct"},
    {0x004A8D40, {0xB8, 0x14, 0x00, 0x00, 0x00}, (void *)S4R_CBuildingInfoEx_GetSize, "game::info::CBuildingInfoEx::GetSize"},
    {0x004A8D60, {0xC7, 0x05, 0xF4, 0x4A, 0x79}, (void *)S4R_CBuildingSiteInfo_Construct, "game::info::CBuildingSiteInfo::Construct"},
    {0x004A8D80, {0xB8, 0x24, 0x00, 0x00, 0x00}, (void *)S4R_CBuildingSiteInfo_GetSize, "game::info::CBuildingSiteInfo::GetSize"},
    {0x004A8F20, {0xC7, 0x05, 0x34, 0x42, 0x79}, (void *)S4R_CBarracksInfo_Construct, "game::info::CBarracksInfo::Construct"},
    {0x004A8F40, {0xB8, 0x20, 0x00, 0x00, 0x00}, (void *)S4R_CBarracksInfo_GetSize, "game::info::CBarracksInfo::GetSize"},
    {0x004A90A0, {0xC7, 0x05, 0xDC, 0x45, 0x79}, (void *)S4R_CFerryLoadInfo_Construct, "game::info::CFerryLoadInfo::Construct"},
    {0x004A90C0, {0xB8, 0x38, 0x00, 0x00, 0x00}, (void *)S4R_CFerryLoadInfo_GetSize, "game::info::CFerryLoadInfo::GetSize"},
    {0x004A91A0, {0xC7, 0x05, 0x74, 0x3F, 0x79}, (void *)S4R_CFreeCarrierInfo_Construct, "game::info::CFreeCarrierInfo::Construct"},
    {0x004A91C0, {0xB8, 0x38, 0x00, 0x00, 0x00}, (void *)S4R_CFreeCarrierInfo_GetSize, "game::info::CFreeCarrierInfo::GetSize"},
    {0x004A91E0, {0xC7, 0x05, 0xC4, 0x46, 0x79}, (void *)S4R_CGoodsStatisticInfo_Construct, "game::info::CGoodsStatisticInfo::Construct"},
    {0x004A9200, {0xB8, 0x64, 0x01, 0x00, 0x00}, (void *)S4R_CGoodsStatisticInfo_GetSize, "game::info::CGoodsStatisticInfo::GetSize"},
    {0x004A9260, {0x33, 0xC0, 0xC7, 0x05, 0xD8}, (void *)S4R_CGoodDistributionInfo_Construct, "game::info::CGoodDistributionInfo::Construct"},
    {0x004A9290, {0xB8, 0x44, 0x00, 0x00, 0x00}, (void *)S4R_CGoodDistributionInfo_GetSize, "game::info::CGoodDistributionInfo::GetSize"},
    {0x004A92B0, {0xC7, 0x05, 0xB4, 0x49, 0x79}, (void *)S4R_CEconomyGameInfo_Construct, "game::info::CEconomyGameInfo::Construct"},
    {0x004A92D0, {0xB8, 0x5C, 0x00, 0x00, 0x00}, (void *)S4R_CEconomyGameInfo_GetSize, "game::info::CEconomyGameInfo::GetSize"},
    {0x004A92F0, {0xC7, 0x05, 0x14, 0x46, 0x79}, (void *)S4R_CExtendedMenuInfo_Construct, "game::info::CExtendedMenuInfo::Construct"},
    {0x004A9310, {0xB8, 0x34, 0x00, 0x00, 0x00}, (void *)S4R_CExtendedMenuInfo_GetSize, "game::info::CExtendedMenuInfo::GetSize"},
    {0x004A9330, {0xC7, 0x05, 0xAC, 0x41, 0x79}, (void *)S4R_CMagicSpellSideBarInfo_Construct, "game::info::CMagicSpellSideBarInfo::Construct"},
    {0x004A9350, {0xB8, 0x88, 0x00, 0x00, 0x00}, (void *)S4R_CMagicSpellSideBarInfo_GetSize, "game::info::CMagicSpellSideBarInfo::GetSize"},
    {0x004A9370, {0xC7, 0x05, 0x5C, 0x4B, 0x79}, (void *)S4R_CGroupSideBarInfo_Construct, "game::info::CGroupSideBarInfo::Construct"},
    {0x004A9390, {0xB8, 0x2C, 0x00, 0x00, 0x00}, (void *)S4R_CGroupSideBarInfo_GetSize, "game::info::CGroupSideBarInfo::GetSize"},
    {0x004A93B0, {0xC7, 0x05, 0xF4, 0x40, 0x79}, (void *)S4R_CAddSoldierSideBarInfo_Construct, "game::info::CAddSoldierSideBarInfo::Construct"},
    {0x004A93D0, {0xB8, 0x18, 0x00, 0x00, 0x00}, (void *)S4R_CAddSoldierSideBarInfo_GetSize, "game::info::CAddSoldierSideBarInfo::GetSize"},
    {0x004A93F0, {0xC7, 0x05, 0x14, 0x4A, 0x79}, (void *)S4R_CAddToolSideBarInfo_Construct, "game::info::CAddToolSideBarInfo::Construct"},
    {0x004A9410, {0xB8, 0x10, 0x00, 0x00, 0x00}, (void *)S4R_CAddToolSideBarInfo_GetSize, "game::info::CAddToolSideBarInfo::GetSize"},
    {0x004A94F0, {0xC7, 0x05, 0xE4, 0x43, 0x79}, (void *)S4R_CEyeCatcherBarInfo_Construct, "game::info::CEyeCatcherBarInfo::Construct"},
    {0x004A9510, {0xB8, 0xC8, 0x00, 0x00, 0x00}, (void *)S4R_CEyeCatcherBarInfo_GetSize, "game::info::CEyeCatcherBarInfo::GetSize"},
    {0x004A9570, {0xC7, 0x05, 0xC4, 0x45, 0x79}, (void *)S4R_CAddVehicleBarInfo_Construct, "game::info::CAddVehicleBarInfo::Construct"},
    {0x004A9590, {0xB8, 0x14, 0x00, 0x00, 0x00}, (void *)S4R_CAddVehicleBarInfo_GetSize, "game::info::CAddVehicleBarInfo::GetSize"},
    /* CMilitaryBuildingInfo (game/info/CMilitaryBuildingInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8E10) and the slot-1 size function */
    {0x004A8E20, {0xC7, 0x05, 0x54, 0x42, 0x79}, (void *)S4R_CMilitaryBuildingInfo_Construct, "game::info::CMilitaryBuildingInfo::Construct"},
    {0x004A8E40, {0xB8, 0x3C, 0x00, 0x00, 0x00}, (void *)S4R_CMilitaryBuildingInfo_GetSize, "game::info::CMilitaryBuildingInfo::GetSize"},
    /* CPortGoodsOutBarInfo (game/info/CPortGoodsOutBarInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9460) and the slot-1 size function */
    {0x004A9470, {0xC7, 0x05, 0x3C, 0x3F, 0x79}, (void *)S4R_CPortGoodsOutBarInfo_Construct, "game::info::CPortGoodsOutBarInfo::Construct"},
    {0x004A9490, {0xB8, 0x34, 0x00, 0x00, 0x00}, (void *)S4R_CPortGoodsOutBarInfo_GetSize, "game::info::CPortGoodsOutBarInfo::GetSize"},
    /* CPortGoodsTradeBarInfo (game/info/CPortGoodsTradeBarInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A94A0) and the slot-1 size function */
    {0x004A94B0, {0xC7, 0x05, 0x1C, 0x4B, 0x79}, (void *)S4R_CPortGoodsTradeBarInfo_Construct, "game::info::CPortGoodsTradeBarInfo::Construct"},
    {0x004A94D0, {0xB8, 0x3C, 0x00, 0x00, 0x00}, (void *)S4R_CPortGoodsTradeBarInfo_GetSize, "game::info::CPortGoodsTradeBarInfo::GetSize"},
    /* CPortInfo (game/info/CPortInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8E50) and the slot-1 size function */
    {0x004A8E60, {0xC7, 0x05, 0x64, 0x46, 0x79}, (void *)S4R_CPortInfo_Construct, "game::info::CPortInfo::Construct"},
    {0x004A8E80, {0xB8, 0x34, 0x00, 0x00, 0x00}, (void *)S4R_CPortInfo_GetSize, "game::info::CPortInfo::GetSize"},
    /* CResourceCollectorInfo (game/info/CResourceCollectorInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8D90) and the slot-1 size function */
    {0x004A8DA0, {0xC7, 0x05, 0x24, 0x3F, 0x79}, (void *)S4R_CResourceCollectorInfo_Construct, "game::info::CResourceCollectorInfo::Construct"},
    {0x004A8DC0, {0xB8, 0x18, 0x00, 0x00, 0x00}, (void *)S4R_CResourceCollectorInfo_GetSize, "game::info::CResourceCollectorInfo::GetSize"},
    /* CResourceUpgradeInfo (game/info/CResourceUpgradeInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8DD0) and the slot-1 size function */
    {0x004A8DE0, {0xC7, 0x05, 0xBC, 0x4A, 0x79}, (void *)S4R_CResourceUpgradeInfo_Construct, "game::info::CResourceUpgradeInfo::Construct"},
    {0x004A8E00, {0xB8, 0x34, 0x00, 0x00, 0x00}, (void *)S4R_CResourceUpgradeInfo_GetSize, "game::info::CResourceUpgradeInfo::GetSize"},
    /* CSettlerProductionInfo (game/info/CSettlerProductionInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9150) and the slot-1 size function */
    {0x004A9160, {0xC7, 0x05, 0x0C, 0x41, 0x79}, (void *)S4R_CSettlerProductionInfo_Construct, "game::info::CSettlerProductionInfo::Construct"},
    {0x004A9180, {0xB8, 0xA0, 0x00, 0x00, 0x00}, (void *)S4R_CSettlerProductionInfo_GetSize, "game::info::CSettlerProductionInfo::GetSize"},
    /* CSettlerStatisticInfo (game/info/CSettlerStatisticInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9110) and the slot-1 size function */
    {0x004A9120, {0xC7, 0x05, 0x6C, 0x48, 0x79}, (void *)S4R_CSettlerStatisticInfo_Construct, "game::info::CSettlerStatisticInfo::Construct"},
    {0x004A9140, {0xB8, 0x48, 0x01, 0x00, 0x00}, (void *)S4R_CSettlerStatisticInfo_GetSize, "game::info::CSettlerStatisticInfo::GetSize"},
    /* CSmallTempleInfo (game/info/CSmallTempleInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8ED0) and the slot-1 size function */
    {0x004A8EE0, {0xC7, 0x05, 0xAC, 0x44, 0x79}, (void *)S4R_CSmallTempleInfo_Construct, "game::info::CSmallTempleInfo::Construct"},
    {0x004A8F00, {0xB8, 0x1C, 0x00, 0x00, 0x00}, (void *)S4R_CSmallTempleInfo_GetSize, "game::info::CSmallTempleInfo::GetSize"},
    /* CSoldierInfo (game/info/CSoldierInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8F90) and the slot-1 size function */
    {0x004A8FA0, {0xC7, 0x05, 0x24, 0x4A, 0x79}, (void *)S4R_CSoldierInfo_Construct, "game::info::CSoldierInfo::Construct"},
    {0x004A8FC0, {0xB8, 0x98, 0x00, 0x00, 0x00}, (void *)S4R_CSoldierInfo_GetSize, "game::info::CSoldierInfo::GetSize"},
    /* CSpecialistsInfo (game/info/CSpecialistsInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8FD0) and the slot-1 size function */
    {0x004A8FE0, {0xC7, 0x05, 0x54, 0x45, 0x79}, (void *)S4R_CSpecialistsInfo_Construct, "game::info::CSpecialistsInfo::Construct"},
    {0x004A9000, {0xB8, 0x44, 0x00, 0x00, 0x00}, (void *)S4R_CSpecialistsInfo_GetSize, "game::info::CSpecialistsInfo::GetSize"},
    /* CStorageInfo (game/info/CStorageInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8E90) and the slot-1 size function */
    {0x004A8EA0, {0xC7, 0x05, 0x9C, 0x45, 0x79}, (void *)S4R_CStorageInfo_Construct, "game::info::CStorageInfo::Construct"},
    {0x004A8EC0, {0xB8, 0x28, 0x00, 0x00, 0x00}, (void *)S4R_CStorageInfo_GetSize, "game::info::CStorageInfo::GetSize"},
    /* CStorageSideBarInfo (game/info/CStorageSideBarInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9520) and the slot-1 size function */
    {0x004A9530, {0xC7, 0x05, 0x7C, 0x40, 0x79}, (void *)S4R_CStorageSideBarInfo_Construct, "game::info::CStorageSideBarInfo::Construct"},
    {0x004A9550, {0xB8, 0x60, 0x00, 0x00, 0x00}, (void *)S4R_CStorageSideBarInfo_GetSize, "game::info::CStorageSideBarInfo::GetSize"},
    /* CTransportpriorityInfo (game/info/CTransportpriorityInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9210) and the slot-1 size function */
    {0x004A9220, {0x33, 0xC0, 0xC7, 0x05, 0xC8}, (void *)S4R_CTransportpriorityInfo_Construct, "game::info::CTransportpriorityInfo::Construct"},
    {0x004A9240, {0xB8, 0x88, 0x00, 0x00, 0x00}, (void *)S4R_CTransportpriorityInfo_GetSize, "game::info::CTransportpriorityInfo::GetSize"},
    /* CVehicleInfo (game/info/CVehicleInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9010) and the slot-1 size function */
    {0x004A9020, {0xC7, 0x05, 0x5C, 0x40, 0x79}, (void *)S4R_CVehicleInfo_Construct, "game::info::CVehicleInfo::Construct"},
    {0x004A9040, {0xB8, 0x20, 0x00, 0x00, 0x00}, (void *)S4R_CVehicleInfo_GetSize, "game::info::CVehicleInfo::GetSize"},
    /* CVehicleLoadInfo (game/info/CVehicleLoadInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9050) and the slot-1 size function */
    {0x004A9060, {0xC7, 0x05, 0x94, 0x42, 0x79}, (void *)S4R_CVehicleLoadInfo_Construct, "game::info::CVehicleLoadInfo::Construct"},
    {0x004A9080, {0xB8, 0x04, 0x01, 0x00, 0x00}, (void *)S4R_CVehicleLoadInfo_GetSize, "game::info::CVehicleLoadInfo::GetSize"},
    /* CVehicleInfoMgr (game/info/CVehicleInfoMgr.cpp): the init, slot 0 of its vtable 0x5CB158 */
    {0x0046C790, {0x8A, 0x44, 0x24, 0x04, 0x55}, (void *)S4R_CVehicleInfoMgr_Init, "game::info::CVehicleInfoMgr::Init"},
    /* CVehicleProductionInfo (game/info/CVehicleProductionInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A8F50) and the slot-1 size function */
    {0x004A8F60, {0xC7, 0x05, 0x9C, 0x46, 0x79}, (void *)S4R_CVehicleProductionInfo_Construct, "game::info::CVehicleProductionInfo::Construct"},
    {0x004A8F80, {0xB8, 0x28, 0x00, 0x00, 0x00}, (void *)S4R_CVehicleProductionInfo_GetSize, "game::info::CVehicleProductionInfo::GetSize"},
    /* CWeaponSideBarInfo (game/info/CWeaponSideBarInfo.cpp): the constructor (its CRT static initializer thunk is 0x004A9420) and the slot-1 size function */
    {0x004A9430, {0xC7, 0x05, 0x2C, 0x48, 0x79}, (void *)S4R_CWeaponSideBarInfo_Construct, "game::info::CWeaponSideBarInfo::Construct"},
    {0x004A9450, {0xB8, 0x3C, 0x00, 0x00, 0x00}, (void *)S4R_CWeaponSideBarInfo_GetSize, "game::info::CWeaponSideBarInfo::GetSize"},
    /* AI entity info classes (game/ai/CAIEntityInfoEx.cpp, CAIEntityInfoTower.cpp) */
    {0x00507F50, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAIEntityInfoTower_Create, "entities::CAIEntityInfoTower::Create"},
    {0x00508560, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIEntityInfoTower_AttachToId, "entities::CAIEntityInfoTower::AttachToId (0x508560)"},
    {0x00507FB0, {0x8B, 0xC1, 0x33, 0xC9, 0x88}, (void *)S4R_CAIEntityInfoTower_Construct, "entities::CAIEntityInfoTower::Construct", true},
    {0x00507FD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIEntityInfoTower_ScalarDtor, "entities::CAIEntityInfoTower scalar deleting destructor"},
    {0x00507FF0, {0xC7, 0x01, 0xFC, 0x61, 0x5F}, (void *)S4R_CAIEntityInfoEx_DtorBody, "entities::CAIEntityInfoEx destructor body", true},
    {0x00508000, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIEntityInfoEx_ScalarDtor, "entities::CAIEntityInfoEx scalar deleting destructor"},
    /* CPlayerInfo (game/info/CPlayerInfo.cpp): Load and Save (slots 0 and 1) */
    {0x004F1160, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CPlayerInfo_Load, "CPlayerInfo::Load (slot 0)"},
    {0x004F1190, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CPlayerInfo_Save, "CPlayerInfo::Save (slot 1)"},
    {0x004F10A0, {0x53, 0x56, 0x57, 0x33, 0xDB}, (void *)S4R_CPlayerInfo_Reset, "CPlayerInfo::Reset"},
    /* CInstallationInfo (game/info/CInstallationInfo.cpp): the constructor, the start-up loads and their helpers */
    {0x004E1990, {0xC7, 0x05, 0xEC, 0x89, 0x7B}, (void *)S4R_CInstallationInfo_Construct, "CInstallationInfo::Construct"},
    {0x004E1350, {0x8B, 0x0D, 0x80, 0xB9, 0x5D}, (void *)S4R_CInstallationInfo_LoadStartupConfigs, "CInstallationInfo::LoadStartupConfigs (slot 0)"},
    {0x004E13D0, {0x6A, 0x01, 0x68, 0x68, 0x64}, (void *)S4R_CInstallationInfo_RunStartResources, "CInstallationInfo::RunStartResources (slot 1)"},
    {0x004E1390, {0x8B, 0x0D, 0x40, 0xBA, 0x5D}, (void *)S4R_CInstallationInfo_LoadStartupGfx, "CInstallationInfo::LoadStartupGfx (slot 2)"},
    {0x004E11F0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_CInstallationInfo_LoadConfigFile, "CInstallationInfo::LoadConfigFile", true},
    {0x004E1250, {0x81, 0xEC, 0x00, 0x02, 0x00}, (void *)S4R_CInstallationInfo_LoadGfxIndex, "CInstallationInfo::LoadGfxIndex", true},
    /* CPile (CPile.cpp): the creation, the load, the destructor body, the scalar deleting destructor and the pile pool's free */
    {0x00419AD0, {0x6A, 0xFF, 0x68, 0xFB, 0x1E}, (void *)S4R_CPile_Construct, "game::simulation::CPile::Construct", true},
    {0x00419D30, {0x6A, 0xFF, 0x68, 0x4B, 0x1F}, (void *)S4R_CPile_ConstructForLoad, "game::simulation::CPile::ConstructForLoad"},
    {0x00419C70, {0x6A, 0xFF, 0x68, 0x18, 0x1F}, (void *)S4R_CPile_Destruct, "game::simulation::CPile::Destruct", true},
    {0x00419C50, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CPile_ScalarDeleting, "game::simulation::CPile::ScalarDeleting"},
    {0x00419C20, {0x33, 0xC0, 0x8A, 0x41, 0x44}, (void *)S4R_CPile_GetPileKind, "game::simulation::CPile::GetPileKind (slot 15; 0x419C20)"},
    {0x00419C30, {0x33, 0xC0, 0x8A, 0x41, 0x45}, (void *)S4R_CPile_GetAmountByte, "game::simulation::CPile::GetAmountByte (slot 10; 0x419C30)"},
    {0x00419C40, {0xA1, 0x50, 0x77, 0x62, 0x00}, (void *)S4R_CPile_ReturnGlobal627750, "game::simulation::CPile::ReturnGlobal627750 (slot 0; 0x419C40; reads the global 0x627750)"},
    {0x0041A5D0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CPile_ReturnZero, "game::simulation::CPile::ReturnZero (slot 6; 0x41A5D0; returns 0)"},
    {0x0041A5E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CPile_NoOpSlot8, "CPile::NoOpSlot8 (virtual slot 8; 0x41A5E0; ret 4 no-op)"},
    {0x0041A900, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CPile_VisitSubRecordSlot20, "game::simulation::CPile::VisitSubRecordSlot20 (slot 28; 0x41A900; visits the sub-record list)"},
    {0x0041A2A0, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CPile_WriteImageRecord, "game::simulation::CPile::WriteImageRecord (0x41A2A0; thiscall; ret 4)"},
    {0x0041A8C0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_QueueStep, "game::simulation::CPile::QueueStep (0x41A8C0; thiscall; ret 4)"},
    {0x0041A0F0, {0x8A, 0x0D, 0x74, 0xCF, 0x68}, (void *)S4R_CPile_FreeBlock, "game::simulation::CPile::FreeBlock"},
    {0x00402DB0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CPile_IdIfPile, "game::simulation::CPile::IdIfPile"},
    {0x0041B9D0, {0x8B, 0x4C, 0x24, 0x08, 0x53}, (void *)S4R_CellRecordMap_Find, "game::map::CellRecordMap::Find"},
    {0x0041B6F0, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_CPileManager_DepositNear, "game::simulation::CPileManager::DepositNear"},
    /* pile creation (CPileManager.cpp, PileRoleFactory.cpp, PileRoleOwner.cpp): the pool alloc, the role factory, the owned pair's move */
    {0x0041B1D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CPileManager_Create, "game::simulation::CPileManager::Create"},
    {0x0041A080, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CPile_AllocBlock, "game::simulation::CPile::AllocBlock"},
    {0x0041B2D0, {0x55, 0x8B, 0xEC, 0x64, 0xA1}, (void *)S4R_PileRoleFactory_Create, "game::roles::piles::CreatePileRole"},
    {0x0041BA20, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_PileRoleOwner_MoveFrom, "game::simulation::PileRoleOwner::MoveFrom", true},
    {0x004BE8E0, {0x6A, 0xFF, 0x68, 0xFB, 0x6C}, (void *)game::states::addons::CStateAOCampaignBonus::Create, "CStateAOCampaignBonus factory", true},
    {0x004BE940, {0x6A, 0xFF, 0x68, 0x18, 0x6D}, (void *)S4R_CStateAOCampaignBonus_ctor, "CStateAOCampaignBonus ctor", true},
    {0x004BE9D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignBonus_DeletingDtor, "CStateAOCampaignBonus deleting dtor"},
    {0x004BE9F0, {0x6A, 0xFF, 0x68, 0x38, 0x6D}, (void *)S4R_CStateAOCampaignBonus_dtor, "CStateAOCampaignBonus dtor", true},
    {0x004BEBA0, {0xA0, 0x88, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignBonus_Run, "CStateAOCampaignBonus::Run"},
    {0x004BEA40, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignBonus_HandleEvent, "CStateAOCampaignBonus::HandleEvent"},
    {0x004BEC10, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignBonus_Open, "CStateAOCampaignBonus::Open", true},
    {0x00530060, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignBonus_InitTexts, "CStateAOCampaignBonus::InitTexts", true},
    {0x005300B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignBonus::DialogProc, "CStateAOCampaignBonus dialog proc", true},
    {0x004BECB0, {0x6A, 0xFF, 0x68, 0x7B, 0x6D}, (void *)game::states::addons::CStateAOCampaignMayan::Create, "CStateAOCampaignMayan factory"},
    {0x004BED10, {0x6A, 0xFF, 0x68, 0x98, 0x6D}, (void *)S4R_CStateAOCampaignMayan_ctor, "CStateAOCampaignMayan ctor", true},
    {0x004BEDA0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignMayan_DeletingDtor, "CStateAOCampaignMayan deleting dtor"},
    {0x004BEDC0, {0x6A, 0xFF, 0x68, 0xB8, 0x6D}, (void *)S4R_CStateAOCampaignMayan_dtor, "CStateAOCampaignMayan dtor", true},
    {0x004BEF70, {0xA0, 0x8C, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignMayan_Run, "CStateAOCampaignMayan::Run"},
    {0x004BEE10, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignMayan_HandleEvent, "CStateAOCampaignMayan::HandleEvent"},
    {0x004BEFE0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignMayan_Open, "CStateAOCampaignMayan::Open", true},
    {0x00530380, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignMayan_InitTexts, "CStateAOCampaignMayan::InitTexts", true},
    {0x00530460, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignMayan::DialogProc, "CStateAOCampaignMayan dialog proc", true},
    {0x004BF080, {0x6A, 0xFF, 0x68, 0xFB, 0x6D}, (void *)game::states::addons::CStateAOCampaignRoman::Create, "CStateAOCampaignRoman factory"},
    {0x004BF0E0, {0x6A, 0xFF, 0x68, 0x18, 0x6E}, (void *)S4R_CStateAOCampaignRoman_ctor, "CStateAOCampaignRoman ctor", true},
    {0x004BF170, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignRoman_DeletingDtor, "CStateAOCampaignRoman deleting dtor"},
    {0x004BF190, {0x6A, 0xFF, 0x68, 0x38, 0x6E}, (void *)S4R_CStateAOCampaignRoman_dtor, "CStateAOCampaignRoman dtor", true},
    {0x004BF340, {0xA0, 0x9A, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignRoman_Run, "CStateAOCampaignRoman::Run"},
    {0x004BF1E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignRoman_HandleEvent, "CStateAOCampaignRoman::HandleEvent"},
    {0x004BF3B0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignRoman_Open, "CStateAOCampaignRoman::Open", true},
    {0x00530820, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignRoman_InitTexts, "CStateAOCampaignRoman::InitTexts", true},
    {0x00530900, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignRoman::DialogProc, "CStateAOCampaignRoman dialog proc", true},
    {0x004BFA40, {0x6A, 0xFF, 0x68, 0x0B, 0x6F}, (void *)game::states::addons::CStateAOCampaignsSettle::Create, "CStateAOCampaignsSettle factory"},
    {0x004BFAA0, {0x6A, 0xFF, 0x68, 0x28, 0x6F}, (void *)S4R_CStateAOCampaignsSettle_ctor, "CStateAOCampaignsSettle ctor", true},
    {0x004BFB30, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignsSettle_DeletingDtor, "CStateAOCampaignsSettle deleting dtor"},
    {0x004BFB50, {0x6A, 0xFF, 0x68, 0x48, 0x6F}, (void *)S4R_CStateAOCampaignsSettle_dtor, "CStateAOCampaignsSettle dtor", true},
    {0x004BFD00, {0xA0, 0xAE, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignsSettle_Run, "CStateAOCampaignsSettle::Run"},
    {0x004BFBA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignsSettle_HandleEvent, "CStateAOCampaignsSettle::HandleEvent"},
    {0x004BFD70, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignsSettle_Open, "CStateAOCampaignsSettle::Open", true},
    {0x00531280, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignsSettle_InitTexts, "CStateAOCampaignsSettle::InitTexts", true},
    {0x00531360, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignsSettle::DialogProc, "CStateAOCampaignsSettle dialog proc", true},
    {0x004BFE10, {0x6A, 0xFF, 0x68, 0x8B, 0x6F}, (void *)game::states::addons::CStateAOCampaignTrojan::Create, "CStateAOCampaignTrojan factory"},
    {0x004BFE70, {0x6A, 0xFF, 0x68, 0xA8, 0x6F}, (void *)S4R_CStateAOCampaignTrojan_ctor, "CStateAOCampaignTrojan ctor", true},
    {0x004BFF00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignTrojan_DeletingDtor, "CStateAOCampaignTrojan deleting dtor"},
    {0x004BFF20, {0x6A, 0xFF, 0x68, 0xC8, 0x6F}, (void *)S4R_CStateAOCampaignTrojan_dtor, "CStateAOCampaignTrojan dtor", true},
    {0x004C0170, {0xA0, 0xB0, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignTrojan_Run, "CStateAOCampaignTrojan::Run"},
    {0x004BFF70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignTrojan_HandleEvent, "CStateAOCampaignTrojan::HandleEvent"},
    {0x004C01E0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignTrojan_Open, "CStateAOCampaignTrojan::Open", true},
    {0x00531720, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignTrojan_InitTexts, "CStateAOCampaignTrojan::InitTexts", true},
    {0x00531970, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignTrojan::DialogProc, "CStateAOCampaignTrojan dialog proc", true},
    {0x004C02D0, {0x6A, 0xFF, 0x68, 0x0B, 0x70}, (void *)game::states::addons::CStateAOCampaignViking::Create, "CStateAOCampaignViking factory"},
    {0x004C0330, {0x6A, 0xFF, 0x68, 0x28, 0x70}, (void *)S4R_CStateAOCampaignViking_ctor, "CStateAOCampaignViking ctor", true},
    {0x004C03C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOCampaignViking_DeletingDtor, "CStateAOCampaignViking deleting dtor"},
    {0x004C03E0, {0x6A, 0xFF, 0x68, 0x48, 0x70}, (void *)S4R_CStateAOCampaignViking_dtor, "CStateAOCampaignViking dtor", true},
    {0x004C0590, {0xA0, 0xC0, 0x43, 0x7B, 0x00}, (void *)S4R_CStateAOCampaignViking_Run, "CStateAOCampaignViking::Run"},
    {0x004C0430, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOCampaignViking_HandleEvent, "CStateAOCampaignViking::HandleEvent"},
    {0x004C0600, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOCampaignViking_Open, "CStateAOCampaignViking::Open", true},
    {0x00532100, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateAOCampaignViking_InitTexts, "CStateAOCampaignViking::InitTexts", true},
    {0x005321E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOCampaignViking::DialogProc, "CStateAOCampaignViking dialog proc", true},
    {0x004BCAD0, {0x6A, 0xFF, 0x68, 0xCB, 0x6B}, (void *)game::states::addons::CStateAOBriefing::Create, "CStateAOBriefing factory", true},
    {0x004BCFF0, {0x6A, 0xFF, 0x68, 0xF7, 0x6B}, (void *)S4R_CStateAOBriefing_ctor, "CStateAOBriefing ctor", true},
    {0x004BD2F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateAOBriefing_DeletingDtor, "CStateAOBriefing deleting dtor"},
    {0x004BD310, {0x6A, 0xFF, 0x68, 0x18, 0x6C}, (void *)S4R_CStateAOBriefing_dtor, "CStateAOBriefing dtor", true},
    {0x004BDC30, {0xA0, 0xBA, 0x42, 0x7B, 0x00}, (void *)S4R_CStateAOBriefing_Run, "CStateAOBriefing::Run"},
    {0x004BD360, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateAOBriefing_HandleEvent, "CStateAOBriefing::HandleEvent"},
    {0x004BDCA0, {0x6A, 0xFF, 0x68, 0xC4, 0x6C}, (void *)S4R_CStateAOBriefing_Open, "CStateAOBriefing::Open", true},
    {0x004BE090, {0x8B, 0x4C, 0x24, 0x04, 0x8D}, (void *)S4R_CStateAOBriefing_SetTexts, "CStateAOBriefing::SetTexts", true},
    {0x0052FB70, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateAOBriefing_InitTexts, "CStateAOBriefing::InitTexts", true},
    {0x0052FC70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateAOBriefing::DialogProc, "CStateAOBriefing dialog proc"},
    {0x004D77F0, {0x6A, 0xFF, 0x68, 0x1B, 0x86}, (void *)game::states::addons::CStateMD2Campaigns::Create, "CStateMD2Campaigns factory"},
    {0x004D7850, {0x6A, 0xFF, 0x68, 0x38, 0x86}, (void *)S4R_CStateMD2Campaigns_ctor, "CStateMD2Campaigns ctor", true},
    {0x004D7910, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMD2Campaigns_DeletingDtor, "CStateMD2Campaigns deleting dtor"},
    {0x004D7930, {0x6A, 0xFF, 0x68, 0x58, 0x86}, (void *)S4R_CStateMD2Campaigns_dtor, "CStateMD2Campaigns dtor", true},
    {0x004D7980, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateMD2Campaigns_HandleEvent, "CStateMD2Campaigns::HandleEvent"},
    {0x004D7C20, {0xA0, 0xB0, 0x87, 0x7B, 0x00}, (void *)S4R_CStateMD2Campaigns_Run, "CStateMD2Campaigns::Run"},
    {0x004D7C90, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMD2Campaigns_Open, "CStateMD2Campaigns::Open", true},
    {0x00544190, {0xA1, 0x3C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMD2Campaigns_InitButtons, "CStateMD2Campaigns::InitButtons", true},
    {0x00544550, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMD2Campaigns::DialogProc, "CStateMD2Campaigns dialog proc"},
    {0x004DF860, {0x6A, 0xFF, 0x68, 0xFB, 0x8E}, (void *)game::states::addons::CStateXMD3Campaigns::Create, "CStateXMD3Campaigns factory"},
    {0x004DF8C0, {0x6A, 0xFF, 0x68, 0x18, 0x8F}, (void *)S4R_CStateXMD3Campaigns_ctor, "CStateXMD3Campaigns ctor", true},
    {0x004DF980, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateXMD3Campaigns_DeletingDtor, "CStateXMD3Campaigns deleting dtor"},
    {0x004DF9A0, {0x6A, 0xFF, 0x68, 0x38, 0x8F}, (void *)S4R_CStateXMD3Campaigns_dtor, "CStateXMD3Campaigns dtor", true},
    {0x004DF9F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateXMD3Campaigns_HandleEvent, "CStateXMD3Campaigns::HandleEvent"},
    {0x004DFC90, {0xA0, 0xAA, 0x89, 0x7B, 0x00}, (void *)S4R_CStateXMD3Campaigns_Run, "CStateXMD3Campaigns::Run"},
    {0x004DFD00, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateXMD3Campaigns_Open, "CStateXMD3Campaigns::Open", true},
    {0x00549D10, {0xA1, 0x3C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateXMD3Campaigns_InitButtons, "CStateXMD3Campaigns::InitButtons", true},
    {0x00549D70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateXMD3Campaigns::DialogProc, "CStateXMD3Campaigns dialog proc", true},
    {0x004D6210, {0x6A, 0xFF, 0x68, 0x4B, 0x85}, (void *)game::states::addons::CStateMD2Briefing::Create, "CStateMD2Briefing factory", true},
    {0x004D6400, {0x6A, 0xFF, 0x68, 0x68, 0x85}, (void *)S4R_CStateMD2Briefing_ctor, "CStateMD2Briefing ctor", true},
    {0x004D67B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateMD2Briefing_DeletingDtor, "CStateMD2Briefing deleting dtor"},
    {0x004D67D0, {0x6A, 0xFF, 0x68, 0x88, 0x85}, (void *)S4R_CStateMD2Briefing_dtor, "CStateMD2Briefing dtor", true},
    {0x004D6820, {0x6A, 0xFF, 0x68, 0xE0, 0x85}, (void *)S4R_CStateMD2Briefing_HandleEvent, "CStateMD2Briefing::HandleEvent"},
    {0x004D7010, {0xA0, 0x60, 0x87, 0x7B, 0x00}, (void *)S4R_CStateMD2Briefing_Run, "CStateMD2Briefing::Run"},
    {0x004D7080, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateMD2Briefing_Open, "CStateMD2Briefing::Open", true},
    {0x004D71F0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)game::states::addons::CStateMD2Briefing::SetTexts, "CStateMD2Briefing::SetTexts", true},
    {0x00543CA0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)game::states::addons::CStateMD2Briefing::InitDialog, "CStateMD2Briefing::InitDialog", true},
    {0x00543DB0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateMD2Briefing::DialogProc, "CStateMD2Briefing dialog proc"},
    {0x004DE3A0, {0x6A, 0xFF, 0x68, 0x3B, 0x8E}, (void *)game::states::addons::CStateXMD3Briefing::Create, "CStateXMD3Briefing factory", true},
    {0x004DE590, {0x6A, 0xFF, 0x68, 0x75, 0x8E}, (void *)S4R_CStateXMD3Briefing_ctor, "CStateXMD3Briefing ctor", true},
    {0x004DE9B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateXMD3Briefing_DeletingDtor, "CStateXMD3Briefing deleting dtor"},
    {0x004DE9D0, {0x6A, 0xFF, 0x68, 0x88, 0x8E}, (void *)S4R_CStateXMD3Briefing_dtor, "CStateXMD3Briefing dtor", true},
    {0x004DEA20, {0x6A, 0xFF, 0x68, 0xC6, 0x8E}, (void *)S4R_CStateXMD3Briefing_HandleEvent, "CStateXMD3Briefing::HandleEvent"},
    {0x004DEFC0, {0xA0, 0x64, 0x89, 0x7B, 0x00}, (void *)S4R_CStateXMD3Briefing_Run, "CStateXMD3Briefing::Run"},
    {0x004DF0F0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateXMD3Briefing_Open, "CStateXMD3Briefing::Open", true},
    {0x004DF260, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)game::states::addons::CStateXMD3Briefing::SetTexts, "CStateXMD3Briefing::SetTexts", true},
    {0x00549790, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)game::states::addons::CStateXMD3Briefing::InitDialog, "CStateXMD3Briefing::InitDialog", true},
    {0x00549870, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::addons::CStateXMD3Briefing::DialogProc, "CStateXMD3Briefing dialog proc"},
    {0x004D3A10, {0x6A, 0xFF, 0x68, 0x4B, 0x82}, (void *)game::states::lobby::CStateLobbyMultiplayerType::Create, "CStateLobbyMultiplayerType factory"},
    {0x004D3A70, {0x6A, 0xFF, 0x68, 0x68, 0x82}, (void *)S4R_CStateLobbyMultiplayerType_ctor, "CStateLobbyMultiplayerType ctor", true},
    {0x004D3AE0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLobbyMultiplayerType_DeletingDtor, "CStateLobbyMultiplayerType deleting dtor"},
    {0x004D3B00, {0x6A, 0xFF, 0x68, 0x88, 0x82}, (void *)S4R_CStateLobbyMultiplayerType_dtor, "CStateLobbyMultiplayerType dtor", true},
    {0x004D3B50, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStateLobbyMultiplayerType_HandleEvent, "CStateLobbyMultiplayerType::HandleEvent"},
    {0x004D4450, {0xA0, 0x3A, 0x87, 0x7B, 0x00}, (void *)S4R_CStateLobbyMultiplayerType_Run, "CStateLobbyMultiplayerType::Run"},
    {0x004D44C0, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateLobbyMultiplayerType_Open, "CStateLobbyMultiplayerType::Open", true},
    {0x00549450, {0x8B, 0x0D, 0x3C, 0x2A, 0xA3}, (void *)S4R_CStateLobbyMultiplayerType_InitTexts, "CStateLobbyMultiplayerType::InitTexts", true},
    {0x00549480, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)game::states::lobby::CStateLobbyMultiplayerType::DialogProc, "CStateLobbyMultiplayerType::DialogProc", true},
    {0x004D3D90, {0x51, 0xA0, 0x38, 0x8C, 0x7B}, (void *)S4R_CStateLobbyMultiplayerType_CopyText_7B8C38, "CStateLobbyMultiplayerType copy text 7B8C38"},
    {0x004D3ED0, {0x51, 0xA0, 0x98, 0x8C, 0x7B}, (void *)S4R_CStateLobbyMultiplayerType_CopyText_7B8C98, "CStateLobbyMultiplayerType copy text 7B8C98"},
    {0x004D4010, {0x51, 0xA0, 0x88, 0x8B, 0x7B}, (void *)S4R_CStateLobbyMultiplayerType_CopyText_7B8B88, "CStateLobbyMultiplayerType copy text 7B8B88"},
    {0x004D4150, {0x51, 0xA0, 0xF0, 0x8C, 0x7B}, (void *)S4R_CStateLobbyMultiplayerType_CopyText_7B8CF0, "CStateLobbyMultiplayerType copy text 7B8CF0"},
    {0x004CBEF0, {0x6A, 0xFF, 0x68, 0xCB, 0x7B}, (void *)game::states::lobby::CStateLobbyConnect::Create, "CStateLobbyConnect factory"},
    {0x004CBF50, {0x6A, 0xFF, 0x68, 0x1B, 0x7C}, (void *)S4R_CStateLobbyConnect_ctor, "CStateLobbyConnect ctor", true},
    {0x004CC110, {0x56, 0x8B, 0xF1, 0xE8, 0xF8}, (void *)S4R_CStateLobbyConnect_DeletingDtor, "CStateLobbyConnect deleting dtor"},
    {0x004CC210, {0x6A, 0xFF, 0x68, 0x4E, 0x7C}, (void *)S4R_CStateLobbyConnect_dtor, "CStateLobbyConnect dtor", true},
    {0x004CC130, {0x51, 0x8A, 0x54, 0x24, 0x03}, (void *)S4R_CStateLobbyConnect_InitSession, "CStateLobbyConnect element ctor (session)", true},
    {0x004CC170, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CStateLobbyConnect_FreeSession, "CStateLobbyConnect element dtor (session)"},
    {0x004CC280, {0x6A, 0xFF, 0x68, 0x6B, 0x7C}, (void *)S4R_CStateLobbyConnect_Run, "CStateLobbyConnect::Run"},
    {0x004CCE40, {0xA1, 0x0C, 0x2A, 0xA3, 0x00}, (void *)S4R_CStateLobbyConnect_Open, "CStateLobbyConnect::Open"},
    {0x004D18F0, {0x6A, 0xFF, 0x68, 0xEB, 0x80}, (void *)game::states::lobby::CStateLobbyMapSettings::Create, "CStateLobbyMapSettings factory"},
    {0x004D1950, {0x6A, 0xFF, 0x68, 0x3D, 0x81}, (void *)S4R_CStateLobbyMapSettings_ctor, "CStateLobbyMapSettings ctor", true},
    {0x004D1D70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLobbyMapSettings_DeletingDtor, "CStateLobbyMapSettings deleting dtor"},
    {0x004D1D90, {0x6A, 0xFF, 0x68, 0x58, 0x81}, (void *)S4R_CStateLobbyMapSettings_dtor, "CStateLobbyMapSettings dtor", true},
    {0x004D2620, {0xA0, 0x2E, 0x87, 0x7B, 0x00}, (void *)S4R_CStateLobbyMapSettings_Run, "CStateLobbyMapSettings::Run"},
    {0x004D3190, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CStateLobbyMapSettings_Open, "CStateLobbyMapSettings::Open"},
    {0x004D2530, {0x56, 0x57, 0xBF, 0x8C, 0x77}, (void *)S4R_CStateLobbyMapSettings_ClearEntries, "CStateLobbyMapSettings clear list"},
    {0x004D2580, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CStateLobbyMapSettings_FreeEntry, "CStateLobbyMapSettings list entry dtor", true},
    {0x004CD040, {0x6A, 0xFF, 0x68, 0x1B, 0x7D}, (void *)::game::states::lobby::CStateLobbyGameSettings::Create, "CStateLobbyGameSettings factory"},
    {0x004CE330, {0xA0, 0xCE, 0x76, 0x7B, 0x00}, (void *)S4R_CStateLobbyGameSettings_Run, "CStateLobbyGameSettings::Run"},
    {0x004CD630, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, (void *)S4R_CStateLobbyGameSettings_DeletingDtor, "CStateLobbyGameSettings deleting dtor"},
    {0x004D1120, {0x6A, 0xFF, 0x68, 0x6B, 0x80}, (void *)::game::states::lobby::CStateLobbyLoadMP::Create, "CStateLobbyLoadMP factory"},
    {0x004D1240, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStateLobbyLoadMP_DeletingDtor, "CStateLobbyLoadMP deleting dtor"},
    {0x004D1260, {0xC7, 0x01, 0x54, 0x95, 0x5D}, (void *)S4R_CStateLobbyLoadMP_dtor, "CStateLobbyLoadMP dtor body", true},
    {0x004D1270, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CStateLobbyLoadMP_HandleEvent, "CStateLobbyLoadMP HandleEvent"},
    {0x004D1280, {0xA0, 0xD4, 0x76, 0x7B, 0x00}, (void *)S4R_CStateLobbyLoadMP_Run, "CStateLobbyLoadMP::Run"},
    {0x00444A60, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, (void *)S4R_CBuilderRole_Construct, "CBuilderRole::Construct"},
    {0x00444A80, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDoorRole_Slot8, "CDoorRole::Slot8"},
    {0x00444B20, {0xB8, 0x03, 0x00, 0x00, 0x00}, (void *)S4R_CBuilderRole_Kind, "CBuilderRole::Kind"},
    {0x00444B30, {0xA1, 0x7C, 0x94, 0x62, 0x00}, (void *)S4R_CBuilderRole_TypeId, "CBuilderRole::TypeId"},
    {0x00444B40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBuilderRole_ScalarDeleting, "CBuilderRole::ScalarDeleting"},
    {0x00444CB0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CBuilderRole_ReleaseWalk, "CBuilderRole::ReleaseWalk"},
    {0x00444CC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuilderRole_ReleaseWalkAndClear, "CBuilderRole::ReleaseWalkAndClear"},
    {0x00444CE0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CBuilderRole_CreateWalk, "CBuilderRole::CreateWalk"},
    {0x00444D10, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CBuilderRole_GetJob, "CBuilderRole::GetJob"},
    {0x00444DB0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CBuilderRole_LogicUpdate, "CBuilderRole::LogicUpdate"},
    {0x00444E60, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuilderRole_QueueStep, "CBuilderRole::QueueStep"},
    {0x00444EB0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CBuilderRole_Release, "CBuilderRole::Release"},
    {0x00444F70, {0x83, 0xEC, 0x0C, 0x56, 0x8B}, (void *)S4R_CBuilderRole_HandleEvent, "CBuilderRole::HandleEvent"},
    {0x00446880, {0xB8, 0x0E, 0x00, 0x00, 0x00}, (void *)S4R_CDarkGardenerRole_TypeId, "CDarkGardenerRole::TypeId"},
    {0x00446890, {0xA1, 0xDC, 0x94, 0x62, 0x00}, (void *)S4R_CDarkGardenerRole_ReturnGlobal6294DC, "CDarkGardenerRole::ReturnGlobal6294DC (slot 0; 0x446890; reads the global 0x6294DC)"},
    {0x00446BA0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDarkGardenerRole_ResetQueue, "CDarkGardenerRole::ResetQueue"},
    {0x00446C00, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDarkGardenerRole_Start, "CDarkGardenerRole::Start"},
    {0x00446C50, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CDarkGardenerRole_NewTask, "CDarkGardenerRole::NewTask"},
    {0x00446FD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CDarkGardenerRole_QueueStep, "CDarkGardenerRole::QueueStep"},
    {0x004475C0, {0x56, 0x8B, 0xF1, 0xE8, 0xF8}, (void *)S4R_CDiggerRole_Construct, "CDiggerRole::Construct"},
    {0x0044A1D0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CFreeWorkerRole_Construct, "CFreeWorkerRole::Construct"},
    {0x00452C70, {0x56, 0x8B, 0xF1, 0xE8, 0x48}, (void *)S4R_ISelectableSettlerRole_Construct, "ISelectableSettlerRole::Construct"},
    {0x00452CC0, {0x6A, 0xFF, 0x68, 0x68, 0x36}, (void *)S4R_ISelectableSettlerRole_Load, "ISelectableSettlerRole::Load", true},
    {0x00450550, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CMushroomFarmerRole_Construct, "CMushroomFarmerRole::Construct"},
    {0x00448050, {0x56, 0x8B, 0xF1, 0xE8, 0x68}, (void *)S4R_CDonkeyRole_Construct, "CDonkeyRole::Construct"},
    {0x0047B320, {0x8B, 0xC1, 0x56, 0x33, 0xD2}, (void *)S4R_CWarriorBehavior_Construct, "CWarriorBehavior::Construct"},
    {0x0047B350, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CWarriorBehavior_Init, "CWarriorBehavior::Init (0x47B350)"},
    {0x0045B200, {0x6A, 0xFF, 0x68, 0x88, 0x3B}, (void *)S4R_CSoldierRole_Construct, "CSoldierRole::Construct"},
    {0x0045B350, {0x6A, 0xFF, 0x68, 0xB3, 0x3B}, (void *)S4R_CSoldierRole_Load, "CSoldierRole::Load"},
    {0x004529C0, {0x6A, 0xFF, 0x68, 0x48, 0x36}, (void *)S4R_CSaboteurRole_Load, "CSaboteurRole::Load"},
    {0x0045D1A0, {0x6A, 0xFF, 0x68, 0xC8, 0x3B}, (void *)S4R_CSquadLeaderRole_Load, "CSquadLeaderRole::Load"},
    {0x00452940, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, (void *)S4R_CSaboteurRole_Construct, "CSaboteurRole::Construct"},
    {0x0045D170, {0x56, 0x8B, 0xF1, 0xE8, 0x88}, (void *)S4R_CSquadLeaderRole_Construct, "CSquadLeaderRole::Construct"},
    {0x00450DA0, {0x6A, 0xFF, 0x68, 0x98, 0x35}, (void *)S4R_CPioneerRole_Construct, "CPioneerRole::Construct"},
    {0x00450F80, {0x6A, 0xFF, 0x68, 0xE3, 0x35}, (void *)S4R_CPioneerRole_Load, "CPioneerRole::Load"},
    {0x00451EC0, {0x6A, 0xFF, 0x68, 0x34, 0x36}, (void *)S4R_CPriestRole_Load, "CPriestRole::Load"},
    {0x0044C8D0, {0x6A, 0xFF, 0x68, 0x48, 0x34}, (void *)S4R_CGeologistRole_Construct, "CGeologistRole::Construct"},
    {0x0044CA90, {0x6A, 0xFF, 0x68, 0x93, 0x34}, (void *)S4R_CGeologistRole_Load, "CGeologistRole::Load"},
    {0x0044B5B0, {0x6A, 0xFF, 0x68, 0xC8, 0x33}, (void *)S4R_CGardenerRole_Construct, "CGardenerRole::Construct"},
    {0x0044B730, {0x6A, 0xFF, 0x68, 0x13, 0x34}, (void *)S4R_CGardenerRole_Load, "CGardenerRole::Load"},
    {0x004475E0, {0xB8, 0x02, 0x00, 0x00, 0x00}, (void *)S4R_CDiggerRole_Kind, "CDiggerRole::Kind"},
    {0x004475F0, {0xA1, 0x3C, 0x96, 0x62, 0x00}, (void *)S4R_CDiggerRole_TypeId, "CDiggerRole::TypeId"},
    {0x00447600, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDiggerRole_ScalarDeleting, "CDiggerRole::ScalarDeleting"},
    {0x00447740, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CDiggerRole_ReleaseWalk, "CDiggerRole::ReleaseWalk"},
    {0x00447750, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CDiggerRole_ReleaseWalkAndClear, "CDiggerRole::ReleaseWalkAndClear"},
    {0x00447770, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CDiggerRole_CreateWalk, "CDiggerRole::CreateWalk"},
    {0x004477A0, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CDiggerRole_GetJob, "CDiggerRole::GetJob"},
    {0x004477F0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDiggerRole_LogicUpdate, "CDiggerRole::LogicUpdate"},
    {0x00447980, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)S4R_CDiggerRole_HandleEvent, "CDiggerRole::HandleEvent"},
    {0x00447A10, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CDiggerRole_QueueStep, "CDiggerRole::QueueStep"},
    {0x00447A60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDiggerRole_Release, "CDiggerRole::Release"},
    {0x004480B0, {0xB8, 0x14, 0x00, 0x00, 0x00}, (void *)S4R_CDonkeyRole_RoleId, "CDonkeyRole::RoleId"},
    {0x004480C0, {0x8B, 0x51, 0x40, 0x33, 0xC0}, (void *)S4R_CDonkeyRole_IsIdle, "CDonkeyRole::IsIdle"},
    {0x004480D0, {0xA1, 0x5C, 0x96, 0x62, 0x00}, (void *)S4R_CDonkeyRole_GlobalValue, "CDonkeyRole::GlobalValue"},
    {0x00448580, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CDonkeyRole_Unlink, "CDonkeyRole::Unlink"},
    {0x00448590, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDonkeyRole_Assign, "CDonkeyRole::Assign"},
    {0x00449050, {0x56, 0x8B, 0xF1, 0x57, 0x66}, (void *)S4R_CDonkeyRole_SetTargetPos, "CDonkeyRole::SetTargetPos (0x449050; thiscall; ret 4; walks the target and runs slot 4)"},
    {0x004480E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDonkeyRole_DeletingDestructor, "CDonkeyRole::DeletingDestructor (slot 2; 0x4480E0; thiscall; ret 4; returns this)"},
    {0x00448D00, {0x33, 0xC0, 0x83, 0xC1, 0x54}, (void *)S4R_CDonkeyRole_HasTableEntry, "CDonkeyRole::HasTableEntry (0x448D00; thiscall; ret 0; table entries at +0x54)"},
    {0x00448670, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CDonkeyRole_MakeWalker, "CDonkeyRole::MakeWalker"},
    {0x00448820, {0x80, 0x79, 0x04, 0x20, 0x75}, (void *)S4R_CDonkeyRole_WalkAdvance, "CDonkeyRole::WalkAdvance"},
    {0x004474D0, {0x6A, 0x20, 0xE8, 0x6B, 0x8D}, (void *)msvc6::S4R_MsvcListNode_Construct, "MsvcListNode::Construct"},
    {0x00420500, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)msvc6::S4R_MsvcListHead_Erase, "msvc6::MsvcListHead::Erase (0x420500)"},
    {0x004204B0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)msvc6::S4R_MsvcListHead_Init, "msvc6::MsvcListHead::Init (0x4204B0)"},
    {0x00449940, {0x6A, 0xFF, 0x68, 0x48, 0x33}, (void *)S4R_CDoorRole_Load, "CDoorRole::Load"},
    {0x004499C0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CDoorRole_Slot5, "CDoorRole::Slot5"},
    {0x004499D0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDoorRole_Slot7, "CDoorRole::Slot7"},
    {0x004499E0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CDoorRole_HandleEvent, "CDoorRole::HandleEvent"},
    {0x004499F0, {0xB8, 0x15, 0x00, 0x00, 0x00}, (void *)S4R_CDoorRole_RoleId, "CDoorRole::RoleId"},
    {0x00449A00, {0xA1, 0xF8, 0x96, 0x62, 0x00}, (void *)S4R_CDoorRole_GlobalValue, "CDoorRole::GlobalValue"},
    {0x00449A10, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDoorRole_ReleaseStep, "CDoorRole::ReleaseStep"},
    {0x00449A20, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDoorRole_LogicStep, "CDoorRole::LogicStep"},
    {0x00449A90, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDoorRole_Assign, "CDoorRole::Assign"},
    {0x00449AC0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CDoorRole_Unlink, "CDoorRole::Unlink"},
    {0x00449AE0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDoorRole_CountGoal, "CDoorRole::CountGoal"},
    {0x00449B40, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDoorRole_CheckTask, "CDoorRole::CheckTask"},
    {0x00449B70, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CDoorRole_Release, "CDoorRole::Release"},
    {0x00449C40, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CFleeRole_Stub7, "CFleeRole::Stub7"},
    {0x00449C50, {0xB8, 0x12, 0x00, 0x00, 0x00}, (void *)S4R_CFleeRole_RoleId, "CFleeRole::RoleId"},
    {0x00449C60, {0xA1, 0x30, 0x97, 0x62, 0x00}, (void *)S4R_CFleeRole_Slot0Value, "CFleeRole::Slot0Value"},
    {0x00449C70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CFleeRole_ScalarDelete, "CFleeRole::ScalarDelete"},
    {0x00449D50, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CFleeRole_WalkRegister, "CFleeRole::WalkRegister"},
    {0x00449D60, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CFleeRole_Begin, "CFleeRole::Begin"},
    {0x00449DA0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CFleeRole_CreateTask, "CFleeRole::CreateTask"},
    {0x0044A080, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CFleeRole_Stub8, "CFleeRole::Stub8"},
    {0x0044A090, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CFleeRole_LogicStep, "CFleeRole::LogicStep"},
    {0x0044A0C0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CFleeRole_QueueStep, "CFleeRole::QueueStep"},
    {0x0044A0D0, {0x32, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_CFleeRole_Release, "CFleeRole::Release"},
    {0x0044A0E0, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CFleeRole_Slot15, "CFleeRole::Slot15"},
    {0x0044A0F0, {0x8B, 0x4C, 0x24, 0x04, 0xF7}, (void *)S4R_CFleeRole_HandleEvent, "CFleeRole::HandleEvent"},
    {0x0044A200, {0xB8, 0x05, 0x00, 0x00, 0x00}, (void *)S4R_CFreeWorkerRole_RoleId, "CFreeWorkerRole::RoleId"},
    {0x0044A210, {0xA1, 0x50, 0x97, 0x62, 0x00}, (void *)S4R_CFreeWorkerRole_GlobalValue, "CFreeWorkerRole::GlobalValue"},
    {0x0044A510, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CFreeWorkerRole_Unlink, "CFreeWorkerRole::Unlink"},
    {0x0044A520, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CFreeWorkerRole_ClearWalk, "CFreeWorkerRole::ClearWalk"},
    {0x0044A550, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CFreeWorkerRole_MakeWalker, "CFreeWorkerRole::MakeWalker"},
    {0x0044B620, {0xB8, 0x0D, 0x00, 0x00, 0x00}, (void *)S4R_CGardenerRole_TypeId, "CGardenerRole::TypeId"},
    {0x0044B630, {0xA1, 0xFC, 0x99, 0x62, 0x00}, (void *)S4R_CGardenerRole_ReturnGlobal6299FC, "CGardenerRole::ReturnGlobal6299FC (slot 0; 0x44B630; reads the global 0x6299FC)"},
    {0x0044BA10, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CGardenerRole_ResetQueue, "CGardenerRole::ResetQueue"},
    {0x0044BA70, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGardenerRole_Start, "CGardenerRole::Start"},
    {0x0044BAC0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CGardenerRole_NewTask, "CGardenerRole::NewTask"},
    {0x0044BAF0, {0x55, 0x8B, 0xE9, 0x66, 0x8B}, (void *)S4R_CGardenerRole_Release, "CGardenerRole::Release"},
    {0x0044BFF0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGardenerRole_QueueStep, "CGardenerRole::QueueStep"},
    {0x0044C940, {0xB8, 0x0C, 0x00, 0x00, 0x00}, (void *)S4R_CGeologistRole_Kind, "CGeologistRole::Kind"},
    {0x0044C950, {0xA1, 0x9C, 0x9B, 0x62, 0x00}, (void *)S4R_CGeologistRole_TypeId, "CGeologistRole::TypeId"},
    {0x0044CDC0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGeologistRole_BeginWalk, "CGeologistRole::BeginWalk"},
    {0x0044CE10, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CGeologistRole_CreateWalk, "CGeologistRole::CreateWalk"},
    {0x00450570, {0xB8, 0x0F, 0x00, 0x00, 0x00}, (void *)S4R_CMushroomFarmerRole_TypeId, "CMushroomFarmerRole::TypeId"},
    {0x00450580, {0xA1, 0x40, 0x9F, 0x62, 0x00}, (void *)S4R_CMushroomFarmerRole_ReturnGlobal629F40, "CMushroomFarmerRole::ReturnGlobal629F40 (slot 0; 0x450580; reads the global 0x629F40)"},
    {0x00450700, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CMushroomFarmerRole_WorkStep, "CMushroomFarmerRole::WorkStep (slot 7)"},
    {0x00450A90, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CMushroomFarmerRole_QueueStep, "CMushroomFarmerRole::QueueStep"},
    {0x00450CD0, {0x66, 0x8B, 0x41, 0x20, 0x56}, (void *)S4R_CMushroomFarmerRole_Release, "CMushroomFarmerRole::Release"},
    {0x00451E80, {0xB8, 0x09, 0x00, 0x00, 0x00}, (void *)S4R_CPriestRole_RoleId, "CPriestRole::RoleId"},
    {0x00451E90, {0xA1, 0xE4, 0x9F, 0x62, 0x00}, (void *)S4R_CPriestRole_Slot0Value, "CPriestRole::Slot0Value"},
    {0x00451EA0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CPriestRole_ScalarDelete, "CPriestRole::ScalarDelete"},
    {0x004520C0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CPriestRole_WalkRegister, "CPriestRole::WalkRegister"},
    {0x004520D0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPriestRole_Assign, "CPriestRole::Assign"},
    {0x004521E0, {0x55, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CPriestRole_LogicStep, "CPriestRole::LogicStep"},
    {0x00452490, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPriestRole_QueueStep, "CPriestRole::QueueStep"},
    {0x00452510, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CPriestRole_HandleEvent, "CPriestRole::HandleEvent"},
    {0x00452840, {0xB8, 0x5E, 0x00, 0x00, 0x00}, (void *)S4R_CPriestRole_Slot27Value, "CPriestRole::Slot27Value"},
    {0x00452D90, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CGeologistRole_Flags, "CGeologistRole::Flags"},
    {0x00452DA0, {0x8B, 0x44, 0x24, 0x04, 0x66}, (void *)S4R_CGeologistRole_SetFlags, "CGeologistRole::SetFlags"},
    {0x00452DB0, {0x66, 0x8B, 0x44, 0x24, 0x04}, (void *)S4R_CGeologistRole_AddFlags, "CGeologistRole::AddFlags"},
    {0x00452DD0, {0x8B, 0x44, 0x24, 0x04, 0xF7}, (void *)S4R_CGeologistRole_ClearFlags, "CGeologistRole::ClearFlags"},
    {0x00452DF0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_ISelectableSettlerRole_AdjustForGoal, "ISelectableSettlerRole::AdjustForGoal (slot 17)"},
    {0x00459890, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_ISettlerRole_BaseReturnOne, "ISettlerRole::BaseReturnOne (slot 27)"},
    {0x00459870, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ISettlerRole_BaseReturnZero, "ISettlerRole::BaseReturnZero (slot 28)"},
    {0x00459860, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ISettlerRole_BaseReturnFalse, "ISettlerRole::BaseReturnFalse (slot 29)"},
    {0x00444AE0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ISettlerRole_BaseReturnZero23, "ISettlerRole::BaseReturnZero23 (slot 23)"},
    {0x00444AF0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ISettlerRole_BaseReturnZero24, "ISettlerRole::BaseReturnZero24 (slot 24)"},
    {0x00444B00, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ISettlerRole_BaseReturnZero25, "ISettlerRole::BaseReturnZero25 (slot 25)"},
    {0x00444B10, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_ISettlerRole_BaseReturnZero26, "ISettlerRole::BaseReturnZero26 (slot 26)"},
    {0x00444AB0, {0x8B, 0x44, 0x24, 0x04, 0xC2}, (void *)S4R_ISettlerRole_BaseReturnArg, "ISettlerRole::BaseReturnArg (slot 17)"},
    {0x00444B70, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ISettlerRole_ScalarDeleting, "ISettlerRole::ScalarDeleting (slot 2)"},
    {0x00458F20, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_ISettlerRole_BaseStepBody, "ISettlerRole::BaseStepBody (slot 4)"},
    {0x0045D7F0, {0x6A, 0xFF, 0x68, 0xE8, 0x3B}, (void *)S4R_CThiefRole_Construct, "CThiefRole::Construct"},
    {0x0045D900, {0x6A, 0xFF, 0x68, 0x13, 0x3C}, (void *)S4R_CThiefRole_Load, "CThiefRole::Load"},
    {0x0045D860, {0xB8, 0x13, 0x00, 0x00, 0x00}, (void *)S4R_CThiefRole_RoleId, "CThiefRole::RoleId"},
    {0x0045D870, {0xA1, 0x3C, 0xC0, 0x62, 0x00}, (void *)S4R_CThiefRole_Slot0Value, "CThiefRole::Slot0Value"},
    {0x0045D880, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CThiefRole_ScalarDelete, "CThiefRole::ScalarDelete"},
    {0x0045D8A0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CThiefRole_DtorBody, "game::roles::settlers::CThiefRole::DtorBody (0x45D8A0; thiscall; ret 0)"},
    {0x0045DB70, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CThiefRole_ResetQueue, "CThiefRole::ResetQueue"},
    {0x0045DBD0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CThiefRole_Assign, "CThiefRole::Assign"},
    {0x0045DC10, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CThiefRole_CreateTask, "CThiefRole::CreateTask"},
    {0x0045DC40, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CThiefRole_Release, "CThiefRole::Release"},
    {0x0045DC90, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_CThiefRole_RandomWalk, "CThiefRole::RandomWalk"},
    {0x0045DCC0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CThiefRole_LogicUpdate, "CThiefRole::LogicUpdate"},
    {0x0045DE00, {0x0F, 0xBE, 0x41, 0x04, 0x83}, (void *)S4R_CThiefRole_AdjustWalkValue, "CThiefRole::AdjustWalkValue"},
    {0x0045E660, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CThiefRole_CellOfOwnerTeam, "CThiefRole::CellOfOwnerTeam"},
    {0x0045DE70, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CThiefRole_LogicStep, "CThiefRole::LogicStep"},
    {0x0045E160, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CThiefRole_QueueStep, "CThiefRole::QueueStep"},
    {0x00444A90, {0x66, 0x8B, 0x44, 0x24, 0x04}, (void *)S4R_ISelectableSettlerRole_SetWord20, "ISelectableSettlerRole::SetWord20"},
    {0x00444AC0, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ISelectableSettlerRole_ReturnFalse, "ISelectableSettlerRole::ReturnFalse"},
    {0x00444AD0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_ISelectableSettlerRole_ReturnZero, "ISelectableSettlerRole::ReturnZero"},
    {0x0044E480, {0xB8, 0x17, 0x00, 0x00, 0x00}, (void *)S4R_CSquadLeaderRole_Kind, "CSquadLeaderRole::Kind"},
    {0x0044E4F0, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CSquadLeaderRole_Flag, "CSquadLeaderRole::Flag"},
    {0x0044E500, {0xA1, 0x38, 0xC0, 0x62, 0x00}, (void *)S4R_CSquadLeaderRole_TypeId, "CSquadLeaderRole::TypeId"},
    {0x00452960, {0xB8, 0x0A, 0x00, 0x00, 0x00}, (void *)S4R_CSaboteurRole_Kind, "CSaboteurRole::Kind"},
    {0x00452970, {0xA1, 0x04, 0xA0, 0x62, 0x00}, (void *)S4R_CSaboteurRole_TypeId, "CSaboteurRole::TypeId"},
    {0x00452980, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSaboteurRole_ScalarDeleting, "CSaboteurRole::ScalarDeleting"},
    {0x004529A0, {0xC7, 0x01, 0x80, 0x7F, 0x5C}, (void *)S4R_CSaboteurRole_ResetVtable, "CSaboteurRole::ResetVtable", true},
    {0x00452C90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_ISelectableSettlerRole_ScalarDeleting, "ISelectableSettlerRole::ScalarDeleting"},
    {0x00452CB0, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISelectableSettlerRole_ResetBaseVtable, "ISelectableSettlerRole::ResetBaseVtable"},
    {0x00459410, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_ISelectableSettlerRole_SetByKind, "ISelectableSettlerRole::SetByKind"},
    {0x00459440, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_ISelectableSettlerRole_GetByKind, "ISelectableSettlerRole::GetByKind"},
    {0x00459AF0, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CShamanRole_Ctor, "CShamanRole::Ctor"},
    {0x00459B20, {0xB8, 0x10, 0x00, 0x00, 0x00}, (void *)S4R_CShamanRole_Kind, "CShamanRole::Kind"},
    {0x00459B30, {0xA1, 0xC4, 0xBE, 0x62, 0x00}, (void *)S4R_CShamanRole_TypeId, "CShamanRole::TypeId"},
    {0x00459B40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CShamanRole_ScalarDelete, "CShamanRole::ScalarDelete"},
    {0x00459B60, {0xC7, 0x01, 0xA8, 0x93, 0x5C}, (void *)S4R_CShamanRole_DestructorBody, "CShamanRole::DestructorBody", true},
    {0x00459B80, {0x6A, 0xFF, 0x68, 0x48, 0x3B}, (void *)S4R_CShamanRole_Load, "CShamanRole::Load"},
    {0x00459C60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CShamanRole_Dump, "CShamanRole::Dump (slot 1)"},
    {0x00459D10, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CShamanRole_GoalStep, "CShamanRole::GoalStep (slot 7)"},
    {0x00459ED0, {0x56, 0x8B, 0xF1, 0xB9, 0xC0}, (void *)S4R_CShamanRole_CheckFlyingGoal, "CShamanRole::CheckFlyingGoal (0x459ED0)"},
    {0x00459FC0, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_CShamanRole_GoalEvent, "CShamanRole::GoalEvent (slot 14)"},
    {0x0045BE40, {0x56, 0x8B, 0xF1, 0x57, 0x0F}, (void *)S4R_CShamanRole_UpdateJob, "CShamanRole::UpdateJob (slot 8)"},
    {0x0045C1E0, {0x81, 0xEC, 0x9C, 0x01, 0x00}, (void *)S4R_CShamanRole_TakeJob, "CShamanRole::TakeJob (slot 10)"},
    {0x00458C10, {0x56, 0x57, 0x8B, 0xF9, 0x80}, (void *)S4R_CShamanRole_StepTarget, "CShamanRole::StepTarget (slot 6)"},
    {0x004597F0, {0x8B, 0x01, 0x56, 0x8B, 0x74}, (void *)S4R_CShamanRole_StepSectorOfSettler, "CShamanRole::StepSectorOfSettler (slot 15)"},
    {0x0045D060, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CShamanRole_GoalWordCode, "CShamanRole::GoalWordCode (slot 27)"},
    {0x0045B710, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CShamanRole_SetGoalEntry, "CShamanRole::SetGoalEntry (slot 3)"},
    {0x0045C550, {0x55, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CShamanRole_AdvanceJob, "CShamanRole::AdvanceJob (slot 9)"},
    {0x0045A270, {0x56, 0x8B, 0xF1, 0xE8, 0x48}, (void *)S4R_CSlaveRole_Ctor, "CSlaveRole::Ctor"},
    {0x0045A2F0, {0x6A, 0xFF, 0x68, 0x68, 0x3B}, (void *)S4R_CSlaveRole_Load, "CSlaveRole::Load"},
    {0x0045E8B0, {0x6A, 0xFF, 0x68, 0x28, 0x3C}, (void *)S4R_CTowerSoldier_Load, "CTowerSoldier::Load"},
    {0x0045E880, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTowerSoldier_ScalarDelete, "CTowerSoldier::ScalarDelete"},
    {0x0045E850, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CTowerSoldier_Slot7, "CTowerSoldier::Slot7"},
    {0x0045E860, {0xB8, 0x16, 0x00, 0x00, 0x00}, (void *)S4R_CTowerSoldier_Kind, "CTowerSoldier::Kind"},
    {0x0045E870, {0xA1, 0xC0, 0xC0, 0x62, 0x00}, (void *)S4R_CTowerSoldier_TypeId, "CTowerSoldier::TypeId"},
    {0x0045EA60, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CTowerSoldier_Slot3, "CTowerSoldier::Slot3"},
    {0x0045EEA0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CTowerSoldier_ReleaseStep, "CTowerSoldier::ReleaseStep"},
    {0x0045E990, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTowerSoldier_Dump, "CTowerSoldier::Dump"},
    {0x0045F230, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_FindNeighbourBuilding, "FindNeighbourBuilding"},
    {0x0045F320, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, (void *)S4R_FindRivalTarget, "FindRivalTarget"},
    {0x0045EF60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTowerSoldier_FindWalkerTarget, "CTowerSoldier::FindWalkerTarget"},
    {0x0045F030, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_CTowerSoldier_Slot14, "CTowerSoldier::ConvertEventIntoGoal"},
    {0x0045EB00, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CTowerSoldier_Slot6, "CTowerSoldier::Slot6"},
    {0x0045EF30, {0x33, 0xC0, 0x56, 0x66, 0x8B}, (void *)S4R_CTowerSoldier_NotifyTargetRole, "CTowerSoldier::NotifyTargetRole"},
    {0x0045F000, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTowerSoldier_WalkOrNotify, "CTowerSoldier::WalkOrNotify", true},
    {0x00447470, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_EntityTaskList_Insert, "EntityTaskList::Insert"},
    {0x00447500, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_EntityTaskList_EraseOne, "EntityTaskList::EraseOne"},
    {0x004598A0, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_EntityTaskList_EraseRange, "EntityTaskList::EraseRange"},
    {0x00487F60, {0x83, 0xEC, 0x08, 0xA1, 0x04}, (void *)S4R_AlertSlots_Add, "AlertSlots::Add"},
    {0x0051C3E0, {0x83, 0xEC, 0x0C, 0x8B, 0x15}, (void *)S4R_BlockList_Collect, "game::map::BlockList::Collect"},
    {0x0051CAE0, {0x81, 0xEC, 0xF0, 0x00, 0x00}, (void *)S4R_AIMapCell_Search_51CAE0, "AIMapCell::Search (0x51CAE0)"},
    {0x0051D1E0, {0x81, 0xEC, 0xF4, 0x00, 0x00}, (void *)S4R_AIMapCell_CandidateSearch_51D1E0, "AIMapCell::CandidateSearch (0x51D1E0)"},
    {0x00515C30, {0x83, 0xC8, 0xFF, 0x89, 0x41}, (void *)S4R_CAITaskForceDerived_ClearTargets_515C30, "CAITaskForceDerived::ClearTargets (0x515C30)"},
    {0x00517720, {0x8B, 0x51, 0x10, 0x85, 0xD2}, (void *)S4R_CAITaskForceDerived_PostFlagAtTarget_517720, "CAITaskForceDerived::PostFlagAtTarget (0x517720)"},
    {0x005177A0, {0x8B, 0x49, 0x10, 0x33, 0xC0}, (void *)S4R_CAITaskForceDerived_HeadCell_5177A0, "CAITaskForceDerived::HeadCell (0x5177A0)"},
    {0x005177D0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CAITaskForceDerived_SubStep_5177D0, "CAITaskForceDerived::SubStep (0x5177D0)"},
    {0x00517750, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAITaskForceDerived_Route_517750, "CAITaskForceDerived::Route (0x517750)"},
    {0x00508D50, {0x83, 0xEC, 0x10, 0x8B, 0x4C}, (void *)S4R_AIMapCell_NearestKind_508D50, "game::ai::AIMapCell::NearestKind (0x508D50)"},
    {0x00516130, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAITaskForceDerived_SetCurrent_516130, "CAITaskForceDerived::SetCurrent (slot 11 at 0x516130)"},
    {0x00509370, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_AIMapCell_FindUnflaggedOffset_509370, "AIMapCell::FindUnflaggedOffset (0x509370)"},
    {0x0051D150, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_AIMapCell_SearchTable807724_51D150, "AIMapCell::SearchTable807724 (0x51D150)"},
    {0x0051D180, {0x8B, 0x4C, 0x24, 0x10, 0xB8}, (void *)S4R_AIMapCell_SearchShiftedBit_51D180, "AIMapCell::SearchShiftedBit (0x51D180)"},
    {0x0051D1B0, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_AIMapCell_SearchTable807700_51D1B0, "AIMapCell::SearchTable807700 (0x51D1B0)"},
    {0x004B7280, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)game::ai::S4R_AIRandomTable_Lookup_4B7280, "game::ai::AIRandomTable::Lookup (0x4B7280)"},
    {0x00517580, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAITaskForceDerived_Pick_517580, "CAITaskForceDerived::Pick (0x517580)"},
    {0x00517380, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAITaskForceDerived_Pick_517380, "CAITaskForceDerived::Pick (0x517380)"},
    {0x00516F40, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAITaskForceDerived_Pick_516F40, "CAITaskForceDerived::Pick (0x516F40)"},
    {0x005171B0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAITaskForceDerived_Pick_5171B0, "CAITaskForceDerived::Pick (0x5171B0)"},
    {0x005170A0, {0x83, 0xEC, 0x40, 0x56, 0x57}, (void *)S4R_AIWeightedPick_5170A0, "AIWeightedPick (0x5170A0)"},
    {0x00517000, {0x83, 0xEC, 0x20, 0x8B, 0x44}, (void *)S4R_CAITaskForceDerived_PickFromFour_517000, "CAITaskForceDerived::PickFromFour (0x517000)"},
    {0x00517120, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CAITaskForceDerived_KindSearch_517120, "CAITaskForceDerived::KindSearch (0x517120)"},
    {0x0051DA40, {0x81, 0xEC, 0xF4, 0x00, 0x00}, (void *)S4R_AIMapCell_NearestSameCount_51DA40, "AIMapCell::NearestSameCount (0x51DA40)"},
    {0x00517650, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CAITaskForceDerived_NearestObject_517650, "CAITaskForceDerived::NearestObject (0x517650)"},
    {0x00517490, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAITaskForceDerived_RandomSpot_517490, "CAITaskForceDerived::RandomSpot (0x517490)"},
    {0x005172B0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CAITaskForceDerived_TypeSearch_5172B0, "CAITaskForceDerived::TypeSearch (0x5172B0)"},
    {0x00508AB0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_Dword4C_508AB0, "AIObjectTable::Dword4C (0x508AB0)"},
    {0x0051D0F0, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_AIMapCell_SearchTable807724_Radius8_51D0F0, "AIMapCell::SearchTable807724Radius8 (0x51D0F0)"},
    {0x0051D120, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_AIMapCell_SearchTable807724_Radius4_51D120, "AIMapCell::SearchTable807724Radius4 (0x51D120)"},
    {0x00515FD0, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CAITaskForceDerived_ResolveTarget_515FD0, "CAITaskForceDerived::ResolveTarget (0x515FD0)"},
    {0x00515C60, {0x83, 0xEC, 0x68, 0x53, 0x55}, (void *)S4R_CAITaskForceDerived_ScanPath_515C60, "CAITaskForceDerived::ScanPath (0x515C60)"},
    {0x0051CA50, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_CWalkingCells_HasOtherGroupNear, "CWalkingCells::HasOtherGroupNear", true},
    {0x0046F4C0, {0x51, 0x8B, 0x54, 0x24, 0x0C}, (void *)S4R_FlyingEntityBuckets_FindNearest, "FlyingEntityBuckets::FindNearest"},
    {0x0045EAC0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTowerSoldier_LogicStep, "CTowerSoldier::LogicStep"},
    {0x0045EEF0, {0x56, 0x8B, 0xF1, 0x66, 0x8B}, (void *)S4R_CTowerSoldier_Release, "CTowerSoldier::Release"},
    {0x0045F580, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CTowerSoldier_Slot17, "CTowerSoldier::Slot17"},
    {0x0045EA70, {0x8B, 0x44, 0x24, 0x04, 0x66}, (void *)S4R_CTowerSoldier_Reset, "CTowerSoldier::Reset"},
    {0x0045EA90, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CTowerSoldier_CreateWalk, "CTowerSoldier::CreateWalk"},
    {0x0045A390, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSlaveRole_Dump, "CSlaveRole::Dump"},
    {0x0045A4A0, {0x56, 0x8B, 0xF1, 0x57, 0x0F}, (void *)S4R_CSlaveRole_StateSwitch, "CSlaveRole::StateSwitch"},
    {0x0045A570, {0x0F, 0xBE, 0x41, 0x04, 0x83}, (void *)S4R_CSlaveRole_CounterStep, "CSlaveRole::CounterStep"},
    {0x0045A840, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CSlaveRole_ReleaseStep, "CSlaveRole::ReleaseStep"},
    {0x0045A600, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CSlaveRole_LogicStep, "CSlaveRole::LogicStep"},
    {0x0045A890, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)S4R_CSlaveRole_EventSwitch, "CSlaveRole::EventSwitch"},
    {0x0045B090, {0x8B, 0x51, 0x2C, 0x85, 0xD2}, (void *)S4R_CSlaveRole_ReleaseCellFlag, "CSlaveRole::ReleaseCellFlag"},
    {0x0045ADB0, {0x83, 0xEC, 0x20, 0x53, 0x55}, (void *)S4R_CSlaveRole_SpiralStep, "CSlaveRole::SpiralStep"},
    {0x0045B060, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CSlaveRole_ReserveCell, "CSlaveRole::ReserveCell", true},
    {0x00470230, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_IFlyingEntity_AddPassenger, "IFlyingEntity::AddPassenger"},
    {0x00470380, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_IFlyingEntity_UnloadPassengers, "IFlyingEntity::UnloadPassengers"},
    {0x004705E0, {0x83, 0xEC, 0x08, 0xB8, 0xAB}, (void *)S4R_FlyingPassengerList_InsertN, "FlyingPassengerList::InsertN (0x4705E0)"},
    {0x00470920, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_FlyingPassenger_CopyPassenger, "FlyingPassenger::Copy (0x470920)", true},
    {0x0045A2A0, {0xB8, 0x11, 0x00, 0x00, 0x00}, (void *)S4R_CSlaveRole_Kind, "CSlaveRole::Kind"},
    {0x0045A2B0, {0xA1, 0x14, 0xBF, 0x62, 0x00}, (void *)S4R_CSlaveRole_TypeId, "CSlaveRole::TypeId"},
    {0x0045A2C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSlaveRole_ScalarDelete, "CSlaveRole::ScalarDelete"},
    {0x0045A420, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CSlaveRole_CleanWalk, "CSlaveRole::CleanWalk"},
    {0x0045A430, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CSlaveRole_Reset, "CSlaveRole::Reset"},
    {0x0045A470, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CSlaveRole_CreateWalk, "CSlaveRole::CreateWalk"},
    {0x0045AD90, {0x66, 0x83, 0x79, 0x20, 0x00}, (void *)S4R_CSlaveRole_IsFree, "CSlaveRole::IsFree"},
    {0x0045AFA0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CSlaveRole_Release, "CSlaveRole::Release"},
    {0x0045B050, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CSlaveRole_Slot15, "CSlaveRole::Slot15"},
    {0x0045B290, {0xB8, 0x07, 0x00, 0x00, 0x00}, (void *)S4R_CSoldierRole_Kind, "CSoldierRole::Kind"},
    {0x0045B2A0, {0xA1, 0x80, 0xBF, 0x62, 0x00}, (void *)S4R_CSoldierRole_TypeId, "CSoldierRole::TypeId"},
    {0x0045B7D0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CShamanRole_BeginWalk, "CShamanRole::BeginWalk"},
    {0x0045CFF0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CShamanRole_CreateWalk, "CShamanRole::CreateWalk"},
    {0x0045D010, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CShamanRole_Release, "CShamanRole::Release"},
    {0x0045D050, {0x85, 0xC9, 0x74, 0x04, 0x8D}, (void *)S4R_CShamanRole_SecondaryBase, "CShamanRole::SecondaryBase"},
    {0x004193E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_IPileRole_BaseStep, "IPileRole::BaseStep"},
    {0x00419400, {0x32, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_IPileRole_Slot18Query, "IPileRole::Slot18Query"},
    {0x00419410, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_IPileRole_ScalarDeleting, "IPileRole::ScalarDeleting"},
    {0x0041BFB0, {0x8B, 0x44, 0x24, 0x04, 0x66}, (void *)S4R_IPileRole_Attach, "IPileRole::Attach"},
    {0x0041CEC0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_IBuildingRole_NoOpSlot9, "IBuildingRole::NoOpSlot9"},
    {0x0041CED0, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_IBuildingRole_NoOpSlot12, "IBuildingRole::NoOpSlot12"},
    {0x0041CEE0, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_IBuildingRole_ReturnFalse, "IBuildingRole::ReturnFalse"},
    {0x0041CEF0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_IBuildingRole_ForwardSlot14, "IBuildingRole::ForwardSlot14"},
    {0x0041CF00, {0x8B, 0x01, 0x33, 0xD2, 0x66}, (void *)S4R_IBuildingRole_ForwardSlot20, "IBuildingRole::ForwardSlot20"},
    {0x0041CF10, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_IBuildingRole_NoOpSlot31, "IBuildingRole::NoOpSlot31"},
    {0x0041CF80, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_IBuildingRole_NoOpSlot18, "IBuildingRole::NoOpSlot18"},
    {0x0041CF90, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_IBuildingRole_ForwardSlot18, "IBuildingRole::ForwardSlot18"},
    {0x0041CFB0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_IBuildingRole_ScalarDeleting, "IBuildingRole::ScalarDeleting"},
    {0x0041E7C0, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_IBuildingRole_SetVtableOnly, "IBuildingRole::SetVtableOnly (0x41E7C0; stores the interface vptr)"},
    {0x004723C0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEntityEvent_DeletingDestructor, "CEntityEvent::DeletingDestructor (0x4723C0; scalar deleting destructor)"},
    {0x0041D840, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_IBuildingRole_SetVtableOnly, "IBuildingRole::SetVtableOnly (0x41D840; base-part vptr store of a derived role)"},
    {0x00425790, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_IBuildingRole_SetVtableOnly, "IBuildingRole::SetVtableOnly (0x425790; base-part vptr store of a derived role)"},
    {0x00425840, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_IBuildingRole_SetVtableOnly, "IBuildingRole::SetVtableOnly (0x425840; base-part vptr store of a derived role)"},
    {0x00572D70, {0xC7, 0x01, 0x98, 0x3B, 0x60}, (void *)S4R_CClient_SetVtableOnly, "game::net::CClient::SetVtableOnly (0x572D70; stores the vptr only)"},
    {0x004A3000, {0xC7, 0x01, 0xE0, 0x6F, 0x5D}, (void *)S4R_CBBObject_SetVtableOnly, "util::CBBObject::SetVtableOnly (0x4A3000; stores the vptr only)"},
    {0x004E3F00, {0xC7, 0x01, 0xFC, 0xC2, 0x5D}, (void *)S4R_IExtraCD_SetVtableOnly, "addons::IExtraCD::SetVtableOnly (0x4E3F00; interface constructor body, stores the vptr)"},
    {0x005237F0, {0xC7, 0x01, 0x3C, 0x93, 0x5F}, (void *)S4R_CWalking_SetVtableOnly, "CWalking::SetVtableOnly (0x5237F0; abstract vptr store only)"},
    {0x004F4FE0, {0xC7, 0x01, 0xAC, 0x4D, 0x5F}, (void *)S4R_CStringEngine_SetVtableOnly, "CStringEngine::SetVtableOnly (0x4F4FE0; constructor body, stores the vptr)"},
    {0x0041A220, {0xC7, 0x01, 0x24, 0x25, 0x5C}, (void *)S4R_CEntityEvent_SetVtableOnly, "CEntityEvent::SetVtableOnly (0x41A220; constructor body, stores the vptr)"},
    {0x0049DB70, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEcoEntry_SetByte1E, "game::ecosector::CEcoEntry::SetByte1E (0x49DB70; clamps 0..99 into +0x1E)"},
    {0x004193D0, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_IPileRole_SetVtableOnly, "IPileRole::SetVtableOnly (0x4193D0; base-part vptr store)"},
    {0x00419490, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_IPileRole_SetVtableOnly, "IPileRole::SetVtableOnly (0x419490; base constructor part)"},
    {0x00419700, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_IPileRole_SetVtableOnly, "IPileRole::SetVtableOnly (0x419700; base-part vptr store)"},
    {0x0041C4D0, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_IPileRole_SetVtableOnly, "IPileRole::SetVtableOnly (0x41C4D0; base-part vptr store)"},
    {0x00429070, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_IBuildingRole_Dump, "IBuildingRole::Dump"},
    {0x004297D0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_IBuildingRole_ScaledCount, "IBuildingRole::ScaledCount"},
    {0x00429E00, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_IBuildingRole_BaseStep, "IBuildingRole::BaseStep"},
    {0x0042A630, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_IBuildingRole_Init, "IBuildingRole::Init"},
    {0x0042A680, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_IBuildingRole_NoOpSlot29, "IBuildingRole::NoOpSlot29"},
    {0x00419430, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CAnyWherePileRole_Slot15, "CAnyWherePileRole::Slot15"},
    {0x00419440, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnyWherePileRole_Slot16, "CAnyWherePileRole::Slot16"},
    {0x00419450, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnyWherePileRole_Slot17, "CAnyWherePileRole::Slot17"},
    {0x004193A0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnyWherePileRole_NoOpSlot7, "CAnyWherePileRole::NoOpSlot7 (slot 7; 0x4193A0)"},
    {0x004193B0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAnyWherePileRole_NoOpSlot8, "CAnyWherePileRole::NoOpSlot8 (slot 8; 0x4193B0)"},
    {0x00419460, {0xA1, 0xC4, 0x76, 0x62, 0x00}, (void *)S4R_CAnyWherePileRole_TypeId, "CAnyWherePileRole::TypeId"},
    {0x00419470, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAnyWherePileRole_ScalarDeleting, "CAnyWherePileRole::ScalarDeleting"},
    {0x004194D0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAnyWherePileRole_Attach, "CAnyWherePileRole::Attach"},
    {0x00419530, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAnyWherePileRole_Slot10, "CAnyWherePileRole::Slot10"},
    {0x00419550, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CAnyWherePileRole_Slot4Lookup, "CAnyWherePileRole::Slot4Lookup"},
    {0x00419570, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAnyWherePileRole_Slot12, "CAnyWherePileRole::Slot12"},
    {0x00419590, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAnyWherePileRole_Slot13, "CAnyWherePileRole::Slot13"},
    {0x004195B0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAnyWherePileRole_Slot18, "CAnyWherePileRole::Slot18"},
    {0x004196D0, {0xA1, 0x00, 0x77, 0x62, 0x00}, (void *)S4R_CBuildingSitePileRole_TypeId, "CBuildingSitePileRole::TypeId"},
    {0x004196E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBuildingSitePileRole_ScalarDeleting, "CBuildingSitePileRole::ScalarDeleting"},
    {0x00419740, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CBuildingSitePileRole_Attach, "CBuildingSitePileRole::Attach"},
    {0x00419760, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CBuildingSitePileRole_Slot16, "CBuildingSitePileRole::Slot16"},
    {0x00419780, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CBuildingSitePileRole_Slot17, "CBuildingSitePileRole::Slot17"},
    {0x004197A0, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CBuildingSitePileRole_Slot2, "CBuildingSitePileRole::Slot2"},
    {0x004198D0, {0xA1, 0x2C, 0x77, 0x62, 0x00}, (void *)S4R_CDeliverPileRole_TypeId, "CDeliverPileRole::TypeId"},
    {0x004198E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDeliverPileRole_ScalarDeleting, "CDeliverPileRole::ScalarDeleting"},
    {0x00419900, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_CDeliverPileRole_BaseDestructor, "CDeliverPileRole::BaseDestructor", true},
    {0x00419910, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDeliverPileRole_Save, "CDeliverPileRole::Save"},
    {0x00419940, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDeliverPileRole_Attach, "CDeliverPileRole::Attach"},
    {0x00419960, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDeliverPileRole_Stop, "CDeliverPileRole::Stop"},
    {0x00419980, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDeliverPileRole_Restart, "CDeliverPileRole::Restart"},
    {0x004199B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDeliverPileRole_DeliverStep, "CDeliverPileRole::DeliverStep"},
    {0x00419A20, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CDeliverPileRole_ReleaseTarget, "CDeliverPileRole::ReleaseTarget"},
    {0x0041B450, {0xA1, 0xD0, 0x7A, 0x62, 0x00}, (void *)S4R_CProductionPileRole_TypeId, "CProductionPileRole::TypeId"},
    {0x0041B460, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CProductionPileRole_ScalarDeleting, "CProductionPileRole::ScalarDeleting"},
    {0x0041B480, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_CProductionPileRole_BaseDestructor, "CProductionPileRole::BaseDestructor", true},
    {0x0041B490, {0xA1, 0xD4, 0x7A, 0x62, 0x00}, (void *)S4R_CStoragePileRole_TypeId, "CStoragePileRole::TypeId"},
    {0x0041B4A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStoragePileRole_ScalarDeleting, "CStoragePileRole::ScalarDeleting"},
    {0x0041B4C0, {0xC7, 0x01, 0x08, 0x37, 0x5C}, (void *)S4R_CStoragePileRole_BaseDestructor, "CStoragePileRole::BaseDestructor", true},
    {0x0041C170, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CProductionPileRole_Save, "CProductionPileRole::Save"},
    {0x0041C1A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CProductionPileRole_Attach, "CProductionPileRole::Attach"},
    {0x0041C1D0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CProductionPileRole_ProduceStep, "CProductionPileRole::ProduceStep"},
    {0x0041C230, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CProductionPileRole_HalveCounter, "CProductionPileRole::HalveCounter"},
    {0x0041C240, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CProductionPileRole_CountStatistics, "CProductionPileRole::CountStatistics"},
    {0x0041C3A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CStoragePileRole_Save, "CStoragePileRole::Save"},
    {0x0041C3D0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CStoragePileRole_Attach, "CStoragePileRole::Attach"},
    {0x0041C480, {0x8B, 0xC1, 0x33, 0xC9, 0x66}, (void *)S4R_CTradePileRole_Construct, "CTradePileRole::Construct"},
    {0x0041C4A0, {0xA1, 0xD8, 0x7A, 0x62, 0x00}, (void *)S4R_CTradePileRole_TypeId, "CTradePileRole::TypeId"},
    {0x0041C4B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTradePileRole_ScalarDeleting, "CTradePileRole::ScalarDeleting"},
    {0x0041C630, {0x8B, 0x44, 0x24, 0x04, 0x66}, (void *)S4R_CTradePileRole_Attach, "CTradePileRole::Attach"},
    {0x0041C8D0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CTradePileRole_Slot4, "CTradePileRole::Slot4"},
    {0x0041C9B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTradePileRole_Slot16, "CTradePileRole::Slot16"},
    {0x0041CA00, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTradePileRole_Slot17, "CTradePileRole::Slot17"},
    {0x0041CB60, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CTradePileRole_State, "CTradePileRole::State"},
    {0x0041CB70, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CTradePileRole_SetCounter, "CTradePileRole::SetCounter"},
    {0x0041CB80, {0x8B, 0x41, 0x0C, 0xC3, 0x90}, (void *)S4R_CTradePileRole_Counter, "CTradePileRole::Counter"},
    {0x0041CB90, {0x56, 0x57, 0xE8, 0xC9, 0xFF}, (void *)S4R_CTradePileRole_Slot12, "CTradePileRole::Slot12"},
    {0x0041CBE0, {0x55, 0x56, 0x8B, 0xE9, 0xE8}, (void *)S4R_CTradePileRole_Slot13, "CTradePileRole::Slot13"},
    {0x0041CC90, {0x56, 0xE8, 0xCA, 0xFE, 0xFF}, (void *)S4R_CTradePileRole_Slot5, "CTradePileRole::Slot5"},
    {0x0041CCD0, {0x56, 0xE8, 0x8A, 0xFE, 0xFF}, (void *)S4R_CTradePileRole_Slot6, "CTradePileRole::Slot6"},
    {0x0041CD10, {0x8B, 0x41, 0x0C, 0x85, 0xC0}, (void *)S4R_CTradePileRole_Slot7, "CTradePileRole::Slot7"},
    {0x0041CD20, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CTradePileRole_Slot8, "CTradePileRole::Slot8"},
    {0x0041CF20, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CWorkUpBuildingRole_ReturnTrue, "CWorkUpBuildingRole::ReturnTrue"},
    {0x0041CF30, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CWorkUpBuildingRole_NoOp23, "CWorkUpBuildingRole::NoOp23"},
    {0x0041CF40, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CWorkUpBuildingRole_DestroyBody, "CWorkUpBuildingRole::DestroyBody"},
    {0x0041CFD0, {0xB8, 0x03, 0x00, 0x00, 0x00}, (void *)S4R_CAnimalRanchRole_Kind, "CAnimalRanchRole::Kind"},
    {0x0041CFE0, {0xA1, 0xDC, 0x7A, 0x62, 0x00}, (void *)S4R_CAnimalRanchRole_TypeId, "CAnimalRanchRole::TypeId"},
    {0x0041CFF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAnimalRanchRole_ScalarDeleting, "CAnimalRanchRole::ScalarDeleting"},
    {0x0041D010, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CAnimalRanchRole_Destruct, "CAnimalRanchRole::Destruct", true},
    {0x0041D680, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CBarrackRole_NoOpSlot17, "CBarrackRole::NoOpSlot17"},
    {0x0041D690, {0xB8, 0x0B, 0x00, 0x00, 0x00}, (void *)S4R_CBarrackRole_ReturnConstSlot28, "CBarrackRole::ReturnConstSlot28"},
    {0x0041D6A0, {0xA1, 0x38, 0x81, 0x62, 0x00}, (void *)S4R_CBarrackRole_TypeId, "CBarrackRole::TypeId"},
    {0x0041D6B0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CBarrackRole_ReturnTrueSlot10, "CBarrackRole::ReturnTrueSlot10"},
    {0x0041D6C0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CBarrackRole_ReturnTrueSlot11, "CBarrackRole::ReturnTrueSlot11"},
    {0x0041D6D0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CBarrackRole_NoOpSlot23, "CBarrackRole::NoOpSlot23"},
    {0x0041D6E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBarrackRole_ScalarDeleting, "CBarrackRole::ScalarDeleting"},
    {0x0041D700, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CBarrackRole_DestructorBody, "CBarrackRole::DestructorBody", true},
    {0x0041D920, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CBarrackRole_SelectFootprint, "CBarrackRole::SelectFootprint"},
    {0x0041DAF0, {0xB0, 0x01, 0xC2, 0x08, 0x00}, (void *)S4R_CBarrackRole_ReturnTrueSlot19, "CBarrackRole::ReturnTrueSlot19"},
    {0x0041E3B0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CBarrackRole_NoOpSlot20, "CBarrackRole::NoOpSlot20"},
    {0x0041D850, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CBarrackRole_Dump, "CBarrackRole::Dump (vtable slot 1; 0x41D850)"},
    {0x0041D0C0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAnimalRanchRole_Slot6, "CAnimalRanchRole::Slot6 (vtable slot 6; 0x41D0C0)"},
    {0x0041D0B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CAnimalRanchRole_SetTableEntry, "CAnimalRanchRole::SetTableEntry (vtable slot 7; 0x41D0B0)"},
    {0x0041D050, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAnimalRanchRole_Dump, "CAnimalRanchRole::Dump (vtable slot 1; 0x41D050)"},
    {0x0042EAF0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CDarkTempleRole_Dump, "CDarkTempleRole::Dump (vtable slot 1; 0x42EAF0)"},
    {0x0042EC90, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDarkTempleRole_Slot6, "CDarkTempleRole::Slot6 (vtable slot 6; 0x42EC90)"},
    {0x0042F540, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CDarkTempleRole_StepAndDraw, "CDarkTempleRole::StepAndDraw (slot 5; 0x42F540)"},
    {0x00431F90, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CMilitaryBuildingRole_Dump, "CMilitaryBuildingRole::Dump (vtable slot 1; 0x431F90)"},
    {0x004374E0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CResidenceBuildingRole_Dump, "CResidenceBuildingRole::Dump (vtable slot 1; 0x4374E0)"},
    {0x0043A020, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CStorageBuildingRole_Dump, "CStorageBuildingRole::Dump (vtable slot 1; 0x43A020)"},
    {0x00443630, {0x81, 0xEC, 0xD0, 0x02, 0x00}, (void *)S4R_CWorkshopBuildingRole_StepAndDraw, "CWorkshopBuildingRole::StepAndDraw (slot 5; 0x443630)"},
    {0x00442B40, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CWorkshopBuildingRole_Dump, "CWorkshopBuildingRole::Dump (vtable slot 1; 0x442B40)"},
    {0x0041E720, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CBigTempleRole_ReturnZero13, "CBigTempleRole::ReturnZero13"},
    {0x0041E730, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CBigTempleRole_ReturnZero14, "CBigTempleRole::ReturnZero14"},
    {0x0041E740, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CBigTempleRole_NoOp17, "CBigTempleRole::NoOp17"},
    {0x0041E750, {0xB8, 0x11, 0x00, 0x00, 0x00}, (void *)S4R_CBigTempleRole_Kind, "CBigTempleRole::Kind"},
    {0x0041E760, {0xA1, 0x5C, 0x81, 0x62, 0x00}, (void *)S4R_CBigTempleRole_TypeId, "CBigTempleRole::TypeId"},
    {0x0041E770, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CBigTempleRole_ReturnTrue, "CBigTempleRole::ReturnTrue"},
    {0x0041E780, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CBigTempleRole_ReturnTrue11, "CBigTempleRole::ReturnTrue11"},
    {0x0041E790, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CBigTempleRole_NoOp23, "CBigTempleRole::NoOp23"},
    {0x0041E7A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBigTempleRole_ScalarDeleting, "CBigTempleRole::ScalarDeleting"},
    {0x0041E7D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBigTempleRole_Dump, "CBigTempleRole::Dump"},
    {0x0041E830, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CBigTempleRole_SetEntry, "CBigTempleRole::SetEntry"},
    {0x0041E870, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CBigTempleRole_Start, "CBigTempleRole::Start"},
    {0x0041E8C0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CBigTempleRole_RunState, "CBigTempleRole::RunState"},
    {0x0041E970, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CBigTempleRole_StartPlacement, "CBigTempleRole::StartPlacement", true},
    {0x0041E9E0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CBigTempleRole_StepAndDraw, "CBigTempleRole::StepAndDraw (slot 5; 0x41E9E0)"},
    {0x00425250, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CProductionBuildingRole_ReturnFourSlot28, "CProductionBuildingRole::ReturnFourSlot28"},
    {0x00425260, {0xA1, 0x1C, 0x92, 0x62, 0x00}, (void *)S4R_CProductionBuildingRole_TypeId, "CProductionBuildingRole::TypeId"},
    {0x00425270, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CProductionBuildingRole_ReturnTrueSlot10, "CProductionBuildingRole::ReturnTrueSlot10"},
    {0x00425280, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CProductionBuildingRole_ReturnTrueSlot11, "CProductionBuildingRole::ReturnTrueSlot11"},
    {0x00425290, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CProductionBuildingRole_NoOpSlot23, "CProductionBuildingRole::NoOpSlot23"},
    {0x004252A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CProductionBuildingRole_ScalarDeleting, "CProductionBuildingRole::ScalarDeleting"},
    {0x004252C0, {0x51, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CProductionBuildingRole_Destruct, "CProductionBuildingRole::Destruct", true},
    {0x00425370, {0xB8, 0x0A, 0x00, 0x00, 0x00}, (void *)S4R_CMilitaryBuildingRole_Kind, "CMilitaryBuildingRole::Kind"},
    {0x00425340, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CMilitaryBuildingRole_Slot13, "CMilitaryBuildingRole::Slot13 (slot 13; 0x425340; shared with CCastleRole)"},
    {0x00425350, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CMilitaryBuildingRole_Slot14, "CMilitaryBuildingRole::Slot14 (slot 14; 0x425350; shared with CCastleRole)"},
    {0x00425360, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CMilitaryBuildingRole_Slot17, "CMilitaryBuildingRole::Slot17 (slot 17; 0x425360; shared with CCastleRole)"},
    {0x00433120, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CMilitaryBuildingRole_Slot27, "CMilitaryBuildingRole::Slot27 (vtable slot 27; 0x433120)"},
    {0x004F16E0, {0xB8, 0x02, 0x00, 0x00, 0x00}, (void *)S4R_CMapGeneratorHost_Slot0, "CMapGeneratorHost::Slot0 (slot 0; 0x4F16E0)"},
    {0x004F1700, {0x8B, 0x81, 0x38, 0x01, 0x00}, (void *)S4R_CMapGeneratorHost_ReturnField138, "CMapGeneratorHost::ReturnField138 (slot 4; 0x4F1700)"},
    {0x004F1710, {0x8B, 0x81, 0x3C, 0x01, 0x00}, (void *)S4R_CMapGeneratorHost_ReturnField13C, "CMapGeneratorHost::ReturnField13C (slot 5; 0x4F1710)"},
    {0x004F16F0, {0x8B, 0x81, 0xD0, 0x00, 0x00}, (void *)S4R_CMapGeneratorHost_ReturnField0D0, "CMapGeneratorHost::ReturnField0D0 (slot 3; 0x4F16F0; reads +0xD0)"},
    {0x004F1720, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CMapGeneratorHost_ReturnFalse, "CMapGeneratorHost::ReturnFalse (slot 8; 0x4F1720)"},
    {0x004A3B40, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEffects_ReadFrameCount, "CEffects::ReadFrameCount (0x4A3B40; frame counter table at +0x441B8)"},
    {0x004A3D50, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEffects_ReadEntryValue, "CEffects::ReadEntryValue (0x4A3D50; entry value table at +0x401B0)"},
    {0x004A3D30, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CEffects_WriteEntryValue, "CEffects::WriteEntryValue (0x4A3D30; vtable slot 19; thiscall; two stack arguments; ret 8; entry value table at +0x401B0)"},
    {0x004A3CB0, {0x8B, 0x54, 0x24, 0x04, 0x85}, (void *)S4R_CEffects_GetEntryDirection, "CEffects::GetEntryDirection (0x4A3CB0; vtable slot 16; thiscall; one stack argument; ret 4; direction of a kind-8 entry)"},
    {0x004A3CE0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEffects_SetEntryDirection, "CEffects::SetEntryDirection (0x4A3CE0; vtable slot 17; thiscall; two stack arguments; ret 8; direction = value % directionCount)"},
    {0x004A3C10, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEffects_SetEntryScale, "CEffects::SetEntryScale (0x4A3C10; vtable slot 14; thiscall; two stack arguments; ret 8; clamped to 10..500 at +0x30)"},
    {0x004A3590, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEffects_LinkEntry, "CEffects::LinkEntry (0x4A3590; entry table at +0x41B0; grid at +0x20B0)"},
    {0x004A3690, {0x83, 0xEC, 0x10, 0xA1, 0x04}, (void *)S4R_CEffects_SweepEntries, "CEffects::SweepEntries (0x4A3690; thiscall; no arguments; ret; expiry sweep and free-list rebuild)"},
    {0x004A4950, {0x8B, 0x54, 0x24, 0x08, 0x56}, (void *)S4R_CFutureEvents_InsertAfter, "CFutureEvents::InsertAfter (0x4A4950; thiscall; two stack arguments; ret 8; links a 24-byte record after another at +0x10)"},
    {0x004A4D70, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CFutureEvents_ReturnZeroSlot7, "CFutureEvents::ReturnZeroSlot7 (slot 7 of 0x5D71A0; 0x4A4D70; returns 0)"},
    {0x00596780, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CConfigManager_Slot1, "CConfigManager::Slot1 (virtual slot 1 of 0x604EF0; 0x596780; slot 16 with (path, 0))"},
    {0x004A49A0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CFutureEvents_UnlinkRecord, "CFutureEvents::UnlinkRecord (0x4A49A0; thiscall; one stack argument; ret 4; removes a 24-byte record from the list at +0x10)"},
    {0x004A4A00, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CFutureEvents_Schedule, "CFutureEvents::Schedule (0x4A4A00; thiscall; five stack arguments; ret 0x14; returns bool; takes the free-list head and inserts it into the bucket of the time)"},
    {0x004A48F0, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CFutureEvents_Init, "CFutureEvents::Init (0x4A48F0; thiscall; no arguments; ret; clears the record table and chains records 0x22..0x3FFF into the free list)"},
    {0x004A4B40, {0x83, 0xEC, 0x08, 0x53, 0x55},(void *)S4R_CFutureEvents_Compact, "CFutureEvents::Compact (0x4A4B40; thiscall; no arguments; ret; returns int; moves used records from the top into free slots of the list)"},
    {0x004A4A90, {0x51, 0x55, 0x8B, 0xE9, 0x56},(void *)S4R_CFutureEvents_Sweep, "CFutureEvents::Sweep (0x4A4A90; thiscall; no arguments; ret; expiry sweep of the future-events chain for the current clock slot)"},
    {0x004A3EE0, {0x83, 0xEC, 0x0C, 0x53, 0x55},(void *)S4R_CEffects_SweepCellsFromCursor, "CEffects::SweepCellsFromCursor (0x4A3EE0; thiscall; no arguments; ret; walks the grid cells from the cursor at +0x441B0 and frees expired entries)"},
    {0x0046AB40, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_CCart_RemoveIdFromList, "CCart::RemoveIdFromList (0x46AB40; thiscall; one stack argument: the id; ret 4; RemoveIdAndNotify on the list at +0x98)"},
    {0x0047A270, {0x55, 0x8B, 0x69, 0x04, 0x56}, (void *)S4R_ObjectIdList_NotifyWhere, "game::simulation::ObjectIdList::NotifyWhere (0x47A270; thiscall; two stack arguments: the value, the filter; ret 8)"},
    {0x004A2960,{0x33, 0xC0, 0x81, 0xF9, 0x00}, (void *)S4R_IntegerSqrt, "IntegerSqrt (0x4A2960; fastcall; value in ecx; result in eax; plain ret; bit-by-bit square root; remainder in ecx not kept)"},
    {0x004A2070,{0x51, 0xD9, 0x44, 0x24, 0x08}, (void *)S4R_CEffects_Entry_DirectionCode, "CEffects::Entry::DirectionCode (0x4A2070; direction code of a float vector)"},
    {0x004A27A0,{0x51, 0xA1, 0x04, 0x2A, 0xA3},(void *)S4R_CEffects_Entry_SetTarget, "CEffects::Entry::SetTarget (0x4A27A0; thiscall; three stack arguments; ret 0xC; eax result; steps the entry's position towards the target and sets its level and direction; calls DirectionCode and IntegerSqrt (both rebuilt))"},
    {0x004A3800, {0x56, 0x57, 0x8B, 0xF9, 0x33},(void *)S4R_CEffects_FillFreeHeadSpan, "CEffects::FillFreeHeadSpan (0x4A3800; thiscall; six stack arguments; ret 0x18; vtable slot 6; empty list returns arg4; else the head is filled by 0x4A22C0 and returns span + arg4)"},
    {0x004A3EA0, {0x8B, 0x54, 0x24, 0x04, 0x85}, (void *)S4R_CEffects_TakePartnerFlag,"CEffects::TakePartnerFlag (0x4A3EA0; thiscall; one stack argument; ret 4; kind 0xB entries: byte +0x18 returned and cleared)"},
    {0x004A3E20, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CEffects_RefillFromPartner, "CEffects::RefillFromPartner (0x4A3E20; thiscall; one stack argument; ret 4; kind 0xB entries refilled from their partner)"},
    {0x004A3DE0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEffects_SetPartnerPair, "CEffects::SetPartnerPair (0x4A3DE0; thiscall; three stack arguments; ret 0xC; kind 0xB entries get screenX (+0x20) and screenY (+0x24))"},
    {0x004A3D60, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CEffects_FillFromFreeHead, "CEffects::FillFromFreeHead (0x4A3D60; thiscall; three stack arguments; ret 0xC; eax result)"},
    {0x004A3C60, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEffects_RefillEntry, "CEffects::RefillEntry (0x4A3C60; thiscall; four stack arguments; ret 0x10; eax result)"},
    {0x004A3600, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEffects_UnlinkEntry, "CEffects::UnlinkEntry (0x4A3600; entry table at +0x41B0; grid at +0x20B0)"},
    {0x004A2990, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEffects_Entry_FillImageFrame, "CEffects::Entry::FillImageFrame (0x4A2990; fastcall; the entry in ecx; the output in edx; one stack argument; ret 4)"},
    {0x004A2DF0, {0x8A, 0x44, 0x24, 0x10, 0x53}, (void *)S4R_CEffects_Entry_FillFromSource, "CEffects::Entry::FillFromSource (0x4A2DF0; thiscall; four stack arguments; ret 0x10; the entry at ecx)"},
    {0x004A2DB0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CEffects_Entry_CopyFrom, "CEffects::Entry::CopyFrom (0x4A2DB0; the entry at ecx; thiscall; one argument; ret 4)"},
    {0x004A2650, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CEffects_Entry_Fill, "CEffects::Entry::Fill (0x4A2650; the entry at ecx; graphics offsets via IGfxEngine)"},
    {0x004A33A0, {0x85, 0xC9, 0x74, 0x0A, 0x8B}, (void *)S4R_CEffects_ReleaseMember, "CEffects::ReleaseMember (vtable slot 3; 0x4A33A0)"},
    {0x004A3540, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEffects_FreeEntry, "CEffects::FreeEntry (0x4A3540; free list at +0x4226)"},
    {0x004A39E0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEffects_ReleaseEntry, "CEffects::ReleaseEntry (vtable slot 9; 0x4A39E0)"},
    {0x004A38F0, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)S4R_CEffects_PlaceEntry, "CEffects::PlaceEntry (0x4A38F0; slot 8 of the CEffects vtable 0x5D6F74 by the scan)"},
    {0x0044E4A0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CHJBRole_Slot39, "CHJBRole::Slot39 (slot 39; 0x44E4A0)"},
    {0x0044E490, {0xA1, 0x6C, 0x9C, 0x62, 0x00}, (void *)S4R_CHJBRole_Slot6, "CHJBRole::Slot6 (slot 6; 0x44E490; reads the global 0x629C6C)"},
    {0x00425380, {0xA1, 0xE4, 0x91, 0x62, 0x00}, (void *)S4R_CMilitaryBuildingRole_TypeId, "CMilitaryBuildingRole::TypeId"},
    {0x00425390, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMilitaryBuildingRole_ScalarDeleting, "CMilitaryBuildingRole::ScalarDeleting"},
    {0x004253B0, {0x51, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CMilitaryBuildingRole_ReleaseBuffers, "CMilitaryBuildingRole::ReleaseBuffers", true},
    {0x00430A20, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CGatherBuildingRole_StepAndDraw, "CGatherBuildingRole::StepAndDraw (slot 5; 0x430A20)"},
    {0x00425410, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CGatherBuildingRole_ReturnZeroSlot13, "CGatherBuildingRole::ReturnZeroSlot13"},
    {0x00425420, {0x33, 0xC0, 0x66, 0x8B, 0x81}, (void *)S4R_CGatherBuildingRole_FoundIdSlot14, "CGatherBuildingRole::FoundIdSlot14"},
    {0x00425430, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CGatherBuildingRole_NoOpSlot17, "CGatherBuildingRole::NoOpSlot17"},
    {0x00425440, {0xB8, 0x06, 0x00, 0x00, 0x00}, (void *)S4R_CGatherBuildingRole_ReturnSixSlot28, "CGatherBuildingRole::ReturnSixSlot28"},
    {0x00425450, {0xA1, 0xB0, 0x8A, 0x62, 0x00}, (void *)S4R_CGatherBuildingRole_TypeId, "CGatherBuildingRole::TypeId"},
    {0x00425460, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CGatherBuildingRole_ReturnTrueSlot10, "CGatherBuildingRole::ReturnTrueSlot10"},
    {0x00425470, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CGatherBuildingRole_NoOpSlot23, "CGatherBuildingRole::NoOpSlot23"},
    {0x00425480, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGatherBuildingRole_ScalarDeleting, "CGatherBuildingRole::ScalarDeleting"},
    {0x004254A0, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CGatherBuildingRole_Destruct, "CGatherBuildingRole::Destruct", true},
    {0x004254B0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CResidenceBuildingRole_Zero13, "CResidenceBuildingRole::Zero13"},
    {0x004254C0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CResidenceBuildingRole_Zero14, "CResidenceBuildingRole::Zero14"},
    {0x004254D0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CResidenceBuildingRole_NoOp17, "CResidenceBuildingRole::NoOp17"},
    {0x004254E0, {0xB8, 0x0E, 0x00, 0x00, 0x00}, (void *)S4R_CResidenceBuildingRole_Kind, "CResidenceBuildingRole::Kind"},
    {0x004254F0, {0xA1, 0x20, 0x92, 0x62, 0x00}, (void *)S4R_CResidenceBuildingRole_TypeId, "CResidenceBuildingRole::TypeId"},
    {0x00425500, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CResidenceBuildingRole_ReturnTrue, "CResidenceBuildingRole::ReturnTrue"},
    {0x00425510, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CResidenceBuildingRole_NoOp23, "CResidenceBuildingRole::NoOp23"},
    {0x00425520, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CResidenceBuildingRole_ScalarDeleting, "CResidenceBuildingRole::ScalarDeleting"},
    {0x00425540, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CResidenceBuildingRole_Release, "CResidenceBuildingRole::Release", true},
    {0x00425550, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CSimpleBuildingRole_ReturnZeroSlot13, "CSimpleBuildingRole::ReturnZeroSlot13"},
    {0x00425560, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CSimpleBuildingRole_ReturnZeroSlot14, "CSimpleBuildingRole::ReturnZeroSlot14"},
    {0x00425570, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CSimpleBuildingRole_NoOpSlot17, "CSimpleBuildingRole::NoOpSlot17"},
    {0x00425580, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CSimpleBuildingRole_ReturnOneSlot28, "CSimpleBuildingRole::ReturnOneSlot28"},
    {0x00425590, {0xA1, 0xD8, 0x93, 0x62, 0x00}, (void *)S4R_CSimpleBuildingRole_TypeId, "CSimpleBuildingRole::TypeId"},
    {0x004255A0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CSimpleBuildingRole_ReturnTrueSlot10, "CSimpleBuildingRole::ReturnTrueSlot10"},
    {0x004255B0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CSimpleBuildingRole_ReturnTrueSlot11, "CSimpleBuildingRole::ReturnTrueSlot11"},
    {0x004255C0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CSimpleBuildingRole_NoOpSlot23, "CSimpleBuildingRole::NoOpSlot23"},
    {0x004255D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSimpleBuildingRole_ScalarDeleting, "CSimpleBuildingRole::ScalarDeleting"},
    {0x004255F0, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CSimpleBuildingRole_Destruct, "CSimpleBuildingRole::Destruct", true},
    {0x00425600, {0xB8, 0x02, 0x00, 0x00, 0x00}, (void *)S4R_CWorkUpBuildingRole_Kind, "CWorkUpBuildingRole::Kind"},
    {0x00425610, {0xA1, 0x78, 0x94, 0x62, 0x00}, (void *)S4R_CWorkUpBuildingRole_TypeId, "CWorkUpBuildingRole::TypeId"},
    {0x00425620, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWorkUpBuildingRole_ScalarDeleting, "CWorkUpBuildingRole::ScalarDeleting"},
    {0x00425640, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CFarmBuildingRole_ReturnZeroSlot13, "CFarmBuildingRole::ReturnZeroSlot13"},
    {0x00425650, {0x33, 0xC0, 0x66, 0x8B, 0x81}, (void *)S4R_CFarmBuildingRole_ObjectId, "CFarmBuildingRole::ObjectId"},
    {0x00425660, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CFarmBuildingRole_NoOpSlot17, "CFarmBuildingRole::NoOpSlot17"},
    {0x00425670, {0xB8, 0x08, 0x00, 0x00, 0x00}, (void *)S4R_CFarmBuildingRole_ReturnConstSlot28, "CFarmBuildingRole::ReturnConstSlot28"},
    {0x004302A0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CFarmBuildingRole_StepAndDraw, "CFarmBuildingRole::StepAndDraw (slot 5; 0x4302A0)"},
    {0x00430480, {0x8A, 0x44, 0x24, 0x08, 0x84}, (void *)S4R_CFarmBuildingRole_SetObjectFlag10, "CFarmBuildingRole::SetObjectFlag10 (vtable slot 18; 0x430480)"},
    {0x0042FDD0, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CFarmBuildingRole_SelectFootprint, "CFarmBuildingRole::SelectFootprint (vtable slot 7; 0x42FDD0)"},
    {0x004389F0, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CSimpleBuildingRole_SetType, "CSimpleBuildingRole::SetType (vtable slot 7; 0x4389F0)"},
    {0x00430630, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CGatherBuildingRole_SetType, "CGatherBuildingRole::SetType (vtable slot 7; 0x430630)"},
    {0x0042E720, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CDarkMushroomFarmRole_CountOwnerRecord, "CDarkMushroomFarmRole::CountOwnerRecord (vtable slot 11; 0x42E720)"},
    {0x0042FD70, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CFarmBuildingRole_Dump, "CFarmBuildingRole::Dump (vtable slot 1; 0x42FD70)"},
    {0x00425680, {0xA1, 0xAC, 0x8A, 0x62, 0x00}, (void *)S4R_CFarmBuildingRole_TypeId, "CFarmBuildingRole::TypeId"},
    {0x00425690, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CFarmBuildingRole_ReturnTrueSlot10, "CFarmBuildingRole::ReturnTrueSlot10"},
    {0x004256A0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CFarmBuildingRole_ReturnTrueSlot11, "CFarmBuildingRole::ReturnTrueSlot11"},
    {0x004256B0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CFarmBuildingRole_NoOpSlot23, "CFarmBuildingRole::NoOpSlot23"},
    {0x004256C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CFarmBuildingRole_ScalarDeleting, "CFarmBuildingRole::ScalarDeleting"},
    {0x004256E0, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CFarmBuildingRole_DestructorBody, "CFarmBuildingRole::DestructorBody", true},
    {0x004256F0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CLookoutTowerRole_ReturnZero13, "CLookoutTowerRole::ReturnZero13"},
    {0x00425700, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CLookoutTowerRole_ReturnZero14, "CLookoutTowerRole::ReturnZero14"},
    {0x00425710, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CLookoutTowerRole_NoOp17, "CLookoutTowerRole::NoOp17"},
    {0x00425720, {0xB8, 0x09, 0x00, 0x00, 0x00}, (void *)S4R_CLookoutTowerRole_Kind, "CLookoutTowerRole::Kind"},
    {0x00425730, {0xA1, 0xB4, 0x8A, 0x62, 0x00}, (void *)S4R_CLookoutTowerRole_TypeId, "CLookoutTowerRole::TypeId"},
    {0x00425740, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CLookoutTowerRole_ReturnTrue, "CLookoutTowerRole::ReturnTrue"},
    {0x00425750, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CLookoutTowerRole_ReturnTrue11, "CLookoutTowerRole::ReturnTrue11"},
    {0x00425760, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CLookoutTowerRole_NoOp23, "CLookoutTowerRole::NoOp23"},
    {0x00425770, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CLookoutTowerRole_ScalarDeleting, "CLookoutTowerRole::ScalarDeleting"},
    {0x004257A0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CSmallTempleRole_ReturnZero13, "CSmallTempleRole::ReturnZero13"},
    {0x004257B0, {0x33, 0xC0, 0x66, 0x8B, 0x81}, (void *)S4R_CSmallTempleRole_Word17C, "CSmallTempleRole::Word17C"},
    {0x004257C0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CSmallTempleRole_NoOp17, "CSmallTempleRole::NoOp17"},
    {0x004257D0, {0xB8, 0x10, 0x00, 0x00, 0x00}, (void *)S4R_CSmallTempleRole_Kind, "CSmallTempleRole::Kind"},
    {0x004257E0, {0xA1, 0xDC, 0x93, 0x62, 0x00}, (void *)S4R_CSmallTempleRole_TypeId, "CSmallTempleRole::TypeId"},
    {0x004257F0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CSmallTempleRole_ReturnTrue, "CSmallTempleRole::ReturnTrue"},
    {0x00425800, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CSmallTempleRole_ReturnTrue11, "CSmallTempleRole::ReturnTrue11"},
    {0x00425810, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CSmallTempleRole_NoOp23, "CSmallTempleRole::NoOp23"},
    {0x00425820, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSmallTempleRole_ScalarDeleting, "CSmallTempleRole::ScalarDeleting"},
    {0x00425850, {0xB8, 0x0F, 0x00, 0x00, 0x00}, (void *)S4R_CCastleRole_Kind, "CCastleRole::Kind"},
    {0x00425860, {0xA1, 0x1C, 0x8A, 0x62, 0x00}, (void *)S4R_CCastleRole_TypeId, "CCastleRole::TypeId"},
    {0x00425870, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CCastleRole_ScalarDeleting, "CCastleRole::ScalarDeleting"},
    {0x00425890, {0x51, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CCastleRole_ReleaseBuffers, "CCastleRole::ReleaseBuffers", true},
    {0x004258F0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CEyeCatcherRole_ReturnFalseSlot13, "CEyeCatcherRole::ReturnFalseSlot13"},
    {0x00425900, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CEyeCatcherRole_ReturnFalseSlot14, "CEyeCatcherRole::ReturnFalseSlot14"},
    {0x00425910, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CEyeCatcherRole_NoOpSlot17, "CEyeCatcherRole::NoOpSlot17"},
    {0x00425920, {0xB8, 0x13, 0x00, 0x00, 0x00}, (void *)S4R_CEyeCatcherRole_Kind, "CEyeCatcherRole::Kind"},
    {0x00425930, {0xA1, 0xA8, 0x8A, 0x62, 0x00}, (void *)S4R_CEyeCatcherRole_TypeId, "CEyeCatcherRole::TypeId"},
    {0x00425940, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CEyeCatcherRole_ReturnTrueSlot10, "CEyeCatcherRole::ReturnTrueSlot10"},
    {0x00425950, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CEyeCatcherRole_ReturnTrueSlot11, "CEyeCatcherRole::ReturnTrueSlot11"},
    {0x00425960, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CEyeCatcherRole_NoOpSlot23, "CEyeCatcherRole::NoOpSlot23"},
    {0x0042FAA0, {0x81, 0xEC, 0xD0, 0x02, 0x00}, (void *)S4R_CEyeCatcherRole_StepAndDraw, "CEyeCatcherRole::StepAndDraw (slot 5; 0x42FAA0)"},
    {0x0042FA60, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEyeCatcherRole_Slot6, "CEyeCatcherRole::Slot6 (vtable slot 6; 0x42FA60)"},
    {0x00425970, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CEyeCatcherRole_ScalarDeleting, "CEyeCatcherRole::ScalarDeleting"},
    {0x00425990, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CEyeCatcherRole_Destruct, "CEyeCatcherRole::Destruct", true},
    {0x004259A0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CDarkMushroomFarmRole_ReturnZeroSlot13, "CDarkMushroomFarmRole::ReturnZeroSlot13"},
    {0x004259B0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CDarkMushroomFarmRole_ReturnZeroSlot14, "CDarkMushroomFarmRole::ReturnZeroSlot14"},
    {0x004259C0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDarkMushroomFarmRole_NoOpSlot17, "CDarkMushroomFarmRole::NoOpSlot17"},
    {0x004259D0, {0xB8, 0x14, 0x00, 0x00, 0x00}, (void *)S4R_CDarkMushroomFarmRole_ReturnConstSlot28, "CDarkMushroomFarmRole::ReturnConstSlot28"},
    {0x0042DD70, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDarkMushroomFarmRole_Slot6, "CDarkMushroomFarmRole::Slot6 (virtual slot 6; 0x42DD70)"},
    {0x0042DE70, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CDarkMushroomFarmRole_Slot3, "CDarkMushroomFarmRole::Slot3 (virtual slot 3; 0x42DE70)"},
    {0x0042E120, {0x56, 0x8B, 0xF1, 0xB0, 0x03}, (void *)S4R_CDarkMushroomFarmRole_StepAndDraw, "CDarkMushroomFarmRole::StepAndDraw (slot 5; 0x42E120)"},
    {0x0042DC00, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDarkMushroomFarmRole_Dump, "CDarkMushroomFarmRole::Dump (vtable slot 1; 0x42DC00)"},
    {0x004259E0, {0xA1, 0x20, 0x8A, 0x62, 0x00}, (void *)S4R_CDarkMushroomFarmRole_TypeId, "CDarkMushroomFarmRole::TypeId"},
    {0x004259F0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CDarkMushroomFarmRole_ReturnTrueSlot10, "CDarkMushroomFarmRole::ReturnTrueSlot10"},
    {0x00425A00, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CDarkMushroomFarmRole_NoOpSlot23, "CDarkMushroomFarmRole::NoOpSlot23"},
    {0x00425A10, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDarkMushroomFarmRole_ScalarDeleting, "CDarkMushroomFarmRole::ScalarDeleting"},
    {0x00425A30, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CDarkMushroomFarmRole_DestructorBody, "CDarkMushroomFarmRole::DestructorBody", true},
    {0x0042A800, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CBuildingSiteRole_Construct, "CBuildingSiteRole::Construct"},
    {0x0042B170, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CBuildingSiteRole_Slot6, "CBuildingSiteRole::Slot6 (virtual slot 6; 0x42B170)"},
    {0x0042C8F0, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CBuildingSiteRole_SendDeliveries, "CBuildingSiteRole::SendDeliveries (virtual slot 24; 0x42C8F0)"},
    {0x0042C6D0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CBuildingSiteRole_Slot9, "CBuildingSiteRole::Slot9 (virtual slot 9; 0x42C6D0)"},
    {0x0042B0F0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CBuildingSiteRole_SetFrameTable, "CBuildingSiteRole::SetFrameTable (virtual slot 7; 0x42B0F0)"},
    {0x0042B2F0, {0x8B, 0x91, 0xAC, 0x01, 0x00}, (void *)S4R_CBuildingSiteRole_StepAndDraw, "CBuildingSiteRole::StepAndDraw (slot 5; 0x42B2F0)"},
    {0x0042A8E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CBuildingSiteRole_Init, "CBuildingSiteRole::Init"},
    {0x0042A8F0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CBuildingSiteRole_ReturnZero, "CBuildingSiteRole::ReturnZero"},
    {0x0042A900, {0xA1, 0x74, 0x89, 0x62, 0x00}, (void *)S4R_CBuildingSiteRole_TypeId, "CBuildingSiteRole::TypeId"},
    {0x0042A910, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CBuildingSiteRole_ReturnTrue, "CBuildingSiteRole::ReturnTrue"},
    {0x0042A920, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CBuildingSiteRole_NoOpSlot23, "CBuildingSiteRole::NoOpSlot23"},
    {0x0042A930, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CBuildingSiteRole_ScalarDeleting, "CBuildingSiteRole::ScalarDeleting"},
    {0x0042A950, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CBuildingSiteRole_Destruct, "CBuildingSiteRole::Destruct", true},
    {0x0042A960, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CBuildingSiteRole_ConstructFromStream, "CBuildingSiteRole::ConstructFromStream"},
    {0x0042C3A0, {0xB0, 0x01, 0xC2, 0x08, 0x00}, (void *)S4R_CBuildingSiteRole_ReturnTrueSlot19, "CBuildingSiteRole::ReturnTrueSlot19"},
    {0x0042C7C0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBuildingSiteRole_Stock, "CBuildingSiteRole::Stock"},
    {0x0042C8A0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CBuildingSiteRole_PileIdOf, "CBuildingSiteRole::PileIdOf"},
    {0x0042C8E0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CBuildingSiteRole_NoOpSlot17, "CBuildingSiteRole::NoOpSlot17"},
    {0x0042D9B0, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CCastleRole_Dump, "CCastleRole::Dump (vtable slot 1; 0x42D9B0)"},
    {0x0042D9C0, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CCastleRole_SetEntry, "CCastleRole::SetEntry"},
    {0x0042DA00, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CCastleRole_Slot6, "CCastleRole::Slot6"},
    {0x0042DA80, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CCastleRole_Slot27, "CCastleRole::Slot27"},
    {0x0042DDE0, {0x8B, 0x44, 0x24, 0x08, 0x66}, (void *)S4R_CDarkMushroomFarmRole_SetTarget, "CDarkMushroomFarmRole::SetTarget"},
    {0x0042E190, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CDarkMushroomFarmRole_NoOpSlot22, "CDarkMushroomFarmRole::NoOpSlot22"},
    {0x0042E8B0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CDarkTempleRole_ReturnFalseSlot13, "CDarkTempleRole::ReturnFalseSlot13"},
    {0x0042E8C0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CDarkTempleRole_ReturnFalseSlot14, "CDarkTempleRole::ReturnFalseSlot14"},
    {0x0042E8D0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CDarkTempleRole_NoOpSlot17, "CDarkTempleRole::NoOpSlot17"},
    {0x0042E8E0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CDarkTempleRole_NoOpSlot22, "CDarkTempleRole::NoOpSlot22"},
    {0x0042E8F0, {0xB8, 0x12, 0x00, 0x00, 0x00}, (void *)S4R_CDarkTempleRole_Kind, "CDarkTempleRole::Kind"},
    {0x0042E900, {0xA1, 0xA4, 0x8A, 0x62, 0x00}, (void *)S4R_CDarkTempleRole_TypeId, "CDarkTempleRole::TypeId"},
    {0x0042E910, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CDarkTempleRole_ReturnTrueSlot10, "CDarkTempleRole::ReturnTrueSlot10"},
    {0x0042E920, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CDarkTempleRole_ReturnTrueSlot11, "CDarkTempleRole::ReturnTrueSlot11"},
    {0x0042E930, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CDarkTempleRole_NoOpSlot23, "CDarkTempleRole::NoOpSlot23"},
    {0x0042E940, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDarkTempleRole_ScalarDeleting, "CDarkTempleRole::ScalarDeleting"},
    {0x0042E960, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CDarkTempleRole_Destruct, "CDarkTempleRole::Destruct", true},
    {0x0042EC30, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CDarkTempleRole_SetTypeEntry, "CDarkTempleRole::SetTypeEntry"},
    {0x0042FA20, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CEyeCatcherRole_SetTypeEntry, "CEyeCatcherRole::SetTypeEntry"},
    {0x0042FA90, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CEyeCatcherRole_NoOpSlot3, "CEyeCatcherRole::NoOpSlot3"},
    {0x004305D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CGatherBuildingRole_Dump, "CGatherBuildingRole::Dump"},
    {0x00430790, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CGatherBuildingRole_Start, "CGatherBuildingRole::Start"},
    {0x00430A90, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CGatherBuildingRole_ReturnTrueSlot11, "CGatherBuildingRole::ReturnTrueSlot11"},
    {0x00430D30, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CLookoutTowerRole_Dump, "CLookoutTowerRole::Dump"},
    {0x0042F9F0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEyeCatcherRole_Dump, "CEyeCatcherRole::Dump (vtable slot 1; 0x42F9F0)"},
    {0x00430D90, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CLookoutTowerRole_SetEntry, "CLookoutTowerRole::SetEntry"},
    {0x00430DD0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CLookoutTowerRole_Start, "CLookoutTowerRole::Start"},
    {0x00430E10, {0xC6, 0x41, 0x1D, 0x01, 0xC6}, (void *)S4R_CLookoutTowerRole_StartTask, "CLookoutTowerRole::StartTask"},
    {0x00430E30, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CLookoutTowerRole_RunState, "CLookoutTowerRole::RunState"},
    {0x00430F30, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CLookoutTowerRole_StepAndDraw, "CLookoutTowerRole::StepAndDraw (slot 5; 0x430F30)"},
    {0x004314A0, {0xA1, 0xB8, 0x8A, 0x62, 0x00}, (void *)S4R_CManakopterHallRole_TypeId, "CManakopterHallRole::TypeId"},
    {0x004314B0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CManakopterHallRole_ReturnZero13, "CManakopterHallRole::ReturnZero13"},
    {0x004314C0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CManakopterHallRole_ReturnZero14, "CManakopterHallRole::ReturnZero14"},
    {0x004314D0, {0xB8, 0x15, 0x00, 0x00, 0x00}, (void *)S4R_CManakopterHallRole_Kind, "CManakopterHallRole::Kind"},
    {0x004314E0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CManakopterHallRole_ReturnTrue, "CManakopterHallRole::ReturnTrue"},
    {0x004314F0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CManakopterHallRole_ReturnTrue11, "CManakopterHallRole::ReturnTrue11"},
    {0x00431500, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CManakopterHallRole_NoOp23, "CManakopterHallRole::NoOp23"},
    {0x004317E0, {0x32, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_CManakopterHallRole_ReturnFalse19, "CManakopterHallRole::ReturnFalse19 (slot 19; 0x4317E0; returns false)"},
    {0x00431510, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CManakopterHallRole_ScalarDeleting, "CManakopterHallRole::ScalarDeleting"},
    {0x00431620, {0xC7, 0x01, 0x44, 0x42, 0x5C}, (void *)S4R_CManakopterHallRole_DestroyBody, "CManakopterHallRole::DestroyBody", true},
    {0x00431740, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CManakopterHallRole_SetTableEntry, "CManakopterHallRole::SetTableEntry"},
    {0x00431780, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CManakopterHallRole_Setup, "CManakopterHallRole::Setup (vtable slot 6; 0x431780)"},
    {0x00431AA0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CManakopterHallRole_OnGoodTeleported, "CManakopterHallRole::OnGoodTeleported (vtable slot 17; 0x431AA0)"},
    {0x00448DD0, {0x8B, 0x41, 0x34, 0xC3, 0x90}, (void *)S4R_CDonkeyRole_ReturnField34, "CDonkeyRole::ReturnField34 (0x448DD0)"},
    {0x00448EB0, {0x8B, 0x41, 0x38, 0xC3, 0x90}, (void *)S4R_CDonkeyRole_ReturnField38, "CDonkeyRole::ReturnField38 (0x448EB0)"},
    {0x00432230, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CMilitaryBuildingRole_SetEntry, "CMilitaryBuildingRole::SetEntry"},
    {0x00434AF0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CMineRole_ReturnZero, "CMineRole::ReturnZero"},
    {0x00434B00, {0xB8, 0x07, 0x00, 0x00, 0x00}, (void *)S4R_CMineRole_Kind, "CMineRole::Kind"},
    {0x00434B10, {0xA1, 0x18, 0x92, 0x62, 0x00}, (void *)S4R_CMineRole_TypeId, "CMineRole::TypeId"},
    {0x00434B20, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CMineRole_ReturnTrue, "CMineRole::ReturnTrue"},
    {0x00434B30, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMineRole_ScalarDeleting, "CMineRole::ScalarDeleting"},
    {0x00434F80, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CMineRole_SetTableEntry, "CMineRole::SetTableEntry"},
    {0x00435530, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CMineRole_ReturnTrue11, "CMineRole::ReturnTrue11"},
    {0x00435540, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CMineRole_EnsureOwnerTask, "CMineRole::EnsureOwnerTask"},
    {0x00436B90, {0x81, 0xEC, 0xD4, 0x02, 0x00}, (void *)S4R_CProductionBuildingRole_StepAndDraw, "CProductionBuildingRole::StepAndDraw (slot 5; 0x436B90)"},
    {0x00436160, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CProductionBuildingRole_Dump, "CProductionBuildingRole::Dump"},
    {0x00436330, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CProductionBuildingRole_SetType, "CProductionBuildingRole::SetType"},
    {0x00436680, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CProductionBuildingRole_NoOpSlot17, "CProductionBuildingRole::NoOpSlot17"},
    {0x00436D10, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CProductionBuildingRole_FindInEitherList, "CProductionBuildingRole::FindInEitherList"},
    {0x00436DC0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CProductionBuildingRole_FindInSecondList, "CProductionBuildingRole::FindInSecondList"},
    {0x00437310, {0x53, 0x8A, 0x5C, 0x24, 0x0C}, (void *)S4R_CProductionBuildingRole_SetListMarks, "CProductionBuildingRole::SetListMarks"},
    {0x00437630, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CResidenceBuildingRole_SetEntry, "CResidenceBuildingRole::SetEntry"},
    {0x00437930, {0x8B, 0x81, 0x78, 0x01, 0x00}, (void *)S4R_CResidenceBuildingRole_SubtractLimitFromStatistic, "CResidenceBuildingRole::SubtractLimitFromStatistic (slot 11)"},
    {0x00437540, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CResidenceBuildingRole_Start, "CResidenceBuildingRole::Start (slot 6)"},
    {0x00437690, {0x51, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CResidenceBuildingRole_RunState, "CResidenceBuildingRole::RunState (slot 3)"},
    {0x004378F0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CResidenceBuildingRole_StepAndDraw, "CResidenceBuildingRole::StepAndDraw (slot 5; 0x4378F0)"},
    {0x004390B0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CSimpleBuildingRole_StepAndDraw, "CSimpleBuildingRole::StepAndDraw (slot 5; 0x4390B0)"},
    {0x00438A70, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CSimpleBuildingRole_Slot6, "CSimpleBuildingRole::Slot6 (vtable slot 6; 0x438A70)"},
    {0x00438990, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSimpleBuildingRole_Dump, "CSimpleBuildingRole::Dump"},
    {0x004394D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSmallTempleRole_Dump, "CSmallTempleRole::Dump"},
    {0x00439550, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CSmallTempleRole_SetEntry, "CSmallTempleRole::SetEntry"},
    {0x00439C40, {0x8A, 0x44, 0x24, 0x08, 0x84}, (void *)S4R_CSmallTempleRole_SetFlag10, "CSmallTempleRole::SetFlag10"},
    {0x00439D90, {0xA1, 0xE0, 0x93, 0x62, 0x00}, (void *)S4R_CStorageBuildingRole_TypeId, "CStorageBuildingRole::TypeId"},
    {0x00439DA0, {0xB8, 0x0C, 0x00, 0x00, 0x00}, (void *)S4R_CStorageBuildingRole_KindSlot28, "CStorageBuildingRole::KindSlot28"},
    {0x00439DB0, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CStorageBuildingRole_ReturnZeroSlot13, "CStorageBuildingRole::ReturnZeroSlot13"},
    {0x00439DC0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CStorageBuildingRole_ReturnTrueSlot10, "CStorageBuildingRole::ReturnTrueSlot10"},
    {0x00439DD0, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CStorageBuildingRole_NoOpSlot23, "CStorageBuildingRole::NoOpSlot23"},
    {0x00439DE0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CStorageBuildingRole_ScalarDeleting, "CStorageBuildingRole::ScalarDeleting"},
    {0x00439E00, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CStorageBuildingRole_DestructorBody, "CStorageBuildingRole::DestructorBody", true},
    {0x0043A3D0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CStorageBuildingRole_StartObjectTask, "CStorageBuildingRole::StartObjectTask"},
    {0x00439E40, {0x53, 0x8B, 0xD9, 0x66, 0x8B}, (void *)S4R_CStorageBuildingRole_Slot11, "CStorageBuildingRole::Slot11 (vtable slot 11; 0x439E40)"},
    {0x0043A400, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CStorageBuildingRole_StepAndDraw, "CStorageBuildingRole::StepAndDraw (slot 5; 0x43A400)"},
    {0x0043A2C0, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CStorageBuildingRole_SelectFootprint, "CStorageBuildingRole::SelectFootprint (vtable slot 7; 0x43A2C0)"},
    {0x0043A790, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CStorageBuildingRole_NoOpSlot17, "CStorageBuildingRole::NoOpSlot17"},
    {0x0043B390, {0x33, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CTradingBuildingRole_ReturnZeroSlot13, "CTradingBuildingRole::ReturnZeroSlot13"},
    {0x0043B3A0, {0xB8, 0x0D, 0x00, 0x00, 0x00}, (void *)S4R_CTradingBuildingRole_KindSlot28, "CTradingBuildingRole::KindSlot28"},
    {0x0043B3B0, {0xA1, 0xE4, 0x93, 0x62, 0x00}, (void *)S4R_CTradingBuildingRole_TypeId, "CTradingBuildingRole::TypeId"},
    {0x0043B3C0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CTradingBuildingRole_ReturnTrueSlot10, "CTradingBuildingRole::ReturnTrueSlot10"},
    {0x0043C610, {0x66, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CTradingBuildingRole_SetTarget, "CTradingBuildingRole::SetTarget"},
    {0x00442940, {0xB8, 0x05, 0x00, 0x00, 0x00}, (void *)S4R_CWorkshopBuildingRole_KindSlot28, "CWorkshopBuildingRole::KindSlot28"},
    {0x00442950, {0xA1, 0x74, 0x94, 0x62, 0x00}, (void *)S4R_CWorkshopBuildingRole_TypeId, "CWorkshopBuildingRole::TypeId"},
    {0x00442960, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CWorkshopBuildingRole_ReturnTrueSlot10, "CWorkshopBuildingRole::ReturnTrueSlot10"},
    {0x00442970, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CWorkshopBuildingRole_NoOpSlot23, "CWorkshopBuildingRole::NoOpSlot23"},
    {0x00442980, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CWorkshopBuildingRole_ScalarDeleting, "CWorkshopBuildingRole::ScalarDeleting"},
    {0x004429A0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CWorkshopBuildingRole_DestructorBody, "CWorkshopBuildingRole::DestructorBody", true},
    {0x00443770, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWorkshopBuildingRole_FindIdWhereValue, "CWorkshopBuildingRole::FindIdWhereValue (vtable slot 14; 0x443770)"},
    {0x00443950, {0x56, 0x8B, 0xF1, 0x66, 0x8B}, (void *)S4R_CWorkshopBuildingRole_Slot11, "CWorkshopBuildingRole::Slot11 (vtable slot 11; 0x443950)"},
    {0x004438F0, {0x53, 0x8A, 0x5C, 0x24, 0x0C}, (void *)S4R_CWorkshopBuildingRole_SetIdsFlag10, "CWorkshopBuildingRole::SetIdsFlag10 (vtable slot 18; 0x4438F0)"},
    {0x0042DD10, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CDarkMushroomFarmRole_SetFrameTable, "CDarkMushroomFarmRole::SetFrameTable (vtable slot 7; 0x42DD10)"},
    {0x0041DB00, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBarrackRole_FindIdWhereValue, "CBarrackRole::FindIdWhereValue (vtable slot 13; 0x41DB00)"},
    {0x0041DFD0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBarrackRole_FindIdWhereValue, "CBarrackRole::FindIdWhereValue (vtable slot 14; 0x41DFD0)"},
    {0x0042C3B0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CBuildingSiteRole_DecrementCountersOf, "CBuildingSiteRole::DecrementCountersOf (helper; 0x42C3B0)"},
    {0x0042AC60, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CBuildingSiteRole_OwnerCellRecordWord, "CBuildingSiteRole::OwnerCellRecordWord (helper; 0x42AC60)"},
    {0x00442CB0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CWorkshopBuildingRole_SetTableEntry, "CWorkshopBuildingRole::SetTableEntry (vtable slot 7; 0x442CB0)"},
    {0x00443890, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWorkshopBuildingRole_FindIdWhereValue, "CWorkshopBuildingRole::FindIdWhereValue (vtable slot 13; 0x443890)"},
    {0x004437D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWorkshopBuildingRole_HasIdWhereValue, "CWorkshopBuildingRole::HasIdWhereValue (vtable slot 15; 0x4437D0)"},
    {0x00443820, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CWorkshopBuildingRole_FindIdWhereValueAndByteSum, "CWorkshopBuildingRole::FindIdWhereValueAndByteSum (vtable slot 16; 0x443820)"},
    {0x00443100, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CWorkshopBuildingRole_NoOpSlot17, "CWorkshopBuildingRole::NoOpSlot17"},
    {0x00444030, {0x8B, 0x54, 0x24, 0x04, 0x85}, (void *)S4R_CWorkUpBuildingRole_SetTableEntry, "CWorkUpBuildingRole::SetTableEntry"},
    {0x00444500, {0x81, 0xEC, 0xD0, 0x02, 0x00}, (void *)S4R_CWorkUpBuildingRole_StepAndDraw, "CWorkUpBuildingRole::StepAndDraw (slot 5; 0x444500)"},
    {0x00444340, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CWorkUpBuildingRole_NoOp, "CWorkUpBuildingRole::NoOp"},
    {0x004446A0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWorkUpBuildingRole_FindIdWithValue14, "CWorkUpBuildingRole::FindIdWithValue14"},
    {0x00444730, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWorkUpBuildingRole_FindIdWithValue13, "CWorkUpBuildingRole::FindIdWithValue13"},
    {0x00444970, {0x53, 0x8A, 0x5C, 0x24, 0x0C}, (void *)S4R_CWorkUpBuildingRole_SetFlag10ForAll, "CWorkUpBuildingRole::SetFlag10ForAll"},
    {0x004449D0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CWorkUpBuildingRole_ReturnTrue11, "CWorkUpBuildingRole::ReturnTrue11"},
    /* remaining AI agents, group "remaining-ai-economy" (CAIAgentGardeners): the deleting destructor, the body and the stub tick */
    {0x00512C00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentGardeners_DeletingDtor, "agents::CAIAgentGardeners deleting destructor"},
    {0x00512C20, {0xE9, 0xCB, 0x04, 0xFF, 0xFF}, (void *)S4R_CAIAgentGardeners_DtorBody, "agents::CAIAgentGardeners destructor body"},
    {0x00505800, {0x33, 0xC0, 0xC2, 0x08, 0x00}, (void *)S4R_CAIAgentGardeners_Tick, "agents::CAIAgentGardeners::Tick (slot 1)"},
    /* CAIAgentMovingHome: the deleting destructor and the body (the tick 0x506580 is still original) */
    {0x00512BD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentMovingHome_DeletingDtor, "agents::CAIAgentMovingHome deleting destructor"},
    {0x00512BF0, {0xE9, 0xFB, 0x04, 0xFF, 0xFF}, (void *)S4R_CAIAgentMovingHome_DtorBody, "agents::CAIAgentMovingHome destructor body"},
    {0x00506580, {0x83, 0xEC, 0x08, 0x8B, 0x41}, (void *)S4R_CAIAgentMovingHome_Tick, "agents::CAIAgentMovingHome::Tick (slot 1)"},
    /* CAIAgentRecruitment: the deleting destructor, the body and the tick (0x5066F0) */
    {0x005066C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentRecruitment_DeletingDtor, "agents::CAIAgentRecruitment deleting destructor"},
    {0x005066E0, {0xE9, 0x0B, 0xCA, 0xFF, 0xFF}, (void *)S4R_CAIAgentRecruitment_DtorBody, "agents::CAIAgentRecruitment destructor body"},
    {0x005066F0, {0x83, 0xEC, 0x0C, 0x8B, 0x41}, (void *)S4R_CAIAgentRecruitment_Tick, "agents::CAIAgentRecruitment::Tick (slot 1)"},
    /* CAIAgentGeologists: the tick, the record fill 0x5055D0 and the cell step 0x505620 (its helpers 0x514910 and 0x514870 are the CAITaskForce members; 0x5085F0 is game::ai::PostPlaceEvent) */
    {0x00505810, {0x83, 0xEC, 0x2C, 0x8B, 0x41}, (void *)S4R_CAIAgentGeologists_Tick, "agents::CAIAgentGeologists::Tick (slot 1)"},
    {0x005055D0, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_CAIAgentGeologists_FillRecord, "agents::CAIAgentGeologists::FillRecord (0x5055D0)"},
    {0x00505620, {0x83, 0xEC, 0x0C, 0x8B, 0x41}, (void *)S4R_CAIAgentGeologists_NextCell, "agents::CAIAgentGeologists::NextCell (0x505620)"},
    /* CAIAgentPioneers: the deleting destructor, the body and the tick (its helpers 0x514910, 0x514870, 0x434140, 0x506010 stay original; 0x5085F0 is game::ai::PostPlaceEvent) */
    {0x00505F40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIAgentPioneers_DeletingDtor, "agents::CAIAgentPioneers deleting destructor"},
    {0x00505F60, {0xE9, 0x8B, 0xD1, 0xFF, 0xFF}, (void *)S4R_CAIAgentPioneers_DtorBody, "agents::CAIAgentPioneers destructor body"},
    {0x005061A0, {0x83, 0xEC, 0x28, 0x53, 0x55}, (void *)S4R_CAIAgentPioneers_Tick, "agents::CAIAgentPioneers::Tick (slot 1)"},
    /* CAIWatchTowers: the eight virtual slots (the helpers 0x517FF0, 0x517FD0, 0x518110, 0x518120, 0x518150, 0x5180C0 and 0x518000 stay original) */
    {0x00518180, {0x56, 0x8B, 0xF1, 0x8D, 0x4E}, (void *)S4R_CAIWatchTowers_Init, "entities::CAIWatchTowers::Init (slot 0)"},
    {0x005181B0, {0x8A, 0x41, 0x04, 0x84, 0xC0}, (void *)S4R_CAIWatchTowers_ClearFlag, "entities::CAIWatchTowers::ClearFlag (slot 1)"},
    {0x005182C0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CAIWatchTowers_SetCallbackSuppressed, "entities::CAIWatchTowers::SetCallbackSuppressed (slot 2)"},
    {0x005182F0, {0xC7, 0x81, 0x30, 0x03, 0x00}, (void *)S4R_CAIWatchTowers_ResetCallback, "entities::CAIWatchTowers::ResetCallback (slot 3)"},
    {0x005181C0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CAIWatchTowers_Allocate, "entities::CAIWatchTowers::Allocate (slot 4)"},
    {0x005181F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAIWatchTowers_Remove, "entities::CAIWatchTowers::Remove (slot 5)"},
    {0x00518220, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAIWatchTowers_Tick, "entities::CAIWatchTowers::Tick (slot 6)"},
    {0x00518280, {0x53, 0x8B, 0xD9, 0x57, 0xBF}, (void *)S4R_CAIWatchTowers_UpdateEntries, "entities::CAIWatchTowers::UpdateEntries (slot 7)"},
    /* CConfigVar (vtable 0x5C5A40): the defaults of every configuration variable, slots 0, 1, 3 to 8, and the base destructor body
     * 0x50ED20; slot 2 (0x431180, empty std::string) and the CAIConfigInt constructor 0x431150 stay original */
    {0x00431310, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CConfigVar_ReturnZeroSlot0, "config::CConfigVar::ReturnZero (slot 0)"},
    {0x00431320, {0xD9, 0x05, 0x68, 0x51, 0x5C}, (void *)S4R_CConfigVar_ReturnZeroFloatSlot1, "config::CConfigVar::ReturnZeroFloat (slot 1)"},
    {0x00431260, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CConfigVar_ReturnZeroSlot3, "config::CConfigVar::ReturnZero (slot 3)"},
    {0x00431250, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CConfigVar_ReturnZeroSlot4, "config::CConfigVar::ReturnZero (slot 4)"},
    {0x00431280, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CConfigVar_NoOpSlot5, "config::CConfigVar::NoOp (slot 5)"},
    {0x00431270, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CConfigVar_NoOpSlot6, "config::CConfigVar::NoOp (slot 6)"},
    {0x00431340, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CConfigVar_NoOpSlot7, "config::CConfigVar::NoOp (slot 7)"},
    {0x00431330, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CConfigVar_NoOpSlot8, "config::CConfigVar::NoOp (slot 8)"},
    {0x00431350, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CConfigVar_DeletingDestructor, "config::CConfigVar deleting destructor (slot 9)"},
    {0x0050ED20, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_DtorBody, "config::CConfigVar destructor body"},
    {0x00431300, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x431300)"},
    {0x0048B430, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x48B430)"},
    {0x004B30C0, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x4B30C0)"},
    {0x004F0970, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x4F0970)"},
    {0x005996C0, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x5996C0)"},
    {0x005996F0, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x5996F0)"},
    {0x00599770, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x599770)"},
    {0x005997E0, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x5997E0)"},
    {0x00599C90, {0xC7, 0x01, 0x40, 0x5A, 0x5C}, (void *)S4R_CConfigVar_SetVtableOnly, "config::CConfigVar::SetVtableOnly (0x599C90)"},
    {0x00444B60, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x444B60; CBuilderRole base part)"},
    {0x00447620, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x447620; CDiggerRole base part)"},
    {0x00448100, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x448100; CDonkeyRole base part)"},
    {0x004BD2E0, {0xC7, 0x01, 0x6C, 0x81, 0x5D}, (void *)S4R_CGameState_SetVtableOnly, "CGameState::SetVtableOnly (0x4BD2E0; base-part store)"},
    {0x00573960, {0xC7, 0x01, 0x6C, 0x81, 0x5D}, (void *)S4R_CGameState_SetVtableOnly, "CGameState::SetVtableOnly (0x573960; base-part store)"},
    /* CAIConfigInt (vtable 0x5C5A14): slots 0, 1, 7, 8, 9 rebuilt (slots 3 to 6 are the CConfigVar defaults above); the constructor
     * 0x431150 and slot 2 (0x431180) stay original */
    {0x00431290, {0x8B, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CAIConfigInt_GetValue, "config::CAIConfigInt::GetValue (slot 0)"},
    {0x004312A0, {0xDB, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CAIConfigInt_GetFloat, "config::CAIConfigInt::GetFloat (slot 1)"},
    {0x004312C0, {0xD9, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIConfigInt_SetFromFloat, "config::CAIConfigInt::SetFromFloat (slot 7)"},
    {0x004312B0, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_CAIConfigInt_SetValue, "config::CAIConfigInt::SetValue (slot 8)"},
    {0x004312E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIConfigInt_DeletingDestructor, "config::CAIConfigInt deleting destructor (slot 9)"},
    /* CAIConfigIntEx (vtable 0x5F6F4C): the value address (slots 3 and 4) and the deleting destructor (slot 9); the other slots are the
     * CConfigVar defaults above, slot 2 (0x431180) stays original */
    {0x005100A0, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CAIConfigIntEx_ValueAddress, "config::CAIConfigIntEx::ValueAddress (slot 3)"},
    {0x00510090, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_CAIConfigIntEx_ValueAddress, "config::CAIConfigIntEx::ValueAddress (slot 4)"},
    {0x0050ED00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIConfigIntEx_DeletingDestructor, "config::CAIConfigIntEx deleting destructor (slot 9)"},
    /* CAIEcoSectorAIEx: the deleting destructor (slot 0) and Execute (slot 1); the body 0x507BA0 and the check 0x509790 stay original */
    {0x00507DA0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIEcoSectorAIEx_DeletingDtor, "sectors::CAIEcoSectorAIEx deleting destructor (slot 0)"},
    {0x00507C60, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIEcoSectorAIEx_Execute, "sectors::CAIEcoSectorAIEx::Execute (slot 1)"},
    /* CAIScripting (vtable 0x5F6F78): slot 0 (the Lua library "AI"), the no-op slots 1 and 2 and the checksum slot 3 */
    {0x0050FEC0, {0x56, 0x57, 0xE8, 0x79, 0xFF}, (void *)S4R_CAIScripting_Slot0, "game::ai::CAIScripting (slot 0)"},
    {0x0050FFD0, {0x6A, 0xFF, 0x68, 0x98, 0xA7}, (void *)S4R_CAIScripting_Slot3, "game::ai::CAIScripting (slot 3)"},
    {0x0050FFB0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAIScripting_Slot1, "game::ai::CAIScripting (slot 1)"},
    {0x0050FFC0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CAIScripting_Slot2, "game::ai::CAIScripting (slot 2)"},
    /* CEcoManager (vtable 0x5F5264): the slots that do not use the object: 0, 31 to 35 and 73 to 75; the others stay original */
    {0x004F7790, {0xB8, 0x02, 0x00, 0x00, 0x00}, (void *)S4R_CEcoManager_Slot0, "game::ecosector::CEcoManager (slot 0)"},
    {0x004F75D0, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CEcoManager_DeletingDtor, "game::ecosector::CEcoManager deleting destructor (slot 1)"},
    {0x004F76C0, {0x6A, 0xFF, 0x68, 0xB6, 0x9F}, (void *)S4R_CEcoManager_DtorBody, "game::ecosector::CEcoManager destructor body (0x4F76C0)"},
    {0x00444C30, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x444C30; base part, site 10)"},
    {0x00445180, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x445180; base part, site 4)"},
    {0x00449A50, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x449A50; base part, site 5)"},
    {0x00449C90, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x449C90; base part, site 6)"},
    {0x0044A1C0, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x44A1C0; base part, site 7)"},
    {0x0044ED70, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x44ED70; base part, site 8)"},
    {0x0044F930, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x44F930; base part, site 9)"},
    {0x004505B0, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x4505B0; base part, site 10)"},
    {0x0045A2E0, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x45A2E0; base part, site 11)"},
    {0x0045E8A0, {0xC7, 0x01, 0xA8, 0x67, 0x5C}, (void *)S4R_ISettlerRole_SetVtableOnly, "ISettlerRole::SetVtableOnly (0x45E8A0; base part, site 12)"},
    {0x004B9630, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_AddToRecordA04, "CStatistic::AddToRecordA04 (0x4B9630; dummy name for the +0xA04 field)"},
    {0x0058A8B0, {0xC7, 0x01, 0xD4, 0x4C, 0x60}, (void *)S4R_CUnnamedVptrA_SetVtableOnly, "game::unnamed::CUnnamedVptrA::SetVtableOnly (0x58A8B0; dummy name)"},
    {0x00594070, {0xC7, 0x01, 0xDC, 0x4C, 0x60}, (void *)S4R_CUnnamedVptrB_SetVtableOnly, "game::unnamed::CUnnamedVptrB::SetVtableOnly (0x594070; dummy name)"},
    {0x00594060, {0x8B, 0xC1, 0xC7, 0x00, 0xDC}, (void *)S4R_CUnnamedVptrB_SetVtableOnlyReturnThis, "game::unnamed::CUnnamedVptrB::SetVtableOnlyReturnThis (0x594060; dummy name)"},
    {0x00404200, {0x8B, 0xC1, 0xC7, 0x00, 0x88}, (void *)S4R_CS4InvalidMapException_SetVtableOnlyReturnThis, "CS4InvalidMapException::SetVtableOnlyReturnThis (0x404200)"},
    {0x004B1180, {0xC7, 0x01, 0xE8, 0x76, 0x5D}, (void *)S4R_CInternationalTrader_SetVtableOnly, "game::trade::CInternationalTrader::SetVtableOnly (0x4B1180)"},
    {0x00599CA0, {0xC7, 0x01, 0xAC, 0x4E, 0x60}, (void *)S4R_CConfigManager_SetVtableOnly, "config::CConfigManager::SetVtableOnly (0x599CA0; base-part store of 0x604EAC)"},
    {0x004F75A0, {0xC7, 0x01, 0xBC, 0x53, 0x5F}, (void *)S4R_CEcoManager_SetVtableOnly, "game::ecosector::CEcoManager::SetVtableOnly (0x4F75A0; IAIEcoManager base part)"},
    {0x00487B40, {0xC7, 0x01, 0x34, 0x66, 0x5D}, (void *)S4R_IScriptFile_SetVtableOnly, "game::script::IScriptFile::SetVtableOnly (0x487B40)"},
    {0x00403AD0, {0xC7, 0x01, 0x48, 0x1B, 0x5C}, (void *)S4R_CFile_SetVtableOnly, "io::CFile::SetVtableOnly (0x403AD0; IFile base part)"},
    {0x004F7B30, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CEcoManager_ClearPlayer, "game::ecosector::CEcoManager (slot 4)"},
    {0x004F7860, {0x6A, 0xFF, 0x68, 0xD0, 0x9F}, (void *)S4R_CEcoManager_Slot2, "game::ecosector::CEcoManager (slot 2)"},
    {0x004F77B0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CEcoManager_Slot3, "game::ecosector::CEcoManager (slot 3)"},
    {0x004F7C80, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot5, "game::ecosector::CEcoManager (slot 5)"},
    {0x004F7CB0, {0x8B, 0x44, 0x24, 0x0C, 0x83}, (void *)S4R_CEcoManager_Slot8, "game::ecosector::CEcoManager (slot 8)"},
    {0x004FBCE0, {0x8B, 0x41, 0x04, 0x33, 0xD2}, (void *)S4R_CEcoManager_Slot78, "game::ecosector::CEcoManager (slot 78)"},
    {0x004F8720, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_CEcoManager_Slot11, "game::ecosector::CEcoManager (slot 11)"},
    {0x004F87E0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot13, "game::ecosector::CEcoManager (slot 13)"},
    {0x004F87A0, {0x8B, 0x0D, 0xA8, 0x29, 0x68}, (void *)S4R_CEcoManager_Slot12, "game::ecosector::CEcoManager (slot 12)"},
    {0x004F77A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot33, "game::ecosector::CEcoManager (slot 33)"},
    {0x004F9140, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot34, "game::ecosector::CEcoManager (slot 34)"},
    {0x004F9100, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot31, "game::ecosector::CEcoManager (slot 31)"},
    {0x004F9160, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot35, "game::ecosector::CEcoManager (slot 35)"},
    {0x004FA350, {0x6A, 0xFF, 0x68, 0xDB, 0xA0}, (void *)S4R_CEcoManager_Slot62, "game::ecosector::CEcoManager (slot 62)"},
    {0x004FA9A0, {0x6A, 0xFF, 0x68, 0x19, 0xA1}, (void *)S4R_CEcoManager_Slot67, "game::ecosector::CEcoManager (slot 67)"},
    {0x004FAAB0, {0x6A, 0xFF, 0x68, 0x39, 0xA1}, (void *)S4R_CEcoManager_Slot68, "game::ecosector::CEcoManager (slot 68)"},
    {0x004FA650, {0x6A, 0xFF, 0x68, 0xFB, 0xA0}, (void *)S4R_CEcoManager_Slot64, "game::ecosector::CEcoManager (slot 64)"},
    {0x004F85F0, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CEcoManager_Slot9, "game::ecosector::CEcoManager (slot 9)"},
    {0x004F8CF0, {0x6A, 0xFF, 0x68, 0x79, 0xA0}, (void *)S4R_CEcoManager_Slot29, "game::ecosector::CEcoManager (slot 29)"},
    {0x004F89F0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot18, "game::ecosector::CEcoManager (slot 18)"},
    {0x004F89D0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot20, "game::ecosector::CEcoManager (slot 20)"},
    {0x004F89A0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot19, "game::ecosector::CEcoManager (slot 19)"},
    {0x004F9330, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot41, "game::ecosector::CEcoManager (slot 41)"},
    {0x004F9390, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot42, "game::ecosector::CEcoManager (slot 42)"},
    {0x4FA030, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot53, "game::ecosector::CEcoManager (slot 53)"},
    {0x4FA070, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot54, "game::ecosector::CEcoManager (slot 54)"},
    {0x4FA0B0, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot55, "game::ecosector::CEcoManager (slot 55)"},
    {0x4FA0F0, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot56, "game::ecosector::CEcoManager (slot 56)"},
    {0x4FA130, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot57, "game::ecosector::CEcoManager (slot 57)"},
    {0x4FA170, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot58, "game::ecosector::CEcoManager (slot 58)"},
    {0x004FA300, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot61, "game::ecosector::CEcoManager (slot 61)"},
    {0x004F91C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot37, "game::ecosector::CEcoManager (slot 37)"},
    {0x004F91E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot38, "game::ecosector::CEcoManager (slot 38)"},
    {0x004F91A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot36, "game::ecosector::CEcoManager (slot 36)"},
    {0x004F8AA0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot24, "game::ecosector::CEcoManager (slot 24)"},
    {0x004FBC70, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEcoManager_Slot76, "game::ecosector::CEcoManager (slot 76)"},
    {0x004FACA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEcoManager_Slot70, "game::ecosector::CEcoManager (slot 70)"},
    {0x004FABC0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEcoManager_Slot69, "game::ecosector::CEcoManager (slot 69)"},
    {0x004F9670, {0x6A, 0xFF, 0x68, 0x9B, 0xA0}, (void *)S4R_CEcoManager_Slot45, "game::ecosector::CEcoManager (slot 45)"},
    {0x004F9B10, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)S4R_CEcoManager_Slot48, "game::ecosector::CEcoManager (slot 48)"},
    {0x004FA4B0, {0x83, 0xEC, 0x18, 0x53, 0x8B}, (void *)S4R_CEcoManager_Slot63, "game::ecosector::CEcoManager (slot 63)"},
    {0x004F97F0, {0x6A, 0xFF, 0x68, 0xBB, 0xA0}, (void *)S4R_CEcoManager_Slot46, "game::ecosector::CEcoManager (slot 46)"},
    {0x004F93F0, {0x83, 0xEC, 0x18, 0x8B, 0x54}, (void *)S4R_CEcoManager_Slot43, "game::ecosector::CEcoManager (slot 43)"},
    {0x004F7E00, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CEcoManager_Slot7, "game::ecosector::CEcoManager (slot 7)"},
    {0x004F8890, {0x8B, 0x44, 0x24, 0x0C, 0x85}, (void *)S4R_CEcoManager_Slot15, "game::ecosector::CEcoManager (slot 15)"},
    {0x004F8A30, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot22, "game::ecosector::CEcoManager (slot 22)"},
    {0x004F9270, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CEcoManager_Slot40, "game::ecosector::CEcoManager (slot 40)"},
    {0x004F9200, {0x55, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEcoManager_Slot39, "game::ecosector::CEcoManager (slot 39)"},
    {0x004FAE00, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot71, "game::ecosector::CEcoManager (slot 71)"},
    {0x004FAE20, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CEcoManager_Slot72, "game::ecosector::CEcoManager (slot 72)"},
    {0x004F8CB0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CEcoManager_Slot28, "game::ecosector::CEcoManager (slot 28)"},
    {0x004F8910, {0x8B, 0x4C, 0x24, 0x08, 0x33}, (void *)S4R_CEcoManager_Slot16, "game::ecosector::CEcoManager (slot 16)"},
    {0x004F8840, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot14, "game::ecosector::CEcoManager (slot 14)"},
    {0x004F8970, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot17, "game::ecosector::CEcoManager (slot 17)"},
    {0x004F8A70, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot23, "game::ecosector::CEcoManager (slot 23)"},
    {0x004F9F20, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot52, "game::ecosector::CEcoManager (slot 52)"},
    {0x004FBF20, {0xE8, 0xBB, 0xD5, 0x09, 0x00}, (void *)S4R_CEcoManager_Slot82, "game::ecosector::CEcoManager (slot 82)"},
    {0x004FA770, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CEcoManager_Slot65, "game::ecosector::CEcoManager (slot 65)"},
    {0x004FA7F0, {0x51, 0x8B, 0x44, 0x24, 0x14}, (void *)S4R_CEcoManager_Slot66, "game::ecosector::CEcoManager (slot 66)"},
    {0x004FA1B0, {0x8B, 0x4C, 0x24, 0x0C, 0xA1}, (void *)S4R_CEcoManager_Slot59, "game::ecosector::CEcoManager (slot 59)"},
    {0x004FA200, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CEcoManager_Slot60, "game::ecosector::CEcoManager (slot 60)"},
    {0x004F9CD0, {0x8B, 0x4C, 0x24, 0x08, 0xA1}, (void *)S4R_CEcoManager_Slot49, "game::ecosector::CEcoManager (slot 49)"},
    {0x004F9D30, {0x8B, 0x4C, 0x24, 0x08, 0x8B}, (void *)S4R_CEcoManager_Slot50, "game::ecosector::CEcoManager (slot 50)"},
    {0x004F8640, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CEcoManager_Slot10, "game::ecosector::CEcoManager (slot 10)"},
    {0x004FBB60, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot32, "game::ecosector::CEcoManager (slot 32)"},
    {0x004FBAD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEcoManager_RecordChainHasOwner, "game::ecosector::CEcoManager::RecordChainHasOwner (0x4FBAD0)"},
    {0x004FBB70, {0x8B, 0x01, 0x51, 0xFF, 0x90}, (void *)S4R_CEcoManager_ObjectKindIsNotThree, "game::ecosector::CEcoManager::ObjectKindIsNotThree (0x4FBB70)"},
    {0x004FBF30, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot83, "game::ecosector::CEcoManager (slot 83)"},
    {0x004FBF40, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot84, "game::ecosector::CEcoManager (slot 84)"},
    {0x004FBCC0, {0x8B, 0x41, 0x04, 0x8B, 0x0C}, (void *)S4R_CEcoManager_Slot77, "game::ecosector::CEcoManager (slot 77)"},
    {0x004FBD10, {0x8B, 0x41, 0x04, 0x8B, 0x0C}, (void *)S4R_CEcoManager_Slot79, "game::ecosector::CEcoManager (slot 79)"},
    {0x004FBD20, {0x8B, 0x41, 0x04, 0x33, 0xD2}, (void *)S4R_CEcoManager_Slot80, "game::ecosector::CEcoManager (slot 80)"},
    {0x004FE3E0, {0x8B, 0x51, 0x04, 0x85, 0xD2}, (void *)S4R_CEcoPointerList_Size, "game::ecosector::CEcoPointerList::Size (0x4FE3E0)"},
    {0x004FE400, {0x56, 0x8B, 0xF1, 0xE8, 0xD8}, (void *)S4R_CEcoPointerList_At, "game::ecosector::CEcoPointerList::At (0x4FE400)"},
    {0x004FE600, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CEcoPointerList_FindByKey, "game::ecosector::CEcoPointerList::FindByKey (0x4FE600)"},
    {0x004FE4E0, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_CEcoPointerList_Lookup, "game::ecosector::CEcoPointerList::Lookup (0x4FE4E0)"},
    {0x004FE580, {0x8B, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_CEcoPointerList_LookupInRange, "game::ecosector::CEcoPointerList::LookupInRange (0x4FE580)"},
    {0x005B0286, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_EhVectorDestructorIterator, "msvc6::EhVectorDestructorIterator (0x5B0286)"},
    {0x005B03B6, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_EhVectorConstructorIterator, "msvc6::EhVectorConstructorIterator (0x5B03B6)"},
    {0x004F6BD0, {0x8B, 0xD1, 0x57, 0x33, 0xC0}, (void *)S4R_CEcoBlockQueue_Reset, "game::ecosector::CEcoBlockQueue::Reset (0x4F6BD0)"},
    {0x004F6C70, {0x8B, 0x81, 0x08, 0x02, 0x00}, (void *)S4R_CEcoBlockQueue_IsEmpty, "game::ecosector::CEcoBlockQueue::IsEmpty (0x4F6C70)"},
    {0x004F6C00, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEcoBlockQueue_Init, "game::ecosector::CEcoBlockQueue::Init (0x4F6C00)"},
    {0x004F6F00, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CEcoBlockQueue_FindStart, "game::ecosector::CEcoBlockQueue::FindStart (0x4F6F00)"},
    {0x004F6FC0, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CEcoBlockQueue_OwnsEntryChain, "game::ecosector::CEcoBlockQueue::OwnsEntryChain (0x4F6FC0)"},
    {0x004F6C90, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CEcoBlockQueue_NextCell, "game::ecosector::CEcoBlockQueue::NextCell (0x4F6C90)"},
    {0x004FCD20, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CEcoTripleList_Insert, "game::ecosector::CEcoTripleList::Insert (0x4FCD20)"},
    {0x004FDE80, {0xB8, 0x04, 0x00, 0x00, 0x00}, (void *)S4R_CEcoTreeNode_ChildCount, "game::ecosector::CEcoTreeNode::ChildCount (0x4FDE80)"},
    {0x004FD9D0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoTreeNode_ReadKey, "game::ecosector::CEcoTreeNode::ReadKey (0x4FD9D0)"},
    {0x004FDF60, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CEcoTreeNode_FindChild, "game::ecosector::CEcoTreeNode::FindChild (0x4FDF60)"},
    {0x004FDE90, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CEcoTreeNode_NonNullChildCount, "game::ecosector::CEcoTreeNode::NonNullChildCount (0x4FDE90)"},
    {0x004FDEE0, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CEcoTreeNode_Child, "game::ecosector::CEcoTreeNode::Child (0x4FDEE0)"},
    {0x004FD4B0, {0x6A, 0xFF, 0x68, 0xF1, 0xA1}, (void *)S4R_CEcoRecord_CopyFrom, "game::ecosector::CEcoRecord::CopyFrom (0x4FD4B0)"},
    {0x004FD3C0, {0x6A, 0xFF, 0x68, 0xCC, 0xA1}, (void *)S4R_CEcoListItem_CopyConstruct, "game::ecosector::CEcoListItem::CopyConstruct (0x4FD3C0)"},
    {0x004FC4A0, {0x83, 0xEC, 0x0C, 0x8B, 0x51}, (void *)S4R_CEcoListItemList_Insert, "game::ecosector::CEcoListItemList::Insert (0x4FC4A0)"},
    {0x004F8510, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CEcoRecord_ClearItems, "game::ecosector::CEcoRecord::ClearItems (0x4F8510)"},
    {0x004FCB30, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CEcoRecord_Assign, "game::ecosector::CEcoRecord::Assign (0x4FCB30)"},
    {0x004FBD40, {0x8B, 0x4C, 0x24, 0x04, 0x56}, (void *)S4R_CEcoRecord_CopyReusingItems, "game::ecosector::CEcoRecord::CopyReusingItems (0x4FBD40)"},
    {0x004F8540, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CEcoRecord_CopyConstruct, "game::ecosector::CEcoRecord::CopyConstruct (0x4F8540)"},
    {0x004F84F0, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, (void *)S4R_CEcoRecord_InitEmpty, "game::ecosector::CEcoRecord::InitEmpty (0x4F84F0)"},
    {0x004FC7E0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CEcoRecordList_Insert, "game::ecosector::CEcoRecordList::Insert (0x4FC7E0)"},
    {0x004FBFF0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CEcoPairList_Assign, "game::ecosector::CEcoPairList::Assign (0x4FBFF0)"},
    {0x004FBF50, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CEcoFlaggedPairList_CopyFrom, "game::ecosector::CEcoFlaggedPairList::CopyFrom (0x4FBF50)"},
    {0x004FBFC0, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CEcoFlaggedPairList_ClearItems, "game::ecosector::CEcoFlaggedPairList::ClearItems (0x4FBFC0)"},
    {0x004FAE40, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CEcoManager_Slot73, "game::ecosector::CEcoManager (slot 73)"},
    {0x004FAE50, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CEcoManager_Slot74, "game::ecosector::CEcoManager (slot 74)"},
    {0x004FAE70, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot75, "game::ecosector::CEcoManager (slot 75)"},
    /* CAIEventQueue: Save (slot 1), Front (slot 2) and Load (slot 0, 0x509E60) */
    {0x00509E60, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CAIEventQueue_Load, "CAIEventQueue::Load (slot 0)"},
    {0x0050A0D0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAIEventQueue_Save, "CAIEventQueue::Save (slot 1)"},
    {0x00509D20, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAIEventQueue_Front, "CAIEventQueue::Front (slot 2)"},
    /* the static tables of the AI that CAIMain resets, saves and loads */
    {0x0050A490, {0x33, 0xC0, 0x89, 0x01, 0x89}, (void *)game::ai::S4R_CAIEvaluationTable_EntryReset, "CAIEvaluationTable::Entry::Reset"},
    {0x0050AA80, {0x56, 0x57, 0x8B, 0xF1, 0xBF}, (void *)game::ai::S4R_CAIEvaluationTable_Reset, "CAIEvaluationTable::Reset"},
    {0x0050AAA0, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)game::ai::S4R_CAIEvaluationTable_EvaluateAll, "CAIEvaluationTable::EvaluateAll"},
    {0x0050AB20, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::ai::S4R_CAIAreaTable_EntryLoad, "CAIAreaTable::Entry::Load"},
    {0x0050AB50, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)game::ai::S4R_CAIAreaTable_EntrySave, "CAIAreaTable::Entry::Save"},
    {0x0050AC10, {0x33, 0xD2, 0x8D, 0x41, 0x0C}, (void *)game::ai::S4R_CAIAreaTable_Reset, "CAIAreaTable::Reset"},
    {0x0050AC50, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)game::ai::S4R_CAIAreaTable_Load, "CAIAreaTable::Load"},
    {0x0050ACA0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)game::ai::S4R_CAIAreaTable_Save, "CAIAreaTable::Save"},
    {0x0050ACF0, {0xC7, 0x01, 0x00, 0x00, 0x00}, (void *)game::ai::S4R_CAIAreaTable_Recount, "CAIAreaTable::Recount"},
    {0x0050F430, {0x8D, 0x81, 0xC4, 0x00, 0x00}, (void *)game::ai::S4R_CAIPlayerSlotTable_SlotReset, "CAIPlayerSlotTable::Slot::Reset"},
    {0x0050F470, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)game::ai::S4R_CAIPlayerSlotTable_SlotLoad, "CAIPlayerSlotTable::Slot::Load"},
    {0x0050F540, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)game::ai::S4R_CAIPlayerSlotTable_SlotSave, "CAIPlayerSlotTable::Slot::Save"},
    {0x0050F590, {0x56, 0x57, 0x8B, 0xF1, 0xBF}, (void *)game::ai::S4R_CAIPlayerSlotTable_Reset, "CAIPlayerSlotTable::Reset"},
    {0x0050F5B0, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)game::ai::S4R_CAIPlayerSlotTable_Load, "CAIPlayerSlotTable::Load"},
    {0x0050F630, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)game::ai::S4R_CAIPlayerSlotTable_Save, "CAIPlayerSlotTable::Save"},
    {0x0050FE40, {0x53, 0x55, 0x56, 0x57, 0xB9}, (void *)game::ai::S4R_CAIPlayerSlotTable_InitDefaultRows, "CAIPlayerSlotTable::InitDefaultRows"},
    /* CAIGoalCache: Load (slot 0) and Save (slot 1); the stream calls are the stream's own vtable entries */
    {0x0050B720, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIGoalCache_Load, "CAIGoalCache::Load (slot 0)"},
    {0x0050B770, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIGoalCache_Save, "CAIGoalCache::Save (slot 1)"},
    /* CAIPlayerAI: Load (slot 0) and Save (slot 1); the eight sub-objects' own code stays original */
    {0x0050D4C0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIPlayerAI_Tick, "players::CAIPlayerAI::Tick (slot 4)"},
    {0x0050D510, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CAIPlayerAI_NoOpSlot5, "players::CAIPlayerAI::NoOpSlot5 (slot 5)"},
    {0x0050C890, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIPlayerAI_Release, "players::CAIPlayerAI::Release (slot 3)"},
    {0x0050D520, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAIPlayerAI_Load, "players::CAIPlayerAI::Load (slot 0)"},
    {0x0050D5E0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIPlayerAI_Save, "players::CAIPlayerAI::Save (slot 1)"},
    /* CAINormalPlayerAI: Load (slot 0) and Save (slot 1); the base's and the list objects' own code stays original */
    {0x0050DBA0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAINormalPlayerAI_Load, "players::CAINormalPlayerAI::Load (slot 0)"},
    {0x0050DCB0, {0x56, 0x8B, 0xF1, 0xE8, 0x58}, (void *)S4R_CAINormalPlayerAI_Slot5, "players::CAINormalPlayerAI::Slot5 (slot 5)"},
    {0x0050DC40, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAINormalPlayerAI_Save, "players::CAINormalPlayerAI::Save (slot 1)"},
    /* CAIDarkTribePlayerAI: Load (slot 0) and Save (slot 1); the base's and the list object's own code stays original */
    {0x0050D790, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAIDarkTribePlayerAI_Load, "players::CAIDarkTribePlayerAI::Load (slot 0)"},
    {0x0050D840, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIDarkTribePlayerAI_Save, "players::CAIDarkTribePlayerAI::Save (slot 1)"},
    {0x0050DA20, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CAIDarkTribePlayerAI_Slot5, "players::CAIDarkTribePlayerAI::Slot5 (slot 5)"},
    {0x0050D8E0, {0x83, 0xEC, 0x08, 0x55, 0x8B}, (void *)S4R_CAIDarkTribePlayerAI_Slot4, "players::CAIDarkTribePlayerAI::Slot4 (slot 4)"},
    /* CAISectorAI: Load (slot 5) and Save (slot 6); the sub-objects and the items' own code stays original */
    {0x005101D0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAISectorAI_Load, "sectors::CAISectorAI::Load (slot 5)"},
    {0x00510270, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAISectorAI_Save, "sectors::CAISectorAI::Save (slot 6)"},
    {0x005104B0, {0x32, 0xC0, 0xC2, 0x04, 0x00}, (void *)S4R_CAISectorAI_Slot10, "sectors::CAISectorAI::Slot10 (0x5104B0)"},
    {0x00510460, {0x8B, 0x44, 0x24, 0x08, 0x85}, (void *)S4R_CAISectorAI_NotifyItem, "sectors::CAISectorAI::NotifyItem (0x510460)"},
    {0x00510440, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAISectorAI_NotifyItemOfKind, "sectors::CAISectorAI::NotifyItemOfKind (0x510440)"},
    {0x005104C0, {0x8B, 0x44, 0x24, 0x14, 0xC7}, (void *)S4R_CAISectorAI_Slot2, "sectors::CAISectorAI::Slot2 (0x5104C0)"},
    {0x00510410, {0x8B, 0x4C, 0x24, 0x04, 0x85}, (void *)S4R_CAISectorAI_Slot0, "sectors::CAISectorAI::Slot0 (0x510410)"},
    {0x005101B0, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CAISectorAI_ScalarDtor, "sectors::CAISectorAI::ScalarDtor (0x5101B0)"},
    {0x005104E0, {0x33, 0xC0, 0xC2, 0x0C, 0x00}, (void *)S4R_CAISectorAI_Slot3, "sectors::CAISectorAI::Slot3 (0x5104E0)"},
    /* CAINormalSectorAI: Load (slot 5) and Save (slot 6); the sub-objects' and the other slots' code stays original */
    {0x00512E80, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAINormalSectorAI_Load, "sectors::CAINormalSectorAI::Load (slot 5)"},
    {0x00513070, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAINormalSectorAI_Save, "sectors::CAINormalSectorAI::Save (slot 6)"},
    {0x00512CC0, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CAINormalSectorAI_Slot9, "sectors::CAINormalSectorAI::Slot9 (0x512CC0)"},
    {0x005136E0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CAINormalSectorAI_Slot10, "sectors::CAINormalSectorAI::Slot10 (0x5136E0)"},
    {0x00513DE0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAINormalSectorAI_Slot8, "sectors::CAINormalSectorAI::Slot8 (0x513DE0)"},
    {0x00513BF0, {0x83, 0xEC, 0x08, 0x56, 0x8B}, (void *)S4R_CAINormalSectorAI_Slot1, "sectors::CAINormalSectorAI::Slot1 (0x513BF0)"},
    {0x005134A0, {0x83, 0xEC, 0x1C, 0x8B, 0x44}, (void *)S4R_CAINormalSectorAI_Slot7, "sectors::CAINormalSectorAI::Slot7 (0x5134A0)"},
    {0x00512CD0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAINormalSectorAI_ScalarDtor, "sectors::CAINormalSectorAI::ScalarDtor (0x512CD0)"},
    {0x00513F40, {0x53, 0x8B, 0xD9, 0x57, 0x33}, (void *)S4R_CAINormalSectorAI_ChildArray_Destroy, "sectors::CAINormalSectorAI::ChildArray::Destroy (0x513F40)"},
    {0x00513E90, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAINormalSectorAI_OrderEntryToCell, "sectors::CAINormalSectorAI::OrderEntryToCell (0x513E90)"},
    {0x00513CC0, {0x83, 0xEC, 0x0C, 0x55, 0x57}, (void *)S4R_CAINormalSectorAI_ChooseMissionTarget, "sectors::CAINormalSectorAI::ChooseMissionTarget (0x513CC0)"},
    {0x005139F0, {0x8B, 0x91, 0x98, 0x0D, 0x00}, (void *)S4R_CAINormalSectorAI_FindChild, "sectors::CAINormalSectorAI::FindChild (0x5139F0)"},
    {0x00513A20, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAINormalSectorAI_RemoveChild, "sectors::CAINormalSectorAI::RemoveChild (0x513A20)"},
    {0x00513970, {0x8B, 0x91, 0x98, 0x0D, 0x00}, (void *)S4R_CAINormalSectorAI_HasChild, "sectors::CAINormalSectorAI::HasChild (0x513970)"},
    {0x00513A80, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CAINormalSectorAI_PruneChildren, "sectors::CAINormalSectorAI::PruneChildren (0x513A80)"},
    {0x00507E10, {0x8B, 0x41, 0x08, 0x8B, 0x49}, (void *)S4R_CAINormalSectorAI_ChildRecord_PairIsValid, "sectors::CAINormalSectorAI::ChildRecord::PairIsValid (0x507E10)"},
    {0x005097E0, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_CEcoSectorManager_SectorOwner, "ecosector::CEcoSectorManager::SectorOwner (0x5097E0)"},
    {0x005097C0, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_CEcoSectorManager_SectorSerial, "ecosector::CEcoSectorManager::SectorSerial (0x5097C0)"},
    {0x00509790, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_CEcoSectorManager_SerialMatches, "ecosector::CEcoSectorManager::SerialMatches (0x509790)"},
    {0x004639E0, {0xE9, 0xEB, 0xA6, 0x00, 0x00}, (void *)S4R_CCatapultMixin_NotifyOwner, "simulation::CCatapultMixin::NotifyOwner (slot 10 0x4639E0)"},
    {0x00463830, {0xC7, 0x01, 0x58, 0x9D, 0x5C}, (void *)S4R_CCatapult_DtorBody, "simulation::CCatapult::DtorBody (0x463830)"},
    {0x004645B0, {0xE9, 0x7B, 0xF2, 0xFF, 0xFF}, (void *)S4R_CRomanCatapult_DtorBody, "simulation::CRomanCatapult::DtorBody (0x4645B0)"},
    {0x00464580, {0xA1, 0x10, 0xC2, 0x62, 0x00}, (void *)S4R_CRomanCatapult_ReturnKindWord, "simulation::CRomanCatapult::ReturnKindWord (0x464580)"},
    {0x00464780, {0xA1, 0x14, 0xC2, 0x62, 0x00}, (void *)S4R_CVikingCatapult_ReturnKindWord, "simulation::CVikingCatapult::ReturnKindWord (0x464780)"},
    {0x00464A00, {0xA1, 0x18, 0xC2, 0x62, 0x00}, (void *)S4R_CMayaCatapult_ReturnKindWord, "simulation::CMayaCatapult::ReturnKindWord (0x464A00)"},
    {0x004647C0, {0xE9, 0x6B, 0xF0, 0xFF, 0xFF}, (void *)S4R_CVikingCatapult_DtorBody, "simulation::CVikingCatapult::DtorBody (0x4647C0)"},
    {0x00464A40, {0xE9, 0xEB, 0xED, 0xFF, 0xFF}, (void *)S4R_CMayaCatapult_DtorBody, "simulation::CMayaCatapult::DtorBody (0x464A40)"},
    {0x00464C40, {0xE9, 0xEB, 0xEB, 0xFF, 0xFF}, (void *)S4R_CTrojanCatapult_DtorBody, "simulation::CTrojanCatapult::DtorBody (0x464C40)"},
    {0x004647A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CVikingCatapult_DeletingDestructor, "simulation::CVikingCatapult::DeletingDestructor (0x4647A0)"},
    {0x00464A20, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMayaCatapult_DeletingDestructor, "simulation::CMayaCatapult::DeletingDestructor (0x464A20)"},
    {0x00464C20, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTrojanCatapult_DeletingDestructor, "simulation::CTrojanCatapult::DeletingDestructor (0x464C20)"},
    {0x0046D9A0, {0xA1, 0x14, 0xC5, 0x62, 0x00}, (void *)S4R_CVikingWarShip_ReturnKindWord, "simulation::CVikingWarShip::ReturnKindWord (0x46D9A0)"},
    {0x0046DB70, {0xA1, 0x18, 0xC5, 0x62, 0x00}, (void *)S4R_CMayaWarShip_ReturnKindWord, "simulation::CMayaWarShip::ReturnKindWord (0x46DB70)"},
    {0x0046DCD0, {0xA1, 0x1C, 0xC5, 0x62, 0x00}, (void *)S4R_CTrojanWarShip_ReturnKindWord, "simulation::CTrojanWarShip::ReturnKindWord (0x46DCD0)"},
    {0x0046D9C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CVikingWarShip_DeletingDestructor, "simulation::CVikingWarShip::DeletingDestructor (0x46D9C0)"},
    {0x0046DB90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMayaWarShip_DeletingDestructor, "simulation::CMayaWarShip::DeletingDestructor (0x46DB90)"},
    {0x0046DCE0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTrojanWarShip_DeletingDestructor, "simulation::CTrojanWarShip::DeletingDestructor (0x46DCE0)"},
    {0x00464590, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CRomanCatapult_DeletingDestructor, "simulation::CRomanCatapult::DeletingDestructor (0x464590)"},
    {0x00464C10, {0xA1, 0x1C, 0xC2, 0x62, 0x00}, (void *)S4R_CTrojanCatapult_ReturnKindWord, "simulation::CTrojanCatapult::ReturnKindWord (0x464C10)"},
    {0x004649A0, {0x33, 0xC0, 0x8A, 0x41, 0x20}, (void *)S4R_CVikingCatapult_ReturnByte20HighNibble, "simulation::CVikingCatapult::ReturnByte20HighNibble (0x4649A0)"},
    {0x00464790, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CVikingCatapult_IgnoreArgument, "simulation::CVikingCatapult::IgnoreArgument (0x464790)"},
    {0x00464A10, {0xB8, 0x08, 0x00, 0x00, 0x00}, (void *)S4R_CMayaCatapult_ClassConstant, "simulation::CMayaCatapult::ClassConstant (0x464A10)"},
    {0x004659C0, {0x83, 0xEC, 0x14, 0x57, 0x8B}, (void *)S4R_CFerryShip_ProcessEntries, "simulation::CFerryShip::ProcessEntries (0x4659C0)"},
    {0x00522DF0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTiling_PositionOfEcoSector, "game::map::CTiling::PositionOfEcoSector (slot 11 0x522DF0)"},
    {0x00509840, {0x8B, 0x0D, 0x6C, 0x91, 0x5F}, (void *)S4R_CTiling_PositionOfEcoSectorXY, "game::map::CTiling::PositionOfEcoSectorXY (0x509840)"},
    {0x00509810, {0x8B, 0x44, 0x24, 0x04, 0x3D}, (void *)S4R_CEcoSectorManager_SectorWord24One, "ecosector::CEcoSectorManager::SectorWord24One (0x509810)"},
    {0x0049A900, {0x8B, 0x54, 0x24, 0x04, 0x33}, (void *)S4R_CEcoSector_Word24, "ecosector::CEcoSector::Word24 (0x49A900)"},
    {0x0049A960, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_EntryChainSum49A960, "entry object chain sum (0x49A960; thiscall; one stack argument; ret 4; eax result)"},
    {0x0049BEB0, {0xA1, 0xB0, 0xFF, 0x64, 0x00}, (void *)S4R_EntryLookup49BEB0, "entry key lookup (0x49BEB0; thiscall; one stack argument; ret 4; value byte at +0x2A4)"},
    {0x00457800, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFreeCarrierInfo_Command457800, "free carrier info command (0x457800; cdecl; record and flag byte; ret 0; SEH frame dropped)"},
    {0x00457620, {0x6A, 0xFF, 0x68, 0xA9, 0x3A}, (void *)S4R_CSettlerProductionInfo_Command457620, "settler production info command (0x457620; cdecl; record and flag byte; ret 0; SEH frame dropped)"},
    {0x00457970, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSoldierInfo_Command457970, "settler selection command (0x457970; cdecl; record and a second argument that the original overwrites with the count; ret 0; SEH frame dropped)"},
    {0x00457BC0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSpecialistsInfo_Command457BC0, "specialists selection command (0x457BC0; cdecl; record and a second argument that the original overwrites with the count; ret 0; SEH frame dropped)"},
    {0x004572E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSettlerStatisticInfo_Command4572E0, "settler statistic command (0x4572E0; cdecl; source object and a flag byte; ret 0; dynamic cast and SEH frame dropped)"},
    {0x00426710, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_LogicRecordCommand426710, "logic record command (0x426710; cdecl; record, event flag, selection flag byte; ret 0; SEH frame dropped)"},
    {0x00426990, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_LogicRecordCommand426990, "logic record command 2 (0x426990; cdecl; record and a flag byte; ret 0; SEH frame dropped)"},
    {0x0041F960, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CInfoExchangeInt_Event41F960, "first selected object event (0x41F960; thiscall; no arguments; eax kept on the no-engine path; SEH frame dropped)"},
    {0x0046E230, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_MovingEntity_HandleEvent46E230, "moving entity base event handler (0x46E230; thiscall; one event argument; ret 4; SEH frame dropped)"},
    {0x004A19B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CursorRecord4A19B0, "cursor object record command (0x4A19B0; cdecl; record and flag; ret 0; SEH frame dropped)"},
    {0x004A18C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CursorRecord4A18C0, "cursor object record update (0x4A18C0; cdecl; one record argument; ret 0; SEH frame dropped)"},
    {0x004A1760, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_GoodsStatisticCommand4A1760, "goods statistic logic command (0x4A1760; cdecl; four arguments; ret 0; SEH frame dropped)"},
    {0x0046C500, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_SelectionCounts46C500, "selection count record command (0x46C500; cdecl; record and flag; ret 0; SEH frame dropped)"},
    {0x004BA690, {0x6A, 0xFF, 0x68, 0x89, 0x6B}, (void *)S4R_GoodsStatisticRefresh4BA690, "statistic refresh of 0x7949B0 (0x4BA690; cdecl; no arguments; ret 0; SEH frame dropped)"},
    {0x004BA360, {0x6A, 0xFF, 0x68, 0x69, 0x6B}, (void *)S4R_PlayerStatSums4BA360, "per-player statistic sums (0x4BA360; thiscall; no stack arguments; ret 0; SEH frame dropped)"},
    {0x004A1D00, {0x83, 0xEC, 0x20, 0xA1, 0x80}, (void *)S4R_CursorIndex4A1D00, "cursor index (0x4A1D00; cdecl; no arguments; SEH-free; returns the index or 0)"},
    {0x004CA970, {0x8B, 0x41, 0x34, 0x56, 0x8B}, (void *)S4R_CursorCell4CA970, "view position in cells (0x4CA970; thiscall; two out-pointers; ret 8)"},
    {0x00515060, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAITaskForce_CreateForPlayer515060, "task force factory (0x515060; cdecl; player 1..8 and a kind index; ret 0; SEH frame dropped)"},
    {0x0049A910, {0x8B, 0x54, 0x24, 0x04, 0x33}, (void *)S4R_CEcoSector_AddToWord24, "ecosector::CEcoSector::AddToWord24 (0x49A910)"},
    {0x00509890, {0x83, 0xEC, 0x08, 0x8B, 0x54}, (void *)S4R_CTiling_SectorOfEcoSector, "game::map::CTiling::SectorOfEcoSector (0x509890)"},
    {0x005139B0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAINormalSectorAI_OwnsSectorStrongly, "ai::sectors::CAINormalSectorAI::OwnsSectorStrongly (0x5139B0)"},
    {0x00513B00, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CAINormalSectorAI_AddChild, "ai::sectors::CAINormalSectorAI::AddChild (0x513B00)"},
    {0x0050B530, {0x8B, 0x51, 0x04, 0xB8, 0x01}, (void *)S4R_CAIKeyedRecordList_FindIndex, "ai::sectors::CAIKeyedRecordList::FindIndex (0x50B530)"},
    {0x0050B560, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAIKeyedRecordList_EraseAt, "ai::sectors::CAIKeyedRecordList::EraseAt (0x50B560)"},
    {0x0050B5B0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIKeyedRecordList_RemoveKey, "ai::sectors::CAIKeyedRecordList::RemoveKey (0x50B5B0)"},
    {0x0050B5D0, {0x51, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CAIKeyedRecordList_Insert, "ai::sectors::CAIKeyedRecordList::Insert (0x50B5D0)"},
    /* CAIDarkTribeSectorAI: Load (slot 5) and Save (slot 6); the sub-objects' and the other slots' code stays original */
    {0x00511A90, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIDarkTribeSectorAI_Slot1, "sectors::CAIDarkTribeSectorAI::Slot1 (slot 1)"},
    {0x00511AB0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAIDarkTribeSectorAI_Slot10, "sectors::CAIDarkTribeSectorAI::Slot10 (0x511AB0)"},
    {0x00511520, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CAIDarkTribeSectorAI_Slot8, "sectors::CAIDarkTribeSectorAI::Slot8 (0x511520)"},
    {0x00511540, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAIDarkTribeSectorAI_ScalarDtor, "sectors::CAIDarkTribeSectorAI::ScalarDtor (0x511540)"},
    {0x0050A140, {0x51, 0x56, 0x8B, 0xF1, 0x8B}, (void *)S4R_CAIDarkTribeSectorAI_Entries16_Release, "sectors::CAIDarkTribeSectorAI::Entries16::Release (0x50A140)"},
    {0x00511880, {0x83, 0xEC, 0x10, 0x8B, 0x44}, (void *)S4R_CAIDarkTribeSectorAI_Slot7, "sectors::CAIDarkTribeSectorAI::Slot7 (0x511880)"},
    {0x00511530, {0x32, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CAIDarkTribeSectorAI_Slot9, "sectors::CAIDarkTribeSectorAI::Slot9 (0x511530)"},
    {0x005116B0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIDarkTribeSectorAI_Load, "sectors::CAIDarkTribeSectorAI::Load (slot 5)"},
    {0x00511780, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIDarkTribeSectorAI_Save, "sectors::CAIDarkTribeSectorAI::Save (slot 6)"},
    {0x005082C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_WordC, "game::ai::ObjectWordC (0x5082C0)"},
    {0x00508940, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_ListKindIs11, "game::ai::ObjectListKindIs11 (0x508940)"},
    {0x005082E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_PackedPosition, "game::ai::ObjectPackedPosition (0x5082E0)"},
    {0x005082F0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_Flag24Or25, "game::ai::ObjectFlag24Or25 (0x5082F0)"},
    {0x00508310, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_Flag25, "game::ai::ObjectFlag25 (0x508310)"},
    {0x005083A0, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_AIObjectTable_ByteNibble20, "game::ai::ObjectByte20HighNibble (0x5083A0)"},
    {0x005083C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_SetField14Bits, "game::ai::ObjectSetField14Bits (0x5083C0)"},
    {0x005083E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_ClearField14Bits, "game::ai::ObjectClearField14Bits (0x5083E0)"},
    {0x00508330, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_Flag24Or25AndSerial, "game::ai::ObjectFlag24Or25AndSerial (0x508330)"},

    /* task forces, group A-C of the remaining classes: CAITaskForce base (game/ai/CAITaskForce.cpp) and the
       taskforce::CAITaskForceGroup lists (game/ai/taskforce::CAITaskForceGroup.cpp); the derived task forces are not hooked */
    {0x00514700, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForce_ScalarDtor, "taskforce::CAITaskForce::ScalarDtor"},
    {0x00514720, {0x56, 0x8B, 0xF1, 0xC7, 0x06}, (void *)S4R_CAITaskForce_DtorBody, "taskforce::CAITaskForce::DtorBody"},
    {0x00514750, {0x85, 0xC9, 0x74, 0x07, 0x8B}, (void *)S4R_CAITaskForce_Delete, "taskforce::CAITaskForce::Delete"},
    {0x005148A0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CAITaskForce_RemoveChild, "taskforce::CAITaskForce::RemoveChild"},
    {0x005147B0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAITaskForce_AddChild, "taskforce::CAITaskForce::AddChild (slot 5 at 0x5147B0)"},
    {0x00514870, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAITaskForce_AddCandidate, "taskforce::CAITaskForce::AddCandidate (0x514870)"},
    {0x00514910, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAITaskForce_RemoveCandidate, "taskforce::CAITaskForce::RemoveCandidate (0x514910)"},
    {0x00514940, {0x8B, 0x41, 0x10, 0x56, 0x33}, (void *)S4R_CAITaskForce_ClearChildren, "taskforce::CAITaskForce::ClearChildren"},
    {0x0050CB00, {0x32, 0xC0, 0xC2, 0x0C, 0x00}, (void *)S4R_CAITaskForce_Slot8, "taskforce::CAITaskForce::Slot8 (0x50CB00)"},
    {0x0050CB10, {0xB0, 0x01, 0xC2, 0x04, 0x00}, (void *)S4R_CAITaskForce_Slot9, "taskforce::CAITaskForce::Slot9 (0x50CB10)"},
    {0x0050CB30, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceReservoir_ScalarDtor, "CAITaskForceReservoir::ScalarDtor (0x50CB30)"},
    {0x0050CB70, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceEx_ScalarDtor, "CAITaskForceEx::ScalarDtor (0x50CB70)"},
    {0x00515360, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceDarkGardeners_ScalarDtor_515360, "taskforce::CAITaskForceDarkGardeners::ScalarDtor (0x515360, vtable 0x5F76A0)"},
    {0x00515390, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceShamans_ScalarDtor_515390, "taskforce::CAITaskForceShamans::ScalarDtor (0x515390, vtable 0x5F766C)"},
    {0x005153C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceManakopters_ScalarDtor_5153C0, "taskforce::CAITaskForceManakopters::ScalarDtor (0x5153C0, vtable 0x5F7638)"},
    {0x005164C0, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CAITaskForceSquad_ScalarDtor_5164C0, "taskforce::CAITaskForceSquad::ScalarDtor (0x5164C0, vtable 0x5F7810)"},
    {0x00516AB0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForcePriests_ScalarDtor_516AB0, "taskforce::CAITaskForcePriests::ScalarDtor (0x516AB0, vtable 0x5F7844)"},
    {0x00516CC0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0, "taskforce::CAITaskForcePriestsMaya::ScalarDtor (0x516CC0, vtable 0x5F78BC)"},
    {0x00516C60, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60, "taskforce::CAITaskForcePriestsRoman::ScalarDtor (0x516C60, vtable 0x5F7934)"},
    {0x00516CF0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForcePriestsTrojan_ScalarDtor_516CF0, "taskforce::CAITaskForcePriestsTrojan::ScalarDtor (0x516CF0, vtable 0x5F7880)"},
    {0x00516C90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForcePriestsViking_ScalarDtor_516C90, "taskforce::CAITaskForcePriestsViking::ScalarDtor (0x516C90, vtable 0x5F78F8)"},
    {0x00514A30, {0x8B, 0x49, 0x10, 0x85, 0xC9}, (void *)S4R_CAITaskForce_FirstMemberPosition, "taskforce::CAITaskForce::FirstMemberPosition (0x514A30)"},
    {0x0050CB20, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CAITaskForceReservoir_Slot10, "CAITaskForceReservoir::Slot10 (0x50CB20)"},
    {0x005167D0, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CAITaskForce_SetState37, "taskforce::CAITaskForce::SetState37 (0x5167D0)"},
    {0x00514A80, {0x8B, 0x41, 0x38, 0x80, 0xCC}, (void *)S4R_CAITaskForce_SetFlag2000, "taskforce::CAITaskForce::SetFlag2000 (0x514A80)"},
    {0x005149D0, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CAITaskForce_SetObjectDword40, "taskforce::CAITaskForce::SetObjectDword40 (0x5149D0)"},
    {0x00508230, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_AIObjectTable_Dword4, "AIObjectTable::Dword4 (0x508230)"},
    {0x005084C0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_KindNibble, "AIObjectTable::KindNibble (0x5084C0)"},
    {0x005084E0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_TypePosition, "AIObjectTable::TypePosition (0x5084E0)"},
    {0x005089A0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_BuildingWord2A, "AIObjectTable::BuildingWord2A (0x5089A0)"},
    {0x0050CAF0, {0x83, 0xC8, 0xFF, 0xC2, 0x04}, (void *)S4R_CAITaskForceReservoir_Slot4_50CAF0, "taskforce::CAITaskForceReservoir::Unused (slot 4 at 0x50CAF0)"},
    {0x005164E0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CAITaskForceSquad_KindCount, "taskforce::CAITaskForceSquad::KindCount (slot 4 at 0x5164E0)"},
    {0x00516530, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_CAITaskForceSquad_AddMember, "taskforce::CAITaskForceSquad::AddMember (slot 5 at 0x516530)"},
    {0x005165B0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAITaskForceSquad_RemoveMember, "taskforce::CAITaskForceSquad::RemoveMember (slot 6 at 0x5165B0)"},
    {0x00516630, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CAITaskForceSquad_ClearMembers, "taskforce::CAITaskForceSquad::ClearMembers (slot 7 at 0x516630)"},
    {0x00516650, {0x8B, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_CAITaskForceSquad_Assign, "taskforce::CAITaskForceSquad::Assign (slot 8 at 0x516650)"},
    {0x005167F0, {0x51, 0x53, 0x56, 0x8B, 0xF1}, (void *)S4R_CAITaskForceSquad_StepState, "taskforce::CAITaskForceSquad::StepState (slot 10 at 0x5167F0)"},
    {0x00516260, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_CAITaskForceSquad_RunSubState, "taskforce::CAITaskForceSquad::RunSubState (0x516260)"},
    {0x005179A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTaskForceWarShips_IsAddEntityOk_5179A0, "taskforce::CTaskForceWarShips::IsAddEntityOk (0x5179A0)"},
    {0x005176D0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTaskForceWarMachines_IsAddEntityOk_5176D0, "taskforce::CTaskForceWarMachines::IsAddEntityOk (0x5176D0)"},
    {0x00515300, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTaskForceWarMachines_ScalarDtor_515300, "taskforce::CTaskForceWarMachines::ScalarDtor (0x515300, vtable 0x5F7708)"},
    {0x00517830, {0x56, 0x8B, 0xF1, 0x57, 0x33}, (void *)S4R_CTaskForceWarMachines_RunStates_517830, "taskforce::CTaskForceWarMachines::RunStates (0x517830, vtable 0x5F7708 slot 10)"},
    {0x00515330, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CAITaskForceDarkGardeners_ScalarDtor, "taskforce::CAITaskForceDarkGardeners::ScalarDtor (0x515330)"},
    {0x005179D0, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_CAITaskForceSquad_Tick_5179D0, "taskforce::CAITaskForceSquad::Tick (0x5179D0)"},
    {0x00516DA0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAITaskForcePriests_IsAddEntityOk_516DA0, "taskforce::CAITaskForcePriests::IsAddEntityOk (0x516DA0)"},
    {0x00516DD0, {0x83, 0xEC, 0x28, 0xA1, 0x50}, (void *)S4R_CAITaskForceDerived_TimedRetarget_516DD0, "taskforce::CAITaskForceDerived::TimedRetarget (0x516DD0)"},
    {0x00517E20, {0x8B, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_CAITaskForceManakopters_AssignKind_517E20, "taskforce::CAITaskForceManakopters::AssignKindManakopters (0x517E20)"},
    {0x00517D60, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)S4R_CAITaskForceManakopters_StepState_517D60, "taskforce::CAITaskForceManakopters::StepState (0x517D60)"},
    {0x00508730, {0x8B, 0x44, 0x24, 0x04, 0xB9}, (void *)S4R_CAITaskForceManakopters_UnloadPassengersOf_508730, "taskforce::CAITaskForceManakopters::UnloadPassengersOf (0x508730)"},
    {0x00508750, {0x8B, 0x44, 0x24, 0x04, 0xB9}, (void *)S4R_CAITaskForceManakopters_SetTargetOf_508750, "taskforce::CAITaskForceManakopters::SetTargetOf (0x508750)"},
    {0x00508780, {0x8B, 0x44, 0x24, 0x04, 0xB9}, (void *)S4R_CAITaskForceManakopters_IsReadyOf_508780, "taskforce::CAITaskForceManakopters::IsReadyOf (0x508780)"},
    {0x00517AB0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CAITaskForceShamans_StepState_517AB0, "taskforce::CAITaskForceShamans::StepState (0x517AB0)"},
    {0x005086A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAITaskForceShamans_SendEvent1C_5086A0, "taskforce::CAITaskForceShamans::SendEvent1C (0x5086A0)"},
    {0x00508800, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAITaskForceShamans_SendEvent3IfKind36_508800, "taskforce::CAITaskForceShamans::SendEvent3IfKind36 (0x508800)"},
    {0x005087D0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAITaskForceShamans_IsShamanGoalStateAtMostZero_5087D0, "taskforce::CAITaskForceShamans::IsShamanGoalStateAtMostZero (0x5087D0)"},
    {0x00508360, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_KindNibbleFlagged, "AIObjectTable::KindNibbleFlagged (0x508360)"},
    {0x00508390, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_AIObjectTable_Field14, "AIObjectTable::Field14 (0x508390)"},
    {0x005085C0, {0x33, 0xC0, 0xA3, 0x4C, 0x89}, (void *)S4R_CAIMain_StopPartGlobals_5085C0, "game::ai::CAIMain::StopPartGlobals (0x5085C0)"},
    {0x005085F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_AIObjectTable_PostPlaceEvent, "game::ai::PostPlaceEvent (0x5085F0)"},
    {0x00508400, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_AIObjectTable_AttachRecord, "game::ai::AttachRecord (0x508400)"},
    {0x00514C50, {0x8B, 0x41, 0x38, 0x8B, 0x54}, (void *)S4R_CAITaskForce_SetObjectFlags, "taskforce::CAITaskForce::SetObjectFlags (0x514C50)"},
    {0x00517A20, {0x8B, 0x44, 0x24, 0x0C, 0x55}, (void *)S4R_CAITaskForce_AssignKind_517A20, "taskforce::CAITaskForce::AssignKind (0x517A20)"},
    {0x00517C10, {0x8B, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_CAITaskForce_AssignKindTable_517C10, "taskforce::CAITaskForce::AssignKindTable (0x517C10)"},
    {0x00516D20, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_CAITaskForceDerived_Slot8, "CAITaskForceDerived::Slot8 (0x516D20)"},
    {0x005149B0, {0x8B, 0x41, 0x2C, 0x33, 0xD2}, (void *)S4R_CAITaskForce_UnlinkPartner, "taskforce::CAITaskForce::UnlinkPartner"},
    {0x00515530, {0x8B, 0x44, 0x24, 0x04, 0x33}, (void *)S4R_CAITaskForce_UnlinkGlobal, "taskforce::CAITaskForce::UnlinkGlobal", true},
    /* the persistence shared by the derived task force vtables (slots 0 and 1); the base's save and load are hooked below */
    {0x00515B70, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_TaskForceFields_Load, "TaskForceFields::Load (slot 0)"},
    {0x00515BD0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_TaskForceFields_Save, "TaskForceFields::Save (slot 1)"},
    {0x00514A90, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAITaskForceBase_Load, "taskforce::CAITaskForce::Load (slot 0 at 0x514A90)"},
    {0x00514B70, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAITaskForceBase_Save, "taskforce::CAITaskForce::Save (slot 1 at 0x514B70)"},
    {0x00514C90, {0x8B, 0xD1, 0x56, 0x57, 0xB9}, (void *)S4R_CAITaskForceGroup_Construct, "taskforce::CAITaskForceGroup::Construct"},
    {0x00514CC0, {0xC7, 0x01, 0x2C, 0x76, 0x5F}, (void *)S4R_CAITaskForceGroup_DtorBody, "taskforce::CAITaskForceGroup::DtorBody"},
    {0x00514D00, {0x53, 0x56, 0x57, 0x8D, 0x79}, (void *)S4R_CAITaskForceGroup_ClearAll, "taskforce::CAITaskForceGroup::ClearAll"},
    {0x00514D30, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAITaskForceGroup_AddTaskForce, "taskforce::CAITaskForceGroup::AddTaskForce"},
    {0x00514D80, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CAITaskForceGroup_RemoveTaskForce, "taskforce::CAITaskForceGroup::RemoveTaskForce", true},
    /* CAIShaman: the search by mask (slot 1); the object is not read */
    {0x00514360, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CAIShaman_SearchByMask, "darktribe::CAIShaman::SearchByMask (slot 1)"},
    {0x005143C0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAIShaman_NearestObject, "darktribe::CAIShaman::NearestObject (slot 2)"},
    {0x00514000, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CAIShaman_BlockScore, "darktribe::CAIShaman::BlockScore (0x514000)"},
    {0x00514070, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_CAIShaman_ScanChain, "darktribe::CAIShaman::ScanChain (0x514070)"},
    {0x005144C0, {0x83, 0xEC, 0x18, 0x8B, 0x44}, (void *)S4R_CAIShaman_FindNearby, "darktribe::CAIShaman::FindNearby (slot 3)"},
    {0x00514100, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CAIShaman_Slot0, "darktribe::CAIShaman::Slot0 (0x514100)"},
    {0x004FF3B0, {0x83, 0x7C, 0x24, 0x08, 0x31}, (void *)S4R_CAIDarkTribe_Slot4, "darktribe::CAIDarkTribe::Slot4 (0x4FF3B0)"},
    {0x004FF3E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAIDarkTribe_Slot5, "darktribe::CAIDarkTribe::Slot5 (0x4FF3E0)"},
    {0x004FF320, {0x55, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAIDarkTribe_Slot3, "darktribe::CAIDarkTribe::Slot3 (0x4FF320)"},
    {0x005019D0, {0x8B, 0x4C, 0x24, 0x04, 0x8B}, (void *)S4R_DwordCopy_5019D0, "DwordCopy (0x5019D0)"},
    {0x00417E10, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_Vector_417E10, "Vector::Noop (0x417E10)"},
    {0x004FFC90, {0x83, 0xEC, 0x14, 0x8B, 0x54}, (void *)S4R_CAIDarkTribe_Visit_4FFC90, "darktribe::CAIDarkTribe::Visit (0x4FFC90)"},
    {0x004FFA10, {0x83, 0xEC, 0x0C, 0x8B, 0x54}, (void *)S4R_CAIDarkTribe_Visit_4FFA10, "darktribe::CAIDarkTribe::VisitFlag (0x4FFA10)"},
    {0x004FF040, {0x6A, 0xFF, 0x68, 0xB8, 0xA3}, (void *)S4R_CAIDarkTribe_Slot2_4FF040, "darktribe::CAIDarkTribe::Slot2 (0x4FF040)"},
    {0x004FEF10, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_CAIDarkTribe_Slot6_4FEF10, "darktribe::CAIDarkTribe::Slot6 (0x4FEF10)"},
    {0x005012D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0, "darktribe::CAIDarkTribe::HasMarkedNeighbour (0x5012D0)"},
    {0x005013A0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CAIDarkTribe_NeighbourFlagCount, "darktribe::CAIDarkTribe::NeighbourFlagCount (0x5013A0)"},
    {0x00500AA0, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CAIDarkTribe_ScanBlockCells_500AA0, "darktribe::CAIDarkTribe::ScanBlockCells (0x500AA0)"},
    {0x00501380, {0x8B, 0x4C, 0x24, 0x08, 0x33}, (void *)S4R_CAIDarkTribe_EntryByteSum, "darktribe::CAIDarkTribe::EntryByteSum (0x501380)"},
    {0x00501A00, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CopyDwordIfSet_501A00, "CopyDwordIfSet (0x501A00)"},
    {0x005004D0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIDarkTribe_VectorRemoveAt_5004D0, "darktribe::CAIDarkTribe::VectorRemoveAt (0x5004D0)"},
    {0x00501720, {0xC2, 0x08, 0x00, 0x90, 0x90}, (void *)S4R_CAIDarkTribe_ListStub_501720, "darktribe::CAIDarkTribe::ListStub (0x501720)"},
    {0x00501730, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CAIDarkTribe_ListErase_501730, "darktribe::CAIDarkTribe::ListErase (0x501730)"},
    {0x00501770, {0x8B, 0x11, 0x8B, 0x02, 0x89}, (void *)S4R_CAIDarkTribe_ListPopFront_501770, "darktribe::CAIDarkTribe::ListPopFront (0x501770)"},
    {0x004FF920, {0x8B, 0x54, 0x24, 0x04, 0x56}, (void *)S4R_CAIDarkTribe_BaseReset_4FF920, "darktribe::CAIDarkTribe::BaseReset (0x4FF920)"},
    {0x004FECF0, {0x6A, 0xFF, 0x68, 0x83, 0xA3}, (void *)S4R_CAIDarkTribe_Teardown_4FECF0, "darktribe::CAIDarkTribe::Teardown (0x4FECF0)"},
    {0x004FEED0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIDarkTribe_Slot0_4FEED0, "darktribe::CAIDarkTribe::Slot0 (0x4FEED0)"},
    {0x004FEEF0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIDarkTribe_Slot1_4FEEF0, "darktribe::CAIDarkTribe::Slot1 (0x4FEEF0)"},
    {0x005016E0, {0x8B, 0x54, 0x24, 0x08, 0x8B}, (void *)S4R_CAIDarkTribe_CopyTail_5016E0, "darktribe::CAIDarkTribe::CopyTail (0x5016E0)"},
    {0x00501410, {0x8B, 0x4C, 0x24, 0x14, 0x8B}, (void *)S4R_CAIDarkTribe_IsNeighbourOffset_501410, "darktribe::CAIDarkTribe::IsNeighbourOffset (0x501410)"},
    {0x00500600, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAIDarkTribe_IndexOfId, "darktribe::CAIDarkTribe::IndexOfId (0x500600)"},
    {0x00500910, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CAIDarkTribe_NearestEntry, "darktribe::CAIDarkTribe::NearestEntry (0x500910)"},
    {0x00500560, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAIDarkTribe_IndexOfVectorValue_500560, "darktribe::CAIDarkTribe::IndexOfVectorValue (0x500560)"},
    {0x00500330, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIDarkTribe_CellWordMinus1_500330, "darktribe::CAIDarkTribe::CellWordMinus1 (0x500330)"},
    {0x00500310, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIDarkTribe_CellHasWord_500310, "darktribe::CAIDarkTribe::CellHasWord (0x500310)"},
    {0x00501640, {0x8B, 0x51, 0x04, 0x85, 0xD2}, (void *)S4R_CAIDarkTribe_RecordCount_501640, "darktribe::CAIDarkTribe::RecordCount (0x501640)"},
    {0x00500640, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CAIDarkTribe_RemoveKeyed_500640, "darktribe::CAIDarkTribe::RemoveKeyed (0x500640)"},
    {0x00500180, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CAIDarkTribe_AppendRecord_500180, "darktribe::CAIDarkTribe::AppendRecord (0x500180)"},
    {0x00500260, {0x8B, 0x4C, 0x24, 0x04, 0x83}, (void *)S4R_CAIDarkTribe_RemoveRecord_500260, "darktribe::CAIDarkTribe::RemoveRecord (0x500260)"},
    {0x005001D0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CAIDarkTribe_SetRecord_5001D0, "darktribe::CAIDarkTribe::SetRecord (0x5001D0)"},
    {0x00500360, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAIDarkTribe_RemoveIndex_500360, "darktribe::CAIDarkTribe::RemoveIndex (0x500360)"},
    {0x00500460, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CAIDarkTribe_IndexOfValue, "darktribe::CAIDarkTribe::IndexOfValue (0x500460)"},
    {0x00500F30, {0x83, 0xEC, 0x24, 0x53, 0x57}, (void *)S4R_CAIDarkTribe_RecordSweep_500F30, "darktribe::CAIDarkTribe::RecordSweep (0x500F30)"},
    {0x00500700, {0x6A, 0xFF, 0x68, 0xF8, 0xA3}, (void *)S4R_CAIDarkTribe_ExpandFrontier_500700, "darktribe::CAIDarkTribe::ExpandFrontier (0x500700)"},
    {0x005014D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAIDarkTribe_RequestManakopterHall_5014D0, "darktribe::CAIDarkTribe::RequestManakopterHall (0x5014D0)"},
    {0x00501350, {0x8B, 0x44, 0x24, 0x08, 0xF6}, (void *)S4R_CAIDarkTribe_EntryFlagged, "darktribe::CAIDarkTribe::EntryFlagged (0x501350)"},
    {0x005005D0, {0x8B, 0x4C, 0x24, 0x08, 0x85}, (void *)S4R_CAIDarkTribe_ListIdAt, "darktribe::CAIDarkTribe::ListIdAt (0x5005D0)"},
    {0x0049A9A0, {0x8B, 0x54, 0x24, 0x04, 0x33}, (void *)S4R_AINode_KindLink, "AINode::KindLink (0x49A9A0)"},
    {0x00431AF0, {0xA1, 0x68, 0xC3, 0x72, 0x00}, (void *)S4R_CAIShaman_SubKindScore, "darktribe::CAIShaman::SubKindScore (0x431AF0)"},
    {0x00514CD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CAITaskForceGroup_CreateTaskForce, "taskforce::CAITaskForceGroup::CreateTaskForce (0x514CD0; factory 0x515060; the bucket of a type)"},
    {0x00514DE0, {0x51, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CAITaskForceGroup_Load, "taskforce::CAITaskForceGroup::Load (slot 0)"},
    {0x00514ED0, {0x51, 0x53, 0x56, 0x8B, 0x74}, (void *)S4R_CAITaskForceGroup_Save, "taskforce::CAITaskForceGroup::Save (slot 1)"},
    /* decorative entities (game/objects/CTree.cpp): the class word, the scalar deleting destructor and the destructor helper of CTree */
    {0x00412C30, {0xA1, 0xE0, 0x6C, 0x62, 0x00}, (void *)S4R_CTree_ClassWord, "CTree::ClassWord"},
    {0x00412C40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTree_ScalarDeleting, "CTree::ScalarDeleting"},
    {0x00413280, {0xB8, 0x16, 0x00, 0x00, 0x00}, (void *)S4R_CTree_ReturnTwentyTwo, "CTree::ReturnTwentyTwo (slot 15; 0x413280; returns 22)"},
    {0x00413230, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CTree_ReturnOne, "CTree::ReturnOne (slot 6; 0x413230; returns 1)"},
    {0x00412C60, {0xC7, 0x01, 0x44, 0x2E, 0x5C}, (void *)S4R_CTree_Destruct, "CTree::Destruct", true},
    /* decorative entities of the same shape (game/objects/CPlant.cpp, CMushroom.cpp, CShadowHerb.cpp, CHive.cpp, CStone.cpp): class word,
       scalar deleting destructor and destructor helper of each */
    {0x00411AF0, {0xA1, 0x80, 0x6C, 0x62, 0x00}, (void *)S4R_CPlant_ClassWord, "CPlant::ClassWord"},
    {0x00411B00, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, (void *)S4R_CPlant_ScalarDeleting, "CPlant::ScalarDeleting"},
    {0x00412070, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CPlant_ReturnOne, "CPlant::ReturnOne (slot 6; 0x412070; returns 1)"},
    {0x00411AE0, {0x33, 0xC0, 0x8A, 0x41, 0x4B}, (void *)S4R_CPlant_ReturnByte4B, "CPlant::ReturnByte4B (slot 15; 0x411AE0; returns the byte at +0x4B)"},
    {0x00411BC0, {0xC7, 0x01, 0x5C, 0x2A, 0x5C}, (void *)S4R_CPlant_Destruct, "CPlant::Destruct", true},
    {0x004114A0, {0xA1, 0x64, 0x6C, 0x62, 0x00}, (void *)S4R_CMushroom_ClassWord, "CMushroom::ClassWord"},
    {0x004114B0, {0x56, 0x8B, 0xF1, 0xE8, 0xA8}, (void *)S4R_CMushroom_ScalarDeleting, "CMushroom::ScalarDeleting"},
    {0x00411560, {0xC7, 0x01, 0x10, 0x29, 0x5C}, (void *)S4R_CMushroom_Destruct, "CMushroom::Destruct", true},
    {0x004121B0, {0xA1, 0xA0, 0x6C, 0x62, 0x00}, (void *)S4R_CShadowHerb_ClassWord, "CShadowHerb::ClassWord"},
    {0x004121C0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CShadowHerb_ScalarDeleting, "CShadowHerb::ScalarDeleting"},
    {0x004125F0, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CShadowHerb_ReturnOne, "CShadowHerb::ReturnOne (slot 6; 0x4125F0; returns 1)"},
    {0x00412600, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CShadowHerb_ReturnWord0C, "CShadowHerb::ReturnWord0C (slot 28; 0x412600; returns the word at +0x0C)"},
    {0x004121E0, {0xC7, 0x01, 0xA8, 0x2B, 0x5C}, (void *)S4R_CShadowHerb_Destruct, "CShadowHerb::Destruct", true},
    {0x00412730, {0xA1, 0xC4, 0x6C, 0x62, 0x00}, (void *)S4R_CStone_ClassWord, "CStone::ClassWord"},
    {0x00412740, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CStone_ScalarDeleting, "CStone::ScalarDeleting"},
    {0x00412AB0, {0xB8, 0x20, 0x00, 0x00, 0x00}, (void *)S4R_CStone_ReturnThirtyTwo, "CStone::ReturnThirtyTwo (slot 15; 0x412AB0; returns 32)"},
    {0x00412AA0, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CStone_ReturnWord0C, "CStone::ReturnWord0C (slot 28; 0x412AA0; returns the word at +0x0C)"},
    {0x004127E0, {0x6A, 0xFF, 0x68, 0xB8, 0x1B}, (void *)S4R_CStone_Destruct, "CStone::Destruct", true},
    {0x00410C50, {0xA1, 0x48, 0x6C, 0x62, 0x00}, (void *)S4R_CHive_ClassWord, "CHive::ClassWord"},
    {0x00410C60, {0x56, 0x8B, 0xF1, 0xE8, 0x78}, (void *)S4R_CHive_ScalarDeleting, "CHive::ScalarDeleting"},
    {0x00411260, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CHive_ReturnOne, "CHive::ReturnOne (slot 6; 0x411260; returns 1)"},
    {0x00411960, {0xB8, 0x01, 0x00, 0x00, 0x00}, (void *)S4R_CMushroom_ReturnOne, "CMushroom::ReturnOne (slot 6; 0x411960; returns 1)"},
    {0x00410CE0, {0xC7, 0x01, 0xC4, 0x27, 0x5C}, (void *)S4R_CHive_Destruct, "CHive::Destruct", true},
    /* the open list of the path search (util/MinHeap.cpp): sift up and sift down of the min-heap at 0x8079E0 */
    {0x0051A0D0, {0x8B, 0x54, 0x24, 0x04, 0x53}, (void *)S4R_MinHeap_SiftUp, "util::MinHeap::SiftUp", true},
    {0x0051A120, {0x83, 0xEC, 0x08, 0x8B, 0x54}, (void *)S4R_MinHeap_SiftDown, "util::MinHeap::SiftDown", true},
    /* the CAStar64 path search (game/astar/CAStar64*.cpp): constructors, setups, callbacks, the search and its helpers */
    {0x005186C0, {0xC7, 0x05, 0x00, 0xFE, 0x81}, (void *)S4R_CAStar64Normal_Construct, "CAStar64Normal::Construct"},
    {0x005186E0, {0xC7, 0x05, 0xF0, 0xFD, 0x81}, (void *)S4R_CAStar64Worker_Construct, "CAStar64Worker::Construct", true},
    {0x00518700, {0xC7, 0x05, 0x04, 0xFE, 0x81}, (void *)S4R_CAStar64Catapult_Construct, "CAStar64Catapult::Construct", true},
    {0x00518720, {0xC7, 0x05, 0xD8, 0x79, 0x80}, (void *)S4R_CAStar64Ship_Construct, "CAStar64Ship::Construct", true},
    {0x00519C80, {0xC7, 0x05, 0x3C, 0xFE, 0x81}, (void *)S4R_CAStar64Normal_Setup, "CAStar64Normal::Setup"},
    {0x00519D50, {0xA1, 0xE4, 0x79, 0x81, 0x00}, (void *)S4R_CAStar64Worker_Setup, "CAStar64Worker::Setup"},
    {0x00519E80, {0xC7, 0x05, 0x3C, 0xFE, 0x81}, (void *)S4R_CAStar64Catapult_Setup, "CAStar64Catapult::Setup"},
    {0x00519F20, {0xC7, 0x05, 0x3C, 0xFE, 0x81}, (void *)S4R_CAStar64Ship_Setup, "CAStar64Ship::Setup"},
    {0x00519CA0, {0xA1, 0xF0, 0x1C, 0x68, 0x00}, (void *)S4R_CAStar64Normal_CellPassable, "CAStar64Normal::CellPassable", true},
    {0x00519CB0, {0x56, 0x57, 0x8B, 0xFA, 0x8B}, (void *)S4R_CAStar64Normal_CellCost, "CAStar64Normal::CellCost", true},
    {0x00519DB0, {0x8B, 0x15, 0x24, 0x41, 0x9A}, (void *)S4R_CAStar64Worker_CellPassable, "CAStar64Worker::CellPassable", true},
    {0x00519DE0, {0x56, 0x57, 0x8B, 0xFA, 0x8B}, (void *)S4R_CAStar64Worker_CellCost, "CAStar64Worker::CellCost", true},
    {0x00519EA0, {0x8B, 0x15, 0x9C, 0x29, 0x68}, (void *)S4R_CAStar64Catapult_CellPassable, "CAStar64Catapult::CellPassable", true},
    {0x00519EC0, {0x56, 0x33, 0xF6, 0x83, 0xFA}, (void *)S4R_CAStar64Catapult_CellCost, "CAStar64Catapult::CellCost", true},
    {0x00519F40, {0xA1, 0xC8, 0x94, 0xA0, 0x00}, (void *)S4R_CAStar64Ship_CellPassable, "CAStar64Ship::CellPassable", true},
    {0x00519F60, {0xA1, 0xC8, 0x94, 0xA0, 0x00}, (void *)S4R_CAStar64Ship_CellCost, "CAStar64Ship::CellCost", true},
    {0x005194B0, {0x8B, 0x44, 0x24, 0x0C, 0x83}, (void *)S4R_CAStar64_Search, "CAStar64::Search", true},
    {0x00519920, {0x83, 0xEC, 0x08, 0x8B, 0x4C}, (void *)S4R_CAStar64_SetupWindow, "CAStar64::SetupWindow", true},
    {0x00519B70, {0x57, 0x8B, 0x7C, 0x24, 0x08}, (void *)S4R_CAStar64_VisitedTest, "CAStar64::VisitedTest", true},
    {0x00519B10, {0x56, 0x8B, 0x35, 0xE8, 0xF9}, (void *)S4R_CAStar64_BackStep, "CAStar64::BackStep", true},
    {0x0051BCA0, {0x56, 0x57, 0x8B, 0xC1, 0x8B}, (void *)S4R_HexDistance, "game::map::HexDistance"},
    /* the path-building callbacks of AStarTiling::FindPath (game/astar/AStarTilingPaths.cpp) */
    {0x00519090, {0xA1, 0x10, 0xFE, 0x81, 0x00}, (void *)S4R_AStarTiling_PathDefaultConstruct, "AStarTiling::PathDefaultConstruct", true},
    {0x005192A0, {0xA1, 0x10, 0xFE, 0x81, 0x00}, (void *)S4R_AStarTiling_PathGoalOnly, "AStarTiling::PathGoalOnly"},
    {0x005192E0, {0x53, 0x56, 0x8B, 0x35, 0x10}, (void *)S4R_AStarTiling_PathSkipFlagged, "AStarTiling::PathSkipFlagged"},
    {0x00519340, {0xA1, 0x10, 0xFE, 0x81, 0x00}, (void *)S4R_AStarTiling_PathCoastConstruct, "AStarTiling::PathCoastConstruct"},
    {0x00519160, {0x83, 0xEC, 0x08, 0xA1, 0x10}, (void *)S4R_AStarTiling_PathBudgetConstruct, "AStarTiling::PathBudgetConstruct", true},
    {0x00518730, {0xB8, 0x50, 0x10, 0x08, 0x00}, (void *)S4R_AStarTiling_FindPath, "AStarTiling::FindPath"},
    /* the path search with its callback per cell (game/astar/AStarTilingEnumerate.cpp); FindPath itself stays original */
    {0x00519F80, {0x8B, 0x44, 0x24, 0x10, 0x8B}, (void *)S4R_EnumeratePath, "AStarTiling::EnumeratePath"},
    /* the heap helpers of AStarTiling::FindPath: the same code as the open list's SiftUp and SiftDown (0x51A0D0, 0x51A120) */
    {0x0051A010, {0x8B, 0x54, 0x24, 0x04, 0x53}, (void *)S4R_MinHeap_SiftUp, "AStarTiling::HeapSiftUp", true},
    {0x0051A060, {0x83, 0xEC, 0x08, 0x8B, 0x54}, (void *)S4R_MinHeap_SiftDown, "AStarTiling::HeapSiftDown", true},
    /* the cost and distance callbacks of AStarTiling::FindPath (game/astar/AStarTilingCosts.cpp) */
    {0x00518F20, {0x8D, 0x14, 0x92, 0x8D, 0x04}, (void *)S4R_AStarTiling_DistanceFast, "AStarTiling::TileDistance", true},
    {0x00518F80, {0x56, 0x8B, 0xF2, 0xE8, 0x98}, (void *)S4R_AStarTiling_DistanceScaled, "AStarTiling::TileDistanceScaled", true},
    {0x00518FF0, {0x56, 0x8B, 0xF2, 0xE8, 0x28}, (void *)S4R_AStarTiling_DistanceMode, "AStarTiling::TileDistanceMode"},
    {0x00519050, {0x56, 0x8B, 0xF2, 0xE8, 0xC8}, (void *)S4R_AStarTiling_DistanceQuarter, "AStarTiling::TileDistanceQuarter"},
    {0x005193C0, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_AStarTiling_ZeroCost, "AStarTiling::ZeroCost"},
    {0x005193D0, {0x83, 0xE9, 0x00, 0x74, 0x24}, (void *)S4R_AStarTiling_KindCost, "AStarTiling::KindCost"},
    {0x00519400, {0x83, 0xF9, 0x05, 0x77, 0x6A}, (void *)S4R_AStarTiling_DirectionCost, "AStarTiling::DirectionCost"},
    /* notify filter (game/simulation/CNotifyExceptMushroomfarmer.cpp): slot 0 of the class */
    {0x0042E700, {0x8B, 0x44, 0x24, 0x04, 0x80}, (void *)S4R_CNotifyExceptMushroomfarmer_Filter, "CNotifyExceptMushroomfarmer::Filter"},
    /* remaining infrastructure (docs/open-points.md, section 3.6): CBBObject, CPlayerGameData, CStatisticArchive, CMessageStack(s) and CSystemEventHandler dtors */
    {0x004A3010, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CBBObject_ScalarDeleting, "CBBObject::ScalarDeleting (slot 0)"},
    {0x004B89B0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CPlayerGameData_Load, "CPlayerGameData::Load (slot 0)"},
    {0x004B89F0, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CPlayerGameData_Save, "CPlayerGameData::Save (slot 1)"},
    {0x004B8A30, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CPlayerGameData_ResetSlotList, "CPlayerGameData::ResetSlotList"},
    {0x004B8AB0, {0x53, 0x8B, 0xD9, 0x56, 0x57}, (void *)S4R_CPlayerGameData_AppendSlot, "CPlayerGameData::AppendSlot"},
    {0x004B8B10, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CPlayerGameData_RemoveSlot, "CPlayerGameData::RemoveSlot"},
    /* CPlayerManager (game/CPlayerManager.cpp): the save part of the player table, slots 0 and 1 */
    {0x004F1430, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CPlayerManager_Load, "CPlayerManager::Load (slot 0)"},
    {0x004F14B0, {0x8B, 0x0D, 0x7C, 0x20, 0x7D}, (void *)S4R_CPlayerManager_Save, "CPlayerManager::Save (slot 1)"},
    {0x004B8930, {0x53, 0x8B, 0x5C, 0x24, 0x10}, (void *)S4R_CPlayerGameData_LoadBlock, "CPlayerGameData::LoadBlock", true},
    {0x004B8980, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CPlayerGameData_SaveBlock, "CPlayerGameData::SaveBlock", true},
    {0x004BA960, {0x8B, 0xD1, 0x56, 0x57, 0x33}, (void *)S4R_CStatisticArchive_Init, "CStatisticArchive::Init (constructor)"},
    {0x004BAA10, {0xC7, 0x01, 0x00, 0x7E, 0x5D}, (void *)S4R_CStatisticArchive_SetVtableOnly, "CStatisticArchive::SetVtableOnly"},
    {0x004BAA20, {0x83, 0xEC, 0x14, 0x56, 0x8B}, (void *)S4R_CStatisticArchive_Load, "CStatisticArchive::Load (slot 0)"},
    {0x004BAAE0, {0x83, 0xEC, 0x14, 0x56, 0x8B}, (void *)S4R_CStatisticArchive_Save, "CStatisticArchive::Save (slot 1)"},
    {0x0057D4F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMessageStack_ScalarDeleting, "CMessageStack::ScalarDeleting (slot 0)"},
    {0x0057D510, {0x53, 0x55, 0x85, 0xC9, 0x57}, (void *)S4R_CMessageStack_DestructBody, "CMessageStack::DestructBody", true},
    {0x0057DD60, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMessageStacks_ScalarDeleting, "CMessageStacks::ScalarDeleting (slot 0)"},
    {0x0057DD80, {0x51, 0x55, 0x57, 0x8B, 0xF9}, (void *)S4R_CMessageStacks_DestructBody, "CMessageStacks::DestructBody", true},
    {0x004E9F10, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CSystemEventHandler_ScalarDeleting, "CSystemEventHandler::ScalarDeleting (slot 1)"},
    {0x004EAA00, {0xC7, 0x01, 0x40, 0xC6, 0x5D}, (void *)S4R_CSystemEventHandler_DestructBody, "CSystemEventHandler::DestructBody", true},
    {0x00429520, {0x56, 0x8B, 0xF1, 0x57, 0x66}, (void *)S4R_IBuildingRole_AcquireTarget, "IBuildingRole::AcquireTarget (vtable slot 30; 0x429520)"},
    {0x00429670, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_IBuildingRole_ReleaseTarget, "IBuildingRole::ReleaseTarget (vtable slot 25; 0x429670)"},
    {0x00429800, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_IBuildingRole_DepositGoods, "IBuildingRole::DepositGoods (vtable slot 24; 0x429800)"},
    {0x004352E0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CMineRole_StartObjectTask, "CMineRole::StartObjectTask (0x4352E0)"},
    {0x00435560, {0x53, 0x8B, 0xD9, 0x55, 0x56}, (void *)S4R_CMineRole_FindIdForKey, "CMineRole::FindIdForKey (0x435560)"},
    {0x0043A310, {0x53, 0x56, 0x57, 0x8B, 0xF1}, (void *)S4R_CStorageBuildingRole_Slot8, "CStorageBuildingRole::Slot8 (0x43A310)"},
    {0x0043A6F0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CStorageBuildingRole_FindPileIdForKey, "CStorageBuildingRole::FindPileIdForKey (0x43A6F0)"},
    {0x0041C660, {0x53, 0x56, 0x57, 0x8B, 0xD9}, (void *)S4R_CTradePileRole_Slot10, "CTradePileRole::Slot10 (0x41C660)"},
    {0x0041C780, {0x56, 0x57, 0x8B, 0xF9, 0xE8}, (void *)S4R_CTradePileRole_Slot2, "CTradePileRole::Slot2 (0x41C780)"},
    {0x0041C830, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CTradePileRole_Slot3, "CTradePileRole::Slot3 (0x41C830)"},
    {0x0041C950, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CTradePileRole_Slot15, "CTradePileRole::Slot15 (0x41C950)"},
    {0x0041CA50, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CTradePileRole_Slot18, "CTradePileRole::Slot18 (0x41CA50)"},
    {0x0041CC50, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CTradePileRole_Slot14, "CTradePileRole::Slot14 (0x41CC50)"},
    {0x0044A220, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CFreeWorkerRole_ScalarDeleting, "CFreeWorkerRole::ScalarDeleting (0x44A220)"},
    {0x0044B640, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGardenerRole_ScalarDeleting, "CGardenerRole::ScalarDeleting (0x44B640)"},
    {0x0044C960, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGeologistRole_ScalarDeleting, "CGeologistRole::ScalarDeleting (0x44C960)"},
    {0x0044E4B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CHJBRole_ScalarDeleting, "CHJBRole::ScalarDeleting (0x44E4B0)"},
    {0x0044E510, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSquadLeaderRole_ScalarDeleting, "CSquadLeaderRole::ScalarDeleting (0x44E510)"},
    {0x00450590, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMushroomFarmerRole_ScalarDeleting, "CMushroomFarmerRole::ScalarDeleting (0x450590)"},
    {0x00450E40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CPioneerRole_ScalarDeleting, "CPioneerRole::ScalarDeleting (0x450E40)"},
    {0x0045B2B0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CSoldierRole_ScalarDeleting, "CSoldierRole::ScalarDeleting (0x45B2B0)"},
    {0x004468A0, {0x56, 0x8B, 0xF1, 0xE8, 0x38}, (void *)S4R_CDarkGardenerRole_ScalarDeleting, "CDarkGardenerRole::ScalarDeleting (0x4468A0)"},
    {0x0044E4D0, {0xC7, 0x01, 0x30, 0x77, 0x5C}, (void *)S4R_CHJBRole_DestructorBody, "CHJBRole::DestructorBody (0x44E4D0)"},
    {0x0044E530, {0xC7, 0x01, 0x30, 0x77, 0x5C}, (void *)S4R_CSquadLeaderRole_DestructorBody, "CSquadLeaderRole::DestructorBody (0x44E530)"},
    {0x00453400, {0x8B, 0x49, 0x64, 0x8B, 0x54}, (void *)S4R_CSettler_RoleSlot24, "CSettler::RoleSlot24 (0x453400)"},
    {0x00453410, {0x8B, 0x49, 0x64, 0x8B, 0x54}, (void *)S4R_CSettler_RoleSlot25, "CSettler::RoleSlot25 (0x453410)"},
    {0x00453420, {0x8B, 0x49, 0x64, 0x8B, 0x54}, (void *)S4R_CSettler_RoleSlot26, "CSettler::RoleSlot26 (0x453420)"},
    {0x00453450, {0x8B, 0xC1, 0x56, 0x8B, 0x74}, (void *)S4R_CSettler_RoleSlot14ForSettler, "CSettler::RoleSlot14ForSettler (0x453450)"},
    {0x00453FB0, {0x56, 0x8B, 0xF1, 0xF7, 0x46}, (void *)S4R_CSettler_SetGoal, "CSettler::SetGoal (0x453FB0)"},
    {0x00454720, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CSettler_ReleaseKindFlag, "CSettler::ReleaseKindFlag (0x454720)"},
    {0x00454760, {0x8B, 0x49, 0x64, 0x8B, 0x54}, (void *)S4R_CSettler_KindObjectId, "CSettler::KindObjectId (0x454760)"},
    {0x004539D0, {0x56, 0x8B, 0xF1, 0x57, 0xBF}, (void *)S4R_CSettler_ReleaseFromWorld, "CSettler::ReleaseFromWorld (0x4539D0)"},
    {0x00410F40, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CHive_StepAndDraw, "CHive::StepAndDraw (slot 5; 0x410F40)"},
    {0x004111B0, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_CHive_RollSequence, "CHive::RollSequence (0x4111B0)"},
    {0x00411790, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CMushroom_StepAndDraw, "CMushroom::StepAndDraw (slot 5; 0x411790)"},
    {0x00411900, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CMushroom_AdvanceFrames, "CMushroom::AdvanceFrames (0x411900)"},
    {0x00411E20, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CPlant_StepAndDraw, "CPlant::StepAndDraw (slot 5; 0x411E20)"},
    {0x00412410, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CShadowHerb_StepAndDraw, "CShadowHerb::StepAndDraw (slot 5; 0x412410)"},
    {0x00412A10, {0x51, 0x53, 0x56, 0x8B, 0xF1}, (void *)S4R_CStone_CountDown, "CStone::CountDown (0x412A10)"},
    {0x00412F20, {0xA1, 0x04, 0x2A, 0xA3, 0x00}, (void *)S4R_CTree_StepAndDraw, "CTree::StepAndDraw (slot 5; 0x412F20)"},
    {0x004131A0, {0x56, 0x8B, 0xF1, 0x80, 0x7E}, (void *)S4R_CTree_AdvanceStage, "CTree::AdvanceStage (0x4131A0)"},
    {0x00413220, {0x8B, 0x01, 0x6A, 0x01, 0xFF}, (void *)S4R_CTree_ForwardStep, "CTree::ForwardStep (0x413220)"},
    {0x0042DA30, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CCastleRole_StepAndDraw, "CCastleRole::StepAndDraw (slot 5; 0x42DA30)"},
    {0x00432C00, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CMilitaryBuildingRole_Slot3, "CMilitaryBuildingRole::Slot3 (0x432C00)"},
    {0x00432F80, {0x33, 0xC0, 0x56, 0x66, 0x8B}, (void *)S4R_CMilitaryBuildingRole_Slot10, "CMilitaryBuildingRole::Slot10 (0x432F80)"},
    {0x00432FD0, {0x33, 0xC0, 0x66, 0x8B, 0x41}, (void *)S4R_CMilitaryBuildingRole_Slot11, "CMilitaryBuildingRole::Slot11 (0x432FD0)"},
    {0x00433000, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CMilitaryBuildingRole_Slot25, "CMilitaryBuildingRole::Slot25 (0x433000)"},
    {0x00433070, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CMilitaryBuildingRole_Slot29, "CMilitaryBuildingRole::Slot29 (0x433070)"},
    {0x00433340, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_CMilitaryBuildingRole_Slot20, "CMilitaryBuildingRole::Slot20 (0x433340)"},
    {0x004341C0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CMilitaryBuildingRole_Slot23, "CMilitaryBuildingRole::Slot23 (0x4341C0)"},
    {0x00434750, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CMilitaryBuildingRole_Slot31, "CMilitaryBuildingRole::Slot31 (0x434750)"},
    {0x00445160, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CCarrierRole_DeletingDestructor, "CCarrierRole::DeletingDestructor (0x445160)"},
    {0x00445450, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CCarrierRole_Assign, "CCarrierRole::Assign (0x445450)"},
    {0x00445510, {0x56, 0x8B, 0xF1, 0x57, 0x80}, (void *)S4R_CCarrierRole_RandomGoal, "CCarrierRole::RandomGoal (0x445510)"},
    {0x00445800, {0x0F, 0xBE, 0x41, 0x04, 0x83}, (void *)S4R_CCarrierRole_AdvanceFrame, "CCarrierRole::AdvanceFrame (0x445800)"},
    {0x004465E0, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CCarrierRole_SetWordByIndex, "CCarrierRole::SetWordByIndex (0x4465E0)"},
    {0x00446640, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CCarrierRole_GetWordByIndex, "CCarrierRole::GetWordByIndex (0x446640)"},
    {0x004485E0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDonkeyRole_CheckTarget, "CDonkeyRole::CheckTarget (0x4485E0)"},
    {0x00448A90, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CDonkeyRole_QueueStep, "CDonkeyRole::QueueStep (0x448A90)"},
    {0x0043B3D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CTradingBuildingRole_ScalarDeleting, "CTradingBuildingRole::ScalarDeleting (0x43B3D0)"},
    {0x0043CA70, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CTradingBuildingRole_StepAndDraw, "CTradingBuildingRole::StepAndDraw (slot 5; 0x43CA70)"},
    {0x0043C0B0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTradingBuildingRole_Slot7, "CTradingBuildingRole::Slot7 (0x43C0B0)"},
    {0x0043C100, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CTradingBuildingRole_Slot8, "CTradingBuildingRole::Slot8 (0x43C100)"},
    {0x004415A0, {0x56, 0x8B, 0xF1, 0xE8, 0x88}, (void *)S4R_CTradingBuildingRole_Slot11, "CTradingBuildingRole::Slot11 (0x4415A0)"},
    {0x0043C2B0, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CTradingBuildingRole_Slot14, "CTradingBuildingRole::Slot14 (0x43C2B0)"},
    {0x0043C440, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CTradingBuildingRole_Slot17, "CTradingBuildingRole::Slot17 (0x43C440)"},
    {0x00441640, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CTradingBuildingRole_Slot23, "CTradingBuildingRole::Slot23 (0x441640)"},
    {0x0042FE10, {0x55, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CFarmBuildingRole_Slot6, "CFarmBuildingRole::Slot6 (vtable slot 6; 0x42FE10)"},
    {0x0042FF50, {0x56, 0x8B, 0xF1, 0x8B, 0x4C}, (void *)S4R_CFarmBuildingRole_Slot19, "CFarmBuildingRole::Slot19 (vtable slot 19; 0x42FF50)"},
    {0x004306A0, {0x55, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CGatherBuildingRole_Slot6, "CGatherBuildingRole::Slot6 (vtable slot 6; 0x4306A0)"},
    {0x00442DB0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CWorkshopBuildingRole_Slot6, "CWorkshopBuildingRole::Slot6 (vtable slot 6; 0x442DB0)"},
    {0x00444070, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CWorkUpBuildingRole_Slot6, "CWorkUpBuildingRole::Slot6 (vtable slot 6; 0x444070)"},
    {0x00436370, {0x83, 0xEC, 0x10, 0x55, 0x8B}, (void *)S4R_CProductionBuildingRole_Slot6, "CProductionBuildingRole::Slot6 (vtable slot 6; 0x436370)"},
    {0x00450850, {0x0F, 0xBE, 0x41, 0x04, 0x83}, (void *)S4R_CMushroomFarmerRole_Update, "CMushroomFarmerRole::Update (vtable slot 8; 0x450850)"},
    {0x00450280, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CHunterRole_QueueStep, "CHunterRole::QueueStep (vtable slot 9; 0x450280)"},
    {0x0048EE30, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CDarkTribe_Slot6, "CDarkTribe::Slot6 (vtable slot 6; 0x48EE30)"},
    {0x0048F2D0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDarkTribe_Slot2, "CDarkTribe::Slot2 (vtable slot 2; 0x48F2D0)"},
    {0x0048F640, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CDarkTribe_Slot4, "CDarkTribe::Slot4 (vtable slot 4; 0x48F640)"},
    {0x0044CD50, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CGeologistRole_ResetQueue, "CGeologistRole::ResetQueue (vtable slot 3; 0x44CD50)"},
    {0x0044D1B0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CGeologistRole_ReleaseStep, "CGeologistRole::ReleaseStep (vtable slot 9; 0x44D1B0)"},
    {0x00451600, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPioneerRole_ReleaseStep, "CPioneerRole::ReleaseStep (vtable slot 9; 0x451600)"},
    {0x004FAEA0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoManager_Slot81, "game::ecosector::CEcoManager (slot 81)"},
    {0x004F8E10, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot30, "game::ecosector::CEcoManager (slot 30)"},
    {0x00449A30, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CDoorRole_ScalarDeleting, "CDoorRole::ScalarDeleting (vtable slot 2; 0x449A30)"},
    {0x0041E030, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CBarrackRole_StepAndDraw, "CBarrackRole::StepAndDraw (slot 5; 0x41E030)"},
    {0x00431A10, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CManakopterHallRole_StepAndDraw, "CManakopterHallRole::StepAndDraw (slot 5; 0x431A10)"},
    {0x0044B0B0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CFreeWorkerRole_QueueStep, "CFreeWorkerRole::QueueStep (vtable slot 9; 0x44B0B0)"},
    {0x00446C80, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CDarkGardenerRole_StateSwitch, "CDarkGardenerRole::StateSwitch (vtable slot 7; 0x446C80)"},
    {0x0044BB70, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CGardenerRole_StateSwitch, "CGardenerRole::StateSwitch (vtable slot 7; 0x44BB70)"},
    {0x004F1D80, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, (void *)S4R_CRandomMaps_ScalarDeletingDtor, "CRandomMaps::ScalarDeletingDtor (vtable slot 16; 0x4F1D80)"},
    {0x004F1DC0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CRandomMaps_ReleaseOwned, "CRandomMaps::ReleaseOwned (vtable slot 1; 0x4F1DC0)"},
    {0x004F1EE0, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CRandomMaps_RunGenerator, "CRandomMaps::RunGenerator (vtable slot 2; 0x4F1EE0)"},
    {0x004F2220, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CRandomMaps_ForwardToSlot5, "CRandomMaps::ForwardToSlot5 (vtable slot 4; 0x4F2220)"},
    {0x004F26B0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CRandomMaps_Slot8, "CRandomMaps::Slot8 (vtable slot 8; 0x4F26B0)"},
    {0x004F1730, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CMapGeneratorHost_ScalarDeletingDtor, "CMapGeneratorHost::ScalarDeletingDtor (vtable slot 9; 0x4F1730)"},
    {0x004F1860, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CMapGeneratorHost_Init, "CMapGeneratorHost::Init (vtable slot 1; 0x4F1860)"},
    {0x004F1930, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CMapGeneratorHost_MarkCellsByKindTable, "CMapGeneratorHost::MarkCellsByKindTable (vtable slot 2; 0x4F1930)"},
    {0x0044E690, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CHJBRole_Slot3, "CHJBRole::Slot3 (vtable slot 3; 0x44E690)"},
    {0x0045D310, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CSquadLeaderRole_BeginWalk, "CSquadLeaderRole::BeginWalk (vtable slot 11; 0x45D310)"},
    {0x0045D340, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CSquadLeaderRole_UpdateField70, "CSquadLeaderRole::UpdateField70 (vtable slot 7; 0x45D340)"},
    {0x0045D370, {0x8B, 0x44, 0x24, 0x0C, 0x56}, (void *)S4R_CSquadLeaderRole_MixinInit, "CSquadLeaderRole::MixinInit (secondary slot 0; 0x45D370)"},
    {0x0045CF80, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CSoldierRole_SecondarySlot4, "CSoldierRole::SecondarySlot4 (secondary slot 4; 0x45CF80)"},
    {0x0045D520, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CSquadLeaderRole_MixinSlot4, "CSquadLeaderRole::MixinSlot4 (secondary slot 4; 0x45D520)"},
    {0x00520620, {0x83, 0xEC, 0x18, 0x56, 0x8B}, (void *)S4R_CTiling_ProbeEdgeCells, "CTiling::ProbeEdgeCells (vtable slot 20; 0x520620)"},
    {0x005226C0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CTiling_ExcludeCellRing, "CTiling::ExcludeCellRing (vtable slot 3; 0x5226C0)"},
    {0x00522750, {0xA1, 0x34, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_SetCellBit9, "CTiling::SetCellBit9 (vtable slot 4; 0x522750)"},
    {0x005228D0, {0x51, 0xA1, 0x34, 0x41, 0x9A}, (void *)S4R_CTiling_ClearExcludedCellRing, "CTiling::ClearExcludedCellRing (vtable slot 5; 0x5228D0)"},
    {0x005229C0, {0xA1, 0x34, 0x41, 0x9A, 0x00}, (void *)S4R_CTiling_ClearCellBit9, "CTiling::ClearCellBit9 (vtable slot 6; 0x5229C0)"},
    {0x00523180, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CTiling_ReinitFromGlobals, "CTiling::ReinitFromGlobals (vtable slot 19; 0x523180)"},
    {0x004E4B20, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CLogicRingBuffer_DrainSaved, "CLogicRingBuffer::DrainSaved (vtable slot 1; 0x4E4B20)"},
    {0x004E4B90, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CLogicRingBuffer_DeletingDestructor, "CLogicRingBuffer::DeletingDestructor (vtable slot 0; 0x4E4B90)"},
    {0x004E72A0, {0x56, 0x57, 0x8B, 0xF9, 0x33}, (void *)S4R_CRingBuffer_CEvn_Logic_PutTailEntry, "CRingBuffer<CEvn_Logic>::PutTailEntry (vtable slot 1; 0x4E72A0)"},
    {0x004E7390, {0x8B, 0x41, 0x10, 0x8B, 0x51}, (void *)S4R_CRingBuffer_CEvn_Logic_TakeSavedEntry, "CRingBuffer<CEvn_Logic>::TakeSavedEntry (vtable slot 6; 0x4E7390)"},
    {0x00410FC0, {0x56, 0x57, 0x8B, 0xF1, 0xBF}, (void *)S4R_CHive_LogicUpdate, "CHive::LogicUpdate (vtable slot 25; 0x410FC0)"},
    {0x00411810, {0x56, 0x8B, 0xF1, 0x8A, 0x46}, (void *)S4R_CMushroom_LogicUpdate, "CMushroom::LogicUpdate (vtable slot 25; 0x411810)"},
    {0x00411EA0, {0x53, 0x56, 0x8B, 0xF1, 0x8A}, (void *)S4R_CPlant_LogicUpdate, "CPlant::LogicUpdate (vtable slot 25; 0x411EA0)"},
    {0x004124A0, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CShadowHerb_LogicUpdate, "CShadowHerb::LogicUpdate (vtable slot 25; 0x4124A0)"},
    {0x00412FB0, {0x53, 0x56, 0x8B, 0xF1, 0x8A}, (void *)S4R_CTree_LogicUpdate, "CTree::LogicUpdate (vtable slot 25; 0x412FB0)"},
    {0x0041A890, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_QueueStepSlot16, "CPile::QueueStepSlot16 (vtable slot 16; 0x41A890)"},
    {0x0046D9B0, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CVikingWarShip_NoOpArg, "CVikingWarShip::NoOpArg (vtable slot 39; 0x46D9B0)"},
    {0x0046DAB0, {0xA1, 0xAC, 0x78, 0x5D, 0x00}, (void *)S4R_CVikingWarShip_CompareOwnerStat, "CVikingWarShip::CompareOwnerStat (vtable slot 51; 0x46DAB0)"},
    {0x0046DAE0, {0xA1, 0xAC, 0x78, 0x5D, 0x00}, (void *)S4R_CVikingWarShip_OwnerStatShare, "CVikingWarShip::OwnerStatShare (vtable slot 52; 0x46DAE0)"},
    {0x0046DB10, {0x33, 0xC0, 0x8A, 0x41, 0x20}, (void *)S4R_CVikingWarShip_OwnerStatValue, "CVikingWarShip::OwnerStatValue (vtable slot 53; 0x46DB10)"},
    {0x0046DA80, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CVikingWarShip_Save, "CVikingWarShip::Save (vtable slot 1; 0x46DA80)"},
    {0x0046DC50, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CMayaWarShip_Save, "CMayaWarShip::Save (vtable slot 1; 0x46DC50)"},
    {0x0046DDA0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTrojanWarShip_Save, "CTrojanWarShip::Save (vtable slot 1; 0x46DDA0)"},
    {0x0046D920, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CRomanWarShip_Save, "CRomanWarShip::Save (vtable slot 1; 0x46D920)"},
    {0x0046D860, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CRomanWarShip_DeletingDestructor, "CRomanWarShip::DeletingDestructor (vtable slot 2; 0x46D860)"},
    {0x004075C0, {0x2B, 0x49, 0xFC, 0xE9, 0xC8}, (void *)S4R_CFileEx_Slot0, "CFileEx vtable slot 0 (0x4075C0; thunk)"},
    {0x004075D0, {0x2B, 0x49, 0xFC, 0xE9, 0x78}, (void *)S4R_CFileEx_Slot1, "CFileEx vtable slot 1 (0x4075D0; thunk)"},
    {0x004075E0, {0x2B, 0x49, 0xFC, 0xE9, 0xE8}, (void *)S4R_CFileEx_Slot2, "CFileEx vtable slot 2 (0x4075E0; thunk)"},
    {0x004075F0, {0x2B, 0x49, 0xFC, 0xE9, 0xA8}, (void *)S4R_CFileEx_Slot3, "CFileEx vtable slot 3 (0x4075F0; thunk)"},
    {0x00407600, {0x2B, 0x49, 0xFC, 0xE9, 0xD8}, (void *)S4R_CFileEx_Slot4, "CFileEx vtable slot 4 (0x407600; thunk)"},
    {0x00407610, {0x2B, 0x49, 0xFC, 0xE9, 0x58}, (void *)S4R_CFileEx_Slot5, "CFileEx vtable slot 5 (0x407610; thunk)"},
    {0x00407620, {0x2B, 0x49, 0xFC, 0xE9, 0x38}, (void *)S4R_CFileEx_Slot6, "CFileEx vtable slot 6 (0x407620; thunk)"},
    {0x00407630, {0x2B, 0x49, 0xFC, 0x83, 0xE9}, (void *)S4R_CFileEx_Slot7, "CFileEx vtable slot 7 (0x407630; thunk)"},
    {0x00407640, {0x2B, 0x49, 0xFC, 0xE9, 0x88}, (void *)S4R_CFileEx_Slot8, "CFileEx vtable slot 8 (0x407640; thunk)"},
    {0x00407650, {0x2B, 0x49, 0xFC, 0xE9, 0x58}, (void *)S4R_CFileEx_Slot9, "CFileEx vtable slot 9 (0x407650; thunk)"},
    {0x00403AE0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_IFSNode_ScalarDeleting, "io::IFSNode::ScalarDeleting (vtable slot 6; 0x403AE0)"},
    {0x00403B10, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)S4R_CFile_Slot5, "io::CFile::CallSlot2OfArgument (vtable slot 5; 0x403B10)"},
    {0x004B30A0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_TStaticConfigIntArray_DeletingDestructor, "TStaticConfigIntArray<7>::DeletingDestructor (slot 9; 0x4B30A0)"},
    {0x0048B410, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_TStaticConfigIntArray_DeletingDestructor, "TStaticConfigIntArray<5>::DeletingDestructor (slot 9; 0x48B410)"},
    {0x004F0950, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_TStaticConfigIntArray_DeletingDestructor, "TStaticConfigIntArray<3>::DeletingDestructor (slot 9; 0x4F0950)"},
    {0x004B7950, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_TStaticConfigIntArray_ReturnDataAddress, "TStaticConfigIntArray<7>::ReturnDataAddress (slot 4; 0x4B7950)"},
    {0x004B7960, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_TStaticConfigIntArray_ReturnDataAddress, "TStaticConfigIntArray<7>::ReturnDataAddress (slot 3; 0x4B7960)"},
    {0x004F0C70, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_TStaticConfigIntArray_ReturnDataAddress, "TStaticConfigIntArray<3>::ReturnDataAddress (slot 4; 0x4F0C70)"},
    {0x004F0C80, {0x8D, 0x41, 0x08, 0xC3, 0x90}, (void *)S4R_TStaticConfigIntArray_ReturnDataAddress, "TStaticConfigIntArray<3>::ReturnDataAddress (slot 3; 0x4F0C80)"},
    {0x004F9570, {0x8B, 0x44, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot44, "game::ecosector::CEcoManager (slot 44; 0x4F9570)"},
    {0x004F9DB0, {0x8B, 0x4C, 0x24, 0x0C, 0x8B}, (void *)S4R_CEcoManager_Slot51, "game::ecosector::CEcoManager (slot 51; 0x4F9DB0)"},
    {0x004F75B0, {0x8A, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CEcoManager_BaseDeletingDtor, "game::ecosector::CEcoManager (IAIEcoManager slot 1; 0x4F75B0)"},
    {0x0040D8F0, {0x56, 0x8B, 0xF1, 0xE8, 0xB8}, (void *)S4R_IAnimatedEntity_ScalarDeleting, "IAnimatedEntity::ScalarDeleting (vtable slot 2; 0x40D8F0)"},
    {0x0046E970, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_IFlyingEntity_ScalarDeleting, "IFlyingEntity::ScalarDeleting (0x46E970)"},
    {0x004A3030, {0x56, 0x8B, 0xF1, 0xE8, 0x28}, (void *)S4R_CEffects_SecondaryScalarDeleting, "CEffects::SecondaryScalarDeleting (0x4A3030)"},
    {0x0041BFE0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_IPileRole_Slot15, "IPileRole::Slot15 (0x41BFE0)"},
    {0x00464940, {0xA1, 0xAC, 0x78, 0x5D, 0x00}, (void *)S4R_CVikingCatapult_CompareOwnerStat, "CVikingCatapult::CompareOwnerStat (0x464940)"},
    {0x00464970, {0xA1, 0xAC, 0x78, 0x5D, 0x00}, (void *)S4R_CVikingCatapult_OwnerStatShare, "CVikingCatapult::OwnerStatShare (0x464970)"},
    {0x0046DB80, {0xB8, 0x08, 0x00, 0x00, 0x00}, (void *)S4R_CMayaWarShip_ReturnEight, "CMayaWarShip::ReturnEight (0x46DB80)"},
    {0x004C5230, {0x56, 0x8B, 0xF1, 0xE8, 0x08}, (void *)S4R_CStateGame_DeletingDestructor, "CStateGame::DeletingDestructor (0x4C5230)"},
    {0x004E3CC0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_MissionCD_DeletingDestructor, "CMissionCD::DeletingDestructor (0x4E3CC0)"},
    {0x004E3D40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_AddOn_DeletingDestructor, "CAddOn::DeletingDestructor (0x4E3D40)"},
    {0x004E3DC0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_MissionCD2_DeletingDestructor, "CMissionCD2::DeletingDestructor (0x4E3DC0)"},
    {0x004E3E40, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_MissionCD3_DeletingDestructor, "CMissionCD3::DeletingDestructor (0x4E3E40)"},
    {0x004E3F30, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_MissionCD_ExtraCDReset, "CMissionCD::ExtraCDReset (0x4E3F30)"},
    {0x004E1920, {0x53, 0x55, 0x8B, 0x2D, 0x64}, (void *)S4R_CInstallationInfo_CheckInstallation, "CInstallationInfo::CheckInstallation (0x4E1920)"},
    {0x004E3B90, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CS4ErrorException_CopyTextTo, "CS4ErrorException::CopyTextTo (0x4E3B90)"},
    {0x004B8D60, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CStatistic_Load, "CStatistic::Load (0x4B8D60)"},
    {0x004B8DE0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CStatistic_Save, "CStatistic::Save (0x4B8DE0)"},
    {0x0045CD60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSoldierRole_SecondarySlot1, "CSoldierRole::SecondarySlot1 (0x45CD60)"},
    {0x0045CFB0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CSoldierRole_SecondarySlot2, "CSoldierRole::SecondarySlot2 (0x45CFB0)"},
    {0x00452BB0, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_CSaboteurRole_MixinSlot3, "CSaboteurRole::MixinSlot3 (0x452BB0)"},
    {0x00452AE0, {0xA1, 0xC0, 0x26, 0xA3, 0x00}, (void *)S4R_CSaboteurRole_Slot6, "CSaboteurRole::Slot6 (0x452AE0)"},
    {0x0045D3A0, {0x83, 0xEC, 0x08, 0x53, 0x56}, (void *)S4R_CSquadLeaderRole_MixinSlot1, "CSquadLeaderRole::MixinSlot1 (0x45D3A0)"},
    {0x0045D4C0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CSquadLeaderRole_MixinSlot2, "CSquadLeaderRole::MixinSlot2 (0x45D4C0)"},
    {0x0045D4F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CSquadLeaderRole_MixinSlot3, "CSquadLeaderRole::MixinSlot3 (0x45D4F0)"},
    {0x004A48E0, {0x85, 0xC9, 0x74, 0x0A, 0x8B}, (void *)S4R_CFutureEvents_DeleteSubobjectAt4, "CFutureEvents::DeleteSubobjectAt4 (0x4A48E0)"},
    {0x004A4C50, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CFutureEvents_Load, "CFutureEvents::Load (0x4A4C50)"},
    {0x004A4D20, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CFutureEvents_Save, "CFutureEvents::Save (0x4A4D20)"},
    {0x00573970, {0xA1, 0x70, 0x12, 0xA3, 0x00}, (void *)S4R_CGame_InitNetwork_PumpFrame, "CGame_InitNetwork::PumpFrame (0x573970)"},
    {0x005739B0, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CGame_InitNetwork_HandleMessage, "CGame_InitNetwork::HandleMessage (0x5739B0)"},
    {0x004E2350, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CClipboard_SetFromString, "CClipboard::SetFromString (0x4E2350)"},
    {0x004E22D0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CClipboard_SetText, "CClipboard::SetText (0x4E22D0)"},
    {0x004E2370, {0x51, 0x8B, 0x44, 0x24, 0x0C}, (void *)S4R_CClipboard_GetText, "CClipboard::GetText (0x4E2370)"},
    {0x00408970, {0xB8, 0x30, 0x68, 0x62, 0x00}, (void *)S4R_SerialError_What, "CPersistence::SerialError::What (0x408970)"},
    {0x00408980, {0xB8, 0x58, 0x68, 0x62, 0x00}, (void *)S4R_BadClassID_What, "CPersistence::BadClassID::What (0x408980)"},
    {0x0048F330, {0x8A, 0x44, 0x24, 0x0C, 0x53}, (void *)S4R_CDarkTribe_Slot3, "CDarkTribe::Slot3 (0x48F330)"},
    {0x00451310, {0x56, 0x8B, 0xF1, 0x0F, 0xBE}, (void *)S4R_CPioneerRole_DispatchReleaseState, "CPioneerRole::DispatchReleaseState (0x451310)"},
    {0x004F1990, {0x83, 0xEC, 0x1C, 0x53, 0x55}, (void *)S4R_CMapGeneratorHost_TryPlaceKind, "CMapGeneratorHost::TryPlaceKind (0x4F1990)"},
    {0x004F8E50, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CEcoManager_Slot27, "game::ecosector::CEcoManager (slot 27; 0x4F8E50)"},
    {0x004F9950, {0x83, 0xEC, 0x18, 0x53, 0x55}, (void *)S4R_CEcoManager_Slot47, "game::ecosector::CEcoManager (slot 47; 0x4F9950)"},
    {0x00410DC0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CHive_Dump, "CHive::Dump (vtable slot 1; 0x410DC0)"},
    {0x00411630, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CMushroom_Dump, "CMushroom::Dump (vtable slot 1; 0x411630)"},
    {0x00411CA0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CPlant_Dump, "CPlant::Dump (vtable slot 1; 0x411CA0)"},
    {0x004122B0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CShadowHerb_Dump, "CShadowHerb::Dump (vtable slot 1; 0x4122B0)"},
    {0x004128C0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CStone_Dump, "CStone::Dump (vtable slot 1; 0x4128C0)"},
    {0x00412DC0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTree_Dump, "CTree::Dump (vtable slot 1; 0x412DC0)"},
    {0x004135C0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CAnimal_Dump, "CAnimal::Dump (vtable slot 1; 0x4135C0)"},
    {0x00418230, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CLandAnimal_Dump, "CLandAnimal::Dump (vtable slot 1; 0x418230)"},
    {0x004476D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDiggerRole_Dump, "CDiggerRole::Dump (vtable slot 1; 0x4476D0)"},
    {0x00449A60, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDoorRole_Dump, "CDoorRole::Dump (vtable slot 1; 0x449A60)"},
    {0x00449D20, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CFleeRole_Dump, "CFleeRole::Dump (vtable slot 1; 0x449D20)"},
    {0x0044E600, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CHJBRole_Dump, "CHJBRole::Dump (vtable slot 1; 0x44E600)"},
    {0x00452030, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CPriestRole_Dump, "CPriestRole::Dump (vtable slot 1; 0x452030)"},
    {0x00452A60, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSaboteurRole_Dump, "CSaboteurRole::Dump (vtable slot 1; 0x452A60)"},
    {0x00452D30, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_ISelectableSettlerRole_Dump, "ISelectableSettlerRole::Dump (vtable slot 1; 0x452D30)"},
    {0x00444C40, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CBuilderRole_Dump, "CBuilderRole::Dump (vtable slot 1; 0x444C40)"},
    {0x0045B590, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CSoldierRole_Dump, "CSoldierRole::Dump (vtable slot 1; 0x45B590)"},
    {0x0045D250, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSquadLeaderRole_Dump, "CSquadLeaderRole::Dump (vtable slot 1; 0x45D250)"},
    {0x00439590, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSmallTempleRole_Slot6, "CSmallTempleRole::Slot6 (vtable slot 6; 0x439590)"},
    {0x00439970, {0x81, 0xEC, 0xD0, 0x02, 0x00}, (void *)S4R_CSmallTempleRole_StepAndDraw, "CSmallTempleRole::StepAndDraw (slot 5; 0x439970)"},
    {0x0042ED30, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CDarkTempleRole_Slot3, "CDarkTempleRole::Slot3 (vtable slot 3; 0x42ED30)"},
    {0x0042F440, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CDarkTempleRole_Slot19, "CDarkTempleRole::Slot19 (vtable slot 19; 0x42F440)"},
    {0x0043C180, {0x83, 0xEC, 0x0C, 0x56, 0x8B}, (void *)S4R_CTradingBuildingRole_Slot12, "CTradingBuildingRole::Slot12 (vtable slot 12; 0x43C180)"},
    {0x0043C6F0, {0x51, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CTradingBuildingRole_Slot6, "CTradingBuildingRole::Slot6 (vtable slot 6; 0x43C6F0)"},
    {0x0043C8C0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CTradingBuildingRole_Slot3, "CTradingBuildingRole::Slot3 (vtable slot 3; 0x43C8C0)"},
    {0x00432270, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CMilitaryBuildingRole_Slot6, "CMilitaryBuildingRole::Slot6 (vtable slot 6; 0x432270)"},
    {0x0043A150, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CStorageBuildingRole_Slot6, "CStorageBuildingRole::Slot6 (vtable slot 6; 0x43A150)"},
    {0x00434FC0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CMineRole_Slot6, "CMineRole::Slot6 (vtable slot 6; 0x434FC0)"},
    {0x004455F0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CCarrierRole_StateSwitch, "CCarrierRole::StateSwitch (vtable slot 7; 0x4455F0)"},
    {0x00446D80, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CDarkGardenerRole_LogicUpdate, "CDarkGardenerRole::LogicUpdate (vtable slot 10; 0x446D80)"},
    {0x00447020, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CDarkGardenerRole_HandleEvent, "CDarkGardenerRole::HandleEvent (vtable slot 14; 0x447020)"},
    {0x004486A0, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CDonkeyRole_JobStep, "CDonkeyRole::JobStep (vtable slot 7; 0x4486A0)"},
    {0x00448850, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CDonkeyRole_LogicUpdate, "CDonkeyRole::LogicUpdate (vtable slot 10; 0x448850)"},
    {0x0044B0E0, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CFreeWorkerRole_HandleEvent, "CFreeWorkerRole::HandleEvent (vtable slot 14; 0x44B0E0)"},
    {0x0044B330, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CFreeWorkerRole_Release, "CFreeWorkerRole::Release (vtable slot 16; 0x44B330)"},
    {0x004508D0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CMushroomFarmerRole_LogicStep, "CMushroomFarmerRole::LogicStep (vtable slot 10; 0x4508D0)"},
    {0x00450AC0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CMushroomFarmerRole_HandleEvent, "CMushroomFarmerRole::HandleEvent (vtable slot 14; 0x450AC0)"},
    {0x004194A0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAnyWherePileRole_Dump, "CAnyWherePileRole::Dump (vtable slot 1; 0x4194A0)"},
    {0x00419710, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CBuildingSitePileRole_Dump, "CBuildingSitePileRole::Dump (vtable slot 1; 0x419710)"},
    {0x00419EF0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CPile_Dump, "CPile::Dump (vtable slot 1; 0x419EF0)"},
    {0x0041BE90, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_IPileRole_Dump, "IPileRole::Dump (vtable slot 1; 0x41BE90)"},
    {0x0041C5A0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTradePileRole_Dump, "CTradePileRole::Dump (vtable slot 1; 0x41C5A0)"},
    {0x0044CBD0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CGeologistRole_Dump, "CGeologistRole::Dump (vtable slot 1; 0x44CBD0)"},
    {0x0044FA10, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CHunterRole_Dump, "CHunterRole::Dump (vtable slot 1; 0x44FA10)"},
    {0x00450650, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CMushroomFarmerRole_Dump, "CMushroomFarmerRole::Dump (vtable slot 1; 0x450650)"},
    {0x004510F0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CPioneerRole_Dump, "CPioneerRole::Dump (vtable slot 1; 0x4510F0)"},
    {0x0045DA60, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CThiefRole_Dump, "CThiefRole::Dump (vtable slot 1; 0x45DA60)"},
    {0x00445320, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CCarrierRole_Dump, "CCarrierRole::Dump (vtable slot 1; 0x445320)"},
    {0x00446A10, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CDarkGardenerRole_Dump, "CDarkGardenerRole::Dump (vtable slot 1; 0x446A10)"},
    {0x004482F0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CDonkeyRole_Dump, "CDonkeyRole::Dump (vtable slot 1; 0x4482F0)"},
    {0x0044B880, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CGardenerRole_Dump, "CGardenerRole::Dump (vtable slot 1; 0x44B880)"},
    {0x00431630, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CManakopterHallRole_Dump, "CManakopterHallRole::Dump (vtable slot 1; 0x431630)"},
    {0x00434D80, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CMineRole_Dump, "CMineRole::Dump (vtable slot 1; 0x434D80)"},
    {0x0043BB40, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CTradingBuildingRole_Dump, "CTradingBuildingRole::Dump (vtable slot 1; 0x43BB40)"},
    {0x00443F40, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CWorkUpBuildingRole_Dump, "CWorkUpBuildingRole::Dump (vtable slot 1; 0x443F40)"},
    {0x00463940, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CCatapult_Dump, "game::simulation::CCatapult::Dump (vtable slot 1; 0x463940)"},
    {0x00464650, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CRomanCatapult_Dump, "game::simulation::CRomanCatapult::Dump (vtable slot 1; 0x464650)"},
    {0x00464860, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CVikingCatapult_Dump, "game::simulation::CVikingCatapult::Dump (vtable slot 1; 0x464860)"},
    {0x00464AE0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CMayaCatapult_Dump, "game::simulation::CMayaCatapult::Dump (vtable slot 1; 0x464AE0)"},
    {0x00464CE0, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CTrojanCatapult_Dump, "game::simulation::CTrojanCatapult::Dump (vtable slot 1; 0x464CE0)"},
    {0x00465110, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CFerryShip_Dump, "game::simulation::CFerryShip::Dump (vtable slot 1; 0x465110)"},
    {0x0046D060, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CWarShip_Dump, "game::simulation::CWarShip::Dump (vtable slot 1; 0x46D060)"},
    {0x0046EB10, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_IFlyingEntity_Dump, "game::simulation::IFlyingEntity::Dump (vtable slot 1; 0x46EB10)"},
    {0x00472B90, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CEntityEvent_Dump, "game::tasks::CEntityEvent::Dump (vtable slot 1; 0x472B90)"},
    {0x00452130, {0x56, 0x8B, 0xF1, 0x57, 0x8A}, (void *)S4R_CPriestRole_Slot7, "CPriestRole::Slot7 (vtable slot 7; 0x452130)"},
    {0x0044CE40, {0x56, 0x8B, 0xF1, 0x0F, 0xBE}, (void *)S4R_CGeologistRole_WorkStep, "CGeologistRole::WorkStep (vtable slot 7; 0x44CE40)"},
    {0x0044CF40, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CGeologistRole_LogicStep, "CGeologistRole::LogicStep (vtable slot 10; 0x44CF40)"},
    {0x0044D200, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CGeologistRole_HandleEvent, "CGeologistRole::HandleEvent (vtable slot 14; 0x44D200)"},
    {0x0044FB30, {0x83, 0xEC, 0x0C, 0x53, 0x55}, (void *)S4R_CHunterRole_WorkStep, "CHunterRole::WorkStep (vtable slot 7; 0x44FB30)"},
    {0x00450000, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CHunterRole_LogicStep, "CHunterRole::LogicStep (vtable slot 10; 0x450000)"},
    {0x00432CA0, {0x81, 0xEC, 0xA4, 0x05, 0x00}, (void *)S4R_CMilitaryBuildingRole_StepAndDraw, "CMilitaryBuildingRole::StepAndDraw (slot 5; 0x432CA0)"},
    {0x004538D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CSettler_Write, "CSettler::Write (vtable slot 1; 0x4538D0; debug dump)"},
    {0x004B1360, {0x81, 0xEC, 0xD4, 0x02, 0x00}, (void *)S4R_CInternationalTrader_Load, "CInternationalTrader::Load (vtable slot 0; 0x4B1360; stdcall; ret 8)"},
    {0x004B1560, {0x51, 0x8B, 0x44, 0x24, 0x08}, (void *)S4R_CInternationalTrader_Save, "CInternationalTrader::Save (vtable slot 1; 0x4B1560; stdcall; ret 8)"},
    {0x0048F840, {0xA1, 0xA8, 0x29, 0x68, 0x00}, (void *)S4R_CDarkTribe_Slot5, "CDarkTribe::Slot5 (vtable slot 5; 0x48F840)"},
    {0x0048F9A0, {0x83, 0xEC, 0x0C, 0x8A, 0x4C}, (void *)S4R_CDarkTribe_Slot7, "CDarkTribe::Slot7 (vtable slot 7; 0x48F9A0)"},
    {0x00488630, {0x51, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CBuildingSupplyPriority_Dump, "CBuildingSupplyPriority::Dump (vtable slot 1; 0x488630)"},
    {0x004F1F10, {0x81, 0xEC, 0xC4, 0x04, 0x00}, (void *)S4R_CRandomMaps_ParseSettings, "CRandomMaps::ParseSettings (vtable slot 5; 0x4F1F10; stdcall ret 8)"},
    {0x004F2240, {0x8B, 0x44, 0x24, 0x08, 0x83}, (void *)S4R_CRandomMaps_EncodeSettings, "CRandomMaps::EncodeSettings (vtable slot 7; 0x4F2240; stdcall ret 8)"},
    {0x004F2370, {0x81, 0xEC, 0x00, 0x04, 0x00}, (void *)S4R_CRandomMaps_FormatSettings, "CRandomMaps::FormatSettings (vtable slot 6; 0x4F2370; thiscall ret 8)"},
    {0x004F2450, {0x51, 0x8B, 0x54, 0x24, 0x08}, (void *)S4R_CRandomMaps_ParseMapName, "CRandomMaps::ParseMapName (vtable slot 9; 0x4F2450; stdcall ret 8)"},
    {0x00574270, {0x56, 0x8B, 0xF1, 0xE8, 0x98}, (void *)S4R_CGameHost_DeletingDestructor, "CGameHost::DeletingDestructor (vtable slot 0; 0x574270)"},
    {0x00574290, {0x8B, 0x41, 0x04, 0xC7, 0x80}, (void *)S4R_CGameHost_InstallHandlerTable, "CGameHost::InstallHandlerTable (vtable slot 1; 0x574290)"},
    {0x00574F00, {0x56, 0x8B, 0xF1, 0xE8, 0xE8}, (void *)S4R_CNet_Event_DeletingDestructor, "CNet_Event::DeletingDestructor (vtable slot 2; 0x574F00)"},
    {0x0057F520, {0x81, 0xEC, 0xB0, 0x01, 0x00}, (void *)S4R_CSimpleNet_CollectLocalAddresses, "CSimpleNet::CollectLocalAddresses (vtable slot 24; 0x57F520)"},
    {0x0057F760, {0x83, 0xEC, 0x1C, 0x55, 0x56}, (void *)S4R_CSimpleNet_OpenSockets, "CSimpleNet::OpenSockets (vtable slot 25; 0x57F760)"},
    {0x004E0050, {0x81, 0xEC, 0x00, 0x09, 0x00}, (void *)S4R_CCDDrive_FindOnDrive, "CCDDrive::FindOnDrive (vtable slot 2; 0x4E0050)"},
    {0x0055F7F0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_CGuiEventHandler_DeletingDestructor, "CGuiEventHandler deleting destructor (vtable slot 1; 0x55F7F0)"},
    {0x00560930, {0x33, 0xC0, 0xC3, 0x90, 0x90}, (void *)S4R_CGuiEventHandler_Slot2, "CGuiEventHandler::Slot2 (vtable slot 2; 0x560930; returns 0)"},
    {0x004317F0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CManakopterHallRole_Step, "CManakopterHallRole::Step (vtable slot 3; 0x4317F0)"},
    {0x0046FD40, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CManakopter_Delete, "CManakopter::Delete (vtable slot 4; 0x46FD40)"},
    {0x004629D0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_CCart_Slot40, "CCart::Slot40 (vtable slot 40; 0x4629D0)"},
    {0x00403270, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_TSparseMapU8_LoadChunk, "util::TSparseMapU8::LoadChunk (vtable slot 0; 0x403270; thiscall; ret 8)"},
    {0x004035D0, {0x56, 0x8B, 0xF1, 0xE8, 0x18}, (void *)S4R_TSparseMapU8_ScalarDeleting, "util::TSparseMapU8 scalar deleting dtor (vtable slot 2; 0x4035D0)"},
    {0x004035F0, {0x51, 0x56, 0x8B, 0xF1, 0xC7}, (void *)S4R_TSparseMapU8_ReleaseBuckets, "util::TSparseMapU8::ReleaseBuckets (0x4035F0; thiscall; ret 0)"},
    {0x004A33B0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CEffects_SecondaryLoad, "CEffects::Load (0x4A33B0; secondary base slot; stdcall; ret 8)"},
    {0x004A34A0, {0x8B, 0x0D, 0x04, 0x2A, 0xA3}, (void *)S4R_CEffects_SecondarySave, "CEffects::Save (0x4A34A0; secondary base slot; stdcall; ret 8)"},
    {0x0044E6D0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CHJBRole_Slot7, "CHJBRole::Slot7 (0x44E6D0)"},
    {0x0045A050, {0xA1, 0xC8, 0x1D, 0x73, 0x00}, (void *)S4R_CShamanRole_SecondarySlot3, "CShamanRole::SecondarySlot3 (0x45A050)"},
    {0x0045CD90, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CSoldierRole_SecondarySlot3, "CSoldierRole::SecondarySlot3 (0x45CD90)"},
    {0x004493D0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CDonkeyRole_Slot33, "CDonkeyRole::Slot33 (vtable slot 33; 0x4493D0)"},
    {0x004F8AD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEcoManager_Slot25, "CEcoManager::Slot25 (vtable slot 25; 0x4F8AD0)"},
    {0x004F8BD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEcoManager_Slot26, "CEcoManager::Slot26 (vtable slot 26; 0x4F8BD0)"},
    {0x004295A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_IBuildingRole_BaseSlot8, "IBuildingRole::BaseSlot8 (vtable slot 8; 0x4295A0)"},
    {0x00443BA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkshopBuildingRole_Slot22, "CWorkshopBuildingRole::Slot22 (vtable slot 22; 0x443BA0)"},
    {0x00444790, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkUpBuildingRole_Slot22, "CWorkUpBuildingRole::Slot22 (vtable slot 22; 0x444790)"},
    {0x00444350, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkUpBuildingRole_Slot3, "CWorkUpBuildingRole::Slot3 (vtable slot 3; 0x444350)"},
    {0x0041D960, {0x6A, 0xFF, 0x68, 0x58, 0x21}, (void *)S4R_CBarrackRole_Slot6, "CBarrackRole::Slot6 (vtable slot 6; 0x41D960)"},
    {0x0041E220, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBarrackRole_Slot22, "CBarrackRole::Slot22 (vtable slot 22; 0x41E220)"},
    {0x0041EA20, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBigTempleRole_Slot22, "CBigTempleRole::Slot22 (vtable slot 22; 0x41EA20)"},
    {0x00430F80, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CLookoutTowerRole_Slot22, "CLookoutTowerRole::Slot22 (vtable slot 22; 0x430F80)"},
    {0x00430310, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFarmBuildingRole_Slot22, "CFarmBuildingRole::Slot22 (vtable slot 22; 0x430310)"},
    {0x00430AA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGatherBuildingRole_Slot22, "CGatherBuildingRole::Slot22 (vtable slot 22; 0x430AA0)"},
    {0x00437970, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CResidenceBuildingRole_Slot22, "CResidenceBuildingRole::Slot22 (vtable slot 22; 0x437970)"},
    {0x0043A480, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CStorageBuildingRole_Slot22, "CStorageBuildingRole::Slot22 (vtable slot 22; 0x43A480)"},
    {0x0043D800, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CTradingBuildingRole_Slot22, "CTradingBuildingRole::Slot22 (vtable slot 22; 0x43D800)"},
    {0x00434300, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CMilitaryBuildingRole_Slot22, "CMilitaryBuildingRole::Slot22 (vtable slot 22; 0x434300)"},
    {0x00435CA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CMineRole_Slot22, "CMineRole::Slot22 (vtable slot 22; 0x435CA0)"},
    {0x00465680, {0x6A, 0xFF, 0x68, 0x28, 0x3F}, (void *)S4R_CFerryShip_ApplyEntries, "CFerryShip::ApplyEntries (vtable slot 4; 0x465680)"},
    {0x00465820, {0x6A, 0xFF, 0x68, 0x48, 0x3F}, (void *)S4R_CFerryShip_EraseEntry, "CFerryShip::EraseEntry (vtable slot 31; 0x465820)"},
    {0x00466500, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFerryShip_ReportSubkindCounts, "CFerryShip::ReportSubkindCounts (vtable slot 37; 0x466500)"},
    {0x00436690, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CProductionBuildingRole_Slot3, "CProductionBuildingRole::Slot3 (vtable slot 3; 0x436690)"},
    {0x00437120, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CProductionBuildingRole_Slot22, "CProductionBuildingRole::Slot22 (vtable slot 22; 0x437120)"},
    {0x00439140, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSimpleBuildingRole_Slot22, "CSimpleBuildingRole::Slot22 (vtable slot 22; 0x439140)"},
    {0x00439810, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSmallTempleRole_Slot3, "CSmallTempleRole::Slot3 (vtable slot 3; 0x439810)"},
    {0x00439AB0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSmallTempleRole_Slot22, "CSmallTempleRole::Slot22 (vtable slot 22; 0x439AB0)"},
    {0x0048F0C0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CDarkTribe_Slot0, "CDarkTribe::Slot0 (vtable slot 0; 0x48F0C0)"},
    {0x0048F1F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CDarkTribe_Slot1, "CDarkTribe::Slot1 (vtable slot 1; 0x48F1F0)"},
    {0x004E4A30, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, (void *)S4R_CLogicRingBuffer_LoadSavedEntries, "CLogicRingBuffer::LoadSavedEntries (secondary vtable slot 0; 0x4E4A30)"},
    {0x004F1E00, {0x6A, 0xFF, 0x68, 0x96, 0x9A}, (void *)S4R_CRandomMaps_Init, "CRandomMaps::Init (vtable slot 0; 0x4F1E00)"},
    {0x004307F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGatherBuildingRole_Step, "CGatherBuildingRole::Step (vtable slot 3; 0x4307F0)"},
    {0x0042FFC0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFarmBuildingRole_Step, "CFarmBuildingRole::Step (vtable slot 3; 0x42FFC0)"},
    {0x0044C040, {0x53, 0x55, 0x8B, 0x6C, 0x24}, (void *)S4R_CGardenerRole_HandleEvent, "CGardenerRole::HandleEvent (vtable slot 14; 0x44C040)"},
    {0x0042C3F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBuildingSiteRole_Slot8, "CBuildingSiteRole::Slot8 (vtable slot 8; 0x42C3F0)"},
    {0x0042C560, {0x6A, 0xFF, 0x68, 0x68, 0x28}, (void *)S4R_CBuildingSiteRole_CrushBuilding, "CBuildingSiteRole::CrushBuilding (vtable slot 11; 0x42C560)"},
    {0x0042D4F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBuildingSiteRole_Slot22, "CBuildingSiteRole::Slot22 (vtable slot 22; 0x42D4F0)"},
    {0x0042FB40, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CEyeCatcherRole_Slot22, "CEyeCatcherRole::Slot22 (vtable slot 22; 0x42FB40)"},
    {0x00449490, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_CDonkeyRole_HandleEvent, "CDonkeyRole::HandleEvent (vtable slot 14; 0x449490)"},
    {0x00449DD0, {0x6A, 0xFF, 0x68, 0x88, 0x33}, (void *)S4R_CFleeRole_FleeSearch, "CFleeRole::FleeSearch (vtable slot 6; 0x449DD0)"},
    {0x00432790, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CMilitaryBuildingRole_Slot19, "CMilitaryBuildingRole::Slot19 (vtable slot 19; 0x432790)"},
    {0x00460EE0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCart_Slot37, "CCart::Slot37 (vtable slot 37; 0x460EE0)"},
    {0x0041A130, {0x6A, 0xFF, 0x68, 0x68, 0x1F}, (void *)S4R_CPile_ReleaseFromWorld, "CPile::ReleaseFromWorld (vtable slot 4; 0x41A130)"},
    {0x004F2B60, {0x6A, 0xFF, 0x68, 0x1C, 0x9B}, (void *)S4R_CRandomMaps_FormatSettingsName, "CRandomMaps::FormatSettingsName (slot 10) (0x4F2B60)"},
    {0x004F2970, {0x6A, 0xFF, 0x68, 0x04, 0x9B}, (void *)S4R_CRandomMaps_WrapInBrackets, "CRandomMaps::WrapInBrackets (slot 11) (0x4F2970)"},
    {0x004F26F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CRandomMaps_WrapNameInBrackets, "CRandomMaps::WrapNameInBrackets (slot 12) (0x4F26F0)"},
    {0x004F2C20, {0x6A, 0xFF, 0x68, 0x78, 0x9B}, (void *)S4R_CRandomMaps_ResolveMapName, "CRandomMaps::ResolveMapName (slot 13) (0x4F2C20)"},
    {0x00438BF0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSimpleBuildingRole_Step, "CSimpleBuildingRole::Step (slot 3) (0x438BF0)"},
    {0x00443110, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkshopBuildingRole_Step, "CWorkshopBuildingRole::Step (slot 3) (0x443110)"},
    {0x0041D140, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CAnimalRanchRole_Slot3, "CAnimalRanchRole::Slot3 (0x41D140)"},
    {0x0044A580, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_CFreeWorkerRole_StateSwitch, "CFreeWorkerRole::StateSwitch (slot 7) (0x44A580)"},
    {0x0044BCD0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGardenerRole_LogicUpdate, "CGardenerRole::LogicUpdate (slot 10) (0x44BCD0)"},
    {0x00445FE0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCarrierRole_HandleEvent, "CCarrierRole::HandleEvent (slot 14) (0x445FE0)"},
    {0x0045C600, {0x83, 0xEC, 0x20, 0x53, 0x55}, (void *)S4R_CSoldierRole_ConvertEventIntoGoal, "CSoldierRole::ConvertEventIntoGoal (slot 14) (0x45C600)"},
    {0x0045B8C0, {0x83, 0xEC, 0x34, 0x53, 0x55}, (void *)S4R_CSoldierRole_Slot7, "CSoldierRole::Slot7 (0x45B8C0)"},
    {0x004533F0, {0x8B, 0x49, 0x64, 0x8B, 0x01}, (void *)S4R_CSettler_RoleSlot23, "CSettler::RoleSlot23 (slot 21) (0x4533F0)"},
    {0x004533E0, {0x8B, 0x49, 0x64, 0x8B, 0x01}, (void *)S4R_CSettler_RoleSlot19, "CSettler::RoleSlot19 (slot 29) (0x4533E0)"},
    {0x00453430, {0x8B, 0x49, 0x64, 0x8B, 0x01}, (void *)S4R_CSettler_RoleSlot22, "CSettler::RoleSlot22 (slot 30) (0x453430)"},
    {0x004653E0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CFerryShip_StepWalkerAndEntries, "CFerryShip::StepWalkerAndEntries (slot 36) (0x4653E0)"},
    {0x00460280, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCart_Dump, "CCart::Dump (slot 1) (0x460280)"},
    {0x0046FAF0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CManakopter_Dump, "CManakopter::Dump (slot 1) (0x46FAF0)"},
    {0x00429A50, {0x83, 0xEC, 0x40, 0x53, 0x55}, (void *)S4R_IBuildingRole_SearchCandidate, "IBuildingRole::SearchCandidate (vtable slot 26) (0x429A50)"},
    {0x0041DB60, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CBarrackRole_Slot3, "CBarrackRole::Slot3 (vtable slot 3) (0x41DB60)"},
    {0x0042B3C0, {0x83, 0xEC, 0x28, 0x53, 0x55}, (void *)S4R_CBuildingSiteRole_Slot3, "CBuildingSiteRole::Slot3 (vtable slot 3) (0x42B3C0)"},
    {0x0050AEC0, {0x8B, 0x0D, 0x6C, 0xF3, 0x65}, (void *)S4R_CAIMain_Slot2, "CAIMain::Slot2 (vtable slot 2) (0x50AEC0)"},
    {0x00474C70, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGroupMgr_DispatchTasks, "CGroupMgr::DispatchTasks (vtable slot 10) (0x474C70)"},
    {0x0046EC80, {0x6A, 0xFF, 0x68, 0x08, 0x44}, (void *)S4R_IFlyingEntity_DetachAllObservers, "IFlyingEntity::DetachAllObservers (vtable slot 4) (0x46EC80)"},
    {0x004A9100, {0xB8, 0xAC, 0x00, 0x00, 0x00}, (void *)S4R_SBuildingMenu_GetSize, "SBuildingMenu::GetSize (vtable slot 1) (0x4A9100)"},
    {0x00522B40, {0x83, 0xEC, 0x08, 0x8B, 0x54}, (void *)S4R_CTiling_ChangeCellOwner, "CTiling::ChangeCellOwner (vtable slot 7) (0x522B40)"},
    {0x004BC040, {0x56, 0x8B, 0x74, 0x24, 0x0C}, (void *)S4R_CTutorial_HandleEvent, "CTutorial::HandleEvent (vtable slot 0) (0x4BC040)"},
    {0x004D0EF0, {0x51, 0xA1, 0xC0, 0x65, 0x7B}, (void *)S4R_CStateLobbyGameSettings_FillRecord, "CStateLobbyGameSettings::FillRecord (vtable slot 4) (0x4D0EF0)"},
    {0x0044AA70, {0x0F, 0xBE, 0x41, 0x04, 0x83}, (void *)S4R_CFreeWorkerRole_WalkAdvance, "CFreeWorkerRole::WalkAdvance (vtable slot 8; 0x44AA70) (0x44AA70)"},
    {0x0044A3A0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CFreeWorkerRole_Dump, "CFreeWorkerRole::Dump (vtable slot 1; 0x44A3A0) (0x44A3A0)"},
    {0x0044EEF0, {0x53, 0x56, 0x8B, 0x74, 0x24}, (void *)S4R_CHouseWorkerRole_Dump, "CHouseWorkerRole::Dump (vtable slot 1; 0x44EEF0) (0x44EEF0)"},
    {0x0046FEC0, {0x83, 0xEC, 0x18, 0x56, 0x8B}, (void *)S4R_CManakopter_Slot25, "CManakopter::Slot25 (vtable slot 25; 0x46FEC0) (0x46FEC0)"},
    {0x0042ACB0, {0x53, 0x56, 0x57, 0x8B, 0x7C}, (void *)S4R_CBuildingSiteRole_Dump, "CBuildingSiteRole::Dump (vtable slot 1; 0x42ACB0) (0x42ACB0)"},
    {0x004540A0, {0x83, 0xEC, 0x08, 0x53, 0x55}, (void *)S4R_CSettler_FillDrawRecord, "CSettler::FillDrawRecord (vtable slot 5; 0x4540A0) (0x4540A0)"},
    {0x004351A0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CMineRole_Slot19, "CMineRole::Slot19 (vtable slot 19; 0x4351A0) (0x4351A0)"},
    {0x00436520, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CProductionBuildingRole_Slot19, "CProductionBuildingRole::Slot19 (vtable slot 19; 0x436520) (0x436520)"},
    {0x00438B00, {0x8B, 0x44, 0x24, 0x08, 0x53}, (void *)S4R_CSimpleBuildingRole_Slot19, "CSimpleBuildingRole::Slot19 (vtable slot 19; 0x438B00) (0x438B00)"},
    {0x004396B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CSmallTempleRole_Slot19, "CSmallTempleRole::Slot19 (vtable slot 19; 0x4396B0) (0x4396B0)"},
    {0x00442F40, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkshopBuildingRole_Slot19, "CWorkshopBuildingRole::Slot19 (vtable slot 19; 0x442F40) (0x442F40)"},
    {0x004441F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CWorkUpBuildingRole_Slot19, "CWorkUpBuildingRole::Slot19 (vtable slot 19 of CWorkUpBuildingRole and CAnimalRanchRole; 0x4441F0) (0x4441F0)"},
    {0x0040CF00, {0x6A, 0xFF, 0x68, 0xCC, 0x16}, (void *)S4R_CUserLogoChunk_Load, "CUserLogoChunk::Load (0x40CF00)"},
    {0x0040D1D0, {0x6A, 0xFF, 0x68, 0x3C, 0x17}, (void *)S4R_CUserLogoChunk_Save, "CUserLogoChunk::Save (0x40D1D0)"},
    {0x0055F860, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CGuiEventHandler_HandleEvent, "CGuiEventHandler::HandleEvent (0x55F860)"},
    {0x0044AB80, {0x83, 0xEC, 0x08, 0xA1, 0x04}, (void *)S4R_CFreeWorkerRole_LogicStep, "CFreeWorkerRole::LogicStep (0x44AB80)"},
    {0x004B7BB0, {0x6A, 0xFF, 0x68, 0x51, 0x6B}, (void *)S4R_CNetInputProcessor_Process, "CNetInputProcessor::Process (0x4B7BB0)"},
    {0x004F02C0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CGameSettings_ApplyMapCheckResult, "game::CGameSettings::ApplyMapCheckResult (0x4F02C0)"},
    {0x0041B620, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CPileManager_IgnoreId_41B620, "game::simulation::CPileManager::IgnoreId (0x41B620)"},
    {0x00426340, {0x8B, 0x44, 0x24, 0x04, 0x83}, (void *)S4R_CBuilding_IsTypeGroupB, "game::simulation::CBuilding::IsTypeGroupB (0x426340)"},
    {0x0046EDE0, {0x8B, 0xD1, 0x57, 0xB9, 0x12}, (void *)S4R_FlyingEntityBuckets_ClearBuckets, "game::simulation::FlyingEntityBuckets::ClearBuckets (0x46EDE0)"},
    {0x00454AF0, {0x8B, 0xD1, 0x57, 0xB9, 0x5B}, (void *)S4R_CSettlers_ClearGrids, "game::simulation::CSettlers::ClearGrids (0x454AF0)"},
    {0x004646F0, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_CRomanCatapult_FreeBlock_4646F0, "game::simulation::CRomanCatapult::FreeBlock (0x4646F0)"},
    {0x00464900, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_CVikingCatapult_FreeBlock_464900, "game::simulation::CVikingCatapult::FreeBlock (0x464900)"},
    {0x00464B80, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_CMayaCatapult_FreeBlock_464B80, "game::simulation::CMayaCatapult::FreeBlock (0x464B80)"},
    {0x00464D80, {0x8A, 0x0D, 0x0C, 0x1F, 0x73}, (void *)S4R_CTrojanCatapult_FreeBlock_464D80, "game::simulation::CTrojanCatapult::FreeBlock (0x464D80)"},
    {0x00408400, {0xC2, 0x04, 0x00, 0x90, 0x90}, (void *)S4R_CMemStream_DiscardBytes, "io::stream::CMemStream::DiscardBytes (0x408400)"},
    {0x00408450, {0xC3, 0x90, 0x90, 0x90, 0x90}, (void *)S4R_CMemStream_DiscardDword, "io::stream::CMemStream::DiscardDword (0x408450)"},
    {0x00534A70, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CStateCredits_DialogProc2, "CStateCredits::DialogProc2 (0x534A70)"},
    {0x00534A80, {0xB0, 0x01, 0xC3, 0x90, 0x90}, (void *)S4R_CStateCredits_DialogProc3, "CStateCredits::DialogProc3 (0x534A80)"},
    {0x005691E0, {0xE9, 0xEB, 0xF5, 0xFF, 0xFF}, (void *)S4R_CGuiEventHandler_DrawPanel4C, "CGuiEventHandler::DrawPanel4C (0x5691E0)"},
    {0x0056A950, {0xE9, 0xCB, 0xF4, 0xFF, 0xFF}, (void *)S4R_CGuiEventHandler_DrawPanel4B, "CGuiEventHandler::DrawPanel4B (0x56A950)"},
    {0x0056C130, {0xE9, 0xCB, 0xF4, 0xFF, 0xFF}, (void *)S4R_CGuiEventHandler_DrawPanel1C, "CGuiEventHandler::DrawPanel1C (0x56C130)"},
    {0x00560940, {0x83, 0x79, 0x24, 0xFF, 0x74}, (void *)S4R_CGuiEventHandler_RefreshPanel, "CGuiEventHandler::RefreshPanel (0x560940)"},
    {0x0057B320, {0x8B, 0x89, 0xC4, 0x00, 0x00}, (void *)S4R_CGameHost_LocalAddress, "game::net::CGameHost::LocalAddress (0x57B320)"},
    {0x00574680, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_CGameHost_SendMessagePairA, "game::net::CGameHost::SendMessagePairA (0x574680)"},
    {0x005795E0, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_CGameHost_SendMessagePairB, "game::net::CGameHost::SendMessagePairB (0x5795E0)"},
    {0x0057CC60, {0x8B, 0x49, 0x08, 0x85, 0xC9}, (void *)S4R_CNetGame_NetSaveDone, "game::net::CNetGame::NetSaveDone (0x57CC60)"},
    {0x00476FA0, {0x8B, 0x41, 0x04, 0x85, 0xC0}, (void *)S4R_EcoVector_Count48, "game::ecosector::EcoVector::Count48 (0x476FA0)"},
    {0x0049DAE0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CEcoSector_StepEachSlot, "game::ecosector::CEcoSector::StepEachSlot (0x49DAE0)"},
    {0x0048EA90, {0x6A, 0x18, 0xE8, 0xAB, 0x17}, (void *)S4R_CSupplyKindMap_NewNode, "CSupplyKindMap::NewNode (0x48EA90)"},
    {0x0048E0F0, {0xA1, 0x64, 0x98, 0x77, 0x00}, (void *)S4R_CSupplyKindMap_EraseSubtree, "CSupplyKindMap::EraseSubtree (0x48E0F0)"},
    {0x0048E680, {0x51, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CSupplyKindMap_CopySubtree, "CSupplyKindMap::CopySubtree (0x48E680)"},
    {0x0048E1E0, {0x8B, 0x01, 0x56, 0x8B, 0x35}, (void *)S4R_CSupplyKindMap_IncrementNode, "CSupplyKindMap::IncrementNode (0x48E1E0)"},
    {0x0048EAC0, {0x8B, 0x01, 0x56, 0x8B, 0x50}, (void *)S4R_CSupplyKindMap_DecrementNode, "CSupplyKindMap::DecrementNode (0x48EAC0)"},
    {0x0048E240, {0x8B, 0x01, 0x56, 0x8B, 0x35}, (void *)S4R_CSupplyKindTable_IncrementNode, "CSupplyKindTable::IncrementNode (0x48E240)"},
    {0x0048EB20, {0x8B, 0x01, 0x56, 0x8B, 0x50}, (void *)S4R_CSupplyKindTable_DecrementNode, "CSupplyKindTable::DecrementNode (0x48EB20)"},
    {0x00433C00, {0x8B, 0x81, 0x78, 0x01, 0x00}, (void *)S4R_CMilitaryBuildingRole_LoadBytesFromEntry, "CMilitaryBuildingRole::LoadBytesFromEntry (0x433C00)"},
    {0x00433290, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CMilitaryBuildingRole_AreaCheckOfObject, "CMilitaryBuildingRole::AreaCheckOfObject (0x433290)"},
    {0x00433E40, {0x33, 0xC0, 0x66, 0x89, 0x81}, (void *)S4R_CMilitaryBuildingRole_ClearField182AndRunState, "CMilitaryBuildingRole::ClearField182AndRunState (0x433E40)"},
    {0x00433E60, {0x66, 0xC7, 0x81, 0x84, 0x01}, (void *)S4R_CMilitaryBuildingRole_ClearField184AndRunState, "CMilitaryBuildingRole::ClearField184AndRunState (0x433E60)"},
    {0x0041D610, {0x8B, 0x4C, 0x24, 0x04, 0x33}, (void *)S4R_CBarrackRole_RankOfKind, "CBarrackRole::RankOfKind (0x41D610)"},
    {0x0042CE10, {0x8A, 0x81, 0xBC, 0x01, 0x00}, (void *)S4R_CBuildingSiteRole_ReleaseSectorByFlagC, "CBuildingSiteRole::ReleaseSectorByFlagC (0x42CE10)"},
    {0x0042C9E0, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, (void *)S4R_CBuildingSiteRole_ReleaseOwnerCellSectors, "CBuildingSiteRole::ReleaseOwnerCellSectors (0x42C9E0)"},
    {0x00435EE0, {0x56, 0x33, 0xF6, 0x33, 0xC0}, (void *)S4R_CMineRole_AverageTable1A8, "CMineRole::AverageTable1A8 (0x435EE0)"},
    {0x00439A80, {0x33, 0xC0, 0x53, 0x66, 0x8B}, (void *)S4R_CSmallTempleRole_TargetSlot10NonZero, "CSmallTempleRole::TargetSlot10NonZero (0x439A80)"},
    {0x004421B0, {0x8B, 0x44, 0x24, 0x04, 0x0F}, (void *)S4R_CTradingBuildingRole_TestTable1D6, "CTradingBuildingRole::TestTable1D6 (0x4421B0)"},
    {0x0044D530, {0xC6, 0x41, 0x04, 0x11, 0x8B}, (void *)S4R_CGeologistRole_EnterWaitState, "CGeologistRole::EnterWaitState (0x44D530)"},
    {0x00449110, {0x57, 0x8B, 0xF9, 0x8B, 0x4C}, (void *)S4R_CDonkeyRole_StartWalk, "CDonkeyRole::StartWalk (0x449110)"},
    {0x00451960, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_GoalTable_SendOwnGoalStep, "GoalTable::SendOwnGoalStep (0x451960)"},
    {0x00451CC0, {0x8B, 0x54, 0x24, 0x04, 0x8B}, (void *)S4R_CPioneerRole_ClearCellMark, "CPioneerRole::ClearCellMark (0x451CC0)"},
    {0x00447160, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_GoalTable_SendOwnGoalStep, "GoalTable::SendOwnGoalStep (0x447160)"},
    {0x00447230, {0x83, 0xEC, 0x24, 0x83, 0xC8}, (void *)S4R_CDarkGardenerRole_FindTargetCell, "CDarkGardenerRole::FindTargetCell (0x447230)"},
    {0x0044C440, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_GoalTable_SendOwnGoalStep, "GoalTable::SendOwnGoalStep (0x44C440)"},
    {0x00517FF0, {0xC7, 0x01, 0xFF, 0xFF, 0xFF}, (void *)S4R_CAIWatchTowers_ResetEntry, "CAIWatchTowers::ResetEntry (0x517FF0)"},
    {0x00517FD0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CAIWatchTowers_SetEntry, "CAIWatchTowers::SetEntry (0x517FD0)"},
    {0x00518120, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CAIWatchTowers_Release, "CAIWatchTowers::Release (0x518120)"},
    {0x005031B0, {0x56, 0x8B, 0xF1, 0x68, 0x0C}, (void *)S4R_CAIScheduler_Construct, "CAIScheduler::Construct (0x5031B0)"},
    {0x00503240, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CAIScheduler_Init, "CAIScheduler::Init (0x503240)"},
    {0x00507F10, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAITaskForceMember_SetInfo, "CAITaskForceMember::SetInfo (0x507F10)"},
    {0x00508960, {0x8B, 0x44, 0x24, 0x04, 0x6A}, (void *)S4R_CAITaskForceSquad_MemberValue, "CAITaskForceSquad::MemberValue (0x508960)"},
    {0x0050CF40, {0x57, 0x8B, 0x79, 0x48, 0x85}, (void *)S4R_CAIPlayerAI_StepItems, "CAIPlayerAI::StepItems (0x50CF40)"},
    {0x0050D470, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CAIPlayerAI_ApplyNodes, "CAIPlayerAI::ApplyNodes (0x50D470)"},
    {0x00510480, {0x56, 0x8B, 0xF1, 0x57, 0x6A}, (void *)S4R_CAISectorAI_DrainEvents, "CAISectorAI::DrainEvents (0x510480)"},
    {0x00510710, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAISectorAI_ReleaseEmptyTaskForces, "CAISectorAI::ReleaseEmptyTaskForces (0x510710)"},
    {0x00508FF0, {0xFF, 0x15, 0x38, 0x10, 0x5C}, (void *)S4R_CAIMain_ApplyMachineTrace, "CAIMain::ApplyMachineTrace (0x508FF0)"},
    {0x005096E0, {0x8B, 0x44, 0x24, 0x0C, 0x83}, (void *)S4R_CAIMain_SendRecruitEvent, "CAIMain::SendRecruitEvent (0x5096E0)"},
    {0x00509730, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CAIMain_SendKindValue, "CAIMain::SendKindValue (0x509730)"},
    {0x00515030, {0xA1, 0x7C, 0x72, 0x80, 0x00}, (void *)S4R_CAITaskForce_DeleteAll, "CAITaskForce::DeleteAll (0x515030)"},
    {0x00515490, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CAITaskForce_RemoveOwnedById, "CAITaskForce::RemoveOwnedById (0x515490)"},
    {0x0044FAD0, {0x56, 0x8B, 0xF1, 0x66, 0x8B}, (void *)S4R_CHunterRole_HasChaseTarget, "CHunterRole::HasChaseTarget (0x44FAD0; thiscall; ret 4; returns bool)"},
    {0x0044FF50, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CHunterRole_ReleaseTarget, "CHunterRole::ReleaseTarget (0x44FF50; thiscall; ret 4)"},
    {0x00449370, {0x57, 0x8B, 0xF9, 0x8B, 0x47}, (void *)S4R_CDonkeyRole_TaskEndCheck, "CDonkeyRole::TaskEndCheck (0x449370; thiscall; ret 0; returns bool)"},
    {0x00434700, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CMilitaryBuildingRole_GarrisonIndexOf, "game::roles::buildings::CMilitaryBuildingRole::GarrisonIndexOf (0x434700; thiscall; one argument; ret 4)"},
    {0x00436810, {0x53, 0x56, 0x57, 0x33, 0xDB}, (void *)S4R_CProductionBuildingRole_SumListASlot10BelowEight, "game::roles::buildings::CProductionBuildingRole::SumListASlot10BelowEight (0x436810; thiscall; ret 4)"},
    {0x00436B40, {0x56, 0x57, 0x8B, 0xF1, 0x33}, (void *)S4R_CProductionBuildingRole_AllListBSlot10Hold, "game::roles::buildings::CProductionBuildingRole::AllListBSlot10Hold (0x436B40; thiscall; ret 4)"},
    {0x0042CE40, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CBuildingSiteRole_CheckDeactivateUrgentBuilder, "game::roles::buildings::CBuildingSiteRole::CheckDeactivateUrgentBuilder (0x42CE40; thiscall; ret 4)"},
    {0x00510740, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CAISectorAI_ResolvePosition, "game::ai::sectors::CAISectorAI::ResolvePosition (0x510740)"},
    {0x0050CF60, {0x53, 0x56, 0x8B, 0x71, 0x48}, (void *)S4R_CAIPlayerAI_NotifySector, "game::ai::players::CAIPlayerAI::NotifySector (0x50CF60)"},
    {0x00509DD0, {0x8B, 0x51, 0x0C, 0x85, 0xD2}, (void *)S4R_CAIEventQueue_Pop, "game::ai::CAIEventQueue::Pop (0x509DD0)"},
    {0x00509A40, {0x8B, 0x54, 0x24, 0x0C, 0x8B}, (void *)S4R_SAIIntruderIterator_Init, "SAIIntruderIterator::Init (0x509A40)"},
    {0x00517FB0, {0x8B, 0x41, 0x04, 0x8B, 0x54}, (void *)S4R_CAIWatchTowers_SetEntryValue, "game::ai::entities::CAIWatchTowers::SetEntryValue (0x517FB0)"},
    {0x00518000, {0x83, 0xEC, 0x0C, 0x8B, 0x41}, (void *)S4R_CAIWatchTowers_UpdateEntry, "game::ai::entities::CAIWatchTowers::UpdateEntry (0x518000)"},
    {0x0050E390, {0x83, 0xEC, 0x40, 0xB9, 0x10}, (void *)S4R_CAIResourceMap_Block_50E390, "game::ai::CAIResourceMap::Block (0x50E390)"},
    {0x0050EAC0, {0x53, 0x55, 0x56, 0x8B, 0x74}, (void *)S4R_CAIResourceMap_CheckBlockThreshold, "game::ai::CAIResourceMap::CheckBlockThreshold (0x50EAC0)"},
    {0x00534A90, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CStateCredits_DialogProc4, "CStateCredits::DialogProc4 (dialog 0x11 procedure; 0x534A90)"},
    {0x0055F810, {0x83, 0xC8, 0xFF, 0xC7, 0x01}, (void *)S4R_CGuiEventHandler_ResetFields, "CGuiEventHandler::ResetFields (destructor body; 0x55F810)"},
    {0x00554500, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CGuiEventHandler_SetNoticeText, "CGuiEventHandler::SetNoticeText (notice text; 0x554500)"},
    {0x0057BF60, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CGameHost_SetStackTimers, "CGameHost::SetStackTimers (0x57BF60)"},
    {0x0057D300, {0xA1, 0xD4, 0x93, 0x7B, 0x00}, (void *)S4R_CStateLobbyGameSettings_RedrawStep, "CStateLobbyGameSettings::RedrawStep (redraw step; 0x57D300)"},
    {0x004CE440, {0xA1, 0xC0, 0x65, 0x7B, 0x00}, (void *)S4R_CStateLobbyGameSettings_CodeStep, "CStateLobbyGameSettings::CodeStep (code step; 0x4CE440)"},
    {0x004E1E80, {0xFF, 0x05, 0x0C, 0x8A, 0x7B}, (void *)S4R_CStateSlideshow_CountKeyPress, "CStateSlideshow::CountKeyPress (key counter; 0x4E1E80)"},
    {0x0051FD20, {0x57, 0x8B, 0x3D, 0x34, 0x41}, (void *)S4R_CTiling_ResetOwnerGrid, "game::CTiling::ResetOwnerGrid (0x51FD20; cdecl; ret 0)"},
    {0x00522260, {0xA1, 0x6C, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_ReleaseEcoSectorIfUnused, "game::CTiling::ReleaseEcoSectorIfUnused (0x522260; cdecl; ret 0)"},
    {0x00521B60, {0xA1, 0x6C, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_AdjustCurrentRecordPos, "game::CTiling::AdjustCurrentRecordPos (0x521B60; cdecl; ret 0)"},
    {0x00521910, {0x8B, 0x54, 0x24, 0x0C, 0x56}, (void *)S4R_CTiling_GatherNeighbourhood, "game::CTiling::GatherNeighbourhood (0x521910; cdecl; 3 args; ret 0)"},
    {0x0040D8B0, {0x56, 0x8B, 0xF1, 0xC7, 0x06}, (void *)S4R_IAnimatedEntity_DestructBody, "game::IAnimatedEntity::DestructBody (0x40D8B0; thiscall; ret 0)"},
    {0x0040EA10, {0x56, 0x8B, 0x74, 0x24, 0x08}, (void *)S4R_CDecoObjects_RemoveObject, "game::CDecoObjects::RemoveObject (0x40EA10; thiscall; ret 4)"},
    {0x0040D640, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CDecoObject_ConstructBase, "game::CDecoObject::ConstructBase (0x40D640; thiscall; ret 0x14)"},
    {0x00463BF0, {0x56, 0x8B, 0xF1, 0x8B, 0x86}, (void *)S4R_CCatapult_AcquireTarget, "game::simulation::CCatapult::AcquireTarget (0x463BF0)"},
    {0x004B7A60, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CObjectList_BuildingWithoutField14Bit4000000, "game::simulation::CObjectList::BuildingWithoutField14Bit4000000 (0x4B7A60; cdecl; ret 0)"},
    {0x004B7AD0, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CObjectList_VehicleWithField14Bit2000000, "game::simulation::CObjectList::VehicleWithField14Bit2000000 (0x4B7AD0; cdecl; ret 0)"},
    {0x004B7B10, {0x8B, 0x44, 0x24, 0x04, 0x50}, (void *)S4R_CCart_CartOfVehicleId, "game::simulation::CCart::CartOfVehicleId (0x4B7B10; cdecl; ret 0)"},
    {0x004B7B40, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CEcoSectorManager_SectorOfIndexOwnedBy, "game::ecosector::CEcoSectorManager::SectorOfIndexOwnedBy (0x4B7B40; cdecl; ret 0)"},
    {0x004B7B70, {0x8B, 0x4C, 0x24, 0x04, 0x85}, (void *)S4R_CEcoSectorManager_SectorOfObjectCell, "game::ecosector::CEcoSectorManager::SectorOfObjectCell (0x4B7B70; cdecl; ret 0)"},
    {0x004F11C0, {0x53, 0x56, 0x57, 0xE8, 0x58}, (void *)S4R_CPlayerManager_ResetPlayers, "game::CPlayerManager::ResetPlayers (0x4F11C0; cdecl; ret 0)"},
    {0x004F13F0, {0xA1, 0x70, 0x20, 0x7D, 0x00}, (void *)S4R_CPlayerManager_Query, "game::CPlayerManager::Query (0x4F13F0; cdecl; bool in al)"},
    {0x004F1420, {0x33, 0xC0, 0xA3, 0x70, 0x20}, (void *)S4R_CPlayerManager_ResetFlags, "game::CPlayerManager::ResetFlags (0x4F1420; cdecl; ret 0)"},
    {0x00415870, {0x8B, 0xD1, 0x57, 0xB9, 0x09}, (void *)S4R_CAnimalManager_ClearBlocks, "game::animals::CAnimalManager::ClearBlocks (0x415870; thiscall; ret 0)"},
    {0x00424A40, {0x51, 0x53, 0x55, 0x8B, 0x6C}, (void *)S4R_CBuildingLists_Remove424A40, "game::buildings::CBuildingLists::Remove (0x424A40; thiscall; ret 4)"},
    {0x0049DBB0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CEcoSector_AddToBytes358, "game::ecosector::CEcoSector::AddToBytes358 (0x49DBB0)"},
    {0x0049DC50, {0x53, 0x56, 0x8B, 0xB1, 0x9C}, (void *)S4R_CEcoSector_AddAmountByKey398, "game::ecosector::CEcoSector::AddAmountByKey398 (0x49DC50)"},
    {0x0049DCF0, {0x80, 0x7C, 0x24, 0x04, 0x01}, (void *)S4R_CEcoSector_SetByte384, "game::ecosector::CEcoSector::SetByte384 (0x49DCF0)"},
    {0x0049DD10, {0x8B, 0x91, 0xAC, 0x03, 0x00}, (void *)S4R_CEcoSector_StoreDwordV3A8, "game::ecosector::CEcoSector::StoreDwordV3A8 (0x49DD10)"},
    {0x0049DD80, {0x53, 0x56, 0x8B, 0xB1, 0x78}, (void *)S4R_CEcoSector_AddAmountByKey374, "game::ecosector::CEcoSector::AddAmountByKey374 (0x49DD80)"},
    {0x0041A400, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_CPile_GivePileToOwner, "game::simulation::CPile::GivePileToOwner (0x41A400; thiscall; ret 4)"},
    {0x0041A910, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CPile_AddEntry, "game::simulation::CPile::AddEntry (0x41A910; thiscall; ret 0xC)"},
    {0x0041C050, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CPile_ChangeKind, "game::simulation::CPile::ChangeKind (0x41C050; static; ret 8)"},
    {0x00459880, {0x8B, 0x4C, 0x24, 0x04, 0xE8}, (void *)S4R_ISettlerRole_SettlerGoalCheck, "game::roles::ISettlerRole::SettlerGoalCheck (0x459880; static; ret 4)"},
    {0x0045CC70, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_ISettlerRole_StartSettlerStep, "game::roles::ISettlerRole::StartSettlerStep (0x45CC70; thiscall; ret 8)"},
    {0x00441750, {0x53, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_CTradingBuildingRole_NotifyOwnerListPair, "game::roles::buildings::CTradingBuildingRole::NotifyOwnerListPair (0x441750)"},
    {0x0043D500, {0x8B, 0xC1, 0x8B, 0x88, 0xAC}, (void *)S4R_CTradingBuildingRole_NotifyOwnerList, "game::roles::buildings::CTradingBuildingRole::NotifyOwnerList (0x43D500)"},
    {0x004439C0, {0x56, 0x8B, 0xF1, 0x66, 0x8B}, (void *)S4R_CWorkshopBuildingRole_ReleaseHolder, "game::roles::buildings::CWorkshopBuildingRole::ReleaseHolder (0x4439C0)"},
    {0x00443370, {0xA1, 0x08, 0x94, 0x62, 0x00}, (void *)S4R_CWorkshopBuildingRole_AdjustField194, "game::roles::buildings::CWorkshopBuildingRole::AdjustField194 (0x443370)"},
    {0x00437670, {0x8B, 0x81, 0x78, 0x01, 0x00}, (void *)S4R_CResidenceBuildingRole_FreeCount, "game::roles::buildings::CResidenceBuildingRole::FreeCount (0x437670)"},
    {0x0043AE10, {0x51, 0x53, 0x8B, 0xD9, 0x55}, (void *)S4R_CStorageBuildingRole_SumForKey, "game::roles::buildings::CStorageBuildingRole::SumForKey (0x43AE10)"},
    {0x00508C90, {0x8B, 0x44, 0x24, 0x0C, 0x83}, (void *)S4R_AIMapCell_RingFindsRecordLow_508C90, "game::ai::AIMapCell::RingFindsRecordLow (0x508C90)"},
    {0x0050A4E0, {0xA1, 0x50, 0x89, 0x7D, 0x00}, (void *)game::ai::S4R_CAIEvaluationTable_Entry_Evaluate_50A4E0, "game::ai::CAIEvaluationTable::Entry::Evaluate (0x50A4E0)"},
    {0x00516080, {0x83, 0xEC, 0x58, 0x57, 0x8B}, (void *)S4R_CAITaskForceEx_Route_516080, "game::ai::taskforce::CAITaskForceEx::Route (0x516080)"},
    {0x0050E430, {0x8B, 0x54, 0x24, 0x08, 0x83}, (void *)S4R_CAIResourceMap_SumNeighbours_50E430, "game::ai::CAIResourceMap::SumNeighbours (0x50E430)"},
    {0x00515010, {0x57, 0xE8, 0x1A, 0x00, 0x00}, (void *)S4R_CAITaskForce_Reset_515010, "game::ai::taskforce::CAITaskForce::Reset (0x515010)"},
    {0x005153F0, {0x8B, 0x0D, 0x70, 0x70, 0x80}, (void *)S4R_CAITaskForce_Step_5153F0, "game::ai::taskforce::CAITaskForce::Step (0x5153F0)"},
    {0x00441D30, {0x51, 0x53, 0x56, 0x8B, 0xF1}, (void *)S4R_CTradingBuildingRole_RefreshTradePiles, "game::roles::buildings::CTradingBuildingRole::RefreshTradePiles (0x441D30; thiscall; ret 0)"},
    {0x004B9330, {0x8B, 0x44, 0x24, 0x04, 0x53}, (void *)S4R_CStatistic_RemoveOfKind, "game::statistics::CStatistic::RemoveOfKind (0x4B9330; thiscall; ret 0xC)"},
    {0x004B1660, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CInternationalTrader_SetFlag, "game::trade::CInternationalTrader::SetFlag (0x4B1660; stdcall; ret 0xC)"},
    {0x004B1680, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CInternationalTrader_ToggleFlag, "game::trade::CInternationalTrader::ToggleFlag (0x4B1680; stdcall; ret 8)"},
    {0x00454550, {0x56, 0x8B, 0xF1, 0xF7, 0x46}, (void *)S4R_MovingEntity_GoalCheck, "game::simulation::MovingEntity::GoalCheck (0x454550)"},
    {0x00434140, {0x83, 0xEC, 0x08, 0x8B, 0x41}, (void *)S4R_NeighbourWalk_Step, "game::map::NeighbourWalk::Step (0x434140)"},
    {0x00508520, {0x8B, 0x44, 0x24, 0x04, 0x56}, (void *)S4R_ObjectKindSectorKey_508520, "game::ai::ObjectKindAndSectorKey (0x508520)"},
    {0x0042A660, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CBuilding_RemoveIdFromObjects_42A660, "game::simulation::CBuilding::RemoveIdFromObjects (0x42A660)"},
    {0x0041AA70, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CPile_ChangeKindTo, "game::simulation::CPile::ChangeKindTo (0x41AA70; thiscall; ret 4)"},
    {0x0041A5F0, {0x56, 0x57, 0x8B, 0x7C, 0x24}, (void *)S4R_CPile_ReserveItems, "game::simulation::CPile::ReserveItems (0x41A5F0; thiscall; ret 4)"},
    {0x0041BAC0, {0x33, 0xC0, 0x53, 0x8A, 0x41}, (void *)S4R_CTaskEntryList_Add, "game::tasks::CTaskEntryList::Add (0x41BAC0; thiscall; ret 0x10)"},
    {0x0041BC40, {0x83, 0xEC, 0x0C, 0x55, 0x57}, (void *)S4R_CTaskEntryList_Load, "game::tasks::CTaskEntryList::Load (0x41BC40; thiscall; ret 4)"},
    {0x00461180, {0x56, 0x8B, 0xF1, 0x8A, 0x86}, (void *)S4R_CCart_ReleaseDirectDamage, "game::simulation::CCart::ReleaseDirectDamage (0x461180)"},
    {0x00461090, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)S4R_CCart_ReleaseDirectDamageSlots, "game::simulation::CCart::ReleaseDirectDamageSlots (0x461090; EH frame not reproduced)"},
    {0x00461350, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CCart_BeginDirectDamage, "game::simulation::CCart::BeginDirectDamage (0x461350)"},
    {0x004612D0, {0x56, 0x57, 0xE8, 0x59, 0x16}, (void *)S4R_CCart_SectorLevelsReached, "game::simulation::CCart::SectorLevelsReached (0x4612D0)"},
    {0x005219B0, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CTiling_ScanRecordList, "game::map::CTiling::ScanRecordList (0x5219B0; cdecl)"},
    {0x00522010, {0x83, 0xEC, 0x28, 0x55, 0x8B}, (void *)S4R_CTiling_MergePendingRecord, "game::map::CTiling::MergePendingRecord (0x522010; cdecl)"},
    {0x00522500, {0xA1, 0x98, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_UnlinkRecordsFromCurrent, "game::map::CTiling::UnlinkRecordsFromCurrent (0x522500; cdecl)"},
    {0x00509990, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_SAIBuildingChainCursor_Begin, "game::ai::SAIBuildingChainCursor::Begin (0x509990; thiscall; ret 8)"},
    {0x005099B0, {0x8B, 0x01, 0x85, 0xC0, 0x7E}, (void *)S4R_SAIBuildingChainCursor_Next, "game::ai::SAIBuildingChainCursor::Next (0x5099B0; thiscall; ret 8)"},
    {0x0050A5C0, {0x53, 0x55, 0x56, 0x57, 0x8B}, (void *)S4R_CAIEvaluationTable_Entry_EvaluateGoods_50A5C0, "game::ai::CAIEvaluationTable::Entry::EvaluateGoods (0x50A5C0; thiscall; ret 4)"},
    {0x0050A690, {0x83, 0xEC, 0x4C, 0x53, 0x55}, (void *)S4R_CAIEvaluationTable_Entry_EvaluateSettlers_50A690, "game::ai::CAIEvaluationTable::Entry::EvaluateSettlers (0x50A690; thiscall; ret 4)"},
    {0x0050A9B0, {0x83, 0xEC, 0x08, 0x53, 0x8B}, (void *)S4R_CAIEvaluationTable_Entry_EvaluateMilBuildings_50A9B0, "game::ai::CAIEvaluationTable::Entry::EvaluateMilBuildings (0x50A9B0; thiscall; ret 4)"},
    {0x00454590, {0x51, 0x53, 0x55, 0x56, 0x57}, (void *)S4R_MovingEntity_GoalValue, "game::simulation::MovingEntity::GoalValue (0x454590)"},
    {0x004B8F00, {0x8B, 0x44, 0x24, 0x04, 0x8D}, (void *)S4R_CStatistic_KindCount, "game::statistics::CStatistic::KindCount (0x4B8F00; thiscall; ret 8)"},
    {0x004B9FC0, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CStatistic_AddWeightedAmount, "game::statistics::CStatistic::AddWeightedAmount (0x4B9FC0; thiscall; ret 0x10)"},
    {0x0041BB10, {0x55, 0x8B, 0x6C, 0x24, 0x08}, (void *)S4R_CTaskEntryList_Remove, "game::tasks::CTaskEntryList::Remove (0x41BB10; thiscall; ret 4)"},
    {0x0041BCF0, {0x51, 0x53, 0x8B, 0x5C, 0x24}, (void *)S4R_CTaskEntryList_Save, "game::tasks::CTaskEntryList::Save (0x41BCF0; thiscall; ret 4)"},
    {0x005217D0, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTiling_MergeTileRecords, "game::map::CTiling::MergeTileRecords (0x5217D0; cdecl)"},
    {0x00521E90, {0x8B, 0x44, 0x24, 0x08, 0x56}, (void *)S4R_CTiling_MergeSectors, "game::map::CTiling::MergeSectors (0x521E90; cdecl)"},
    {0x00521F30, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_CTiling_MergeEcoSectors, "game::map::CTiling::MergeEcoSectors (0x521F30; cdecl)"},
    {0x00520EC0, {0x81, 0xEC, 0x14, 0x09, 0x00}, (void *)S4R_CTiling_RegionTouchesTile, "game::map::CTiling::RegionTouchesTile (0x520EC0; cdecl; bool)"},
    {0x00521A60, {0xA1, 0x6C, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_MarkProbeNeighbours, "game::map::CTiling::MarkProbeNeighbours (0x521A60; cdecl)"},
    {0x00521980, {0xA1, 0xB8, 0x40, 0x90, 0x00}, (void *)S4R_CTiling_GatherProbe, "game::map::CTiling::GatherProbe (0x521980; cdecl)"},
    {0x004626F0, {0x83, 0xEC, 0x24, 0x8B, 0x41}, (void *)S4R_CCart_RingCellsReachLimit, "game::simulation::CCart::RingCellsReachLimit (0x4626F0; thiscall; ret 0; bool)"},
    {0x00462830, {0x83, 0xEC, 0x20, 0x8B, 0x41}, (void *)S4R_CCart_ClaimRingCells, "game::simulation::CCart::ClaimRingCells (0x462830; thiscall; ret 0)"},
    {0x00461280, {0x56, 0x8B, 0xF1, 0x8B, 0x0D}, (void *)S4R_CCart_ReplaceWithPile, "game::simulation::CCart::ReplaceWithPile (0x461280; thiscall; ret 0; bool)"},
    {0x004490A0, {0x53, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CDonkeyRole_AssignWalk, "game::roles::settlers::CDonkeyRole::AssignWalk (0x4490A0; thiscall; ret 8)"},
    {0x00442190, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)S4R_CTradingBuildingRole_ClearTable1D6Bits, "game::roles::buildings::CTradingBuildingRole::ClearTable1D6Bits (0x442190; thiscall; ret 8)"},
    {0x0043EE50, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)S4R_CTradingBuildingRole_SweepEntriesA, "game::roles::buildings::CTradingBuildingRole::SweepEntriesA (0x43EE50; thiscall; ret 0)"},
    {0x0043F000, {0x83, 0xEC, 0x14, 0x53, 0x55}, (void *)S4R_CTradingBuildingRole_SweepEntriesB, "game::roles::buildings::CTradingBuildingRole::SweepEntriesB (0x43F000; thiscall; ret 0)"},
    {0x0043F190, {0x66, 0x8B, 0x81, 0x7C, 0x01}, (void *)S4R_CTradingBuildingRole_ProbeTradeTargets, "game::roles::buildings::CTradingBuildingRole::ProbeTradeTargets (0x43F190; thiscall; ret 0)"},
    {0x0043CD30, {0x83, 0xEC, 0x08, 0x66, 0x8B}, (void *)S4R_CTradingBuildingRole_DrawIconLinks, "game::roles::buildings::CTradingBuildingRole::DrawIconLinks (0x43CD30; thiscall; ret 0)"},
    {0x0041B5E0, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CPileManager_KillPile, "game::simulation::CPileManager::KillPile (0x41B5E0; thiscall; ret 4)"},
    {0x0041B600, {0x8B, 0x44, 0x24, 0x04, 0x85}, (void *)S4R_CPileManager_KillPile_41B600, "game::simulation::CPileManager::KillPile (0x41B600; same code; thiscall; ret 4)"},
    {0x004C73F0, {0x56, 0x57, 0x8B, 0x3D, 0x7C}, (void *)S4R_CLogic_ModifierKeys, "game::simulation::CLogic::ModifierKeys (0x4C73F0; cdecl; ret 0)"},
    {0x00431B90, {0x8B, 0xC1, 0xB2, 0x03, 0x53}, (void *)S4R_CManakopterHallRole_CheckBuilding, "game::roles::buildings::CManakopterHallRole::CheckBuilding (0x431B90; thiscall; ret 4)"},
    {0x00510330, {0x6A, 0xFF, 0x68, 0xDB, 0xA7}, (void *)S4R_CAINormalSectorAI_Create, "game::ai::sectors::CAINormalSectorAI::Create (0x510330; cdecl; ret 0)"},
    {0x00521570, {0x81, 0xEC, 0x08, 0x04, 0x00}, (void *)S4R_CTiling_FloodTileWords, "game::map::CTiling::FloodTileWords (0x521570; cdecl)"},
    {0x0051F2B0, {0x83, 0xEC, 0x08, 0x8B, 0x44}, (void *)S4R_CTiling_MergeTileLinks, "game::map::CTiling::MergeTileLinks (0x51F2B0; cdecl)"},
    {0x00521700, {0xB8, 0x08, 0x00, 0x02, 0x00}, (void *)S4R_CTiling_MoveEcoSectorTiles, "game::map::CTiling::MoveEcoSectorTiles (0x521700; cdecl)"},
    {0x00520CC0, {0x8B, 0x44, 0x24, 0x04, 0x81}, (void *)S4R_CTiling_RebuildTileLinks, "game::map::CTiling::RebuildTileLinks (0x520CC0; cdecl)"},
    {0x00520E60, {0x53, 0x8B, 0x5C, 0x24, 0x0C}, (void *)S4R_CTiling_SplitCellTile, "game::map::CTiling::SplitCellTile (0x520E60; cdecl)"},
    {0x00462940, {0x8B, 0x0D, 0xA8, 0x29, 0x68}, (void *)S4R_CTiling_SectorOfCell, "game::map::CTiling::SectorOfCell (0x462940; cdecl)"},
    {0x00523280, {0x56, 0x8B, 0x31, 0x33, 0xC0}, (void *)S4R_CTiling_FreeSlot, "game::map::CTiling::FreeSlot (0x523280; thiscall; ret 4)"},
    {0x00448DE0, {0x55, 0x56, 0x8B, 0xF1, 0x57}, (void *)S4R_CDonkeyRole_ReleaseTarget34, "game::roles::settlers::CDonkeyRole::ReleaseTarget34 (0x448DE0; thiscall; ret 0)"},
    {0x00448EC0, {0x56, 0x8B, 0xF1, 0x57, 0x6A}, (void *)S4R_CDonkeyRole_ReleaseTarget38, "game::roles::settlers::CDonkeyRole::ReleaseTarget38 (0x448EC0; thiscall; ret 0)"},
    {0x00449240, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, (void *)S4R_CDonkeyRole_SwapTargets, "game::roles::settlers::CDonkeyRole::SwapTargets (0x449240; thiscall; ret 0)"},
    {0x0041CAC0, {0x56, 0x57, 0x8B, 0xF9, 0x83}, (void *)S4R_CTradePileRole_SetState, "game::roles::piles::CTradePileRole::SetState (0x41CAC0; thiscall; ret 4)"},
    {0x0041BC10, {0x33, 0xD2, 0x33, 0xC0, 0x8A}, (void *)S4R_CTaskEntryList_FindIndex, "game::tasks::CTaskEntryList::FindIndex (0x41BC10; thiscall; ret 4)"},
    {0x0043FBB0, {0x51, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_CTradingBuildingRole_ClearShipTarget, "game::roles::buildings::CTradingBuildingRole::ClearShipTarget (0x43FBB0; thiscall; ret 0)"},
    {0x00440DF0, {0x83, 0xEC, 0x60, 0x56, 0x8B}, (void *)S4R_CTradingBuildingRole_RouteCartGoods, "game::roles::buildings::CTradingBuildingRole::RouteCartGoods (0x440DF0; thiscall; ret 0)"},
    {0x004405A0, {0x51, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_CTradingBuildingRole_ClearDonkeyTarget, "game::roles::buildings::CTradingBuildingRole::ClearDonkeyTarget (0x4405A0; thiscall; ret 0)"},
    {0x00468AC0, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CTransportShip_ResetSecondaryDispatch, "game::simulation::CTransportShip::ResetSecondaryDispatch (0x468AC0; thiscall; ret 0)"},
    {0x004B9C50, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)S4R_CStatistic_AddToPlayerSums, "game::statistics::CStatistic::AddToPlayerSums (0x4B9C50; thiscall on the player block; ret 0x14)"},
    {0x004A0F30, {0x8B, 0x44, 0x24, 0x04, 0x8B}, (void *)S4R_CEcoSectorManager_AbsorbSector, "game::ecosector::CEcoSectorManager::AbsorbSector (0x4A0F30; thiscall; ret 8)"},
};
#define HOOK_COUNT (sizeof kHooks / sizeof kHooks[0])

static bool IsExpectedGameBuild()
{
    BYTE             *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos  = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS *nt   = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (base != (BYTE *)0x400000 || nt->FileHeader.TimeDateStamp != S4_MAIN_TIMESTAMP)
        return false;
    for (size_t i = 0; i < HOOK_COUNT; i++)
        if (memcmp((void *)kHooks[i].original, kHooks[i].expected, 5) != 0) {
            S4R_Log("unexpected code at %08X (%s)", (unsigned)kHooks[i].original, kHooks[i].name);
            return false;
        }
    return true;
}

static bool Patch(uintptr_t at, const void *target)
{
    BYTE    jmp[5];
    DWORD   old;
    int32_t rel = (int32_t)((uintptr_t)target - (at + 5));

    jmp[0] = 0xE9;
    memcpy(jmp + 1, &rel, 4);
    if (!VirtualProtect((void *)at, 5, PAGE_EXECUTE_READWRITE, &old))
        return false;
    memcpy((void *)at, jmp, 5);
    VirtualProtect((void *)at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, 5);
    return true;
}

/* is name one of the comma-separated entries of list? */
static bool IsListed(const char *list, const char *name)
{
    size_t n = strlen(name);
    for (const char *p = list; *p;) {
        const char *end = strchr(p, ',');
        size_t      len = end ? (size_t)(end - p) : strlen(p);
        if (len == n && memcmp(p, name, n) == 0)
            return true;
        if (!end)
            break;
        p = end + 1;
    }
    return false;
}

/* test switch (not part of the original): S4REBUILD_COUNT=1 counts the calls of every hook. Each hook then jumps
   through a stub that increments its counter (inc dword [counter]) and jumps to the rebuilt function, so the
   arguments, the stack and the ret N of the thunk are unchanged. The counts are logged when the DLL detaches. */
static volatile uint32_t g_hitCounts[HOOK_COUNT];
static BYTE             *g_countStubs;
static bool              g_counting;

static bool MakeCountStub(size_t i, const void *rebuilt, void **stub)
{
    BYTE   *at = g_countStubs + 16 * i;
    int32_t rel = (int32_t)((uintptr_t)rebuilt - ((uintptr_t)at + 11));
    uint32_t counter = (uint32_t)(uintptr_t)&g_hitCounts[i];
    at[0] = 0xFF; /* inc dword ptr [counter] */
    at[1] = 0x05;
    memcpy(at + 2, &counter, 4);
    at[6] = 0xE9; /* jmp rebuilt */
    memcpy(at + 7, &rel, 4);
    *stub = at;
    return true;
}

static void DumpHitCounts()
{
    for (size_t i = 0; i < HOOK_COUNT; i++)
        if (g_hitCounts[i] != 0)
            S4R_Log("hits %u %s", (unsigned)g_hitCounts[i], kHooks[i].name);
}

/* Assumed-unused hooks (the entries of kHooks with assumedUnused set, from the static analysis of the callers): the
   trampoline logs the first call of each hook and counts all calls; the counts are logged at detach. Logging only: no
   message box. The trampoline saves the flags and all registers, so the arguments, ECX of a thiscall and the stack are
   unchanged when it jumps to the next target (the count stub or the rebuilt function). S4REBUILD_TRAP=0 leaves them out. */
static volatile uint32_t g_trapCounts[HOOK_COUNT];
static BYTE             *g_trapStubs;
static bool              g_trapping;

static void CC_CDECL TrapHit(uint32_t idx)
{
    if (g_trapCounts[idx]++ == 0)
        S4R_Log("ASSUMED UNUSED HOOK CALLED: %08X %s", (unsigned)kHooks[idx].original, kHooks[idx].name);
}

static bool MakeTrapStub(size_t i, const void *next, void **stub)
{
    BYTE    *at = g_trapStubs + 32 * i;
    uint32_t idx = (uint32_t)i;
    int32_t  relCall, relJmp;

    at[0] = 0x9C;                       /* pushfd */
    at[1] = 0x60;                       /* pushad */
    at[2] = 0x68;                       /* push idx */
    memcpy(at + 3, &idx, 4);
    at[7] = 0xE8;                       /* call TrapHit (returns to offset 12) */
    relCall = (int32_t)((uintptr_t)&TrapHit - ((uintptr_t)at + 12));
    memcpy(at + 8, &relCall, 4);
    at[12] = 0x83;                      /* add esp, 4 */
    at[13] = 0xC4;
    at[14] = 0x04;
    at[15] = 0x61;                      /* popad */
    at[16] = 0x9D;                      /* popfd */
    at[17] = 0xE9;                      /* jmp next */
    relJmp = (int32_t)((uintptr_t)next - ((uintptr_t)at + 22));
    memcpy(at + 18, &relJmp, 4);
    *stub = at;
    return true;
}

static void DumpTrapCounts()
{
    unsigned flagged = 0, called = 0;
    for (size_t i = 0; i < HOOK_COUNT; i++) {
        if (kHooks[i].assumedUnused)
            flagged++;
        if (g_trapCounts[i] != 0) {
            called++;
            S4R_Log("assumed unused hook called %u times: %08X %s", (unsigned)g_trapCounts[i],
                    (unsigned)kHooks[i].original, kHooks[i].name);
        }
    }
    S4R_Log("assumed unused hooks: %u in the table, %u called in this run", flagged, called);
}

/* Caller trace (debugging only, S4REBUILD_CALLERS=1): a trampoline at the start of two original routines logs the
   return address and the first three stack arguments of the first calls, then runs the original instructions it
   replaced and continues in the original routine. Logging only. */
static volatile uint32_t g_callerLogs[2];
static BYTE             *g_callerStubs;
static const uintptr_t   kCallerAt[2]    = {0x00521270u, 0x004A09E0u};
static const uintptr_t   kCallerNext[2]  = {0x00521275u, 0x004A09E7u};
static const BYTE        kCallerReplay[2][8] = {{0xB8, 0x08, 0x00, 0x02, 0x00, 0, 0, 0},
                                                {0x53, 0x55, 0x56, 0x8B, 0x74, 0x24, 0x14, 0}};
static const size_t      kCallerReplayLen[2] = {5, 7};
static const char       *kCallerName[2]  = {"CTiling flood fill (0x521270)", "eco sector routine (0x4A09E0)"};

static void CC_CDECL CallerTrace(uint32_t who, uint32_t ret, uint32_t a1, uint32_t a2, uint32_t a3)
{
    if (g_callerLogs[who]++ < 40)
        S4R_Log("CALLER %s ret=%08X a1=%08X a2=%08X a3=%08X", kCallerName[who], (unsigned)ret, (unsigned)a1,
                (unsigned)a2, (unsigned)a3);
}

static bool MakeCallerStub(size_t w, BYTE *at)
{
    size_t  n = 0;
    uint32_t who = (uint32_t)w;
    int32_t rel;
    at[n++] = 0x9C;                     /* pushfd */
    at[n++] = 0x60;                     /* pushad */
    for (int k = 0; k < 4; k++) {       /* push a3, a2, a1, ret: each is at [esp+48] after the previous push */
        at[n++] = 0xFF;
        at[n++] = 0x74;
        at[n++] = 0x24;
        at[n++] = 0x30;
    }
    at[n++] = 0x68;                     /* push who */
    memcpy(at + n, &who, 4);
    n += 4;
    at[n++] = 0xE8;                     /* call CallerTrace */
    rel = (int32_t)((uintptr_t)&CallerTrace - ((uintptr_t)at + n + 4));
    memcpy(at + n, &rel, 4);
    n += 4;
    at[n++] = 0x83;                     /* add esp, 20 */
    at[n++] = 0xC4;
    at[n++] = 0x14;
    at[n++] = 0x61;                     /* popad */
    at[n++] = 0x9D;                     /* popfd */
    memcpy(at + n, kCallerReplay[w], kCallerReplayLen[w]);
    n += kCallerReplayLen[w];
    at[n++] = 0xE9;                     /* jmp back into the original routine */
    rel = (int32_t)(kCallerNext[w] - ((uintptr_t)at + n + 4));
    memcpy(at + n, &rel, 4);
    n += 4;
    return n <= 64;
}

static void InstallCallerTraps()
{
    char flag[8] = "";
    if (!GetEnvironmentVariableA("S4REBUILD_CALLERS", flag, sizeof flag) || flag[0] != '1')
        return;
    g_callerStubs = (BYTE *)VirtualAlloc(NULL, 64 * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!g_callerStubs) {
        S4R_Log("caller trace: no memory for the trampolines");
        return;
    }
    for (size_t w = 0; w < 2; w++) {
        BYTE *at = g_callerStubs + 64 * w;
        if (!MakeCallerStub(w, at)) {
            S4R_Log("caller trace: stub too long for %08X", (unsigned)kCallerAt[w]);
            continue;
        }
        if (Patch(kCallerAt[w], at))
            S4R_Log("caller trace installed at %08X (%s)", (unsigned)kCallerAt[w], kCallerName[w]);
        else
            S4R_Log("caller trace FAILED at %08X", (unsigned)kCallerAt[w]);
    }
}

static void InstallHooks()
{
    char flag[8];
    if (GetEnvironmentVariableA("S4REBUILD", flag, sizeof flag) && flag[0] == '0') {
        S4R_Log("S4REBUILD=0: nothing installed, the original code runs (DbgHelp fix still applied)");
        return;
    }
    if (!IsExpectedGameBuild()) {
        S4R_Log("host is not S4_Main.exe build %08X: nothing installed, the original code runs", S4_MAIN_TIMESTAMP);
        return;
    }
    /* test switch (not part of the original): S4REBUILD_SKIP=name,name leaves those hooks out, so the
       original code runs for them; used to compare rebuilt code with the original */
    char skip[32768] = ""; /* a list of all hook names is longer than 8 KiB */
    GetEnvironmentVariableA("S4REBUILD_SKIP", skip, sizeof skip);
    char count[8] = "";
    g_counting = GetEnvironmentVariableA("S4REBUILD_COUNT", count, sizeof count) && count[0] == '1';
    if (g_counting) {
        g_countStubs = (BYTE *)VirtualAlloc(NULL, 16 * HOOK_COUNT, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!g_countStubs) {
            S4R_Log("S4REBUILD_COUNT: no memory for the counters, the hooks are not counted");
            g_counting = false;
        }
    }
    char trap[8] = "";
    g_trapping = !GetEnvironmentVariableA("S4REBUILD_TRAP", trap, sizeof trap) || trap[0] != '0';
    if (g_trapping) {
        g_trapStubs = (BYTE *)VirtualAlloc(NULL, 32 * HOOK_COUNT, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!g_trapStubs) {
            S4R_Log("assumed unused hooks: no memory for the trap stubs, not trapped");
            g_trapping = false;
        }
    }
    unsigned ok = 0, skipped = 0, trapped = 0;
    for (size_t i = 0; i < HOOK_COUNT; i++) {
        if (IsListed(skip, kHooks[i].name)) {
            skipped++;
            continue;
        }
        const void *target = kHooks[i].rebuilt;
        if (g_counting) {
            void *stub;
            MakeCountStub(i, kHooks[i].rebuilt, &stub);
            target = stub;
        }
        if (g_trapping && kHooks[i].assumedUnused) {
            void *stub;
            MakeTrapStub(i, target, &stub);
            target = stub;
            trapped++;
        }
        if (Patch(kHooks[i].original, target))
            ok++;
        else
            S4R_Log("FAILED to install %s at %08X", kHooks[i].name, (unsigned)kHooks[i].original);
    }
    S4R_Log("%u of %u rebuilt functions installed", ok, (unsigned)HOOK_COUNT);
    InstallCallerTraps();
    if (g_trapping)
        S4R_Log("%u assumed unused hooks trapped (logging only)", trapped);
    if (skipped)
        S4R_Log("%u left out by S4REBUILD_SKIP=%s", skipped, skip);
}

/*
 * Compatibility fix (not part of the original game):
 * the game ships DbgHelp.dll 5.00.2195 (Windows 2000), which BB_Support loads with
 * LoadLibraryA("DbgHelp.dll"). Current graphics drivers (e.g. AMD atiumdag.dll)
 * import MiniDumpWriteDump from dbghelp.dll, get bound to that old copy and fail
 * with "entry point not found". Loading the system dbghelp.dll first makes every
 * LoadLibrary("DbgHelp.dll") by name return the system copy instead.
 */
static void PreloadSystemDbgHelp()
{
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH - 16); /* SysWOW64 for this 32-bit process */
    if (n == 0 || n >= MAX_PATH - 16)
        return;
    lstrcatA(path, "\\dbghelp.dll");
    S4R_Log("preloading %s: %s", path, LoadLibraryA(path) ? "ok" : "FAILED");
}

/* A crash logger: the game's own "Fatal error" dialog only names the address, so every access violation
   (and the other fatal exception codes) is written to the log first, with the registers and the words on top
   of the stack (return addresses of the callers). The handler only logs: the game's handler still runs. */
static LONG WINAPI CrashLogger(EXCEPTION_POINTERS *ep)
{
    static int count;
    DWORD      code = ep->ExceptionRecord->ExceptionCode;
    /* 0xE06D7363: a C++ throw (MSVC _CxxThrowException) that nothing catches, the one of the fatal error "Exception 0xe06d7363" */
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION &&
        code != EXCEPTION_PRIV_INSTRUCTION && code != EXCEPTION_STACK_OVERFLOW && code != EXCEPTION_INT_DIVIDE_BY_ZERO &&
        code != 0xE06D7363)
        return EXCEPTION_CONTINUE_SEARCH;
    /* the startup throws (failed Version.txt open, caught by the game) use up the first entries: keep the limit high
       enough that the throws after the save load are logged too */
    if (count++ >= 200)
        return EXCEPTION_CONTINUE_SEARCH;
    const CONTEXT *c = ep->ContextRecord;
    S4R_Log("CRASH exception 0x%08lX at 0x%08lX (access %lu at 0x%08lX)", code, (DWORD)(uintptr_t)ep->ExceptionRecord->ExceptionAddress,
            ep->ExceptionRecord->NumberParameters > 0 ? (DWORD)ep->ExceptionRecord->ExceptionInformation[0] : 0,
            ep->ExceptionRecord->NumberParameters > 1 ? (DWORD)ep->ExceptionRecord->ExceptionInformation[1] : 0);
    S4R_Log("CRASH eax %08lX ebx %08lX ecx %08lX edx %08lX esi %08lX edi %08lX ebp %08lX esp %08lX eip %08lX", c->Eax, c->Ebx, c->Ecx,
            c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp, c->Eip);
    {
        /* the game tick: game::CGameClock::Tick reads the dword at CGameClock::kTickOffset of the clock object at
           CGameClock::kGlobalPointer. The memory may be bad after the fault, so both reads are checked first; "?" when
           they cannot be read */
        const game::CGameClock *clock = *reinterpret_cast<const game::CGameClock *const *>(game::CGameClock::kGlobalPointer);
        if (clock != NULL && !IsBadReadPtr(&clock->tick, sizeof(int32_t)))
            S4R_Log("CRASH tick %d", (int)clock->GetTick());
        else
            S4R_Log("CRASH tick ?");
    }
    {
        HMODULE mod = NULL;
        char    name[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)(uintptr_t)c->Eip, &mod))
            GetModuleFileNameA(mod, name, MAX_PATH);
        S4R_Log("CRASH eip in module %s (base %p)", name, (void *)mod);
    }
    /* the words on the stack that point into the game (0x401000-0x5C0737) or into this DLL */
    HMODULE self = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&CrashLogger, &self);
    const DWORD *sp = (const DWORD *)c->Esp;
    char         line[256];
    int          n = 0, found = 0;
    for (int i = 0; i < 256 && found < 24; i++) {
        DWORD v;
        if (!ReadProcessMemory(GetCurrentProcess(), sp + i, &v, 4, NULL))
            break;
        bool game = v >= 0x401000 && v < 0x5C0737;
        bool dll  = self && v >= (DWORD)(uintptr_t)self && v < (DWORD)(uintptr_t)self + 0x74000;
        if (!game && !dll)
            continue;
        n += wsprintfA(line + n, " %s%08lX", dll ? "dll+" : "", dll ? v - (DWORD)(uintptr_t)self : v);
        found++;
        if (n > 200) {
            S4R_Log("CRASH stack:%s", line);
            n = 0;
            line[0] = 0;
        }
    }
    if (n)
        S4R_Log("CRASH stack:%s", line);
    return EXCEPTION_CONTINUE_SEARCH;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE hDll, DWORD reason, void *reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_DETACH) {
        if (g_counting)
            DumpHitCounts();
        if (g_trapping)
            DumpTrapCounts();
        return TRUE;
    }
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    DisableThreadLibraryCalls(hDll);

    DWORD n = GetModuleFileNameA(hDll, g_logPath, MAX_PATH);
    while (n > 0 && g_logPath[n - 1] != '\\')
        n--;
    if (n == 0 || n + 16 > MAX_PATH)
        g_logPath[0] = '\0';
    else
        lstrcpyA(g_logPath + n, "S4Rebuild.log");

    S4R_Log("S4Rebuild.dll loaded into process %lu", GetCurrentProcessId());
    AddVectoredExceptionHandler(1, CrashLogger);
    PreloadSystemDbgHelp();
    game::movement::WalkKinds::RegisterBuiltin();
    game::movement::ship::CWalkingShip::RegisterKind();
    InstallHooks();
    return TRUE;
}
