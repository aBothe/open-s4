# Class coverage (RTTI classes of S4_Main.exe, 2026-12-28)

Generated from `tools\rtti.py` (the binary's RTTI names) and the source tree: "declared" = a `class` or `struct` definition (forward declarations do not count) under `main\src`; "hook entries" = the hook-table entries whose name mentions the class. Library and template classes (MSVC runtime, BaseLib, CRT) are listed too and show as not declared. Approximate, see docs/open-points.md.

| class | vtable | status | declared in | hook entries |
|---|---|---|---|---:|
| ?$CRingBuffer@VCEvn_Logic@@ | 5DC41C | not declared |  | 0 |
| ?$TDestructor@VCDefineTranslator@@ | 5D6AD8 | not declared |  | 0 |
| ?$TSparseMap@E | 5C1A5C | not declared |  | 0 |
| ?$TStaticConfigIntArray@$03 | 5E8B2C | not declared |  | 0 |
| ?$TStaticConfigIntArray@$05 | 5D68E0 | not declared |  | 0 |
| ?$TStaticConfigIntArray@$07 | 5D7A6C | not declared |  | 0 |
| BadClassID | 5C1F84 | covered (declared, hooked) | game/persistence/BadClassID.hpp | 1 |
| CAddOn | 5DC28C | covered (declared, hooked) | addons/CAddOn.hpp | 3 |
| CAddSoldierSideBarInfo | 5D74C8 | covered (declared, hooked) | game/info/CAddSoldierSideBarInfo.hpp | 2 |
| CAddToolSideBarInfo | 5D74D4 | covered (declared, hooked) | game/info/CAddToolSideBarInfo.hpp | 2 |
| CAddVehicleBarInfo | 5D751C | covered (declared, hooked) | game/info/CAddVehicleBarInfo.hpp | 2 |
| CAIAgent | 5F5990 | covered (declared, hooked) | game/ai/agents/CAIAgent.hpp | 8 |
| CAIAgentAttack | 5F5A94 | covered (declared, hooked) | game/ai/agents/CAIAgentAttack.hpp | 8 |
| CAIAgentDarkTribeAttack | 5F58A4 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeAttack.hpp | 24 |
| CAIAgentDarkTribeDarkGardeners | 5F7238 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeDarkGardeners.hpp | 3 |
| CAIAgentDarkTribeManakopterHalls | 5F71A8 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp | 5 |
| CAIAgentDarkTribeManakopters | 5F71D8 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeManakopters.hpp | 3 |
| CAIAgentDarkTribeMushroomFarms | 5F7220 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeMushroomFarms.hpp | 3 |
| CAIAgentDarkTribeRecruitment | 5F7208 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeRecruitment.hpp | 3 |
| CAIAgentDarkTribeShamans | 5F71F0 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeShamans.hpp | 3 |
| CAIAgentDarkTribeSquadManager | 5F71C0 | covered (declared, hooked) | game/ai/darktribe/CAIAgentDarkTribeSquadManager.hpp | 3 |
| CAIAgentEvalDefence | 5F5D40 | covered (declared, hooked) | game/ai/agents/CAIAgentEvalDefence.hpp | 7 |
| CAIAgentEvalOffence | 5F73E4 | covered (declared, hooked) | game/ai/agents/CAIAgentEvalOffence.hpp | 3 |
| CAIAgentEvaluation | 5F5C54 | covered (declared, hooked) | game/ai/agents/CAIAgentEvaluation.hpp | 3 |
| CAIAgentGardeners | 5F73B4 | covered (declared, hooked) | game/ai/agents/CAIAgentGardeners.hpp | 3 |
| CAIAgentGeologists | 5F73CC | covered (declared, hooked) | game/ai/agents/CAIAgentGeologists.hpp | 1 |
| CAIAgentGlobalSuicideMission | 5F6940 | covered (declared, hooked) | game/ai/agents/CAIAgentGlobalSuicideMission.hpp | 6 |
| CAIAgentIntruderCombat | 5F5D58 | covered (declared, hooked) | game/ai/agents/CAIAgentIntruderCombat.hpp | 4 |
| CAIAgentMovingHome | 5F739C | covered (declared, hooked) | game/ai/agents/CAIAgentMovingHome.hpp | 3 |
| CAIAgentPioneers | 5F5D70 | covered (declared, hooked) | game/ai/agents/CAIAgentPioneers.hpp | 5 |
| CAIAgentRecruitment | 5F5D88 | covered (declared, hooked) | game/ai/agents/CAIAgentRecruitment.hpp | 4 |
| CAIAgentSquads | 5F5F48 | covered (declared, hooked) | game/ai/agents/CAIAgentSquads.hpp | 4 |
| CAIAgentSuicideMissions | 5F7384 | covered (declared, hooked) | game/ai/agents/CAIAgentSuicideMissions.hpp | 3 |
| CAIAgentThieves | 5F736C | covered (declared, hooked) | game/ai/agents/CAIAgentThieves.hpp | 3 |
| CAIAgentTowerOccupation | 5F7354 | covered (declared, hooked) | game/ai/agents/CAIAgentTowerOccupation.hpp | 3 |
| CAIConfigInt | 5C5A14 | covered (declared, hooked) | game/ai/config/CAIConfigInt.hpp | 68 |
| CAIConfigIntEx | 5F6F4C | covered (declared, hooked) | game/ai/config/CAIConfigIntEx.hpp | 27 |
| CAIDarkTribe | 5F5790 | covered (declared, hooked) | game/ai/darktribe/CAIDarkTribe.hpp | 38 |
| CAIDarkTribePlayerAI | 5F6A90 | covered (declared, hooked) | game/ai/players/CAIDarkTribePlayerAI.hpp | 8 |
| CAIDarkTribeSectorAI | 5F7178 | covered (declared, hooked) | game/ai/sectors/CAIDarkTribeSectorAI.hpp | 13 |
| CAIEcoSectorAIEx | 5F6108 | covered (declared, hooked) | game/ai/sectors/CAIEcoSectorAIEx.hpp | 4 |
| CAIEntityInfoEx | 5F61FC | covered (declared, hooked) | game/ai/entities/CAIEntityInfoEx.hpp | 1 |
| CAIEntityInfoTower | 5F61F4 | covered (declared, hooked) | game/ai/entities/CAIEntityInfoTower.hpp | 1 |
| CAIEventQueue | 5F6470 | covered (declared, hooked) | game/ai/CAIEventQueue.hpp | 10 |
| CAIGoalCache | 5F73FC | covered (declared, hooked) | game/ai/CAIGoalCache.hpp | 2 |
| CAIMain | 5F6628 | covered (declared, hooked) | game/ai/CAIMain.hpp | 20 |
| CAINormalPlayerAI | 5F6B80 | covered (declared, hooked) | game/ai/players/CAINormalPlayerAI.hpp | 5 |
| CAINormalSectorAI | 5F7324 | covered (declared, hooked) | game/ai/sectors/CAINormalSectorAI.hpp | 29 |
| CAIPlayerAI | 5F6924 | covered (declared, hooked) | game/ai/players/CAIPlayerAI.hpp | 11 |
| CAIScheduler | 5F59A8 | covered (declared, hooked) | game/ai/agents/CAIScheduler.hpp | 6 |
| CAIScripting | 5F6F78 | covered (declared, hooked) | game/ai/CAIScripting.hpp | 20 |
| CAISectorAI | 5F7060 | covered (declared, hooked) | game/ai/sectors/CAISectorAI.hpp | 17 |
| CAIShaman | 5F74DC | covered (declared, hooked) | game/ai/darktribe/CAIShaman.hpp | 6 |
| CAITaskForce | 5F75FC | covered (declared, hooked) | game/ai/taskforce/CAITaskForce.hpp | 19 |
| CAITaskForceDarkGardeners | 5F76A0 | covered (declared, hooked) | game/ai/taskforce/CAITaskForceDarkGardeners.hpp | 2 |
| CAITaskForceEx | 5F6988 | covered (declared, hooked) | game/ai/taskforce/CAITaskForceEx.hpp | 1 |
| CAITaskForceGroup | 5F762C | covered (declared, hooked) | game/ai/taskforce/CAITaskForceGroup.hpp | 4 |
| CAITaskForceManakopters | 5F7638 | covered (declared, hooked) | game/ai/taskforce/CAITaskForceManakopters.hpp | 3 |
| CAITaskForcePriests | 5F7844 | covered (declared, hooked) | game/ai/taskforce/CAITaskForcePriests.hpp | 3 |
| CAITaskForcePriestsMaya | 5F78BC | covered (declared, hooked) | game/ai/taskforce/CAITaskForcePriestsMaya.hpp | 1 |
| CAITaskForcePriestsRoman | 5F7934 | covered (declared, hooked) | game/ai/taskforce/CAITaskForcePriestsRoman.hpp | 1 |
| CAITaskForcePriestsTrojan | 5F7880 | covered (declared, hooked) | game/ai/taskforce/CAITaskForcePriestsTrojan.hpp | 1 |
| CAITaskForcePriestsViking | 5F78F8 | covered (declared, hooked) | game/ai/taskforce/CAITaskForcePriestsViking.hpp | 1 |
| CAITaskForceReservoir | 5F6958 | covered (declared, hooked) | game/ai/taskforce/CAITaskForceReservoir.hpp | 3 |
| CAITaskForceShamans | 5F766C | covered (declared, hooked) | game/ai/taskforce/CAITaskForceShamans.hpp | 2 |
| CAITaskForceSquad | 5F7810 | covered (declared, hooked) | game/ai/taskforce/CAITaskForceSquad.hpp | 10 |
| CAIWatchTowers | 5F7A48 | covered (declared, hooked) | game/ai/entities/CAIWatchTowers.hpp | 11 |
| CAnimal | 5C2F90 | covered (declared, hooked) | game/animals/CAnimal.hpp | 14 |
| CAnimalRanchRole | 5C41C0 | covered (declared, hooked) | game/roles/buildings/CAnimalRanchRole.hpp | 10 |
| CAnyWherePileRole | 5C36B4 | covered (declared, hooked) | game/roles/piles/CAnyWherePileRole.hpp | 16 |
| CAStar64Catapult | 5F7CDC | covered (declared, hooked) | game/movement/CAStar64Catapult.hpp | 2 |
| CAStar64Normal | 5F7CCC | covered (declared, hooked) | game/movement/CAStar64Normal.hpp | 2 |
| CAStar64Ship | 5F7CE4 | covered (declared, hooked) | game/movement/CAStar64Ship.hpp | 2 |
| CAStar64Worker | 5F7CD4 | covered (declared, hooked) | game/movement/CAStar64Worker.hpp | 2 |
| CBarrackRole | 5C439C | covered (declared, hooked) | game/roles/buildings/CBarrackRole.hpp | 20 |
| CBarracksInfo | 5D73F0 | covered (declared, hooked) | game/info/CBarracksInfo.hpp | 2 |
| CBBObject | 5D6FE0 | covered (declared, hooked) | util/CBBObject.hpp | 2 |
| CBigTempleRole | 5C44F4 | covered (declared, hooked) | game/roles/buildings/CBigTempleRole.hpp | 17 |
| CBuilderRole | 5C6720 | covered (declared, hooked) | game/roles/settlers/CBuilderRole.hpp | 14 |
| CBuilding | 5C464C | covered (declared, hooked) | game/objects/CBuilding.hpp | 33 |
| CBuildingInfoEx | 5D7390 | covered (declared, hooked) | game/info/CBuildingInfoEx.hpp | 2 |
| CBuildingSiteInfo | 5D739C | covered (declared, hooked) | game/info/CBuildingSiteInfo.hpp | 2 |
| CBuildingSitePileRole | 5C3830 | covered (declared, hooked) | game/roles/piles/CBuildingSitePileRole.hpp | 9 |
| CBuildingSiteRole | 5C50E0 | covered (declared, hooked) | game/roles/buildings/CBuildingSiteRole.hpp | 34 |
| CBuildingSupplyPriority | 5D68D4 | covered (declared, hooked) | game/ecosector/supply/CBuildingSupplyPriority.hpp | 8 |
| CCarrierRole | 5C6904 | covered (declared, hooked) | game/roles/settlers/CCarrierRole.hpp | 20 |
| CCart | 5C9B78 | covered (declared, hooked) | game/objects/CCart.hpp | 47 |
| CCastleRole | 5C4A94 | covered (declared, hooked) | game/roles/buildings/CCastleRole.hpp | 14 |
| CCatapult | 5C9D40 | covered (declared, hooked) | game/objects/CCatapult.hpp | 17 |
| CCDDrive | 5DA930 | covered (declared, hooked) | game/CCDDrive.hpp | 4 |
| CClient | 603B98 | covered (declared, hooked) | game/net/CClient.hpp | 5 |
| CClientList | 603C74 | covered (declared, hooked) | game/net/CClientList.hpp | 17 |
| CClipboard | 5DBF30 | covered (declared, hooked) | CClipboard.hpp | 4 |
| CConfigVar | 5C5A40 | covered (declared, hooked) | config/CConfigVar.hpp | 32 |
| CDarkGardenerRole | 5C6A60 | covered (declared, hooked) | game/roles/settlers/CDarkGardenerRole.hpp | 14 |
| CDarkMushroomFarmRole | 5C4908 | covered (declared, hooked) | game/roles/buildings/CDarkMushroomFarmRole.hpp | 22 |
| CDarkTempleRole | 5C540C | covered (declared, hooked) | game/roles/buildings/CDarkTempleRole.hpp | 23 |
| CDarkTribe | 5D69E0 | covered (declared, hooked) | game/CDarkTribe.hpp | 13 |
| CDecoObject | 5C25A4 | covered (declared, hooked) | game/objects/CDecoObject.hpp | 20 |
| CDeliverPileRole | 5C3958 | covered (declared, hooked) | game/roles/piles/CDeliverPileRole.hpp | 10 |
| CDestructor | 5D6AE0 | not declared |  | 0 |
| CDiggerRole | 5C6BBC | covered (declared, hooked) | game/roles/settlers/CDiggerRole.hpp | 16 |
| CDonkeyRole | 5C6D18 | covered (declared, hooked) | game/roles/settlers/CDonkeyRole.hpp | 27 |
| CDoorRole | 5C6EA4 | covered (declared, hooked) | game/roles/settlers/CDoorRole.hpp | 17 |
| CEcoManager | 5F5264 | covered (declared, hooked) | game/ecosector/CEcoManager.hpp | 100 |
| CEconomyGameInfo | 5D7498 | covered (declared, hooked) | game/info/CEconomyGameInfo.hpp | 2 |
| CEcoSector | 5D6BBC | covered (declared, hooked) | game/ecosector/CEcoSector.hpp | 51 |
| CEffects | 5D6F60 | covered (declared, hooked) | game/CEffects.hpp | 43 |
| CEndStatistic | 5D70BC | covered (declared, hooked) | game/CEndStatistic.hpp | 11 |
| CEntityEvent | 5C2524 | covered (declared, hooked) | game/tasks/CEntityEvent.hpp | 15 |
| CEntityTask | 5C3018 | covered (declared, hooked) | game/tasks/CEntityTask.hpp | 13 |
| CErrorMessages | 5DC0E8 | covered (declared, hooked) | game/CErrorMessages.hpp | 4 |
| CEvn_Logic | 5DC46C | covered (declared, hooked) | engine/eventengine/CEvn_Logic.hpp | 7 |
| CExtendedMenuInfo | 5D74A4 | covered (declared, hooked) | game/info/CExtendedMenuInfo.hpp | 2 |
| CExtraCD | 5DC2E0 | covered (declared, hooked) | addons/CExtraCD.hpp | 4 |
| CEyeCatcherBarInfo | 5D7504 | covered (declared, hooked) | game/info/CEyeCatcherBarInfo.hpp | 2 |
| CEyeCatcherRole | 5C498C | covered (declared, hooked) | game/roles/buildings/CEyeCatcherRole.hpp | 17 |
| CFarmBuildingRole | 5C4CA4 | covered (declared, hooked) | game/roles/buildings/CFarmBuildingRole.hpp | 19 |
| CFerryLoadInfo | 5D7438 | covered (declared, hooked) | game/info/CFerryLoadInfo.hpp | 2 |
| CFerryShip | 5CA328 | covered (declared, hooked) | game/objects/CFerryShip.hpp | 25 |
| CFile | 5C1B68 | covered (declared, hooked) | io/CFile.hpp | 19 |
| CFileEx | 5C1C68 | covered (declared, hooked) | io/CFileEx.hpp | 21 |
| CFleeRole | 5C7000 | covered (declared, hooked) | game/roles/settlers/CFleeRole.hpp | 17 |
| CFogging | 5F7DEC | covered (declared, hooked) | game/map/CFogging.hpp | 22 |
| CFreeCarrierInfo | 5D7468 | covered (declared, hooked) | game/info/CFreeCarrierInfo.hpp | 2 |
| CFreeWorkerRole | 5C715C | covered (declared, hooked) | game/roles/settlers/CFreeWorkerRole.hpp | 15 |
| CFutureEvents | 5D71A0 | covered (declared, hooked) | CFutureEvents.hpp | 17 |
| CGame_InitNetwork | 603D50 | covered (declared, hooked) | CGame_InitNetwork.hpp | 5 |
| CGameChunkGeneral | 5D91B0 | covered (declared, hooked) | game/savegame/CGameChunkGeneral.hpp | 1 |
| CGameHost | 603F64 | covered (declared, hooked) | game/net/CGameHost.hpp | 89 |
| CGameScriptManager | 5CC810 | covered (declared, hooked) | game/script/CGameScriptManager.hpp | 28 |
| CGameState | 5D816C | covered (declared, hooked) | game/states/CGameState.hpp | 4 |
| CGameStateEventHandle | 5DC640 | not declared |  | 0 |
| CGardenerRole | 5C72C8 | covered (declared, hooked) | game/roles/settlers/CGardenerRole.hpp | 14 |
| CGatherBuildingRole | 5C4D28 | covered (declared, hooked) | game/roles/buildings/CGatherBuildingRole.hpp | 19 |
| CGeologistRole | 5C7424 | covered (declared, hooked) | game/roles/settlers/CGeologistRole.hpp | 18 |
| CGfxManager | 604B0C | covered (declared, hooked) | resources/CGfxManager.hpp | 11 |
| CGoodDistributionInfo | 5D748C | covered (declared, hooked) | game/info/CGoodDistributionInfo.hpp | 2 |
| CGoodsStatisticInfo | 5D7474 | covered (declared, hooked) | game/info/CGoodsStatisticInfo.hpp | 2 |
| CGoodTransportPriority | 5D7298 | covered (declared, hooked) | game/ecosector/CGoodTransportPriority.hpp | 6 |
| CGroupMgr | 5CC298 | covered (declared, hooked) | game/CGroupMgr.hpp | 17 |
| CGroupSideBarInfo | 5D74BC | covered (declared, hooked) | game/info/CGroupSideBarInfo.hpp | 2 |
| CGuiEventHandler | 602040 | covered (declared, hooked) | CGuiEventHandler.hpp | 33 |
| CHive | 5C27C4 | covered (declared, hooked) | game/objects/CHive.hpp | 11 |
| CHJBMgr | 5C7580 | covered (declared, hooked) | game/cheats/CHJBMgr.hpp | 9 |
| CHJBRole | 5C7674 | covered (declared, hooked) | game/roles/CHJBRole.hpp | 11 |
| CHouseWorkerRole | 5C7890 | covered (declared, hooked) | game/roles/settlers/CHouseWorkerRole.hpp | 14 |
| CHunterRole | 5C79F8 | covered (declared, hooked) | game/roles/settlers/CHunterRole.hpp | 16 |
| CInfoExchangeEx | 5D7378 | covered (declared, hooked) | game/info/CInfoExchangeEx.hpp | 2 |
| CInfoExchangeInt | 5D7384 | covered (declared, hooked) | game/info/CInfoExchangeInt.hpp | 2 |
| CInputProcessor | 5D75FC | covered (declared, hooked) | CInputProcessor.hpp | 21 |
| CInstallationInfo | 5DBCA0 | covered (declared, hooked) | game/info/CInstallationInfo.hpp | 7 |
| CInternationalTrader | 5D76E8 | covered (declared, hooked) | game/trade/CInternationalTrader.hpp | 6 |
| CLandAnimal | 5C3558 | covered (declared, hooked) | game/animals/CLandAnimal.hpp | 9 |
| CLogic | 5D77C8 | covered (declared, hooked) | game/simulation/CLogic.hpp | 6 |
| CLogicRingBuffer | 5DC3F0 | covered (declared, hooked) | CLogicRingBuffer.hpp | 3 |
| CLookoutTowerRole | 5C4C20 | covered (declared, hooked) | game/roles/buildings/CLookoutTowerRole.hpp | 18 |
| CMagicSpellSideBarInfo | 5D74B0 | covered (declared, hooked) | game/info/CMagicSpellSideBarInfo.hpp | 2 |
| CManakopter | 5CBBE4 | covered (declared, hooked) | game/objects/CManakopter.hpp | 14 |
| CManakopterHallRole | 5C5A6C | covered (declared, hooked) | game/roles/buildings/CManakopterHallRole.hpp | 20 |
| CMapCheck | 5E894C | covered (declared, hooked) | game/CMapCheck.hpp | 5 |
| CMapFile | 5C1B40 | covered (declared, hooked) | io/CMapFile.hpp | 20 |
| CMapGeneratorHost | 5E8DF8 | covered (declared, hooked) | game/CMapGeneratorHost.hpp | 11 |
| CMayaCatapult | 5CA04C | covered (declared, hooked) | game/objects/CMayaCatapult.hpp | 8 |
| CMayaWarShip | 5CB52C | covered (declared, hooked) | game/objects/CMayaWarShip.hpp | 7 |
| CMilitaryBuildingInfo | 5D73C0 | covered (declared, hooked) | game/info/CMilitaryBuildingInfo.hpp | 2 |
| CMilitaryBuildingRole | 5C4B9C | covered (declared, hooked) | game/roles/buildings/CMilitaryBuildingRole.hpp | 33 |
| CMineRole | 5C5C98 | covered (declared, hooked) | game/roles/buildings/CMineRole.hpp | 24 |
| CMissionCD | 5DC270 | covered (declared, hooked) | addons/CMissionCD.hpp | 4 |
| CMissionCD2 | 5DC2A8 | covered (declared, hooked) | addons/CMissionCD2.hpp | 3 |
| CMissionCD3 | 5DC2C4 | covered (declared, hooked) | addons/CMissionCD3.hpp | 3 |
| CMsgStack | 604214 | not declared |  | 0 |
| CMsgStacks | 6042FC | not declared |  | 0 |
| CMushroom | 5C2910 | covered (declared, hooked) | game/objects/CMushroom.hpp | 10 |
| CMushroomFarmerRole | 5C7B54 | covered (declared, hooked) | game/roles/settlers/CMushroomFarmerRole.hpp | 17 |
| CNet_Event | 603F70 | covered (declared, hooked) | game/net/CNet_Event.hpp | 2 |
| CNetInputProcessor | 5D7B6C | covered (declared, hooked) | game/CNetInputProcessor.hpp | 3 |
| CNotifyExceptMushroomfarmer | 5C5318 | covered (declared, hooked) | game/simulation/CNotifyExceptMushroomfarmer.hpp | 1 |
| CPersistence | 5C2224 | covered (declared, hooked) | game/persistence/CPersistence.hpp | 2 |
| CPile | 5C3A80 | covered (declared, hooked) | game/objects/CPile.hpp | 30 |
| CPioneerRole | 5C7CB0 | covered (declared, hooked) | game/roles/settlers/CPioneerRole.hpp | 13 |
| CPlant | 5C2A5C | covered (declared, hooked) | game/objects/CPlant.hpp | 14 |
| CPlayerGameData | 5E8D18 | covered (declared, hooked) | game/CPlayerGameData.hpp | 5 |
| CPlayerInfo | 5E8D0C | covered (declared, hooked) | game/info/CPlayerInfo.hpp | 6 |
| CPlayerManager | 5E8D00 | covered (declared, hooked) | game/CPlayerManager.hpp | 9 |
| CPortGoodsOutBarInfo | 5D74EC | covered (declared, hooked) | game/info/CPortGoodsOutBarInfo.hpp | 2 |
| CPortGoodsTradeBarInfo | 5D74F8 | covered (declared, hooked) | game/info/CPortGoodsTradeBarInfo.hpp | 2 |
| CPortInfo | 5D73CC | covered (declared, hooked) | game/info/CPortInfo.hpp | 2 |
| CPriestRole | 5C7E0C | covered (declared, hooked) | game/roles/settlers/CPriestRole.hpp | 18 |
| CProductionBuildingRole | 5C4DAC | covered (declared, hooked) | game/roles/buildings/CProductionBuildingRole.hpp | 20 |
| CProductionPileRole | 5C3C20 | covered (declared, hooked) | game/roles/piles/CProductionPileRole.hpp | 9 |
| CRandomMaps | 5E8EF8 | covered (declared, hooked) | CRandomMaps.hpp | 18 |
| CRegistry | 5E9034 | covered (declared, hooked) | addons/CRegistry.hpp | 2 |
| CResidenceBuildingRole | 5C4B18 | covered (declared, hooked) | game/roles/buildings/CResidenceBuildingRole.hpp | 17 |
| CResourceCollectorInfo | 5D73A8 | covered (declared, hooked) | game/info/CResourceCollectorInfo.hpp | 2 |
| CResourceUpgradeInfo | 5D73B4 | covered (declared, hooked) | game/info/CResourceUpgradeInfo.hpp | 2 |
| CRomanCatapult | 5C9E44 | covered (declared, hooked) | game/objects/CRomanCatapult.hpp | 7 |
| CRomanWarShip | 5CB334 | covered (declared, hooked) | game/objects/CRomanWarShip.hpp | 6 |
| CS4ErrorException | 5DC0F0 | covered (declared, hooked) | CS4ErrorException.hpp | 2 |
| CS4InvalidMapException | 5C1B88 | covered (declared, hooked) | CS4InvalidMapException.hpp | 2 |
| CS4MemChunk | 5C1E90 | not declared |  | 0 |
| CSaboteurRole | 5C7F68 | covered (declared, hooked) | game/roles/settlers/CSaboteurRole.hpp | 9 |
| CScriptManager | 5D6724 | covered (declared, hooked) | game/script/CScriptManager.hpp | 2 |
| CSettler | 5C8238 | covered (declared, hooked) | game/objects/CSettler.hpp | 27 |
| CSettlerProductionInfo | 5D745C | covered (declared, hooked) | game/info/CSettlerProductionInfo.hpp | 2 |
| CSettlerStatisticInfo | 5D7450 | covered (declared, hooked) | game/info/CSettlerStatisticInfo.hpp | 2 |
| CShadowHerb | 5C2BA8 | covered (declared, hooked) | game/objects/CShadowHerb.hpp | 12 |
| CShamanRole | 5C9390 | covered (declared, hooked) | game/roles/settlers/CShamanRole.hpp | 21 |
| CShip | 5CA4E4 | covered (declared, hooked) | game/objects/CShip.hpp | 15 |
| CSimpleBuildingRole | 5C4EB4 | covered (declared, hooked) | game/roles/buildings/CSimpleBuildingRole.hpp | 18 |
| CSimpleNet | 6044AC | covered (declared, hooked) | game/net/CSimpleNet.hpp | 30 |
| CSlaveRole | 5C9504 | covered (declared, hooked) | game/roles/settlers/CSlaveRole.hpp | 20 |
| CSmallTempleInfo | 5D73E4 | covered (declared, hooked) | game/info/CSmallTempleInfo.hpp | 2 |
| CSmallTempleRole | 5C4A10 | covered (declared, hooked) | game/roles/buildings/CSmallTempleRole.hpp | 19 |
| CSoldierInfo | 5D7408 | covered (declared, hooked) | game/info/CSoldierInfo.hpp | 2 |
| CSoldierRole | 5C9664 | covered (declared, hooked) | game/roles/settlers/CSoldierRole.hpp | 16 |
| CSpecialistsInfo | 5D7414 | covered (declared, hooked) | game/info/CSpecialistsInfo.hpp | 2 |
| CSquadLeaderRole | 5C7718 | covered (declared, hooked) | game/roles/settlers/CSquadLeaderRole.hpp | 19 |
| CStateAOBriefing | 5D8250 | covered (declared, hooked) | game/states/campaigns/CStateAOBriefing.hpp | 6 |
| CStateAOCampaignBonus | 5D8334 | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignBonus.hpp | 3 |
| CStateAOCampaignMayan | 5D8418 | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignMayan.hpp | 3 |
| CStateAOCampaignRoman | 5D84FC | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignRoman.hpp | 3 |
| CStateAOCampaigns | 5D85E0 | covered (declared, hooked) | game/states/campaigns/CStateAOCampaigns.hpp | 5 |
| CStateAOCampaignsSettle | 5D86C4 | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignsSettle.hpp | 3 |
| CStateAOCampaignTrojan | 5D87A8 | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignTrojan.hpp | 3 |
| CStateAOCampaignViking | 5D888C | covered (declared, hooked) | game/states/campaigns/CStateAOCampaignViking.hpp | 4 |
| CStateAOSplash | 5D8970 | covered (declared, hooked) | game/states/CStateAOSplash.hpp | 5 |
| CStateBriefing | 5D8A54 | covered (declared, hooked) | game/states/CStateBriefing.hpp | 9 |
| CStateCampaign3X3 | 5D8B38 | covered (declared, hooked) | game/states/campaigns/CStateCampaign3X3.hpp | 5 |
| CStateCampaignDark | 5D8C1C | covered (declared, hooked) | game/states/campaigns/CStateCampaignDark.hpp | 6 |
| CStateCredits | 5D8D00 | covered (declared, hooked) | game/states/CStateCredits.hpp | 8 |
| CStateEcoStatistic | 5D8DE4 | covered (declared, hooked) | game/states/CStateEcoStatistic.hpp | 4 |
| CStateEndStatistic | 5D8EC8 | covered (declared, hooked) | game/states/CStateEndStatistic.hpp | 9 |
| CStateGame | 5D8FB0 | covered (declared, hooked) | game/states/CStateGame.hpp | 26 |
| CStateLoadGame | 5D91A0 | covered (declared, hooked) | game/savegame/CStateLoadGame.hpp | 4 |
| CStateLoadType | 5D9290 | covered (declared, hooked) | game/savegame/CStateLoadType.hpp | 4 |
| CStateLobbyConnect | 5D9374 | covered (declared, hooked) | game/states/lobby/CStateLobbyConnect.hpp | 10 |
| CStateLobbyGameSettings | 5D9460 | covered (declared, hooked) | game/states/lobby/CStateLobbyGameSettings.hpp | 22 |
| CStateLobbyLoadMP | 5D9554 | covered (declared, hooked) | game/states/lobby/CStateLobbyLoadMP.hpp | 7 |
| CStateLobbyMapSettings | 5D9640 | covered (declared, hooked) | game/states/lobby/CStateLobbyMapSettings.hpp | 14 |
| CStateLobbyMultiplayerType | 5D9724 | covered (declared, hooked) | game/states/lobby/CStateLobbyMultiplayerType.hpp | 6 |
| CStateLocalType | 5D9808 | covered (declared, hooked) | game/states/CStateLocalType.hpp | 4 |
| CStateMainMenu | 5D9904 | covered (declared, hooked) | game/states/CStateMainMenu.hpp | 4 |
| CStateMD2Briefing | 5D99F4 | covered (declared, hooked) | game/states/campaigns/CStateMD2Briefing.hpp | 6 |
| CStateMD2Campaigns | 5D9AD8 | covered (declared, hooked) | game/states/campaigns/CStateMD2Campaigns.hpp | 5 |
| CStateMDBriefing | 5D9BBC | covered (declared, hooked) | game/states/campaigns/CStateMDBriefing.hpp | 5 |
| CStateMDCampaignMayan | 5D9CA0 | covered (declared, hooked) | game/states/campaigns/CStateMDCampaignMayan.hpp | 3 |
| CStateMDCampaignRoman | 5D9D84 | covered (declared, hooked) | game/states/campaigns/CStateMDCampaignRoman.hpp | 3 |
| CStateMDCampaigns | 5D9E68 | covered (declared, hooked) | game/states/campaigns/CStateMDCampaigns.hpp | 4 |
| CStateMDCampaignsEcoConflict | 5D9F4C | covered (declared, hooked) | game/states/campaigns/CStateMDCampaignsEcoConflict.hpp | 3 |
| CStateMDCampaignViking | 5DA030 | covered (declared, hooked) | game/states/campaigns/CStateMDCampaignViking.hpp | 3 |
| CStateMDRandomMapParameters | 5DA114 | covered (declared, hooked) | game/states/campaigns/CStateMDRandomMapParameters.hpp | 8 |
| CStateMessageBox | 5DA1F8 | covered (declared, hooked) | game/states/CStateMessageBox.hpp | 4 |
| CStateSlideshow | 5DA3B0 | covered (declared, hooked) | game/states/CStateSlideshow.hpp | 6 |
| CStateTutorial | 5DA494 | covered (declared, hooked) | game/states/CStateTutorial.hpp | 7 |
| CStateVictoryScreen | 5DA578 | covered (declared, hooked) | game/states/CStateVictoryScreen.hpp | 3 |
| CStateVideo | 5DA65C | covered (declared, hooked) | game/states/CStateVideo.hpp | 4 |
| CStateXMD3Briefing | 5DA740 | covered (declared, hooked) | game/states/campaigns/CStateXMD3Briefing.hpp | 6 |
| CStateXMD3Campaigns | 5DA824 | covered (declared, hooked) | game/states/campaigns/CStateXMD3Campaigns.hpp | 4 |
| CStaticConfigVarInt | 5C6E78 | covered (declared, hooked) | config/CConfigVar.hpp | 3 |
| CStatistic | 5D7D1C | covered (declared, hooked) | game/statistics/CStatistic.hpp | 48 |
| CStatisticArchive | 5D7E00 | covered (declared, hooked) | game/statistics/CStatisticArchive.hpp | 5 |
| CStdCargoCounter | 5D6530 | covered (declared, hooked) | util/CStdCargoCounter.hpp | 3 |
| CStdScriptFile | 5D6624 | covered (declared, hooked) | game/script/CStdScriptFile.hpp | 4 |
| CStone | 5C2CF4 | covered (declared, hooked) | game/objects/CStone.hpp | 15 |
| CStorageBuildingRole | 5C6244 | covered (declared, hooked) | game/roles/buildings/CStorageBuildingRole.hpp | 27 |
| CStorageInfo | 5D73D8 | covered (declared, hooked) | game/info/CStorageInfo.hpp | 2 |
| CStoragePileRole | 5C3BCC | covered (declared, hooked) | game/roles/piles/CStoragePileRole.hpp | 6 |
| CStorageSideBarInfo | 5D7510 | covered (declared, hooked) | game/info/CStorageSideBarInfo.hpp | 2 |
| CStringEngine | 5F4DAC | covered (declared, hooked) | util/CStringEngine.hpp | 2 |
| CStringEngineEx | 5F4DA0 | covered (declared, hooked) | util/CStringEngineEx.hpp | 2 |
| CTaskForceWarMachines | 5F7708 | covered (declared, hooked) | game/ai/taskforce/CTaskForceWarMachines.hpp | 3 |
| CTaskForceWarShips | 5F76D4 | covered (declared, hooked) | game/ai/taskforce/CTaskForceWarShips.hpp | 1 |
| CTextMsgHandler | 5F4F04 | covered (declared, hooked) | game/CTextMsgHandler.hpp | 14 |
| CThiefRole | 5C98C0 | covered (declared, hooked) | game/roles/settlers/CThiefRole.hpp | 17 |
| CTiling | 5F9210 | covered (declared, hooked) | game/map/CTiling.hpp | 48 |
| CTowerSoldier | 5C9A1C | covered (declared, hooked) | game/roles/settlers/CTowerSoldier.hpp | 17 |
| CTrace | 5F4FE0 | covered (declared, hooked) | util/CTrace.hpp | 2 |
| CTradePileRole | 5C4098 | covered (declared, hooked) | game/roles/piles/CTradePileRole.hpp | 25 |
| CTradingBuildingRole | 5C639C | covered (declared, hooked) | game/roles/buildings/CTradingBuildingRole.hpp | 58 |
| CTransportpriorityInfo | 5D7480 | covered (declared, hooked) | game/info/CTransportpriorityInfo.hpp | 2 |
| CTransportShip | 5CA698 | covered (declared, hooked) | game/objects/CTransportShip.hpp | 18 |
| CTree | 5C2E44 | covered (declared, hooked) | game/objects/CTree.hpp | 15 |
| CTrojanCatapult | 5CA150 | covered (declared, hooked) | game/objects/CTrojanCatapult.hpp | 7 |
| CTrojanWarShip | 5CB628 | covered (declared, hooked) | game/objects/CTrojanWarShip.hpp | 6 |
| CTutorial | 5D7FBC | covered (declared, hooked) | game/CTutorial.hpp | 13 |
| CUnique | 5C2218 | not declared |  | 0 |
| CUserLogoChunk | 5D9914 | covered (declared, hooked) | game/savegame/CUserLogoChunk.hpp | 2 |
| CVehicle | 5CA9AC | covered (declared, hooked) | game/objects/CVehicle.hpp | 36 |
| CVehicleInfo | 5D7420 | covered (declared, hooked) | game/info/CVehicleInfo.hpp | 2 |
| CVehicleInfoMgr | 5CB158 | covered (declared, hooked) | game/info/CVehicleInfoMgr.hpp | 3 |
| CVehicleLoadInfo | 5D742C | covered (declared, hooked) | game/info/CVehicleLoadInfo.hpp | 2 |
| CVehicleProductionInfo | 5D73FC | covered (declared, hooked) | game/info/CVehicleProductionInfo.hpp | 2 |
| CVikingCatapult | 5C9F48 | covered (declared, hooked) | game/objects/CVikingCatapult.hpp | 11 |
| CVikingWarShip | 5CB430 | covered (declared, hooked) | game/objects/CVikingWarShip.hpp | 10 |
| CWalking | 5F933C | covered (declared, hooked) | game/movement/CWalking.hpp | 7 |
| CWalkingBase | 5F937C | not declared |  | 19 |
| CWalkingCatapult | 5F9460 | covered (declared, hooked) | game/movement/CWalkingCatapult.hpp | 8 |
| CWalkingNormal | 5F93C8 | covered (declared, hooked) | game/movement/CWalkingNormal.hpp | 2 |
| CWalkingShip | 5F94AC | covered (declared, hooked) | game/movement/ship/CWalkingShip.hpp | 6 |
| CWalkingWorker | 5F9414 | covered (declared, hooked) | game/movement/CWalkingWorker.hpp | 5 |
| CWarriorBehavior | 5CC704 | covered (declared, hooked) | game/roles/CWarriorBehavior.hpp | 27 |
| CWarShip | 5CB238 | covered (declared, hooked) | game/objects/CWarShip.hpp | 14 |
| CWeaponSideBarInfo | 5D74E0 | covered (declared, hooked) | game/info/CWeaponSideBarInfo.hpp | 2 |
| CWheeler | 5CB800 | covered (declared, hooked) | game/objects/CWheeler.hpp | 7 |
| CWorkshopBuildingRole | 5C64F4 | covered (declared, hooked) | game/roles/buildings/CWorkshopBuildingRole.hpp | 29 |
| CWorkUpBuildingRole | 5C4E30 | covered (declared, hooked) | game/roles/buildings/CWorkUpBuildingRole.hpp | 20 |
| CWorldManager | 5C1A54 | covered (declared, hooked) | CWorldManager.hpp | 21 |
| Error | 5C1F94 | not declared |  | 0 |
| IAIDarkTribeEcoAI | 5F57B0 | not declared |  | 0 |
| IAIEcoManager | 5F53BC | not declared |  | 2 |
| IAIMain | 5F6668 | not declared |  | 0 |
| IAISectorAI | 5F7090 | not declared |  | 0 |
| IAIUnknown | 5F6114 | not declared |  | 0 |
| IAnimatedEntity | 5C2530 | covered (declared, hooked) | game/objects/IAnimatedEntity.hpp | 5 |
| IBuildingRole | 5C4244 | covered (declared, hooked) | game/roles/IBuildingRole.hpp | 24 |
| IDecoObject | 5C24AC | not declared |  | 0 |
| IEntity | 5CBEE0 | not declared |  | 0 |
| IEventEngine | 604958 | covered (declared, hooked) | engine/IEventEngine.hpp | 1 |
| IEventHandler | 5D7608 | covered (declared, hooked) | IEventHandler.hpp | 1 |
| IExtraCD | 5DC2FC | covered (declared, hooked) | addons/IExtraCD.hpp | 2 |
| IFileEx | 5C1CB4 | not declared |  | 0 |
| IFlyingEntity | 5CB9BC | covered (declared, hooked) | game/objects/IFlyingEntity.hpp | 9 |
| IFogging | 5F7E40 | not declared |  | 0 |
| IFSNode | 5C1B48 | covered (declared, hooked) | io/IFSNode.hpp | 1 |
| IMovingEntity | 5CC494 | not declared |  | 0 |
| INetworkEngine | 604058 | not declared |  | 0 |
| IPileRole | 5C3708 | covered (declared, hooked) | game/roles/IPileRole.hpp | 19 |
| IS4ChunkObject | 5CC820 | not declared |  | 0 |
| IScriptFile | 5D6634 | covered (declared, hooked) | game/script/IScriptFile.hpp | 2 |
| ISelectableSettlerRole | 5C80DC | covered (declared, hooked) | game/roles/ISelectableSettlerRole.hpp | 9 |
| ISettlerRole | 5C67A8 | covered (declared, hooked) | game/roles/ISettlerRole.hpp | 22 |
| ISimpleNet | 604518 | not declared |  | 0 |
| ISoundEngine | 5E879C | covered (declared, hooked) | engine/ISoundEngine.hpp | 1 |
| istrstream | 5C91A0 | not declared |  | 0 |
| SerialError | 5C1F8C | covered (declared, hooked) | game/persistence/SerialError.hpp | 1 |
| strstreambuf | 5C91B0 | not declared |  | 1 |
| type_info | 604FCC | not declared |  | 0 |

Totals: covered 308, declared only 0, not declared 30, of 338 distinct names.
