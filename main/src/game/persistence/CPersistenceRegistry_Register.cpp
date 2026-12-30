/* game/persistence/CPersistenceRegistry_Register.cpp - 0x409770: the registration of the persistent classes. Each call of
 * RegisterClass (0x408770; cdecl: the address of the class's id variable, the factory that reads an object from a stream,
 * and the id, 0 for the next free one) adds one class to the registry. A flag keeps it to the first run.
 * RegisterClass: the insert-or-overwrite of the registry map, the lower-bound walk inlined as in the original; the tree's
 * _Insert (0x409380) and its
 * _Decrement are those of msvc6_tree.h and msvc6_map.h. */
#include "msvc6_tree.h"
#include "msvc6.h"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/persistence/LoadFactories.hpp"

namespace {
struct ClassEntry {
    int     *idVariable; /* the class's id */
    void *(CC_CDECL *factory)(void *stream); /* its stream factory (LoadFactories.hpp) */
};

/* 78 entries, in the original's order */
const ClassEntry kClasses[] = {
    {&game::persistence::PersistentClassIds::building, S4R_Load_CBuilding}, {&game::persistence::PersistentClassIds::settler, S4R_Load_CSettler}, {&game::persistence::PersistentClassIds::pile, S4R_Load_CPile}, {&game::persistence::PersistentClassIds::landAnimal, S4R_Load_CLandAnimal},
    {&game::persistence::PersistentClassIds::plant, S4R_Load_CPlant}, {&game::persistence::PersistentClassIds::stone, S4R_Load_CStone}, {&game::persistence::PersistentClassIds::tree, S4R_Load_CTree}, {&game::persistence::PersistentClassIds::shadowHerb, S4R_Load_CShadowHerb},
    {&game::persistence::PersistentClassIds::decoObject, S4R_Load_CDecoObject}, {&game::persistence::PersistentClassIds::anyWherePileRole, S4R_Load_CAnyWherePileRole}, {&game::persistence::PersistentClassIds::buildingSitePileRole, S4R_Load_CBuildingSitePileRole}, {&game::persistence::PersistentClassIds::deliverPileRole, S4R_Load_CDeliverPileRole},
    {&game::persistence::PersistentClassIds::productionPileRole, S4R_Load_CProductionPileRole}, {&game::persistence::PersistentClassIds::storagePileRole, S4R_Load_CStoragePileRole}, {&game::persistence::PersistentClassIds::tradePileRole, S4R_Load_CTradePileRole}, {&game::persistence::PersistentClassIds::animalRanchRole, S4R_Load_CAnimalRanchRole},
    {&game::persistence::PersistentClassIds::barrackRole, S4R_Load_CBarrackRole}, {&game::persistence::PersistentClassIds::bigTempleRole, S4R_Load_CBigTempleRole}, {&game::persistence::PersistentClassIds::buildingSiteRole, S4R_Load_CBuildingSiteRole}, {&game::persistence::PersistentClassIds::castleRole, S4R_Load_CCastleRole},
    {&game::persistence::PersistentClassIds::darkTempleRole, S4R_Load_CDarkTempleRole}, {&game::persistence::PersistentClassIds::eyeCatcherRole, S4R_Load_CEyeCatcherRole}, {&game::persistence::PersistentClassIds::farmBuildingRole, S4R_Load_CFarmBuildingRole}, {&game::persistence::PersistentClassIds::gatherBuildingRole, S4R_Load_CGatherBuildingRole},
    {&game::persistence::PersistentClassIds::lookoutTowerRole, S4R_Load_CLookoutTowerRole}, {&game::persistence::PersistentClassIds::militaryBuildingRole, S4R_Load_CMilitaryBuildingRole}, {&game::persistence::PersistentClassIds::mineRole, S4R_Load_CMineRole}, {&game::persistence::PersistentClassIds::productionBuildingRole, S4R_Load_CProductionBuildingRole},
    {&game::persistence::PersistentClassIds::residenceBuildingRole, S4R_Load_CResidenceBuildingRole}, {&game::persistence::PersistentClassIds::simpleBuildingRole, S4R_Load_CSimpleBuildingRole}, {&game::persistence::PersistentClassIds::smallTempleRole, S4R_Load_CSmallTempleRole}, {&game::persistence::PersistentClassIds::storageBuildingRole, S4R_Load_CStorageBuildingRole},
    {&game::persistence::PersistentClassIds::tradingBuildingRole, S4R_Load_CTradingBuildingRole}, {&game::persistence::PersistentClassIds::workshopBuildingRole, S4R_Load_CWorkshopBuildingRole}, {&game::persistence::PersistentClassIds::workUpBuildingRole, S4R_Load_CWorkUpBuildingRole}, {&game::persistence::PersistentClassIds::builderRole, S4R_Load_CBuilderRole},
    {&game::persistence::PersistentClassIds::carrierRole, S4R_Load_CCarrierRole}, {&game::persistence::PersistentClassIds::darkGardenerRole, S4R_Load_CDarkGardenerRole}, {&game::persistence::PersistentClassIds::diggerRole, S4R_Load_CDiggerRole}, {&game::persistence::PersistentClassIds::hunterRole, S4R_Load_CHunterRole},
    {&game::persistence::PersistentClassIds::donkeyRole, S4R_Load_CDonkeyRole}, {&game::persistence::PersistentClassIds::doorRole, S4R_Load_CDoorRole}, {&game::persistence::PersistentClassIds::fleeRole, S4R_Load_CFleeRole}, {&game::persistence::PersistentClassIds::freeWorkerRole, S4R_Load_CFreeWorkerRole},
    {&game::persistence::PersistentClassIds::gardenerRole, S4R_Load_CGardenerRole}, {&game::persistence::PersistentClassIds::geologistRole, S4R_Load_CGeologistRole}, {&game::persistence::PersistentClassIds::houseWorkerRole, S4R_Load_CHouseWorkerRole}, {&game::persistence::PersistentClassIds::mushroomFarmerRole, S4R_Load_CMushroomFarmerRole},
    {&game::persistence::PersistentClassIds::pioneerRole, S4R_Load_CPioneerRole}, {&game::persistence::PersistentClassIds::priestRole, S4R_Load_CPriestRole}, {&game::persistence::PersistentClassIds::saboteurRole, S4R_Load_CSaboteurRole}, {&game::persistence::PersistentClassIds::shamanRole, S4R_Load_CShamanRole},
    {&game::persistence::PersistentClassIds::slaveRole, S4R_Load_CSlaveRole}, {&game::persistence::PersistentClassIds::soldierRole, S4R_Load_CSoldierRole}, {&game::persistence::PersistentClassIds::thiefRole, S4R_Load_CThiefRole}, {&game::persistence::PersistentClassIds::towerSoldier, S4R_Load_CTowerSoldier},
    {&game::persistence::PersistentClassIds::cart, S4R_Load_CCart}, {&game::persistence::PersistentClassIds::romanCatapult, S4R_Load_CRomanCatapult}, {&game::persistence::PersistentClassIds::mayaCatapult, S4R_Load_CMayaCatapult}, {&game::persistence::PersistentClassIds::vikingCatapult, S4R_Load_CVikingCatapult},
    {&game::persistence::PersistentClassIds::trojanCatapult, S4R_Load_CTrojanCatapult}, {&game::persistence::PersistentClassIds::ferryShip, S4R_Load_CFerryShip}, {&game::persistence::PersistentClassIds::transportShip, S4R_Load_CTransportShip}, {&game::persistence::PersistentClassIds::warShip, S4R_Load_CWarShip},
    {&game::persistence::PersistentClassIds::entityTask, S4R_Load_CEntityTask}, {&game::persistence::PersistentClassIds::entityEvent, S4R_Load_CEntityEvent}, {&game::persistence::PersistentClassIds::ecoSector, S4R_Load_CEcoSector}, {&game::persistence::PersistentClassIds::goodTransportPriority, S4R_Load_CGoodTransportPriority},
    {&game::persistence::PersistentClassIds::buildingSupplyPriority, S4R_Load_CBuildingSupplyPriority}, {&game::persistence::PersistentClassIds::darkMushroomFarmRole, S4R_Load_CDarkMushroomFarmRole}, {&game::persistence::PersistentClassIds::romanWarShip, S4R_Load_CRomanWarShip}, {&game::persistence::PersistentClassIds::mayaWarShip, S4R_Load_CMayaWarShip},
    {&game::persistence::PersistentClassIds::vikingWarShip, S4R_Load_CVikingWarShip}, {&game::persistence::PersistentClassIds::trojanWarShip, S4R_Load_CTrojanWarShip}, {&game::persistence::PersistentClassIds::squadLeaderRole, S4R_Load_CSquadLeaderRole}, {&game::persistence::PersistentClassIds::manakopter, S4R_Load_CManakopter},
    {&game::persistence::PersistentClassIds::manakopterHallRole, S4R_Load_CManakopterHallRole}, {&game::persistence::PersistentClassIds::hJBRole, S4R_Load_CHJBRole},
};

}

namespace game::persistence {

void RegisterClasses()
{
    uint8_t &registered = ClassesRegistered();
    if (registered != 0)
        return;
    for (const ClassEntry &entry : kClasses)
        RegisterClass(reinterpret_cast<uint32_t *>(entry.idVariable), reinterpret_cast<void *>(entry.factory), 0);
    registered = 1;
}

}

namespace {

using game::persistence::PersistenceRegistryNode;

/* the value_type of the registry map: the class id and the value, which is 0 when the node is made and is set to the
   factory by RegisterClass afterwards */
struct RegistryEntry {
    uint32_t classId;
    void    *factory;
};

/* the policy of msvc6_tree.h for the registry map: the nil node is at 0x6829F8, the colour follows the node */
struct RegistryMap {
    /* PersistenceRegistryNode with the colour; its links typed as the tree code walks them */
    struct Node {
        Node                              *left, *parent, *right;
        uint32_t                           classId;
        game::persistence::PersistenceFactory factory;
        int                                color; /* +0x14: 1 black, 0 red */
    };
    using Value = RegistryEntry;

    static Node *Nil() { return reinterpret_cast<Node *>(game::persistence::PersistenceRegistryNil()); }
    static int &Color(Node *node) { return node->color; }
    static bool Less(const Value &value, const Node *node) { return value.classId < node->classId; }
    static void Construct(Node *node, const Value &value)
    {
        node->classId = value.classId;
        node->factory = reinterpret_cast<game::persistence::PersistenceFactory>(value.factory);
    }
};
static_assert(sizeof(RegistryMap::Node) == 0x18, "a registry node is 0x18 bytes");

/* _Tree::_Insert (0x409380) */
PersistenceRegistryNode *InsertNode(msvc6::Tree<PersistenceRegistryNode> &tree, PersistenceRegistryNode *where,
                                    PersistenceRegistryNode *parent, const RegistryEntry &entry)
{
    static_assert(offsetof(RegistryMap::Node, classId) == offsetof(PersistenceRegistryNode, classId), "registry node");
    auto &map = reinterpret_cast<msvc6::Tree<RegistryMap::Node> &>(tree);
    return reinterpret_cast<PersistenceRegistryNode *>(msvc6::TreeInsertAt<RegistryMap>(
        map, reinterpret_cast<RegistryMap::Node *>(where), reinterpret_cast<RegistryMap::Node *>(parent), entry));
}

}

namespace game::persistence {

/* 0x408770 (cdecl; three stack arguments; plain ret). */
void RegisterClass(uint32_t *idVariable, void *factory, uint32_t id)
{
    if (id == 0) {                                      /* test ecx, ecx: the next free id, post-incremented */
        uint32_t &next = NextFreeClassId();
        id = next;
        next = next + 1;
    }
    *idVariable = id;                                   /* mov [eax], ecx */

    msvc6::Tree<PersistenceRegistryNode> &tree = PersistenceRegistry();
    PersistenceRegistryNode *const nil = PersistenceRegistryNil();
    PersistenceRegistryNode *parent = tree.head;        /* edi: the last node the walk visited (the head at first) */
    PersistenceRegistryNode *where = tree.head->parent; /* esi: the root */
    bool less = true;                                   /* al: id < the last visited node's id */
    while (where != nil) {
        parent = where;
        less = id < where->classId;
        where = less ? where->left : where->right;
    }

    RegistryEntry entry = {id, nullptr};
    PersistenceRegistryNode *node;
    if (tree.multi != 0) {                              /* cl = [0x6829E8]: the multimap form always inserts */
        node = InsertNode(tree, where, parent, entry);
    } else if (less && parent == tree.head->left) {     /* the walk ended at begin(): insert without a search */
        node = InsertNode(tree, where, parent, entry);
    } else {
        PersistenceRegistryNode *previous = parent;
        if (less) {
            /* _Tree::_Decrement (0x409620) is msvc6::TreeDecrementNode: the same branches and nil on this node layout */
            using RawNode = msvc6::TreeNode<msvc6::Opaque<4>>;
            RawNode *iterator = reinterpret_cast<RawNode *>(previous);
            msvc6::TreeDecrementNode(&iterator, reinterpret_cast<const RawNode *>(nil));
            previous = reinterpret_cast<PersistenceRegistryNode *>(iterator);
        }
        /* the entry exists when its predecessor's id is not less than the id; else a new node after the parent */
        node = previous->classId < id ? InsertNode(tree, where, parent, entry) : previous;
    }
    node->factory = reinterpret_cast<PersistenceFactory>(factory); /* mov [eax+0x10], factory */
}

}

void CC_CDECL S4R_PersistenceRegistry_RegisterClasses()
{
    game::persistence::RegisterClasses();
    S4R_NO_TAIL_JUMP();
}

/* 0x408770 (cdecl, three stack arguments; plain ret; the original's eax after it is not read: RegisterClasses ignores it) */
void CC_CDECL S4R_PersistenceRegistry_Register(uint32_t *idVariable, void *factory, uint32_t id)
{
    game::persistence::RegisterClass(idVariable, factory, id);
    S4R_NO_TAIL_JUMP();
}
