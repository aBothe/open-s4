/* game/persistence/LoadFactories.cpp - see LoadFactories.hpp. Generated from the binary: every function has the same
   code (allocate, construct unless null, return the block; the block is released when the constructor throws), and only
   the pool, the size and the constructor differ. The block is returned, not the constructor's result (the same value
   in the original; some rebuilt load members return nothing). They are free functions: each is a registry entry, not a
   call on an object. */
#include "game/persistence/LoadFactories.hpp"
#include "UnwindGuard.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ecosector/CGoodTransportPriority.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CRomanCatapult.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/CTrojanCatapult.hpp"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/settlers/CDoorRole.hpp"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/objects/CMayaWarShip.hpp"
#include "game/objects/CPlant.hpp"
#include "game/objects/CRomanWarShip.hpp"
#include "game/objects/CShadowHerb.hpp"
#include "game/objects/CStone.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CTree.hpp"
#include "game/objects/CTrojanWarShip.hpp"
#include "game/objects/CVikingWarShip.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/roles/buildings/CLookoutTowerRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/roles/settlers/CBuilderRole.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/settlers/CDiggerRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/roles/settlers/CFreeWorkerRole.hpp"
#include "game/roles/settlers/CHouseWorkerRole.hpp"
#include "game/roles/settlers/CHunterRole.hpp"
#include "game/roles/settlers/CMushroomFarmerRole.hpp"
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "util/BlockPool.hpp"

namespace {

using BlockAllocator      = void *(CC_CDECL *)(int);
using BlockRelease        = void (CC_CDECL *)(void *);


void *CC_CDECL NewBlock(int size)
{
    return msvc6::OperatorNew(static_cast<uint32_t>(size));
}

void CC_CDECL DeleteBlock(void *block)
{
    msvc6::OperatorDelete(block);
}

template <class T, class S, class R>
void *LoadNew(BlockAllocator allocate, BlockRelease release, int size, R (CC_THISCALL *construct)(T *, S *), void *stream)
{
    void *const block = allocate(size);
    msvc6::UnwindGuard onThrow([&] { release(block); });
    if (block != nullptr)
        construct(static_cast<T *>(block), static_cast<S *>(stream));
    onThrow.Dismiss();
    return block;
}

}

/* 0x409CE0: CEntityEvent, 0x18 bytes */
void *CC_CDECL S4R_Load_CEntityEvent(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x18, S4R_CEntityEvent_Read, stream);
}

/* 0x409D40: CBuilding, 0x68 bytes */
void *CC_CDECL S4R_Load_CBuilding(void *stream)
{
    return LoadNew(S4R_CBuildingLists_AllocBlock, S4R_CBuildingLists_FreeBlock, 0x68, S4R_CBuilding_ConstructForLoad, stream);
}

/* 0x409DA0: CEntityTask, 0x18 bytes */
void *CC_CDECL S4R_Load_CEntityTask(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x18, S4R_CEntityTask_Read, stream);
}

/* 0x409E00: CDecoObject, 0x50 bytes */
void *CC_CDECL S4R_Load_CDecoObject(void *stream)
{
    return LoadNew(S4R_CDecoObjects_AllocBlock, S4R_CDecoObjects_FreeBlock, 0x50, S4R_CDecoObject_Load, stream);
}

/* 0x409E60: CPile, 0x80 bytes */
void *CC_CDECL S4R_Load_CPile(void *stream)
{
    return LoadNew(S4R_CPile_AllocBlock, S4R_CPile_FreeBlock, 0x80, S4R_CPile_ConstructForLoad, stream);
}

/* 0x409EC0: CSettler, 0x68 bytes */
void *CC_CDECL S4R_Load_CSettler(void *stream)
{
    return LoadNew(S4R_CSettler_AllocBlock, S4R_CSettler_FreeBlock, 0x68, S4R_CSettler_ConstructFromStream, stream);
}

/* 0x409F20: CPlant, 0x50 bytes */
void *CC_CDECL S4R_Load_CPlant(void *stream)
{
    return LoadNew(S4R_CDecoObjects_AllocBlock, S4R_CDecoObjects_FreeBlock, 0x50, S4R_CPlant_ConstructForLoad, stream);
}

/* 0x409F80: CStone, 0x48 bytes */
void *CC_CDECL S4R_Load_CStone(void *stream)
{
    return LoadNew(S4R_CDecoObjects_AllocBlock, S4R_CDecoObjects_FreeBlock, 0x48, S4R_CStone_ConstructForLoad, stream);
}

/* 0x409FE0: CTree, 0x50 bytes */
void *CC_CDECL S4R_Load_CTree(void *stream)
{
    return LoadNew(S4R_CDecoObjects_AllocBlock, S4R_CDecoObjects_FreeBlock, 0x50, S4R_CTree_ConstructForLoad, stream);
}

/* 0x40A040: CShadowHerb, 0x50 bytes */
void *CC_CDECL S4R_Load_CShadowHerb(void *stream)
{
    return LoadNew(S4R_CDecoObjects_AllocBlock, S4R_CDecoObjects_FreeBlock, 0x50, S4R_CShadowHerb_ConstructForLoad, stream);
}

/* 0x40A0A0: CLandAnimal, 0xAC bytes */
void *CC_CDECL S4R_Load_CLandAnimal(void *stream)
{
    return LoadNew(S4R_AllocAnimalBlock, S4R_FreeAnimalBlock, 0xAC, S4R_CLandAnimal_ConstructForLoad, stream);
}

/* 0x40A100: CAnyWherePileRole, 8 bytes (the eight-byte pile roles: the object is the vptr and the word at +4) */
void *CC_CDECL S4R_Load_CAnyWherePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, S4R_CAnyWherePileRole_ConstructForLoad, stream);
}

/* 0x40A160: CBuildingSitePileRole, 8 bytes */
void *CC_CDECL S4R_Load_CBuildingSitePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, S4R_CBuildingSitePileRole_ConstructForLoad, stream);
}

/* 0x40A1C0: CDeliverPileRole, 8 bytes */
void *CC_CDECL S4R_Load_CDeliverPileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, S4R_CDeliverPileRole_ConstructForLoad, stream);
}

/* 0x40A220: CProductionPileRole, 8 bytes */
void *CC_CDECL S4R_Load_CProductionPileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, S4R_CProductionPileRole_ConstructForLoad, stream);
}

/* 0x40A280: CStoragePileRole, 8 bytes */
void *CC_CDECL S4R_Load_CStoragePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, S4R_CStoragePileRole_ConstructForLoad, stream);
}

/* 0x40A2E0: CTradePileRole, 0x14 bytes */
void *CC_CDECL S4R_Load_CTradePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x14, S4R_CTradePileRole_ConstructForLoad, stream);
}

/* 0x40A340: CWorkUpBuildingRole, 0x190 bytes */
void *CC_CDECL S4R_Load_CWorkUpBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x190, S4R_CWorkUpBuildingRole_ConstructForLoad, stream);
}

/* 0x40A3A0: CAnimalRanchRole, 0x194 bytes */
void *CC_CDECL S4R_Load_CAnimalRanchRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x194, S4R_CAnimalRanchRole_ConstructForLoad, stream);
}

/* 0x40A400: CBarrackRole, 0x190 bytes */
void *CC_CDECL S4R_Load_CBarrackRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x190, S4R_CBarrackRole_ConstructForLoad, stream);
}

/* 0x40A460: CBigTempleRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CBigTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CBigTempleRole_ConstructForLoad, stream);
}

/* 0x40A4C0: CBuildingSiteRole, 0x1C8 bytes */
void *CC_CDECL S4R_Load_CBuildingSiteRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1C8, S4R_CBuildingSiteRole_ConstructFromStream, stream);
}

/* 0x40A520: CMilitaryBuildingRole, 0x1B8 bytes */
void *CC_CDECL S4R_Load_CMilitaryBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B8, S4R_CMilitaryBuildingRole_ConstructForLoad, stream);
}

/* 0x40A580: CCastleRole, 0x1C0 bytes */
void *CC_CDECL S4R_Load_CCastleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1C0, S4R_CCastleRole_ConstructFromStream, stream);
}

/* 0x40A5E0: CDarkTempleRole, 0x1B4 bytes */
void *CC_CDECL S4R_Load_CDarkTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B4, S4R_CDarkTempleRole_ConstructForLoad, stream);
}

/* 0x40A640: CDarkMushroomFarmRole, 0x19C bytes */
void *CC_CDECL S4R_Load_CDarkMushroomFarmRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x19C, S4R_CDarkMushroomFarmRole_ConstructForLoad, stream);
}

/* 0x40A6A0: CEyeCatcherRole, 0x17C bytes */
void *CC_CDECL S4R_Load_CEyeCatcherRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x17C, S4R_CEyeCatcherRole_ConstructForLoad, stream);
}

/* 0x40A700: CFarmBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CFarmBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CFarmBuildingRole_ConstructForLoad, stream);
}

/* 0x40A760: CGatherBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CGatherBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CGatherBuildingRole_ConstructForLoad, stream);
}

/* 0x40A7C0: CLookoutTowerRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CLookoutTowerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CLookoutTowerRole_ConstructForLoad, stream);
}

/* 0x40A820: CManakopterHallRole, 0x198 bytes */
void *CC_CDECL S4R_Load_CManakopterHallRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x198, S4R_CManakopterHallRole_ConstructForLoad, stream);
}

/* 0x40A880: CMineRole, 0x1BC bytes */
void *CC_CDECL S4R_Load_CMineRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1BC, S4R_CMineRole_ConstructForLoad, stream);
}

/* 0x40A8E0: CProductionBuildingRole, 0x1B0 bytes */
void *CC_CDECL S4R_Load_CProductionBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B0, S4R_CProductionBuildingRole_ConstructForLoad, stream);
}

/* 0x40A940: CResidenceBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CResidenceBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CResidenceBuildingRole_ConstructForLoad, stream);
}

/* 0x40A9A0: CSimpleBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CSimpleBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, S4R_CSimpleBuildingRole_ConstructForLoad, stream);
}

/* 0x40AA00: CSmallTempleRole, 0x184 bytes */
void *CC_CDECL S4R_Load_CSmallTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x184, S4R_CSmallTempleRole_ConstructForLoad, stream);
}

/* 0x40AA60: CStorageBuildingRole, 0x1BC bytes */
void *CC_CDECL S4R_Load_CStorageBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1BC, S4R_CStorageBuildingRole_ConstructForLoad, stream);
}

/* 0x40AAC0: CTradingBuildingRole, 0x2B4 bytes */
void *CC_CDECL S4R_Load_CTradingBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x2B4, S4R_CTradingBuildingRole_ConstructForLoad, stream);
}

/* 0x40AB20: CWorkshopBuildingRole, 0x19C bytes */
void *CC_CDECL S4R_Load_CWorkshopBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x19C, S4R_CWorkshopBuildingRole_ConstructForLoad, stream);
}

/* 0x40AB80: CBuilderRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CBuilderRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, S4R_CBuilderRole_ConstructForLoad, stream);
}

/* 0x40ABE0: CCarrierRole, 0x38 bytes */
void *CC_CDECL S4R_Load_CCarrierRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x38, S4R_CCarrierRole_ConstructForLoad, stream);
}

/* 0x40AC40: CDarkGardenerRole, 0x50 bytes */
void *CC_CDECL S4R_Load_CDarkGardenerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x50, S4R_CDarkGardenerRole_ConstructForLoad, stream);
}

/* 0x40ACA0: CDiggerRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CDiggerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, S4R_CDiggerRole_ConstructForLoad, stream);
}

/* 0x40AD00: CDonkeyRole, 0x7C bytes */
void *CC_CDECL S4R_Load_CDonkeyRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x7C, S4R_CDonkeyRole_ConstructForLoad, stream);
}

/* 0x40AD60: CDoorRole (the original allocates 0x2C bytes; the class has the base's 0x30) */
void *CC_CDECL S4R_Load_CDoorRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, sizeof(game::roles::settlers::CDoorRole), S4R_CDoorRole_Load, stream);
}

/* 0x40ADC0: CFleeRole (the original allocates 0x2C bytes; the class has the base's 0x30) */
void *CC_CDECL S4R_Load_CFleeRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, sizeof(game::roles::settlers::CFleeRole), S4R_CFleeRole_ConstructForLoad, stream);
}

/* 0x40AE20: CFreeWorkerRole, 0x38 bytes */
void *CC_CDECL S4R_Load_CFreeWorkerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x38, S4R_CFreeWorkerRole_ConstructForLoad, stream);
}

/* 0x40AE80: CGardenerRole, 0x54 bytes */
void *CC_CDECL S4R_Load_CGardenerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x54, S4R_CGardenerRole_Load, stream);
}

/* 0x40AEE0: CGeologistRole, 0x54 bytes */
void *CC_CDECL S4R_Load_CGeologistRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x54, S4R_CGeologistRole_Load, stream);
}

/* 0x40AF40: CHouseWorkerRole, 0x34 bytes */
void *CC_CDECL S4R_Load_CHouseWorkerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x34, S4R_CHouseWorkerRole_ConstructForLoad, stream);
}

/* 0x40AFA0: CMushroomFarmerRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CMushroomFarmerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, S4R_CMushroomFarmerRole_ConstructForLoad, stream);
}

/* 0x40B000: CPioneerRole, 0x4C bytes */
void *CC_CDECL S4R_Load_CPioneerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x4C, S4R_CPioneerRole_Load, stream);
}

/* 0x40B060: CPriestRole, 0x40 bytes */
void *CC_CDECL S4R_Load_CPriestRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x40, S4R_CPriestRole_Load, stream);
}

/* 0x40B0C0: CSoldierRole, 0x64 bytes */
void *CC_CDECL S4R_Load_CSoldierRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x64, S4R_CSoldierRole_Load, stream);
}

/* 0x40B120: CSaboteurRole, 0x68 bytes */
void *CC_CDECL S4R_Load_CSaboteurRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x68, S4R_CSaboteurRole_Load, stream);
}

/* 0x40B180: CShamanRole, 0x74 bytes */
void *CC_CDECL S4R_Load_CShamanRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x74, S4R_CShamanRole_Load, stream);
}

/* 0x40B1E0: CSlaveRole, 0x38 bytes */
void *CC_CDECL S4R_Load_CSlaveRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x38, S4R_CSlaveRole_Load, stream);
}

/* 0x40B240: CThiefRole, 0x44 bytes */
void *CC_CDECL S4R_Load_CThiefRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x44, S4R_CThiefRole_Load, stream);
}

/* 0x40B2A0: CTowerSoldier, 0x34 bytes */
void *CC_CDECL S4R_Load_CTowerSoldier(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x34, S4R_CTowerSoldier_Load, stream);
}

/* 0x40B300: CHunterRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CHunterRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, S4R_CHunterRole_ConstructForLoad, stream);
}

/* 0x40B360: CSquadLeaderRole, 0x74 bytes */
void *CC_CDECL S4R_Load_CSquadLeaderRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x74, S4R_CSquadLeaderRole_Load, stream);
}

/* 0x40B3C0: CCart, 0x140 bytes */
void *CC_CDECL S4R_Load_CCart(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_BlockPool_FreeShipPool_4609F0, 0x140, S4R_CCart_ConstructForLoad, stream);
}

/* 0x40B420: CRomanCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CRomanCatapult(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CRomanCatapult_FreeBlock_4646F0, 0xD4, S4R_CRomanCatapult_ConstructForLoad, stream);
}

/* 0x40B480: CMayaCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CMayaCatapult(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CMayaCatapult_FreeBlock_464B80, 0xD4, S4R_CMayaCatapult_ConstructForLoad, stream);
}

/* 0x40B4E0: CVikingCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CVikingCatapult(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CVikingCatapult_FreeBlock_464900, 0xD4, S4R_CVikingCatapult_ConstructForLoad, stream);
}

/* 0x40B540: CTrojanCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CTrojanCatapult(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CTrojanCatapult_FreeBlock_464D80, 0xD4, S4R_CTrojanCatapult_ConstructForLoad, stream);
}

/* 0x40B5A0: CFerryShip, 0xD4 bytes */
void *CC_CDECL S4R_Load_CFerryShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_BlockPool_FreeShipPool_4653A0, 0xD4, S4R_CFerryShip_ConstructForLoad, stream);
}

/* 0x40B600: CTransportShip, 0x128 bytes */
void *CC_CDECL S4R_Load_CTransportShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_BlockPool_FreeShipPool_468510, 0x128, S4R_CTransportShip_ConstructForLoad, stream);
}

/* 0x40B660: CWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CWarShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CWarShip_FreeBlock_46D170, 0xC4, S4R_CWarShip_ConstructForLoad, stream);
}

/* 0x40B6C0: CRomanWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CRomanWarShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CWarShip_FreeBlock_46D170, 0xC4, S4R_CRomanWarShip_ConstructForLoad, stream);
}

/* 0x40B720: CMayaWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CMayaWarShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CWarShip_FreeBlock_46D170, 0xC4, S4R_CMayaWarShip_ConstructForLoad, stream);
}

/* 0x40B780: CVikingWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CVikingWarShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CWarShip_FreeBlock_46D170, 0xC4, S4R_CVikingWarShip_ConstructForLoad, stream);
}

/* 0x40B7E0: CTrojanWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CTrojanWarShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_CWarShip_FreeBlock_46D170, 0xC4, S4R_CTrojanWarShip_ConstructForLoad, stream);
}

/* 0x40B840: CManakopter, 0x94 bytes */
void *CC_CDECL S4R_Load_CManakopter(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x94, S4R_CManakopter_ConstructForLoad, stream);
}

/* 0x40B8A0: CBuildingSupplyPriority, 0x14 bytes */
void *CC_CDECL S4R_Load_CBuildingSupplyPriority(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x14, S4R_CBuildingSupplyPriority_ConstructForLoad, stream);
}

/* 0x40B900: CGoodTransportPriority, 0x64 bytes */
void *CC_CDECL S4R_Load_CGoodTransportPriority(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x64, S4R_CGoodTransportPriority_Read, stream);
}

/* 0x40B960: CEcoSector, 0x3C8 bytes */
void *CC_CDECL S4R_Load_CEcoSector(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x3C8, S4R_CEcoSector_ConstructForLoad, stream);
}

/* 0x40B9C0: CHJBRole, 0x80 bytes */
void *CC_CDECL S4R_Load_CHJBRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x80, S4R_CHJBRole_ConstructForLoad, stream);
}
