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

namespace {
struct ClassEntry {
    int     *idVariable; /* the class's id */
    uint32_t factory;    /* the address of its stream factory */
};

/* 78 entries, in the original's order */
const ClassEntry kClasses[] = {
    {&game::persistence::PersistentClassIds::building, 0x00409D40u}, {&game::persistence::PersistentClassIds::settler, 0x00409EC0u}, {&game::persistence::PersistentClassIds::pile, 0x00409E60u}, {&game::persistence::PersistentClassIds::landAnimal, 0x0040A0A0u},
    {&game::persistence::PersistentClassIds::plant, 0x00409F20u}, {&game::persistence::PersistentClassIds::stone, 0x00409F80u}, {&game::persistence::PersistentClassIds::tree, 0x00409FE0u}, {&game::persistence::PersistentClassIds::shadowHerb, 0x0040A040u},
    {&game::persistence::PersistentClassIds::decoObject, 0x00409E00u}, {&game::persistence::PersistentClassIds::anyWherePileRole, 0x0040A100u}, {&game::persistence::PersistentClassIds::buildingSitePileRole, 0x0040A160u}, {&game::persistence::PersistentClassIds::deliverPileRole, 0x0040A1C0u},
    {&game::persistence::PersistentClassIds::productionPileRole, 0x0040A220u}, {&game::persistence::PersistentClassIds::storagePileRole, 0x0040A280u}, {&game::persistence::PersistentClassIds::tradePileRole, 0x0040A2E0u}, {&game::persistence::PersistentClassIds::animalRanchRole, 0x0040A3A0u},
    {&game::persistence::PersistentClassIds::barrackRole, 0x0040A400u}, {&game::persistence::PersistentClassIds::bigTempleRole, 0x0040A460u}, {&game::persistence::PersistentClassIds::buildingSiteRole, 0x0040A4C0u}, {&game::persistence::PersistentClassIds::castleRole, 0x0040A580u},
    {&game::persistence::PersistentClassIds::darkTempleRole, 0x0040A5E0u}, {&game::persistence::PersistentClassIds::eyeCatcherRole, 0x0040A6A0u}, {&game::persistence::PersistentClassIds::farmBuildingRole, 0x0040A700u}, {&game::persistence::PersistentClassIds::gatherBuildingRole, 0x0040A760u},
    {&game::persistence::PersistentClassIds::lookoutTowerRole, 0x0040A7C0u}, {&game::persistence::PersistentClassIds::militaryBuildingRole, 0x0040A520u}, {&game::persistence::PersistentClassIds::mineRole, 0x0040A880u}, {&game::persistence::PersistentClassIds::productionBuildingRole, 0x0040A8E0u},
    {&game::persistence::PersistentClassIds::residenceBuildingRole, 0x0040A940u}, {&game::persistence::PersistentClassIds::simpleBuildingRole, 0x0040A9A0u}, {&game::persistence::PersistentClassIds::smallTempleRole, 0x0040AA00u}, {&game::persistence::PersistentClassIds::storageBuildingRole, 0x0040AA60u},
    {&game::persistence::PersistentClassIds::tradingBuildingRole, 0x0040AAC0u}, {&game::persistence::PersistentClassIds::workshopBuildingRole, 0x0040AB20u}, {&game::persistence::PersistentClassIds::workUpBuildingRole, 0x0040A340u}, {&game::persistence::PersistentClassIds::builderRole, 0x0040AB80u},
    {&game::persistence::PersistentClassIds::carrierRole, 0x0040ABE0u}, {&game::persistence::PersistentClassIds::darkGardenerRole, 0x0040AC40u}, {&game::persistence::PersistentClassIds::diggerRole, 0x0040ACA0u}, {&game::persistence::PersistentClassIds::hunterRole, 0x0040B300u},
    {&game::persistence::PersistentClassIds::donkeyRole, 0x0040AD00u}, {&game::persistence::PersistentClassIds::doorRole, 0x0040AD60u}, {&game::persistence::PersistentClassIds::fleeRole, 0x0040ADC0u}, {&game::persistence::PersistentClassIds::freeWorkerRole, 0x0040AE20u},
    {&game::persistence::PersistentClassIds::gardenerRole, 0x0040AE80u}, {&game::persistence::PersistentClassIds::geologistRole, 0x0040AEE0u}, {&game::persistence::PersistentClassIds::houseWorkerRole, 0x0040AF40u}, {&game::persistence::PersistentClassIds::mushroomFarmerRole, 0x0040AFA0u},
    {&game::persistence::PersistentClassIds::pioneerRole, 0x0040B000u}, {&game::persistence::PersistentClassIds::priestRole, 0x0040B060u}, {&game::persistence::PersistentClassIds::saboteurRole, 0x0040B120u}, {&game::persistence::PersistentClassIds::shamanRole, 0x0040B180u},
    {&game::persistence::PersistentClassIds::slaveRole, 0x0040B1E0u}, {&game::persistence::PersistentClassIds::soldierRole, 0x0040B0C0u}, {&game::persistence::PersistentClassIds::thiefRole, 0x0040B240u}, {&game::persistence::PersistentClassIds::towerSoldier, 0x0040B2A0u},
    {&game::persistence::PersistentClassIds::cart, 0x0040B3C0u}, {&game::persistence::PersistentClassIds::romanCatapult, 0x0040B420u}, {&game::persistence::PersistentClassIds::mayaCatapult, 0x0040B480u}, {&game::persistence::PersistentClassIds::vikingCatapult, 0x0040B4E0u},
    {&game::persistence::PersistentClassIds::trojanCatapult, 0x0040B540u}, {&game::persistence::PersistentClassIds::ferryShip, 0x0040B5A0u}, {&game::persistence::PersistentClassIds::transportShip, 0x0040B600u}, {&game::persistence::PersistentClassIds::warShip, 0x0040B660u},
    {&game::persistence::PersistentClassIds::entityTask, 0x00409DA0u}, {&game::persistence::PersistentClassIds::entityEvent, 0x00409CE0u}, {&game::persistence::PersistentClassIds::ecoSector, 0x0040B960u}, {&game::persistence::PersistentClassIds::goodTransportPriority, 0x0040B900u},
    {&game::persistence::PersistentClassIds::buildingSupplyPriority, 0x0040B8A0u}, {&game::persistence::PersistentClassIds::darkMushroomFarmRole, 0x0040A640u}, {&game::persistence::PersistentClassIds::romanWarShip, 0x0040B6C0u}, {&game::persistence::PersistentClassIds::mayaWarShip, 0x0040B720u},
    {&game::persistence::PersistentClassIds::vikingWarShip, 0x0040B780u}, {&game::persistence::PersistentClassIds::trojanWarShip, 0x0040B7E0u}, {&game::persistence::PersistentClassIds::squadLeaderRole, 0x0040B360u}, {&game::persistence::PersistentClassIds::manakopter, 0x0040B840u},
    {&game::persistence::PersistentClassIds::manakopterHallRole, 0x0040A820u}, {&game::persistence::PersistentClassIds::hJBRole, 0x0040B9C0u},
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
