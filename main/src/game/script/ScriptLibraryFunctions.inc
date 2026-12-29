/* Generated from the function library tables of 2.50.1516: {name, rebuilt function}; the comment is the address the exe's
 * table held. A null entry ends each table. */

/* 0x0062F748: the functions of the Buildings library */
static const LuaLibraryFunction kBuildingsFunctions[] = {
    {"AddBuilding", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482CE0)}, /* 0x482CE0 */
    {"AddBuildingEx", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482E60)}, /* 0x482E60 */
    {"Amount", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482F80)}, /* 0x482F80 */
    {"CrushBuilding", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482E00)}, /* 0x482E00 */
    {"ExistsBuildingInArea", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483070)}, /* 0x483070 */
    {"ExistsNearPt", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483070)}, /* 0x483070 */
    {"IsWorkingArea", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483280)}, /* 0x483280 */
    {"WaNearPt", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483280)}, /* 0x483280 */
    {"IsSelected", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483440)}, /* 0x483440 */
    {"CheckBuildingInhabitants", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483560)}, /* 0x483560 */
    {"GetInhabitantAmount", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483620)}, /* 0x483620 */
    {"GetFirstBuilding", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483720)}, /* 0x483720 */
    {"GetTarget", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4837B0)}, /* 0x4837B0 */
    {"Delete", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483840)}, /* 0x483840 */
    {nullptr, nullptr},
};

/* 0x0062F7C0: the functions of the dbg library */
static const LuaLibraryFunction kDbgFunctions[] = {
    {"aioff", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482AB0)}, /* 0x482AB0 */
    {"aion", reinterpret_cast<void *>(&game::script::S4R_LuaActivateAI)}, /* 0x482300 */
    {"af", reinterpret_cast<void *>(&DoNothing)}, /* 0x482B90 */
    {"amk", reinterpret_cast<void *>(&game::script::S4R_LuaSpawnFlyingEntity)}, /* 0x487320 */
    {"av", reinterpret_cast<void *>(&game::script::S4R_LuaDbgAccessViolation)}, /* 0x482B70 */
    {"cg", reinterpret_cast<void *>(&CheckGfxFrames)}, /* 0x482B60 */
    {"dawc", reinterpret_cast<void *>(&game::script::S4R_LuaSetDebugFlag)}, /* 0x4819B0 */
    {"db", reinterpret_cast<void *>(&game::script::S4R_LuaDb)}, /* 0x4817A0 */
    {"de", reinterpret_cast<void *>(&game::simulation::S4R_CMapObjectMgr_DebugDumpOwnersIfDevelopment)}, /* 0x481E20 */
    {"dt", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_481E50)}, /* 0x481E50 */
    {"fe", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BD0)}, /* 0x482BD0 */
    {"ods", reinterpret_cast<void *>(&game::script::S4R_LuaDebugOutput)}, /* 0x481E90 */
    {"ol", reinterpret_cast<void *>(&game::script::S4R_LuaOl)}, /* 0x4819F0 */
    {"oom", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BB0)}, /* 0x482BB0 */
    {"pcb", reinterpret_cast<void *>(&S4R_ProfileCheckBuild)}, /* 0x481880 */
    {"pfs", reinterpret_cast<void *>(&game::script::S4R_LuaPfs)}, /* 0x482290 */
    {"pi", reinterpret_cast<void *>(&DoNothing)}, /* 0x482CD0 */
    {"pmm", reinterpret_cast<void *>(&S4R_ProfileMiniMap)}, /* 0x481940 */
    {"ptm", reinterpret_cast<void *>(&S4R_SyncRingsDump_481860)}, /* 0x481860 */
    {"psu", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482B00)}, /* 0x482B00 */
    {"rbi", reinterpret_cast<void *>(&ReloadBuildingInfo)}, /* 0x481790 */
    {"sg", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_481F80)}, /* 0x481F80 */
    {"scv", reinterpret_cast<void *>(&game::script::S4R_LuaDbgSetConfigValue)}, /* 0x484670 */
    {"sdl", reinterpret_cast<void *>(&game::script::S4R_LuaGet50EB40)}, /* 0x483E90 */
    {"stm", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BF0)}, /* 0x482BF0 */
    {"tpd", reinterpret_cast<void *>(&DoNothing)}, /* 0x482C40 */
    {"tst", reinterpret_cast<void *>(&game::script::ScriptPointEvent_481BE0)}, /* 0x481BE0 */
    {"tp", reinterpret_cast<void *>(&DoNothing)}, /* 0x482C30 */
    {"activateai", reinterpret_cast<void *>(&game::script::S4R_LuaActivateAI)}, /* 0x482300 */
    {"deactivateai", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482AB0)}, /* 0x482AB0 */
    {"clearblocking", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482180)}, /* 0x482180 */
    {"setblocking", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_481EE0)}, /* 0x481EE0 */
    {"setkey", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482220)}, /* 0x482220 */
    {"setborderstones", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482350)}, /* 0x482350 */
    {"checkblocking", reinterpret_cast<void *>(&CheckBlocking)}, /* 0x482B50 */
    {"setboundingcircle", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4825E0)}, /* 0x4825E0 */
    {"mcs", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4826D0)}, /* 0x4826D0 */
    {"ae", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482810)}, /* 0x482810 */
    {"aa", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4828E0)}, /* 0x4828E0 */
    {"aan", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4829E0)}, /* 0x4829E0 */
    {"scp", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482C50)}, /* 0x482C50 */
    {"md", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4820A0)}, /* 0x4820A0 */
    {"mg", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482110)}, /* 0x482110 */
    {nullptr, nullptr},
};

/* 0x0062F920: the functions of the Debug library */
static const LuaLibraryFunction kDebugFunctions[] = {
    {"ActivateAI", reinterpret_cast<void *>(&game::script::S4R_LuaActivateAI)}, /* 0x482300 */
    {"AssertFailed", reinterpret_cast<void *>(&DoNothing)}, /* 0x482B90 */
    {"AccessViolation", reinterpret_cast<void *>(&game::script::S4R_LuaDbgAccessViolation)}, /* 0x482B70 */
    {"DeactivateAI", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482AB0)}, /* 0x482AB0 */
    {"DumpTable", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_481E50)}, /* 0x481E50 */
    {"Error", reinterpret_cast<void *>(&DoNothing)}, /* 0x482BA0 */
    {"FatalError", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BD0)}, /* 0x482BD0 */
    {"Freeze", reinterpret_cast<void *>(&game::script::S4R_LuaFreeze)}, /* 0x481740 */
    {"OutOfMemory", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BB0)}, /* 0x482BB0 */
    {"OutputDebugString", reinterpret_cast<void *>(&game::script::S4R_LuaDebugOutput)}, /* 0x481E90 */
    {"PrintInt", reinterpret_cast<void *>(&DoNothing)}, /* 0x482CD0 */
    {"ShowTextMessage", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482BF0)}, /* 0x482BF0 */
    {"TerminateApplication", reinterpret_cast<void *>(&game::script::S4R_SendEvent6C)}, /* 0x481CF0 */
    {"TracePrint", reinterpret_cast<void *>(&DoNothing)}, /* 0x482C30 */
    {"SendKey", reinterpret_cast<void *>(&game::script::S4R_LuaSendEvent11)}, /* 0x481D70 */
    {"MakeDark", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4820A0)}, /* 0x4820A0 */
    {"MakeGreen", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_482110)}, /* 0x482110 */
    {nullptr, nullptr},
};

/* 0x0062F9B0: the functions of the Effects library */
static const LuaLibraryFunction kEffectsFunctions[] = {
    {"AddEffect", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4838D0)}, /* 0x4838D0 */
    {nullptr, nullptr},
};

/* 0x0062FA20: the functions of the Game library */
static const LuaLibraryFunction kGameFunctions[] = {
    {"ArePlayerAreasConnected", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483A10)}, /* 0x483A10 */
    {"DefaultGameEndCheck", reinterpret_cast<void *>(&game::script::S4R_LuaCheckVictory)}, /* 0x4851D0 */
    {"DefaultPlayerLostCheck", reinterpret_cast<void *>(&game::script::S4R_LuaDefaultPlayerLostCheck)}, /* 0x484F90 */
    {"DefaultPlayersLostCheck", reinterpret_cast<void *>(&S4R_CGameScriptManager_SendPlayerStateEvents)}, /* 0x4850B0 */
    {"DisableLastNPlayersInStatistic", reinterpret_cast<void *>(&game::script::S4R_LuaSetValue79F3A4)}, /* 0x485190 */
    {"EnableLandExploredCheck", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483D30)}, /* 0x483D30 */
    {"EnemyPlayersLost", reinterpret_cast<void *>(&game::script::S4R_LuaEnemyPlayersLost)}, /* 0x484DC0 */
    {"FindAnyUnit", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483D70)}, /* 0x483D70 */
    {"GetAmountOfTreesInArea", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_483F00)}, /* 0x483F00 */
    {"GetDifficulty", reinterpret_cast<void *>(&game::script::S4R_LuaGetDifficulty)}, /* 0x484070 */
    {"GetNumberOfSquaresWithDarkLand", reinterpret_cast<void *>(&game::script::S4R_LuaGet50EB40)}, /* 0x483E90 */
    {"GetOffenceFightingStrength", reinterpret_cast<void *>(&game::script::S4R_LuaGetOffenceFightingStrength)}, /* 0x4840A0 */
    {"HasPlayerLost", reinterpret_cast<void *>(&game::script::S4R_LuaPlayerFlag144)}, /* 0x484F00 */
    {"IsAlmostAllLandExplored", reinterpret_cast<void *>(&game::script::S4R_LuaIsAlmostAllLandExplored)}, /* 0x484130 */
    {"IsAreaDarkLand", reinterpret_cast<void *>(&game::script::S4R_LuaRingAllFlag4)}, /* 0x4841C0 */
    {"IsAreaGreen", reinterpret_cast<void *>(&game::script::S4R_LuaRingFreeOfFlag4)}, /* 0x4842A0 */
    {"IsAreaOwned", reinterpret_cast<void *>(&game::script::S4R_LuaGet51DF30)}, /* 0x484380 */
    {"LocalPlayer", reinterpret_cast<void *>(&game::script::S4R_LuaLocalPlayer)}, /* 0x4844A0 */
    {"NumberOfPlayers", reinterpret_cast<void *>(&game::script::S4R_LuaNumberOfPlayers)}, /* 0x4844D0 */
    {"PlayerLost", reinterpret_cast<void *>(&game::script::S4R_LuaPlayerLost)}, /* 0x484CD0 */
    {"Random", reinterpret_cast<void *>(&game::script::S4R_LuaRandomRoll)}, /* 0x484500 */
    {"Random100", reinterpret_cast<void *>(&game::script::S4R_LuaRandom100)}, /* 0x4845C0 */
    {"ResetFogging", reinterpret_cast<void *>(&ResetFogging)}, /* 0x484620 */
    {"SetAlliesDontRevealFog", reinterpret_cast<void *>(&game::script::S4R_LuaSetFlagSlot11)}, /* 0x484630 */
    {"SetConfigVar", reinterpret_cast<void *>(&game::script::S4R_LuaDbgSetConfigValue)}, /* 0x484670 */
    {"SetFightingStrength", reinterpret_cast<void *>(&game::script::S4R_LuaSetFightingStrength)}, /* 0x484960 */
    {"ShowClock", reinterpret_cast<void *>(&game::script::S4R_LuaOpenWaitDialog)}, /* 0x4849F0 */
    {"ShowText", reinterpret_cast<void *>(&game::script::S4R_LuaMessageByName)}, /* 0x484AB0 */
    {"Time", reinterpret_cast<void *>(&game::script::S4R_LuaScaledQuotient60)}, /* 0x484C60 */
    {"PlayerRace", reinterpret_cast<void *>(&game::script::S4R_LuaGetRecord48)}, /* 0x484170 */
    {nullptr, nullptr},
};

/* 0x0062FB68: the functions of the Goods library */
static const LuaLibraryFunction kGoodsFunctions[] = {
    {"AddPileEx", reinterpret_cast<void *>(&game::script::S4R_LuaDepositPile)}, /* 0x485670 */
    {"Amount", reinterpret_cast<void *>(&game::script::S4R_LuaKindCountOfPlayer)}, /* 0x485750 */
    {"GetAmountInArea", reinterpret_cast<void *>(&game::script::S4R_LuaGetAmountInArea)}, /* 0x485800 */
    {"Delete", reinterpret_cast<void *>(&game::script::S4R_LuaDeletePileAmounts)}, /* 0x485A50 */
    {nullptr, nullptr},
};

/* 0x0062FD90: the functions of the Magic library */
static const LuaLibraryFunction kMagicFunctions[] = {
    {"CastSpell", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_485C00)}, /* 0x485C00 */
    {"CurrentManaAmount", reinterpret_cast<void *>(&game::script::S4R_LuaGet4B72F0)}, /* 0x485D80 */
    {"DbgPrt", reinterpret_cast<void *>(&game::script::S4R_LuaCall4B7940)}, /* 0x485F00 */
    {"IncreaseMana", reinterpret_cast<void *>(&game::script::S4R_LuaCall4B7760)}, /* 0x485E00 */
    {"DecreaseMana", reinterpret_cast<void *>(&game::script::S4R_LuaCall4B77A0)}, /* 0x485E80 */
    {nullptr, nullptr},
};

/* 0x0062FDC0: the functions of the Map library */
static const LuaLibraryFunction kMapFunctions[] = {
    {"AddDecoObject", reinterpret_cast<void *>(&game::script::S4R_LuaMarkCellIfFree)}, /* 0x486130 */
    {"AddReef", reinterpret_cast<void *>(&game::script::S4R_LuaMarkKindIfFree)}, /* 0x4863C0 */
    {"DeleteReef", reinterpret_cast<void *>(&game::script::S4R_LuaRemoveKind6BTo6E)}, /* 0x486530 */
    {"Height", reinterpret_cast<void *>(&game::script::S4R_LuaHeight)}, /* 0x485F70 */
    {"PointIsOnScreen", reinterpret_cast<void *>(&game::script::S4R_LuaScreenOffsetIs3)}, /* 0x485FA0 */
    {"Width", reinterpret_cast<void *>(&game::script::S4R_LuaWidth)}, /* 0x485F40 */
    {"SetScreenPos", reinterpret_cast<void *>(&game::script::S4R_LuaSetScreenPos)}, /* 0x486060 */
    {"DeleteDecoObject", reinterpret_cast<void *>(&game::script::S4R_LuaRemoveRingFlag40)}, /* 0x4862A0 */
    {nullptr, nullptr},
};

/* 0x0062FF68: the functions of the Sounds library */
static const LuaLibraryFunction kSoundsFunctions[] = {
    {"PlaySound", reinterpret_cast<void *>(&game::script::S4R_LuaPlayGuiSound)}, /* 0x4865E0 */
    {nullptr, nullptr},
};

/* 0x0062FFF0: the functions of the Statistic library */
static const LuaLibraryFunction kStatisticFunctions[] = {
    {"BuildingsCaptured", reinterpret_cast<void *>(&game::script::S4R_LuaPushZero)}, /* 0x486620 */
    {"GoodsProduced", reinterpret_cast<void *>(&game::script::S4R_LuaTeamCheckPushZero)}, /* 0x486680 */
    {"LandOwnedByPlayer", reinterpret_cast<void *>(&game::script::S4R_LuaStrengthPercent)}, /* 0x486720 */
    {"ManaCollected", reinterpret_cast<void *>(&game::script::S4R_LuaStatValueB)}, /* 0x4867E0 */
    {"MushroomFarmsDestroyed", reinterpret_cast<void *>(&game::script::S4R_LuaStatBlock78)}, /* 0x486860 */
    {"ServantsFreed", reinterpret_cast<void *>(&game::script::S4R_LuaStatBlock7C)}, /* 0x4868E0 */
    {"SpellsCast", reinterpret_cast<void *>(&game::script::S4R_LuaStatValueC)}, /* 0x486960 */
    {"UnitsDestroyed", reinterpret_cast<void *>(&game::script::S4R_LuaKind1ByAttackerTotal)}, /* 0x486A20 */
    {nullptr, nullptr},
};

/* 0x00630038: the functions of the Tutorial library */
static const LuaLibraryFunction kTutorialFunctions[] = {
    {"Exit", reinterpret_cast<void *>(&game::script::S4R_SendEvent17)}, /* 0x486B60 */
    {"Won", reinterpret_cast<void *>(&game::script::S4R_SendEvent37)}, /* 0x486AE0 */
    {"GetCurrentZoomFactor", reinterpret_cast<void *>(&game::script::S4R_LuaGetCurrentZoomFactor)}, /* 0x486BE0 */
    {"ClearMarker", reinterpret_cast<void *>(&game::script::S4R_SendEvent26E)}, /* 0x486D00 */
    {"DisableControls", reinterpret_cast<void *>(&game::script::S4R_LuaTutorialClearFlags)}, /* 0x487090 */
    {"DisableExcept", reinterpret_cast<void *>(&game::script::S4R_LuaTutorialResetClear)}, /* 0x486F80 */
    {"EnableControls", reinterpret_cast<void *>(&game::script::S4R_LuaTutorialClearFlags)}, /* 0x487010 */
    {"EnableAllControls", reinterpret_cast<void *>(&EnableAllControls)}, /* 0x486F70 */
    {"PressButton", reinterpret_cast<void *>(&game::script::S4R_LuaSelectControl)}, /* 0x486EF0 */
    {"SetMarker", reinterpret_cast<void *>(&game::script::S4R_LuaSendEvent26E)}, /* 0x486C10 */
    {"ShowText", reinterpret_cast<void *>(&game::script::S4R_LuaDebugEventByName)}, /* 0x486D80 */
    {"SelectNextBuilding", reinterpret_cast<void *>(&game::script::S4R_LuaSendLogicEvent198)}, /* 0x487110 */
    {"RWM", reinterpret_cast<void *>(&game::script::S4R_LuaSetFogFlag)}, /* 0x486AA0 */
    {"SetZoom", reinterpret_cast<void *>(&game::script::S4R_LuaSendEvent12)}, /* 0x4871E0 */
    {"SetWorldCursor", reinterpret_cast<void *>(&game::script::S4R_LuaTutorialSetHandleInMap)}, /* 0x487290 */
    {"DeleteWorldCursor", reinterpret_cast<void *>(&DeleteWorldCursor)}, /* 0x487310 */
    {nullptr, nullptr},
};

/* 0x00630100: the functions of the Vehicles library */
static const LuaLibraryFunction kVehiclesFunctions[] = {
    {"AddVehicle", reinterpret_cast<void *>(&game::script::S4R_LuaAddVehicle)}, /* 0x4808A0 */
    {"AddWheelerToFerry", reinterpret_cast<void *>(&game::script::S4R_LuaAddWheelerToFerry)}, /* 0x480AB0 */
    {"Amount", reinterpret_cast<void *>(&game::script::S4R_LuaAmount)}, /* 0x480BB0 */
    {"AmountInArea", reinterpret_cast<void *>(&game::script::S4R_LuaVehicleAmountInArea)}, /* 0x480CD0 */
    {"AmountInSector", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_480EB0)}, /* 0x480EB0 */
    {"GetFerryCargoInArea", reinterpret_cast<void *>(&game::script::S4R_LuaGetFerryCargoInArea)}, /* 0x481020 */
    {"KillVehicles", reinterpret_cast<void *>(&game::script::S4R_LuaKillVehicles)}, /* 0x481280 */
    {"IsSelected", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4814D0)}, /* 0x4814D0 */
    {"GetHealth", reinterpret_cast<void *>(&game::script::S4R_LuaCellObjectByte21)}, /* 0x481640 */
    {nullptr, nullptr},
};

/* 0x0062FF98: the functions of the Settlers library */
static const LuaLibraryFunction kSettlersFunctions[] = {
    {"AddSettlers", reinterpret_cast<void *>(&game::script::S4R_LuaAddSettlers)}, /* 0x47FAE0 */
    {"AddSettlersToFerry", reinterpret_cast<void *>(&game::script::S4R_LuaAddSettlersToFerry)}, /* 0x47FC10 */
    {"Amount", reinterpret_cast<void *>(&game::script::S4R_LuaPlayerKindCount)}, /* 0x480010 */
    {"AmountInSector", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_4800C0)}, /* 0x4800C0 */
    {"AmountInArea", reinterpret_cast<void *>(&game::script::S4R_LuaAmountInArea)}, /* 0x480480 */
    {"Kill", reinterpret_cast<void *>(&game::script::S4R_LuaReleaseSettler)}, /* 0x47FD60 */
    {"KillSelectableSettlers", reinterpret_cast<void *>(&game::script::S4R_LuaKillSelectableSettlers)}, /* 0x47FDB0 */
    {"ProductionAmount", reinterpret_cast<void *>(&game::script::S4R_LuaTableValueByKey)}, /* 0x4806D0 */
    {"IsSelected", reinterpret_cast<void *>(&game::script::S4R_LuaCommand_480750)}, /* 0x480750 */
    {"SetHealthInArea", reinterpret_cast<void *>(&game::script::S4R_LuaSetHealthInArea)}, /* 0x480210 */
    {nullptr, nullptr},
};

/* 0x00630150: the functions of the DarkTribe library */
static const LuaLibraryFunction kDarkTribeFunctions[] = {
    {"AddManakopter", reinterpret_cast<void *>(&game::script::S4R_LuaSpawnFlyingEntity)}, /* 0x487320 */
    {"FlyTo", reinterpret_cast<void *>(&game::script::S4R_LuaSetFlyingTarget)}, /* 0x4873C0 */
    {"CreateCrew", reinterpret_cast<void *>(&game::script::S4R_LuaAddSettlersAt)}, /* 0x487440 */
    {"LeaveMk", reinterpret_cast<void *>(&S4R_UnloadPassengersOfBucketsHead)}, /* 0x4875D0 */
    {nullptr, nullptr},
};
