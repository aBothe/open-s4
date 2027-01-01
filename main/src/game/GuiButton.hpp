/* game/GuiButton.hpp - the control numbers of the GUI's buttons (the low word of wParam in a dialog procedure's message 3, and
   the control argument of the GUI engine's SelectControl and EnableControl). Each dialog has its own numbers, also for buttons
   that do the same, so a name starts with its panel. The names follow the game's tooltips; a button without a tooltip is named
   after its label or its effect, or else by its place (Goods1, Slot1, Arrow641). "EcoSector" is the "Local/Global" button:
   whether a panel counts the selected eco sector or the whole settlement. Namespace game. */
#pragma once

namespace game {

enum class GuiButton : int {

    /* dialog 0x00: the main menu tabs and the four map switches above them */
    MainBuildMenu = 0x25E,
    MainSettlers = 0x25F,
    MainProduction = 0x260,
    MainStatistics = 0x261,
    MainOptions = 0x262,
    MainExtras = 0x263,
    MainShowBuildings = 0x266,
    MainShowSettlers = 0x267,
    MainShowWarriors = 0x268,
    MainShowSectorColors = 0x269,

    /* dialog 0x02: the camera window */
    CameraSelection = 0x282,
    CameraMinimumZoom = 0x283,
    CameraNormalZoom = 0x284,
    CameraMaximumZoom = 0x285,

    /* dialog 0x03: the sub-tabs of the build menu */
    BuildTabBasic = 0x218,
    BuildTabMetal = 0x219,
    BuildTabFood = 0x21A,
    BuildTabTown = 0x21B,
    BuildTabMilitary = 0x21C,

    /* dialog 0x04: the sub-tabs of the settlers menu */
    SettlersTabSpecialists = 0x2E9,
    SettlersTabBasicOccupations = 0x2EA,
    SettlersTabJobOverview = 0x2EB,
    SettlersTabFindSettler = 0x2EC,

    /* dialog 0x05: the sub-tabs of the production menu */
    ProductionTabDistribution = 0x42B,
    ProductionTabTransportPriority = 0x42C,
    ProductionTabGoods = 0x42D,

    /* dialog 0x06: the sub-tabs of the statistics */
    StatisticsTabWarriors = 0x618,
    StatisticsTabLand = 0x619,
    StatisticsTabGoods = 0x61A,

    /* dialog 0x07: the sub-tabs of the options */
    OptionsTabGraphics = 0x3FD,
    OptionsTabSound = 0x3FE,
    OptionsTabGameSettings = 0x3FF,
    OptionsTabMessageFilter = 0x400,

    /* dialog 0x08: the sub-tabs of the extras */
    ExtrasTabSave = 0x3A0,
    ExtrasTabBriefing = 0x3A1,
    ExtrasTabQuit = 0x3A2,
    ExtrasTabChatOptions = 0x3A3,

    /* dialog 0x09: build menu, basic buildings */
    BuildBasicSawmill = 0x175,
    BuildBasicForestersHut = 0x177,
    BuildBasicStonecuttersHut = 0x179,
    BuildBasicWoodcuttersHut = 0x17B,
    BuildBasicSmallResidence = 0x17D,
    BuildBasicMediumResidence = 0x17E,
    BuildBasicLargeResidence = 0x17F,
    BuildBasicEcoSector = 0x18A,
    BuildBasicStoneMine = 0x191,

    /* dialog 0x0A: build menu, metal buildings */
    BuildMetalIronMine = 0x1DA,
    BuildMetalIronSmeltingWorks = 0x1DC,
    BuildMetalCoalMine = 0x1DE,
    BuildMetalGoldMine = 0x1E0,
    BuildMetalGoldSmeltingWorks = 0x1E1,
    BuildMetalToolsmithsWorks = 0x1E2,
    BuildMetalWeaponsmithsWorks = 0x1EC,
    BuildMetalEcoSector = 0x1EF,
    BuildMetalSulfurMine = 0x1F2,
    BuildMetalCoalMakersHut = 0xB58,

    /* dialog 0x0B: build menu, food buildings */
    BuildFoodPigRanch = 0x1AC,
    BuildFoodSlaughterhouse = 0x1AE,
    BuildFoodGrainFarm = 0x1B0,
    BuildFoodGrainMill = 0x1B2,
    BuildFoodFishermansHut = 0x1B3,
    BuildFoodHuntersHut = 0x1B4,
    BuildFoodWaterworkersHut = 0x1BE,
    BuildFoodBakery = 0x1C3,
    BuildFoodEcoSector = 0x1CA,
    BuildFoodBeekeepersHut = 0xB54,
    BuildFoodMeadMakersHut = 0xB55,

    /* dialog 0x0C: build menu, town buildings */
    BuildTransportMarketplace = 0x21D,
    BuildTransportShipyard = 0x21F,
    BuildTransportStorageArea = 0x221,
    BuildTransportDonkeyRanch = 0x223,
    BuildTransportEyecatchers = 0x224,
    BuildTransportHarbor = 0x22C,
    BuildTransportSmallTemple = 0x22D,
    BuildTransportLargeTemple = 0x22E,
    BuildTransportEcoSector = 0x233,

    /* dialog 0x0D: build menu, military buildings */
    BuildMilitarySmallTower = 0x1F9,
    BuildMilitaryCastle = 0x1FB,
    BuildMilitaryBarracks = 0x1FD,
    BuildMilitaryLargeTower = 0x1FF,
    BuildMilitaryHealersQuarters = 0x201,
    BuildMilitaryLookoutTower = 0x20D,
    BuildMilitaryVehicleHall = 0x20E,
    BuildMilitaryEcoSector = 0x211,

    /* dialog 0x0E: building site */
    BuildingSiteNextBuilding = 0x194,
    BuildingSiteSetWorkingArea = 0x195,
    BuildingSiteCrushBuilding = 0x196,
    BuildingSiteStopProduction = 0x197,
    BuildingSiteHighPriority = 0x1A1,

    /* dialog 0x0F: buildings without a panel of their own */
    BuildingNextBuilding = 0x1D1,
    BuildingCrushBuilding = 0x1D2,

    /* dialog 0x10: storage area: the goods it takes */
    StorageNextBuilding = 0x3CA,
    StorageCrushBuilding = 0x3CB,
    StorageStopProduction = 0x3CC,
    StorageFull = 0x3E7,
    StorageEmpty = 0x3E8,
    StorageGoods1 = 0x3E9,
    StorageGoods2 = 0x3EA,
    StorageGoods3 = 0x3EB,
    StorageGoods4 = 0x3EC,
    StorageGoods5 = 0x3ED,
    StorageGoods6 = 0x3EE,
    StorageGoods7 = 0x3EF,
    StorageGoods8 = 0x3F0,
    StorageGoods9 = 0x3F1,
    StorageGoods10 = 0x3F2,
    StorageGoods11 = 0x3F3,
    StorageGoods12 = 0x3F4,
    StorageGoods13 = 0x3F5,
    StorageGoods14 = 0x3F6,
    StorageGoods15 = 0x3F7,
    StorageGoods16 = 0x3F8,
    StorageGoods17 = 0x3F9,
    StorageGoods18 = 0x3FA,
    StorageGoods19 = 0x3FB,
    StorageGoods20 = 0x3FC,

    /* trade: dialog 0x11 */
    TradeNextBuilding = 0x401, /* "Next" */
    TradeCrushBuilding = 0x402, /* "Crush building" */
    TradeStopProduction = 0x403, /* "Stop Production"; shown selected while the building is stopped */
    TradeCargoSidebarMenu = 0x421, /* not seen on screen: named after the trade info it opens; hidden in the game modes 1 and 3 */
    TradeGoodsSidebarMenu = 0x424, /* "Sidebar menu": the goods to send */
    TradeSetTarget = 0x425, /* "Set Target" */

    /* dialog 0x12: buildings with a working area */
    WorkingAreaNextBuilding = 0x43B,
    WorkingAreaSetWorkingArea = 0x43C,
    WorkingAreaCrushBuilding = 0x43D,
    WorkingAreaStopProduction = 0x43E,

    /* dialog 0x13: buildings that work up a resource */
    WorkUpBuildingNextBuilding = 0x449,
    WorkUpBuildingCrushBuilding = 0x44A,
    WorkUpBuildingStopProduction = 0x44B,
    WorkUpBuildingSidebarMenu = 0x472,

    /* dialog 0x14: temple (manna supply) */
    TempleNextBuilding = 0x56B,
    TempleCrushBuilding = 0x56C,
    TempleStopProduction = 0x56D,

    /* dialog 0x16: barracks */
    BarracksNextBuilding = 0x148,
    BarracksCrushBuilding = 0x149,
    BarracksStopProduction = 0x14A,
    BarracksSidebarMenu = 0x158,
    BarracksSetAssemblyPoint = 0x15B,

    /* dialog 0x17: dialog 0x17, the storage statistic */
    StorageStatisticNextBuilding = 0x645,
    StorageStatisticCrushBuilding = 0x646,
    StorageStatisticStopProduction = 0x647,
    StorageStatisticSidebarMenu = 0x657,

    /* dialog 0x18: workshop */
    WorkshopNextBuilding = 0x553,
    WorkshopCrushBuilding = 0x554,
    WorkshopStopProduction = 0x555,
    WorkshopSidebarMenu = 0x565,
    WorkshopCrushVehicle = 0x567,

    /* dialog 0x19: transport priority: the goods and the arrows */
    TransportPriorityGoods1 = 0x687,
    TransportPriorityGoods2 = 0x688,
    TransportPriorityGoods3 = 0x689,
    TransportPriorityGoods4 = 0x68A,
    TransportPriorityGoods5 = 0x68B,
    TransportPriorityGoods6 = 0x68C,
    TransportPriorityGoods7 = 0x68D,
    TransportPriorityGoods8 = 0x68E,
    TransportPriorityGoods9 = 0x68F,
    TransportPriorityGoods10 = 0x690,
    TransportPriorityGoods11 = 0x691,
    TransportPriorityGoods12 = 0x692,
    TransportPriorityGoods13 = 0x693,
    TransportPriorityGoods14 = 0x694,
    TransportPriorityGoods15 = 0x695,
    TransportPriorityGoods16 = 0x696,
    TransportPriorityGoods17 = 0x697,
    TransportPriorityGoods18 = 0x698,
    TransportPriorityGoods19 = 0x699,
    TransportPriorityGoods20 = 0x69A,
    TransportPriorityGoods21 = 0x69B,
    TransportPriorityGoods22 = 0x69C,
    TransportPriorityGoods23 = 0x69D,
    TransportPriorityGoods24 = 0x69E,
    TransportPriorityGoods25 = 0x69F,
    TransportPriorityGoods26 = 0x6A0,
    TransportPriorityGoods27 = 0x6A1,
    TransportPriorityGoods28 = 0x6A2,
    TransportPriorityTop = 0x6A3,
    TransportPriorityUp = 0x6A4,
    TransportPriorityDown = 0x6A5,
    TransportPriorityLowest = 0x6A6,
    TransportPriorityGoods29 = 0x6A8,

    /* dialog 0x1A: distribution menu: the goods to distribute */
    DistributionCoal = 0x308,
    DistributionIron = 0x309,
    DistributionGrain = 0x30A,
    DistributionWater = 0x30B,
    DistributionBread = 0x30C,
    DistributionMeat = 0x30D,
    DistributionFish = 0x30E,
    DistributionLogs = 0xB40,

    /* dialog 0x1B: goods menu */
    GoodsMenuEcoSector = 0x143,

    /* dialog 0x1C: warrior statistics */
    WarriorStatisticFifteenMinutes = 0x61C,
    WarriorStatisticOneHour = 0x61D,
    WarriorStatisticFourHours = 0x61E,
    WarriorStatisticPlayer1 = 0x61F,
    WarriorStatisticPlayer2 = 0x620,
    WarriorStatisticPlayer3 = 0x621,
    WarriorStatisticPlayer4 = 0x622,
    WarriorStatisticPlayer5 = 0x623,
    WarriorStatisticPlayer6 = 0x624,
    WarriorStatisticPlayer7 = 0x625,
    WarriorStatisticPlayer8 = 0x626,
    WarriorStatisticWarriors = 0x63D,
    WarriorStatisticEnemyLosses = 0x63E,
    WarriorStatisticLosses = 0x63F,
    WarriorStatisticBuildingsDestroyed = 0x640,
    WarriorStatisticArrow641 = 0x641,
    WarriorStatisticArrow642 = 0x642,
    WarriorStatisticArrow643 = 0x643,
    WarriorStatisticArrow644 = 0x644,

    /* dialog 0x1D: find settler */
    FindSettlerSwordsmen = 0x4D4,
    FindSettlerBowmen = 0x4D5,
    FindSettlerAxeWarriors = 0x4D6,
    FindSettlerSquadLeaders = 0x4D7,
    FindSettlerGardeners = 0x4D8,
    FindSettlerGeologists = 0x4D9,
    FindSettlerSaboteur = 0x4DA,
    FindSettlerPioneers = 0x4DB,
    FindSettlerThieves = 0x4DC,
    FindSettlerOneUnit = 0x4DD,
    FindSettlerVisibleOnScreen = 0x4DE,
    FindSettlerSector = 0x4DF,
    FindSettlerPriests = 0x4E0,

    /* dialog 0x1E: specialists: how many there should be */
    SpecialistGardener = 0x4E3,
    SpecialistGeologist = 0x4E4,
    SpecialistSaboteur = 0x4E5,
    SpecialistPioneer = 0x4E6,
    SpecialistThief = 0x4E7,
    SpecialistZero = 0x4F4,
    SpecialistFiveMore = 0x4F5,
    SpecialistFiveLess = 0x4F6,
    SpecialistOneMore = 0x4F7,
    SpecialistOneLess = 0x4F8,

    /* dialog 0x1F: job overview */
    JobOverviewEcoSector = 0x546,

    /* dialog 0x20: basic occupations: how many there should be */
    BasicOccupationZero = 0x2F3,
    BasicOccupationFiveMore = 0x2F4,
    BasicOccupationFiveLess = 0x2F5,
    BasicOccupationOneMore = 0x2F6,
    BasicOccupationOneLess = 0x2F7,
    BasicOccupationBuilders = 0x2F8,
    BasicOccupationDiggers = 0x2F9,
    BasicOccupationCarriers = 0x2FD,

    /* dialog 0x21: save menu */
    SaveMenuSave = 0x390,
    SaveMenuDelete = 0x391,

    /* dialog 0x22: quit confirmation */
    QuitYes = 0x42F,
    QuitNo = 0x430,

    /* dialog 0x24: graphics options */
    GraphicsResolution800x600 = 0x48D,
    GraphicsResolution1024x768 = 0x48E,
    GraphicsResolution1280x1024 = 0x48F,
    GraphicsTextureQualityLow = 0x490,
    GraphicsTextureQualityHigh = 0x491,
    GraphicsObjectHardwareOff = 0x492,
    GraphicsObjectHardwareOn = 0x493,
    GraphicsLandscapeHardwareOff = 0x494,
    GraphicsLandscapeHardwareOn = 0x495,
    GraphicsTextureFiltering = 0x496,

    /* dialog 0x25: sound options */
    SoundMusic = 0x4C2,
    SoundEffects = 0x4C3,
    SoundVoiceChat = 0x4C9,
    SoundOwnMusic = 0x4D1,

    /* dialog 0x26: game settings */
    GameSettingsExtendedToolTips = 0x473,
    GameSettingsBorderScroll = 0x47A,
    GameSettingsPopupAllMessages = 0x47E,

    /* dialog 0x27: message filter (names from the labels beside the boxes) */
    MessageFilterBuildingSite = 0x4AA,
    MessageFilterResourcesFound = 0x4AB,
    MessageFilterOccupyBuilding = 0x4AC,
    MessageFilterToolsMissing = 0x4AD,
    MessageFilterResourcesMissing = 0x4AE,
    MessageFilterBuildingSabotaged = 0x4AF,
    MessageFilterThievesSighted = 0x4B0,
    MessageFilterEnemySighted = 0x4B1,
    MessageFilterLandLost = 0x4B2,
    MessageFilterUnitLost = 0x4B3,
    MessageFilterBattleStarted = 0x4B4,
    MessageFilterNetwork = 0x4B5,
    MessageFilterPeriodicSave = 0x4B6,

    /* dialog 0x28: war machine */
    WarMachineSidebarGroups = 0x6E1,
    WarMachineEscort = 0x6E2,
    WarMachineUnload = 0x6E3,
    WarMachineLoad = 0x6E4,
    WarMachineCrush = 0x6E5,

    /* dialog 0x29: ferry and cart */
    TransportNext = 0x6B1,
    TransportUnload = 0x6B5,
    TransportFoundationCart = 0x6D6,
    TransportEstablishSettlement = 0x6D7,
    TransportCrush = 0x6D8,

    /* dialog 0x2A: dialog 0x2A, a loaded vehicle */
    VehicleCargoNext = 0x2CA,
    VehicleCargoUnload = 0x2DA,
    VehicleCargoContextMenu = 0x2E6,

    /* dialog 0x2B: the confirmation before crushing */
    CrushConfirmYes = 0x707,
    CrushConfirmNo = 0x708,

    /* dialog 0x2C: selected specialists */
    SpecialistSelectionSelectWounded = 0x5B9,
    SpecialistSelectionSidebarGroups = 0x5BA,
    SpecialistSelectionTransformSpecialists = 0x5BB,

    /* dialog 0x2D: selected soldiers */
    SoldierSelectionSelectWounded = 0x59D,
    SoldierSelectionPatrol = 0x59E,
    SoldierSelectionHoldPosition = 0x59F,
    SoldierSelectionSidebarGroups = 0x5A0,
    SoldierSelectionSidebarMagic = 0x5A4,

    /* dialog 0x2E: side menu: weapon production */
    WeaponProductionConstantly = 0x6E6,
    WeaponProductionZero = 0x6E7,
    WeaponProductionFiveMore = 0x6E8,
    WeaponProductionFiveLess = 0x6E9,
    WeaponProductionOneMore = 0x6EA,
    WeaponProductionOneLess = 0x6EB,
    WeaponProductionSword = 0x6EF,
    WeaponProductionBow = 0x6F0,
    WeaponProductionArmor = 0x6F1,
    WeaponProductionAutoProduction = 0x6F2,
    WeaponProductionBattleAxe = 0xB60,

    /* dialog 0x2F: side menu: tool production */
    ToolProductionConstantly = 0x0DD,
    ToolProductionZero = 0x0DE,
    ToolProductionFiveMore = 0x0DF,
    ToolProductionFiveLess = 0x0E0,
    ToolProductionOneMore = 0x0E1,
    ToolProductionOneLess = 0x0E2,
    ToolProductionAxe = 0x0E3,
    ToolProductionHammer = 0x0E4,
    ToolProductionPickaxe = 0x0E5,
    ToolProductionFishingPole = 0x0E6,
    ToolProductionScythe = 0x0E7,
    ToolProductionShovel = 0x0E8,
    ToolProductionSaw = 0x0E9,

    /* dialog 0x30: side menu: soldier production */
    BarracksProductionSwordsmanLevel1 = 0x08C,
    BarracksProductionSwordsmanLevel2 = 0x08D,
    BarracksProductionSwordsmanLevel3 = 0x08E,
    BarracksProductionBowmanLevel1 = 0x08F,
    BarracksProductionBowmanLevel2 = 0x090,
    BarracksProductionBowmanLevel3 = 0x091,
    BarracksProductionAxeWarriorLevel1 = 0x092,
    BarracksProductionAxeWarriorLevel2 = 0x093,
    BarracksProductionAxeWarriorLevel3 = 0x094,
    BarracksProductionSquadLeader = 0x095,
    BarracksProductionConstantly = 0x0A0,
    BarracksProductionZero = 0x0A1,
    BarracksProductionFiveMore = 0x0A2,
    BarracksProductionFiveLess = 0x0A3,
    BarracksProductionOneMore = 0x0A4,
    BarracksProductionOneLess = 0x0A5,

    /* dialog 0x31: side menu: specialist production */
    SpecialistProductionGardener = 0x0AB,
    SpecialistProductionGeologist = 0x0AC,
    SpecialistProductionSaboteur = 0x0AD,
    SpecialistProductionPioneer = 0x0AE,
    SpecialistProductionConstantly = 0x0B3,
    SpecialistProductionZero = 0x0B4,
    SpecialistProductionFiveMore = 0x0B5,
    SpecialistProductionFiveLess = 0x0B6,
    SpecialistProductionOneMore = 0x0B7,
    SpecialistProductionOneLess = 0x0B8,

    /* dialog 0x32: side menu: goods of a storage */
    StorageGoodsLogs = 0x0BD,
    StorageGoodsPlanks = 0x0BE,
    StorageGoodsStone = 0x0BF,
    StorageGoodsIronOre = 0x0C0,
    StorageGoodsIron = 0x0C1,
    StorageGoodsGoldOre = 0x0C2,
    StorageGoodsGoldIngots = 0x0C3,
    StorageGoodsCoal = 0x0C4,
    StorageGoodsAxe = 0x0C5,
    StorageGoodsHammer = 0x0C6,
    StorageGoodsPickaxe = 0x0C7,
    StorageGoodsFishingPole = 0x0C8,
    StorageGoodsScythe = 0x0C9,
    StorageGoodsShovel = 0x0CA,
    StorageGoodsSaw = 0x0CB,
    StorageGoodsSword = 0x0CC,
    StorageGoodsBow = 0x0CD,
    StorageGoodsArmor = 0x0CE,
    StorageGoodsSulfur = 0x0CF,
    StorageGoodsBread = 0x0D1,
    StorageGoodsFish = 0x0D2,
    StorageGoodsMeat = 0x0D3,
    StorageGoodsFlour = 0x0D4,
    StorageGoodsGrain = 0x0D5,
    StorageGoodsWater = 0x0D6,
    StorageGoodsMead = 0x0DA,
    StorageGoodsBattleAxe = 0x0DB,
    StorageGoodsHoney = 0x0DC,

    /* dialog 0x33: side menu: vehicle production */
    VehicleProductionConstantly = 0x0F4,
    VehicleProductionZero = 0x0F5,
    VehicleProductionFiveMore = 0x0F6,
    VehicleProductionFiveLess = 0x0F7,
    VehicleProductionOneMore = 0x0F8,
    VehicleProductionOneLess = 0x0F9,
    VehicleProductionVehicle1 = 0x0FD,
    VehicleProductionVehicle2 = 0x0FE,
    VehicleProductionVehicle3 = 0x0FF,

    /* dialog 0x34: side menu: eyecatchers */
    EyeCatcherCoatOfArms = 0x2A0,
    EyeCatcherSmallGarden = 0x2A2,
    EyeCatcherRoundBench = 0x2A4,
    EyeCatcherTwoBouquets = 0x2A6,
    EyeCatcherHolyCarving = 0x2A7,
    EyeCatcherHolyTrunk = 0x2A8,
    EyeCatcherGreatWarrior = 0x2B2,
    EyeCatcherFlowerBasket = 0x2B7,
    EyeCatcherGreatFarmer = 0x2BA,
    EyeCatcherParkOfPeace = 0x2C1,
    EyeCatcherBurialChamber = 0x2C2,
    EyeCatcherFountain = 0x2C3,

    /* dialog 0x35: side menu: the goods to send */
    TradeGoodsConstantly = 0x325,
    TradeGoodsZero = 0x326,
    TradeGoodsFiveMore = 0x327,
    TradeGoodsFiveLess = 0x328,
    TradeGoodsOneMore = 0x329,
    TradeGoodsOneLess = 0x32A,
    TradeGoodsBasics = 0x338,
    TradeGoodsFood = 0x339,
    TradeGoodsTools = 0x33A,
    TradeGoodsWeapons = 0x33B,
    TradeGoodsSlot1 = 0x33D,
    TradeGoodsSlot2 = 0x33E,
    TradeGoodsSlot3 = 0x33F,
    TradeGoodsSlot4 = 0x340,
    TradeGoodsSlot5 = 0x341,
    TradeGoodsSlot6 = 0x342,
    TradeGoodsSlot7 = 0x343,
    TradeGoodsSlot8 = 0x344,
    TradeGoodsSlot9 = 0x345,

    /* dialog 0x36: side menu: the cargo and the trading partners */
    TradeCargoBasics = 0x34A,
    TradeCargoFood = 0x34B,
    TradeCargoTools = 0x34C,
    TradeCargoWeapons = 0x34D,
    TradeCargoPartner8 = 0x34E,
    TradeCargoPartner7 = 0x34F,
    TradeCargoPartner6 = 0x350,
    TradeCargoPartner5 = 0x351,
    TradeCargoPartner4 = 0x352,
    TradeCargoPartner3 = 0x353,
    TradeCargoPartner2 = 0x354,
    TradeCargoPartner1 = 0x355,
    TradeCargoSlot1 = 0x360,
    TradeCargoSlot2 = 0x361,
    TradeCargoSlot3 = 0x362,
    TradeCargoSlot4 = 0x363,
    TradeCargoSlot5 = 0x364,
    TradeCargoSlot6 = 0x365,
    TradeCargoSlot7 = 0x366,
    TradeCargoSlot8 = 0x367,
    TradeCargoSlot9 = 0x368,

    /* dialog 0x37: side menu: unit groups */
    SidebarGroupsSelectGroup1 = 0x369,
    SidebarGroupsSelectGroup2 = 0x36A,
    SidebarGroupsSelectGroup3 = 0x36B,
    SidebarGroupsSelectGroup4 = 0x36C,
    SidebarGroupsSelectGroup5 = 0x36D,
    SidebarGroupsSelectGroup6 = 0x36E,
    SidebarGroupsSelectGroup7 = 0x36F,
    SidebarGroupsSelectGroup8 = 0x370,
    SidebarGroupsSelectGroup9 = 0x371,

    /* dialog 0x38: side menu: spells */
    MagicGodlyGift = 0x3A4,
    MagicStoneToIron = 0x3A5,
    MagicAbsolutelyAnimals = 0x3A6,
    MagicShortcut = 0x3A7,
    MagicFreezeFoes = 0x3A8,
    MagicFrenzy = 0x3A9,
    MagicFesteringFear = 0x3AA,
    MagicThorsHammer = 0x3AB,

    /* dialog 0x3A: chat options */
    ChatPlayer1 = 0x243,
    ChatPlayer2 = 0x244,
    ChatPlayer3 = 0x245,
    ChatPlayer4 = 0x246,
    ChatPlayer5 = 0x247,
    ChatPlayer6 = 0x248,
    ChatPlayer7 = 0x249,
    ChatPlayer8 = 0x24A,
    ChatAllPlayers = 0x24B,
    ChatAlliesOnly = 0x24C,
    ChatEnemiesOnly = 0x24D,

    /* dialog 0x3B: the button that shows and hides the messages */
    MessagesToggle = 0x37B,

    /* dialog 0x3C: the message window (dialogs 0x3C-0x41) */
    MessageBoxScrollUp = 0x3C6,
    MessageBoxScrollDown = 0x3C7,
    MessageBoxClose = 0x3C8,

    /* dialog 0x4B: land statistics */
    LandStatisticFifteenMinutes = 0x5F0,
    LandStatisticOneHour = 0x5F1,
    LandStatisticFourHours = 0x5F2,
    LandStatisticPlayer1 = 0x5F3,
    LandStatisticPlayer2 = 0x5F4,
    LandStatisticPlayer3 = 0x5F5,
    LandStatisticPlayer4 = 0x5F6,
    LandStatisticPlayer5 = 0x5F7,
    LandStatisticPlayer6 = 0x5F8,
    LandStatisticPlayer7 = 0x5F9,
    LandStatisticPlayer8 = 0x5FA,
    LandStatisticArrow611 = 0x611,
    LandStatisticArrow612 = 0x612,
    LandStatisticTerritoryPercentage = 0x613,
    LandStatisticHowManySettlers = 0x614,
    LandStatisticResourcesUsed = 0x615,
    LandStatisticArrow616 = 0x616,
    LandStatisticArrow617 = 0x617,

    /* dialog 0x4C: goods statistics */
    GoodsStatisticFifteenMinutes = 0x5C0,
    GoodsStatisticOneHour = 0x5C1,
    GoodsStatisticFourHours = 0x5C2,
    GoodsStatisticArrow5CA = 0x5CA,
    GoodsStatisticArrow5CB = 0x5CB,
    GoodsStatisticLogs = 0x5CC,
    GoodsStatisticStone = 0x5CD,
    GoodsStatisticPlanks = 0x5CE,
    GoodsStatisticIron = 0x5CF,
    GoodsStatisticGoldIngots = 0x5D0,
    GoodsStatisticBread = 0x5D1,
    GoodsStatisticSword = 0x5D2,
    GoodsStatisticHammer = 0x5D3,
    GoodsStatisticCoal = 0x5D5,
    GoodsStatisticArrow5D6 = 0x5D6,
    GoodsStatisticArrow5D7 = 0x5D7,
    GoodsStatisticGoldOre = 0x5D8,
    GoodsStatisticIronOre = 0x5D9,
    GoodsStatisticBow = 0x5DA,
    GoodsStatisticArmor = 0x5DB,
    GoodsStatisticSulfur = 0x5DC,
    GoodsStatisticFish = 0x5DE,
    GoodsStatisticMeat = 0x5DF,
    GoodsStatisticGrain = 0x5E0,
    GoodsStatisticFlour = 0x5E1,
    GoodsStatisticShovel = 0x5E4,
    GoodsStatisticSaw = 0x5E5,
    GoodsStatisticScythe = 0x5E6,
    GoodsStatisticPickaxe = 0x5E7,
    GoodsStatisticFishingPole = 0x5E8,
    GoodsStatisticAxe = 0x5E9,
    GoodsStatisticWater = 0x5EE,
    GoodsStatisticBattleAxe = 0xB5C,
    GoodsStatisticPigs = 0xB5D,
    GoodsStatisticMead = 0xB5E,
    GoodsStatisticHoney = 0xB5F,
};

/* The button as the number the messages and the GUI engine carry. */
constexpr unsigned ControlWord(GuiButton button) { return static_cast<unsigned>(button); }

} // namespace game
