/* Hooks assumed not to be needed any more (generated from the static analysis of the S4_Main.exe callers:
   no call, vtable or data reference in the original code; the analysis cannot see indirect calls, so these
   are checked at run time: the first call of each one logs and shows a message box, see TrapHit in dllmain.cpp).
   Regenerate with the classifier, do not edit by hand. */
static const uint32_t kAssumedUnused[] = {
    0x004025C0, /* save world part */
    0x00402F90, /* GfxOwnerId */
    0x00404BE0, /* chunk pack */
    0x00404E10, /* CMapFile::Crc */
    0x00404F80, /* CMapFile::WriteObject */
    0x00405020, /* CMapFile::WriteSection */
    0x00406C50, /* MapFileSub::Init */
    0x00407500, /* MapFileSub::Close */
    0x00407560, /* MapFileSub::Write */
    0x00407CE0, /* general chunk checksum */
    0x00407EF0, /* crc high 16 */
    0x00407F30, /* crc buffer */
    0x00407F80, /* crc byte */
    0x00408410, /* stream add size */
    0x00408420, /* stream write bytes */
    0x00408460, /* stream add four */
    0x00408470, /* stream write dword */
    0x004095F0, /* PersistenceRegistry::LowerBound */
    0x0040DB60, /* CDecoObject::Destruct */
    0x0040E120, /* save deco objects chunk */
    0x0040FC80, /* cell object in range */
    0x00410CE0, /* CHive::Destruct */
    0x00411560, /* CMushroom::Destruct */
    0x00411BC0, /* CPlant::Destruct */
    0x004121E0, /* CShadowHerb::Destruct */
    0x004127E0, /* CStone::Destruct */
    0x00412C60, /* CTree::Destruct */
    0x00413310, /* animals::CAnimal::Construct */
    0x00413A50, /* CAnimal::Move */
    0x00413B20, /* CAnimal::MoveTo */
    0x00413B60, /* CAnimal::SetState2AndMoveTo */
    0x00413B80, /* CAnimal::SetPendingAndTask */
    0x00413BC0, /* CAnimal::SetPending */
    0x00413C10, /* CAnimal::SetState1 */
    0x00413C60, /* CAnimal::SetState2 */
    0x00413CA0, /* CAnimal::SetState3 */
    0x00413CE0, /* CAnimal::SetState4 */
    0x00413D10, /* CAnimal::SetState5 */
    0x00413F40, /* CAnimalQuotas::Construct */
    0x00413F90, /* CAnimalQuotas::ReleaseRandom */
    0x004141E0, /* CAnimalQuotas::SetLimit1 */
    0x00414260, /* CAnimalQuotas::SetLimit2 */
    0x004142C0, /* CAnimalQuotas::SetLimit3 */
    0x00414EA0, /* save animals chunk */
    0x00415300, /* animals::FindKind */
    0x00415910, /* CAnimalManager::PlaceKind */
    0x00415970, /* CAnimalManager::Remove */
    0x00415E80, /* CAnimalManager::Update */
    0x00416390, /* CAnimalManager::LoadAnimalData */
    0x00417070, /* CAnimalManager::Spawn */
    0x00417240, /* animals::CreateAnimal */
    0x004172D0, /* CAnimalManager::ViewSpawnCells */
    0x004173C0, /* CAnimalManager::SpawnKindAt */
    0x00417590, /* CAnimalManager::ViewSpawnBlock */
    0x00417760, /* animals::CountCellGroups */
    0x004177F0, /* CAnimalManager::HasNearCell */
    0x00417F30, /* animals::CLandAnimal::Construct */
    0x00418000, /* CLandAnimal::Destruct */
    0x004187B0, /* CLandAnimal::FeasibleHere */
    0x004187D0, /* CLandAnimal::Feasible */
    0x00418860, /* CLandAnimal::ChooseFeasible */
    0x00418910, /* CAnimal::SetKind */
    0x00418A70, /* CLandAnimal::ChooseNearDirection */
    0x00418B90, /* CLandAnimal::SearchListClear */
    0x00418BA0, /* CLandAnimal::SearchListAdd */
    0x00418BD0, /* CLandAnimal::TargetSearch */
    0x00418F90, /* CLandAnimal::ScanPlayers */
    0x00419010, /* CLandAnimal::TargetDirection */
    0x004190A0, /* CLandAnimal::CellFreeAndState */
    0x004190D0, /* CLandAnimal::CellFree */
    0x00419110, /* CLandAnimal::StateLookup */
    0x004191C0, /* CLandAnimal::NeighbourHasObject */
    0x00419900, /* CDeliverPileRole::BaseDestructor */
    0x00419AD0, /* game::simulation::CPile::Construct */
    0x00419C70, /* game::simulation::CPile::Destruct */
    0x0041AD60, /* save piles chunk */
    0x0041B480, /* CProductionPileRole::BaseDestructor */
    0x0041B4C0, /* CStoragePileRole::BaseDestructor */
    0x0041B4D0, /* game::persistence::LoadObjectByKind (0x41B4D0) */
    0x0041BA20, /* game::simulation::PileRoleOwner::MoveFrom */
    0x0041D010, /* CAnimalRanchRole::Destruct */
    0x0041D700, /* CBarrackRole::DestructorBody */
    0x0041E970, /* CBigTempleRole::StartPlacement */
    0x0041EE60, /* game::simulation::CBuilding::Destruct */
    0x00423F30, /* save buildings chunks */
    0x004252C0, /* CProductionBuildingRole::Destruct */
    0x004253B0, /* CMilitaryBuildingRole::ReleaseBuffers */
    0x004254A0, /* CGatherBuildingRole::Destruct */
    0x00425540, /* CResidenceBuildingRole::Release */
    0x004255F0, /* CSimpleBuildingRole::Destruct */
    0x004256E0, /* CFarmBuildingRole::DestructorBody */
    0x00425890, /* CCastleRole::ReleaseBuffers */
    0x00425990, /* CEyeCatcherRole::Destruct */
    0x00425A30, /* CDarkMushroomFarmRole::DestructorBody */
    0x0042A950, /* CBuildingSiteRole::Destruct */
    0x0042E960, /* CDarkTempleRole::Destruct */
    0x00431620, /* CManakopterHallRole::DestroyBody */
    0x00439E00, /* CStorageBuildingRole::DestructorBody */
    0x0043C6B0, /* game::simulation::RemoveKindPair (0x43C6B0) */
    0x0043CF50, /* game::simulation::KeyPairContains (0x43CF50) */
    0x0043F7C0, /* game::simulation::ArmObjectTaskA (0x43F7C0) */
    0x0043F810, /* game::simulation::ArmObjectTaskB (0x43F810) */
    0x0043FEE0, /* game::simulation::HandleKindOne (0x43FEE0) */
    0x0043FF70, /* game::simulation::TaskKindOneB (0x43FF70) */
    0x0043FF80, /* game::simulation::KeyPairRemoveKindOne (0x43FF80) */
    0x00440200, /* game::simulation::ArmOwnerValueA (0x440200) */
    0x00440240, /* game::simulation::ArmOwnerValueB (0x440240) */
    0x00440850, /* game::simulation::HandleKindTwo (0x440850) */
    0x004408E0, /* game::simulation::TaskKindTwoB (0x4408E0) */
    0x004408F0, /* game::simulation::ClearTaskPairTwo (0x4408F0) */
    0x00440BC0, /* game::simulation::ArmPendingA (0x440BC0) */
    0x00440C10, /* game::simulation::ArmPendingB (0x440C10) */
    0x004410C0, /* game::simulation::HandleKindThree (0x4410C0) */
    0x00441130, /* game::simulation::TaskKindThreeB (0x441130) */
    0x00441140, /* game::simulation::RemoveTaskPairThree (0x441140) */
    0x004429A0, /* CWorkshopBuildingRole::DestructorBody */
    0x00449350, /* game::simulation::SetByteAt2E (0x449350) */
    0x00449360, /* game::simulation::SetByteAt2F (0x449360) */
    0x0044E130, /* CHJBMgr::Activate */
    0x0044E160, /* CHJBMgr::CheckDataFile */
    0x004529A0, /* CSaboteurRole::ResetVtable */
    0x00452CC0, /* ISelectableSettlerRole::Load */
    0x004535E0, /* game::simulation::CSettler::Destruct */
    0x00454B30, /* save settlers chunk */
    0x00459B60, /* CShamanRole::DestructorBody */
    0x0045B060, /* CSlaveRole::ReserveCell */
    0x0045F000, /* CTowerSoldier::WalkOrNotify */
    0x00460AD0, /* game::simulation::CCart::ReleaseIfWork */
    0x00460AF0, /* game::simulation::CCart::ReleaseCargo */
    0x00461920, /* game::simulation::CCart::GetObjectIdA */
    0x00461A00, /* game::simulation::CCart::SetObjectIdB */
    0x00461A10, /* game::simulation::CCart::GetObjectIdB */
    0x00461BC0, /* game::simulation::CCart::SetFlag128 */
    0x00461BD0, /* game::simulation::CCart::SetFlag12A */
    0x00462140, /* game::simulation::CCart::ReleaseGarrison */
    0x004625E0, /* game::simulation::CCart::DepositGarrisonPlans */
    0x00462C80, /* game::simulation::SetFlag13D (0x462C80) */
    0x00462CA0, /* game::ReleaseFlaggedRecords (0x462CA0) */
    0x004672F0, /* CJobRecord::CopyFrom */
    0x0046B7A0, /* save vehicles chunk */
    0x0046C3A0, /* game::simulation::RemoveFromOwnerBucket (0x46C3A0) */
    0x0046EE00, /* save flying entities chunk */
    0x00470920, /* FlyingPassenger::Copy (0x470920) */
    0x00475610, /* save map objects chunk */
    0x00475FE0, /* game::RegisterObject */
    0x00476D00, /* GfxObjectInfo */
    0x0047D5E0, /* script handler list Find */
    0x0047DB10, /* CGameScriptManager Load */
    0x0047DD10, /* CGameScriptManager::Update */
    0x0047F0C0, /* script run file */
    0x0047F120, /* script load file */
    0x0047F3F0, /* Lua SetLibraryFunction */
    0x0047F460, /* Lua RegisterFunctionTable */
    0x0047F490, /* Lua RegisterFunctionLibrary */
    0x0047F4D0, /* Lua SetLibraryNumber */
    0x0047F580, /* Lua RegisterConstants */
    0x0047F600, /* script set global value */
    0x0047F800, /* Lua LuaEqualValues */
    0x00487CD0, /* CScriptManager dtor */
    0x00487CF0, /* CScriptManager::FindRef */
    0x00488090, /* CBuildingSupplyPriority::Construct */
    0x00497EA0, /* CEcoSector::~CEcoSector */
    0x0049AA20, /* game::simulation::CellListRemove (0x49AA20) */
    0x0049DA10, /* CEcoSector::AddStock */
    0x0049FEE0, /* CEcoSectorManager::Update */
    0x004A00C0, /* CEcoSectorManager::ClearSlot */
    0x004A0140, /* save eco sectors chunk */
    0x004A0920, /* sector table 1 */
    0x004A0940, /* sector table 2 */
    0x004A0960, /* sector table 3 */
    0x004A0D10, /* CEcoSectorManager::RemoveSector */
    0x004A16C0, /* CEcoSectorManager::RemoveId */
    0x004A41A0, /* CEndStatistic::Clear */
    0x004A4290, /* CEndStatistic::MarkGameEnd */
    0x004A42A0, /* CEndStatistic::Store */
    0x004A5A60, /* CGoodTransportPriority::Construct */
    0x004B2860, /* CLogic::Update */
    0x004B2980, /* NeighbourX */
    0x004B29B0, /* NeighbourY */
    0x004B29E0, /* RandomDirection */
    0x004B2A20, /* CLogic::UpdateCursor */
    0x004B2D00, /* CLogic::UpdateAmbientSound */
    0x004B2DE0, /* CLogic::SpreadLevels */
    0x004B8930, /* CPlayerGameData::LoadBlock */
    0x004B8980, /* CPlayerGameData::SaveBlock */
    0x004B8E30, /* CStatistic::Add */
    0x004B8EA0, /* CStatistic::Subtract */
    0x004B9020, /* CStatistic::CountEvent */
    0x004B96D0, /* game::simulation::SubtractStatTable5 (0x4B96D0) */
    0x004B9820, /* CStatistic::CountKindTable1 (0x4B9820) */
    0x004B98C0, /* CStatistic::CountKindTable2 (0x4B98C0) */
    0x004B99A0, /* CStatistic::CountKindTable3 (0x4B99A0) */
    0x004B9A40, /* CStatistic::CountKindTable4 (0x4B9A40) */
    0x004BA070, /* CStatistic::UpdateValues */
    0x004BA180, /* CStatistic::Assign */
    0x004BCAD0, /* CStateAOBriefing factory */
    0x004BCFF0, /* CStateAOBriefing ctor */
    0x004BD310, /* CStateAOBriefing dtor */
    0x004BDCA0, /* CStateAOBriefing::Open */
    0x004BE090, /* CStateAOBriefing::SetTexts */
    0x004BE8E0, /* CStateAOCampaignBonus factory */
    0x004BE940, /* CStateAOCampaignBonus ctor */
    0x004BE9F0, /* CStateAOCampaignBonus dtor */
    0x004BEC10, /* CStateAOCampaignBonus::Open */
    0x004BED10, /* CStateAOCampaignMayan ctor */
    0x004BEDC0, /* CStateAOCampaignMayan dtor */
    0x004BEFE0, /* CStateAOCampaignMayan::Open */
    0x004BF0E0, /* CStateAOCampaignRoman ctor */
    0x004BF190, /* CStateAOCampaignRoman dtor */
    0x004BF3B0, /* CStateAOCampaignRoman::Open */
    0x004BF4B0, /* CStateAOCampaigns ctor */
    0x004BF550, /* CStateAOCampaigns dtor */
    0x004BF940, /* CStateAOCampaigns::Open */
    0x004BFAA0, /* CStateAOCampaignsSettle ctor */
    0x004BFB50, /* CStateAOCampaignsSettle dtor */
    0x004BFD70, /* CStateAOCampaignsSettle::Open */
    0x004BFE70, /* CStateAOCampaignTrojan ctor */
    0x004BFF20, /* CStateAOCampaignTrojan dtor */
    0x004C01E0, /* CStateAOCampaignTrojan::Open */
    0x004C0330, /* CStateAOCampaignViking ctor */
    0x004C03E0, /* CStateAOCampaignViking dtor */
    0x004C0600, /* CStateAOCampaignViking::Open */
    0x004C0700, /* CStateAOSplash ctor */
    0x004C07A0, /* CStateAOSplash dtor */
    0x004C08D0, /* CStateAOSplash::Open */
    0x004C0B80, /* CStateAOSplash::CreateGui */
    0x004C1310, /* CStateBriefing ctor */
    0x004C15F0, /* CStateBriefing dtor */
    0x004C1F70, /* CStateBriefing::ShowPreview */
    0x004C22D0, /* CStateBriefing::CreateGui */
    0x004C2420, /* CStateBriefing::SetTexts */
    0x004C2A70, /* CStateCampaign3X3 ctor */
    0x004C2B10, /* CStateCampaign3X3 dtor */
    0x004C2D50, /* CStateCampaign3X3::Open */
    0x004C2E50, /* CStateCampaignDark ctor */
    0x004C2ED0, /* CStateCampaignDark dtor */
    0x004C31D0, /* CStateCampaignDark::Open */
    0x004C32D0, /* CStateCredits ctor */
    0x004C3370, /* CStateCredits dtor */
    0x004C3690, /* CStateCredits::Open */
    0x004C3780, /* CStateEcoStatistic factory */
    0x004C37E0, /* CStateEcoStatistic ctor */
    0x004C3880, /* CStateEcoStatistic dtor */
    0x004C3A60, /* CStateEcoStatistic::Open */
    0x004C3D00, /* CStateEcoStatistic::CreateGui */
    0x004C3ED0, /* CStateEndStatistic factory */
    0x004C3F30, /* CStateEndStatistic ctor */
    0x004C4050, /* CStateEndStatistic dtor */
    0x004C43E0, /* CStateEndStatistic::Open */
    0x004C4680, /* CStateEndStatistic::CreateGui */
    0x004C5B90, /* CStateGame::OnGameEnd */
    0x004C6110, /* CStateGame::DrawGame */
    0x004C73D0, /* CStateGame::ClockRunning */
    0x004CA9B0, /* CStateGame::BorderScroll */
    0x004CAC50, /* CStateLoadGame ctor */
    0x004CAD70, /* CStateLoadGame dtor */
    0x004CAF90, /* PlayTimeReminder */
    0x004CB060, /* CStateLoadGame::Open */
    0x004CB520, /* FreeSaveList */
    0x004CB560, /* SaveEntry dtor */
    0x004CB600, /* ReadSaveHeader */
    0x004CB990, /* CStateLoadType ctor */
    0x004CBA20, /* CStateLoadType dtor */
    0x004CBD70, /* CStateLoadType::Open */
    0x004CBF50, /* CStateLobbyConnect ctor */
    0x004CC130, /* CStateLobbyConnect element ctor (session) */
    0x004CC210, /* CStateLobbyConnect dtor */
    0x004D1260, /* CStateLobbyLoadMP dtor body */
    0x004D1950, /* CStateLobbyMapSettings ctor */
    0x004D1D90, /* CStateLobbyMapSettings dtor */
    0x004D2580, /* CStateLobbyMapSettings list entry dtor */
    0x004D3A70, /* CStateLobbyMultiplayerType ctor */
    0x004D3B00, /* CStateLobbyMultiplayerType dtor */
    0x004D44C0, /* CStateLobbyMultiplayerType::Open */
    0x004D45C0, /* CStateLocalType ctor */
    0x004D4650, /* CStateLocalType dtor */
    0x004D49A0, /* CStateLocalType::Open */
    0x004D4AA0, /* CStateMainMenu ctor */
    0x004D5150, /* CStateMainMenu dtor */
    0x004D5800, /* GetTipsPath */
    0x004D59C0, /* OpenStartScreens */
    0x004D5C50, /* LoadSave */
    0x004D6050, /* CreateGuiEngine */
    0x004D6210, /* CStateMD2Briefing factory */
    0x004D6400, /* CStateMD2Briefing ctor */
    0x004D67D0, /* CStateMD2Briefing dtor */
    0x004D7080, /* CStateMD2Briefing::Open */
    0x004D71F0, /* CStateMD2Briefing::SetTexts */
    0x004D7850, /* CStateMD2Campaigns ctor */
    0x004D7930, /* CStateMD2Campaigns dtor */
    0x004D7C90, /* CStateMD2Campaigns::Open */
    0x004D7D30, /* CStateMDBriefing factory */
    0x004D7DA0, /* CStateMDBriefing::InitMapFormats */
    0x004D7FC0, /* CStateMDBriefing::RegisterDestroyMapFormats */
    0x004D7FD0, /* CStateMDBriefing::DestroyMapFormats */
    0x004D7FF0, /* CStateMDBriefing ctor */
    0x004D83E0, /* CStateMDBriefing dtor */
    0x004D8C00, /* CStateMDBriefing::Open */
    0x004D8C20, /* CStateMDBriefing::CreateGui */
    0x004D8D70, /* CStateMDBriefing::SetTexts */
    0x004D9670, /* CStateMDCampaignMayan ctor */
    0x004D9720, /* CStateMDCampaignMayan dtor */
    0x004D9940, /* CStateMDCampaignMayan::Open */
    0x004D9A40, /* CStateMDCampaignRoman ctor */
    0x004D9AF0, /* CStateMDCampaignRoman dtor */
    0x004D9D10, /* CStateMDCampaignRoman::Open */
    0x004D9E10, /* CStateMDCampaigns ctor */
    0x004D9EC0, /* CStateMDCampaigns dtor */
    0x004DA250, /* CStateMDCampaigns::Open */
    0x004DA350, /* CStateMDCampaignsEcoConflict ctor */
    0x004DA410, /* CStateMDCampaignsEcoConflict dtor */
    0x004DA6B0, /* CStateMDCampaignsEcoConflict::Open */
    0x004DA7B0, /* CStateMDCampaignViking ctor */
    0x004DA860, /* CStateMDCampaignViking dtor */
    0x004DAA80, /* CStateMDCampaignViking::Open */
    0x004DAB80, /* CStateMDRandomMapParameters ctor */
    0x004DAF10, /* CStateMDRandomMapParameters dtor */
    0x004DBD20, /* CStateMDRandomMapParameters::RenderPreview */
    0x004DC080, /* CStateMessageBox ctor */
    0x004DC260, /* CStateMessageBox dtor */
    0x004DC3F0, /* CStateMessageBox::Open */
    0x004DC690, /* CStateMessageBox::CreateGui */
    0x004DC940, /* CStateSlideshow ctor */
    0x004DC9E0, /* CStateSlideshow dtor */
    0x004DD0C0, /* CStateTutorial ctor */
    0x004DD160, /* CStateTutorial dtor */
    0x004DD7F0, /* CStateVictoryScreen factory */
    0x004DD850, /* CStateVictoryScreen ctor */
    0x004DD900, /* CStateVictoryScreen dtor */
    0x004DDA00, /* CStateVictoryScreen::Open */
    0x004DDCA0, /* CStateVictoryScreen::CreateGui */
    0x004DDE70, /* CStateVideo factory */
    0x004DDED0, /* CStateVideo ctor */
    0x004DE070, /* CStateVideo dtor */
    0x004DE1C0, /* CStateVideo::PlayVideo */
    0x004DE2F0, /* CStateVideo::Stop */
    0x004DE3A0, /* CStateXMD3Briefing factory */
    0x004DE590, /* CStateXMD3Briefing ctor */
    0x004DE9D0, /* CStateXMD3Briefing dtor */
    0x004DF0F0, /* CStateXMD3Briefing::Open */
    0x004DF260, /* CStateXMD3Briefing::SetTexts */
    0x004DF8C0, /* CStateXMD3Campaigns ctor */
    0x004DF9A0, /* CStateXMD3Campaigns dtor */
    0x004DFD00, /* CStateXMD3Campaigns::Open */
    0x004E0660, /* SaveScreenshot */
    0x004E0D30, /* file lookup FindFile */
    0x004E11F0, /* CInstallationInfo::LoadConfigFile */
    0x004E1250, /* CInstallationInfo::LoadGfxIndex */
    0x004E13E0, /* script file check core */
    0x004E14E0, /* install check Config file */
    0x004E1530, /* install check Gfx file */
    0x004E1720, /* script LuaCheckFile */
    0x004E17D0, /* script LuaCheckFiles */
    0x004E2070, /* date string */
    0x004E2A70, /* CheckSystem */
    0x004E2B60, /* IsSupportedOS */
    0x004E2B90, /* TraceSystemInfo */
    0x004E2D70, /* CheckOS */
    0x004E2F80, /* CheckCPU */
    0x004E3080, /* CheckMemory */
    0x004E30D0, /* CheckSystem stub */
    0x004E3C70, /* new CMissionCD */
    0x004E3CF0, /* new CAddOn */
    0x004E3D70, /* new CMissionCD2 */
    0x004E3DF0, /* new CMissionCD3 */
    0x004E3F60, /* FileExists */
    0x004E4150, /* AllFilesExist */
    0x004E4180, /* CExtraCD::LoadGuiSet */
    0x004E4BD0, /* UpdateCamera */
    0x004E5030, /* CGameRun::Run */
    0x004E5C50, /* save section */
    0x004E5CD0, /* save object */
    0x004E5D10, /* WriteSave */
    0x004E6E90, /* save general chunk */
    0x004E7270, /* save current part */
    0x004E8490, /* ReadSettings */
    0x004E8FF0, /* ApplyConfigOverrides */
    0x004E9060, /* CountResolutions */
    0x004E9220, /* LoadAINames */
    0x004E9F00, /* CSystemEventHandler ctor */
    0x004EAA00, /* CSystemEventHandler::DestructBody */
    0x004EAB90, /* GameLoopTick */
    0x004EADF0, /* CGameStateHandler::Init */
    0x004EB4C0, /* Shutdown */
    0x004EBD70, /* RegisterConfigTables */
    0x004EBEC0, /* LoadConfigFile */
    0x004EC0D0, /* CreateTextManagerFromConfig */
    0x004EC100, /* RegisterLibraries */
    0x004EC130, /* InitGfxEngine */
    0x004EC270, /* SetupRenderConfig */
    0x004EC7B0, /* InitSoundEngine */
    0x004EC900, /* InitGfxManager */
    0x004ECA70, /* InitRTCompiler */
    0x004ECB50, /* InitSoundManager */
    0x004ED2B0, /* SetWindowStyles */
    0x004ED850, /* StateList::Erase */
    0x004EDAB0, /* CGameSettings::Reset */
    0x004F0B70, /* ApplyClassMask */
    0x004F31C0, /* animals::KindName */
    0x004F3380, /* CSoundManager ctor */
    0x004F3410, /* CSoundManager dtor */
    0x004F37D0, /* CSoundManager::SetMusicVolume */
    0x004F3840, /* CSoundManager::SetSoundVolume */
    0x004F38B0, /* CSoundManager::PlayMusicDir */
    0x004F38D0, /* CSoundManager::LoadDirPlaylist */
    0x004F3C10, /* CSoundManager::LoadPlaylists */
    0x004F3C80, /* CSoundManager::LoadRacePlaylists */
    0x004F43D0, /* CSoundManager::PlayMusic */
    0x004F44F0, /* CSoundManager::ChangePlaylist */
    0x004F4690, /* CSoundManager::OpenSoundFiles */
    0x004F4B20, /* CSoundManager::CalcPosition */
    0x004F4C60, /* CSoundManager::Update */
    0x004F5650, /* CreateTextManager */
    0x004F5850, /* CTextMsgHandler::Add */
    0x004F5A80, /* CTextMsgHandler::ShowChat */
    0x004F5F40, /* CTextMsgHandler::ShowPlayerMessage */
    0x004F5FE0, /* CTextMsgHandler::Age */
    0x004F6110, /* CTextMsgHandler::Classify */
    0x004F6290, /* CTextMsgHandler::Activate */
    0x004F6530, /* CTextMsgHandler::Refresh */
    0x004F6660, /* CTextMsgHandler::PlayerClass */
    0x004F66D0, /* CTextMsgHandler::IsDuplicate */
    0x004F6730, /* CTextMsgHandler::LowestFlag */
    0x00501DC0, /* CAIAgentDarkTribeAttack::Locate */
    0x00503730, /* CAIAgentAttack::SetCounters */
    0x005037D0, /* CAIAgentAttack::Init */
    0x00503820, /* CAIAgentAttack::Reset */
    0x00503840, /* CAIAgentAttack::SetTarget */
    0x00503E60, /* CAIAgentAttack::FindNodeNear */
    0x005048E0, /* CAIAgentDarkTribeRecruitment::Scale (cdecl) */
    0x005049A0, /* CAIAgentDarkTribeSquadManager::AttachMembers */
    0x00504A80, /* CAIAgentDarkTribeSquadManager::LinkNodes */
    0x00504B00, /* CAIAgentDarkTribeSquadManager::MarkObjects */
    0x00505440, /* CAIAgentEvaluation constructor */
    0x00505BE0, /* CAIAgentIntruderCombat::SendToFreePlace */
    0x00505C70, /* CAIAgentIntruderCombat::NextScan */
    0x00505CA0, /* CAIAgentIntruderCombat::ScanKind */
    0x00506930, /* CAIAgentGlobalSuicideMission::FindTarget */
    0x00506E20, /* CAIAgentSquads::AttachMembers */
    0x00506F00, /* CAIAgentSquads::LinkNodes */
    0x00507EE0, /* game::ReleaseOwnedMembers (0x507EE0) */
    0x00507FB0, /* CAIEntityInfoTower::Construct */
    0x00507FF0, /* CAIEntityInfoEx destructor body */
    0x0050AF80, /* CAIMain::CreatePlayer */
    0x0050B960, /* SAISquadTable::Find */
    0x0050B990, /* SAISquadTable::Add */
    0x0050BA20, /* SAISquadTable::SetFlag */
    0x0050BA50, /* SAISquadTable::FirstUnflagged */
    0x0050E010, /* animals::MatchesCell */
    0x00514D80, /* CAITaskForceGroup::RemoveTaskForce */
    0x00515530, /* CAITaskForce::UnlinkGlobal */
    0x005186E0, /* CAStar64Worker::Construct */
    0x00518700, /* CAStar64Catapult::Construct */
    0x00518720, /* CAStar64Ship::Construct */
    0x00518F20, /* AStarTiling::TileDistance */
    0x00518F80, /* AStarTiling::TileDistanceScaled */
    0x00519090, /* AStarTiling::PathDefaultConstruct */
    0x00519160, /* AStarTiling::PathBudgetConstruct */
    0x005194B0, /* CAStar64::Search */
    0x00519920, /* CAStar64::SetupWindow */
    0x00519B10, /* CAStar64::BackStep */
    0x00519B70, /* CAStar64::VisitedTest */
    0x00519CA0, /* CAStar64Normal::CellPassable */
    0x00519CB0, /* CAStar64Normal::CellCost */
    0x00519DB0, /* CAStar64Worker::CellPassable */
    0x00519DE0, /* CAStar64Worker::CellCost */
    0x00519EA0, /* CAStar64Catapult::CellPassable */
    0x00519EC0, /* CAStar64Catapult::CellCost */
    0x00519F40, /* CAStar64Ship::CellPassable */
    0x00519F60, /* CAStar64Ship::CellCost */
    0x0051A010, /* AStarTiling::HeapSiftUp */
    0x0051A060, /* AStarTiling::HeapSiftDown */
    0x0051A0D0, /* util::MinHeap::SiftUp */
    0x0051A120, /* util::MinHeap::SiftDown */
    0x0051A470, /* CFogging::SweepSectors */
    0x0051A4C0, /* CFogging::ScanSector */
    0x0051A6A0, /* CFogging::SliceRows */
    0x0051A6E0, /* CFogging::Spread */
    0x0051A760, /* CFogging::CopyLevelRows */
    0x0051A7A0, /* CFogging::ClearSecondaryRows */
    0x0051A7D0, /* CFogging::SightRing */
    0x0051A920, /* CFogging::ObjectSightPass */
    0x0051AB30, /* CFogging::RefreshRows */
    0x0051ACD0, /* CFogging::CopyLevelsToGrid */
    0x0051ADE0, /* CFogging::ClearSectorLevels */
    0x0051BE00, /* CWalkingCells::Add */
    0x0051CA50, /* CWalkingCells::HasOtherGroupNear */
    0x005238E0, /* CWalkingBase::AttachTo */
    0x005239F0, /* CWalkingBase::ArgLowNibble */
    0x005261B0, /* CShipRegistryLeaves::MinDistanceCode */
    0x00526260, /* CShipRegistryLeaves::CollectAround */
    0x005264B0, /* CShipRegistryLeaves::ListAppend */
    0x005264D0, /* CShipRegistryLeaves::CollectNear */
    0x00526550, /* CShipRegistry::ClearTable */
    0x00526570, /* CShipRegistry::ClearFlagB8 */
    0x00526580, /* CShipRegistryLeaves::RegisterCell */
    0x00526660, /* CShipRegistryLeaves::RemoveCell */
    0x00526710, /* CShipCoastMap::FillRow */
    0x00526750, /* CShipCoastMap::FillColumn */
    0x00526790, /* CShipCoastMap::Build */
    0x00526AA0, /* CShipRegistry::Init */
    0x00526AD0, /* CShipRegistry::ResetWords */
    0x00526AE0, /* CShipMark::MarkCell */
    0x00526BB0, /* CShipCoast::Recompute */
    0x0052FB70, /* CStateAOBriefing::InitTexts */
    0x00530060, /* CStateAOCampaignBonus::InitTexts */
    0x005300B0, /* CStateAOCampaignBonus dialog proc */
    0x00530380, /* CStateAOCampaignMayan::InitTexts */
    0x00530460, /* CStateAOCampaignMayan dialog proc */
    0x00530820, /* CStateAOCampaignRoman::InitTexts */
    0x00530900, /* CStateAOCampaignRoman dialog proc */
    0x00531280, /* CStateAOCampaignsSettle::InitTexts */
    0x00531360, /* CStateAOCampaignsSettle dialog proc */
    0x00531720, /* CStateAOCampaignTrojan::InitTexts */
    0x00531970, /* CStateAOCampaignTrojan dialog proc */
    0x00532100, /* CStateAOCampaignViking::InitTexts */
    0x005321E0, /* CStateAOCampaignViking dialog proc */
    0x00533BF0, /* InitCampaign3X3Dialog */
    0x00533DE0, /* Campaign3X3DialogProc */
    0x00534460, /* InitBriefingDialog */
    0x00534570, /* BriefingDialogProc */
    0x0053C070, /* LoadGameDialogProc */
    0x0053C650, /* InitLoadTypeDialog */
    0x0053C680, /* LoadTypeDialogProc */
    0x0053CA30, /* InitLocalTypeDialog */
    0x0053CAD0, /* LocalTypeDialogProc */
    0x0053F1D0, /* BuildMainScreen */
    0x00543CA0, /* CStateMD2Briefing::InitDialog */
    0x00544190, /* CStateMD2Campaigns::InitButtons */
    0x00545180, /* CStateMDBriefing::InitScroller */
    0x005451A0, /* CStateMDBriefing::RegisterDestroyScroller */
    0x005451B0, /* CStateMDBriefing::DestroyScroller */
    0x005451C0, /* CStateMDBriefing::InitDialog */
    0x005452D0, /* CStateMDBriefing::DialogProc */
    0x005456B0, /* CStateMDCampaignMayan::InitButtons */
    0x005457F0, /* CStateMDCampaignMayan dialog proc */
    0x00545C50, /* CStateMDCampaignRoman::InitButtons */
    0x00545D90, /* CStateMDCampaignRoman dialog proc */
    0x005461F0, /* CStateMDCampaigns::InitButtons */
    0x005462B0, /* CStateMDCampaigns dialog proc */
    0x00546740, /* CStateMDCampaignsEcoConflict::InitButtons */
    0x005468B0, /* CStateMDCampaignsEcoConflict dialog proc */
    0x00546D70, /* CStateMDCampaignViking::InitButtons */
    0x00546EB0, /* CStateMDCampaignViking dialog proc */
    0x00549450, /* CStateLobbyMultiplayerType::InitTexts */
    0x00549480, /* CStateLobbyMultiplayerType::DialogProc */
    0x00549790, /* CStateXMD3Briefing::InitDialog */
    0x00549D10, /* CStateXMD3Campaigns::InitButtons */
    0x00549D70, /* CStateXMD3Campaigns dialog proc */
    0x00564360, /* InitQuitDialog */
    0x00572480, /* CScreenManager::Get */
    0x005724F0, /* CScreenManager::Reset */
    0x00572500, /* CScreenManager::Destroy */
    0x00572530, /* CScreenManager::Construct */
    0x00572550, /* CScreenManager::Show */
    0x005726B0, /* CScreenManager::Current */
    0x00572830, /* CTextScroller::WrapLine */
    0x00572A70, /* CTextScroller::SkipLineEnd */
    0x00572AE0, /* CTextScroller::Layout */
    0x005746C0, /* CGameHost::AddressText */
    0x00579620, /* CGameHost::SetStacksOnce */
    0x0057A0E0, /* CGameHost::SendAsyncMessage */
    0x0057D510, /* CMessageStack::DestructBody */
    0x0057DD80, /* CMessageStacks::DestructBody */
    0x0057E440, /* CMessageStacks::ResetPlayer */
    0x0057E5D0, /* HasWinsock2 */
    0x0057E9A0, /* Winsock unload */
    0x00581C00, /* RegisterWindowClass */
    0x005825A0, /* GetSystemLanguage */
    0x00583060, /* ClearReadOnlyGfxFiles */
    0x00583090, /* ClearReadOnly */
    0x00583170, /* CreateEventEngine */
    0x00583280, /* ParseCommandLine */
    0x005833C0, /* CountCommandLineArgs */
    0x00583440, /* FreeCommandLine */
    0x00583480, /* ReadSerialNumber */
    0x00583500, /* FixupWorkingDirectory */
    0x00583650, /* FormatModuleBuildDate */
    0x005836E0, /* IsDirectory */
    0x00583710, /* GetFileVersion */
    0x00583AA0, /* CGfxManager ctor */
    0x00583C30, /* CGfxManager dtor */
    0x00583D80, /* CGfxManager::Init */
    0x00585C80, /* CGfxManager::DisableGfxFile */
    0x00586050, /* animals::KindTableCount */
    0x005860E0, /* GfxFrames3 */
    0x005869E0, /* CGfxManager::ShowError */
    0x00586EB0, /* GfxConcat */
    0x005873B0, /* CGfxManager::PutAccessoryIcons */
    0x00587400, /* CGfxManager::PutLandscapeObjects */
    0x00587BE0, /* GfxReload */
    0x00587D60, /* CGfxManager::GetJobRange */
    0x00589080, /* CFile::Tell */
    0x00589290, /* cipher init */
    0x0058A210, /* FileTrace */
    0x0059CF60, /* archive mount */
    0x0059D470, /* archive finish */
    0x0059D820, /* archive add dir */
    0x0059D940, /* archive insert file */
    0x0059E010, /* archive open */
    0x0059E180, /* archive read */
    0x0059E510, /* archive close */
    0x0059E580, /* archive seek */
    0x0059E600, /* archive size */
    0x0059E6B0, /* archive map */
    0x0059E7F0, /* archive unmap */
    0x0059E8A0, /* archive has file */
};
#define ASSUMED_UNUSED_COUNT (sizeof kAssumedUnused / sizeof kAssumedUnused[0])
