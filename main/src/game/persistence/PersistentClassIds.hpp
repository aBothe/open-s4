/* game/persistence/PersistentClassIds.hpp - the class ids of the persistent classes, one variable each. RegisterClasses
   gives them out in the order of its table; the saved games store them. Before that each is -1, as in the exe's data.
   The names are those of the classes that read them. */
#ifndef S4R_GAME_PERSISTENCE_PERSISTENTCLASSIDS_HPP
#define S4R_GAME_PERSISTENCE_PERSISTENTCLASSIDS_HPP

namespace game::persistence {

struct PersistentClassIds {
    static inline int building = -1; /* 0x00628180 */
    static inline int settler = -1; /* 0x0062A044 */
    static inline int pile = -1; /* 0x00627750 */
    static inline int landAnimal = -1; /* 0x006276A0 */
    static inline int plant = -1; /* 0x00626C80 */
    static inline int stone = -1; /* 0x00626CC4 */
    static inline int tree = -1; /* 0x00626CE0 */
    static inline int shadowHerb = -1; /* 0x00626CA0 */
    static inline int decoObject = -1; /* 0x00626AD0 */
    static inline int anyWherePileRole = -1; /* 0x006276C4 */
    static inline int buildingSitePileRole = -1; /* 0x00627700 */
    static inline int deliverPileRole = -1; /* 0x0062772C */
    static inline int productionPileRole = -1; /* 0x00627AD0 */
    static inline int storagePileRole = -1; /* 0x00627AD4 */
    static inline int tradePileRole = -1; /* 0x00627AD8 */
    static inline int animalRanchRole = -1; /* 0x00627ADC */
    static inline int barrackRole = -1; /* 0x00628138 */
    static inline int bigTempleRole = -1; /* 0x0062815C */
    static inline int buildingSiteRole = -1; /* 0x00628974 */
    static inline int castleRole = -1; /* 0x00628A1C */
    static inline int darkTempleRole = -1; /* 0x00628AA4 */
    static inline int eyeCatcherRole = -1; /* 0x00628AA8 */
    static inline int farmBuildingRole = -1; /* 0x00628AAC */
    static inline int gatherBuildingRole = -1; /* 0x00628AB0 */
    static inline int lookoutTowerRole = -1; /* 0x00628AB4 */
    static inline int militaryBuildingRole = -1; /* 0x006291E4 */
    static inline int mineRole = -1; /* 0x00629218 */
    static inline int productionBuildingRole = -1; /* 0x0062921C */
    static inline int residenceBuildingRole = -1; /* 0x00629220 */
    static inline int simpleBuildingRole = -1; /* 0x006293D8 */
    static inline int smallTempleRole = -1; /* 0x006293DC */
    static inline int storageBuildingRole = -1; /* 0x006293E0 */
    static inline int tradingBuildingRole = -1; /* 0x006293E4 */
    static inline int workshopBuildingRole = -1; /* 0x00629474 */
    static inline int workUpBuildingRole = -1; /* 0x00629478 */
    static inline int builderRole = -1; /* 0x0062947C */
    static inline int carrierRole = -1; /* 0x006294BC */
    static inline int darkGardenerRole = -1; /* 0x006294DC */
    static inline int diggerRole = -1; /* 0x0062963C */
    static inline int hunterRole = -1; /* 0x00629D44 */
    static inline int donkeyRole = -1; /* 0x0062965C */
    static inline int doorRole = -1; /* 0x006296F8 */
    static inline int fleeRole = -1; /* 0x00629730 */
    static inline int freeWorkerRole = -1; /* 0x00629750 */
    static inline int gardenerRole = -1; /* 0x006299FC */
    static inline int geologistRole = -1; /* 0x00629B9C */
    static inline int houseWorkerRole = -1; /* 0x00629CE8 */
    static inline int mushroomFarmerRole = -1; /* 0x00629F40 */
    static inline int pioneerRole = -1; /* 0x00629FC4 */
    static inline int priestRole = -1; /* 0x00629FE4 */
    static inline int saboteurRole = -1; /* 0x0062A004 */
    static inline int shamanRole = -1; /* 0x0062BEC4 */
    static inline int slaveRole = -1; /* 0x0062BF14 */
    static inline int soldierRole = -1; /* 0x0062BF80 */
    static inline int thiefRole = -1; /* 0x0062C03C */
    static inline int towerSoldier = -1; /* 0x0062C0C0 */
    static inline int cart = -1; /* 0x0062C114 */
    static inline int romanCatapult = -1; /* 0x0062C210 */
    static inline int mayaCatapult = -1; /* 0x0062C218 */
    static inline int vikingCatapult = -1; /* 0x0062C214 */
    static inline int trojanCatapult = -1; /* 0x0062C21C */
    static inline int ferryShip = -1; /* 0x0062C2B8 */
    static inline int transportShip = -1; /* 0x0062C30C */
    static inline int warShip = -1; /* 0x0062C50C */
    static inline int entityTask = -1; /* 0x0062C728 */
    static inline int entityEvent = -1; /* 0x0062C724 */
    static inline int ecoSector = -1; /* 0x0064FFF8 */
    static inline int goodTransportPriority = -1; /* 0x00650224 */
    static inline int buildingSupplyPriority = -1; /* 0x0064EDB0 */
    static inline int darkMushroomFarmRole = -1; /* 0x00628A20 */
    static inline int romanWarShip = -1; /* 0x0062C510 */
    static inline int mayaWarShip = -1; /* 0x0062C518 */
    static inline int vikingWarShip = -1; /* 0x0062C514 */
    static inline int trojanWarShip = -1; /* 0x0062C51C */
    static inline int squadLeaderRole = -1; /* 0x0062C038 */
    static inline int manakopter = -1; /* 0x0062C650 */
    static inline int manakopterHallRole = -1; /* 0x00628AB8 */
    static inline int hJBRole = -1; /* 0x00629C6C */
};

}

#endif
