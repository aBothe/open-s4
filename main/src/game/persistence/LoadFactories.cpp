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
#include "game/objects/CDecoObject.hpp"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CRomanCatapult.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/CTrojanCatapult.hpp"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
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
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "util/BlockPool.hpp"

namespace {

using BlockAllocator      = void *(CC_CDECL *)(int);
using BlockRelease        = void (CC_CDECL *)(void *);
using OriginalConstructor = void (CC_THISCALL *)(void *, void *);

const auto kAllocBlock_411D70 = reinterpret_cast<BlockAllocator>(0x00411D70); /* still original: the allocation pool of CPlant */
const auto kAllocBlock_412360 = reinterpret_cast<BlockAllocator>(0x00412360); /* still original: the allocation pool of CShadowHerb */
const auto kAllocBlock_4128F0 = reinterpret_cast<BlockAllocator>(0x004128F0); /* still original: the allocation pool of CStone */
const auto kAllocBlock_412E70 = reinterpret_cast<BlockAllocator>(0x00412E70); /* still original: the allocation pool of CTree */
const auto kAllocBlock_460980 = reinterpret_cast<BlockAllocator>(0x00460980); /* still original: the allocation pool of CCart */
const auto kAllocBlock_464680 = reinterpret_cast<BlockAllocator>(0x00464680); /* still original: the allocation pool of CRomanCatapult */
const auto kAllocBlock_464890 = reinterpret_cast<BlockAllocator>(0x00464890); /* still original: the allocation pool of CVikingCatapult */
const auto kAllocBlock_464B10 = reinterpret_cast<BlockAllocator>(0x00464B10); /* still original: the allocation pool of CMayaCatapult */
const auto kAllocBlock_464D10 = reinterpret_cast<BlockAllocator>(0x00464D10); /* still original: the allocation pool of CTrojanCatapult */
const auto kAllocBlock_46D100 = reinterpret_cast<BlockAllocator>(0x0046D100); /* still original: the allocation pool of CTrojanWarShip */
const auto kConstructCAnimalRanchRole = reinterpret_cast<OriginalConstructor>(0x0041CE30); /* still original: CAnimalRanchRole from a stream */
const auto kConstructCBarrackRole = reinterpret_cast<OriginalConstructor>(0x0041D740); /* still original: CBarrackRole from a stream */
const auto kConstructCBigTempleRole = reinterpret_cast<OriginalConstructor>(0x0041E680); /* still original: CBigTempleRole from a stream */
const auto kConstructCBuilderRole = reinterpret_cast<OriginalConstructor>(0x00444B90); /* still original: CBuilderRole from a stream */
const auto kConstructCBuildingSupplyPriority = reinterpret_cast<OriginalConstructor>(0x004882D0); /* still original: CBuildingSupplyPriority from a stream */
const auto kConstructCCarrierRole = reinterpret_cast<OriginalConstructor>(0x00445190); /* still original: CCarrierRole from a stream */
const auto kConstructCCart = reinterpret_cast<OriginalConstructor>(0x0045FD40); /* still original: CCart from a stream */
const auto kConstructCCastleRole = reinterpret_cast<OriginalConstructor>(0x0042D990); /* still original: CCastleRole from a stream */
const auto kConstructCDarkGardenerRole = reinterpret_cast<OriginalConstructor>(0x004468C0); /* still original: CDarkGardenerRole from a stream */
const auto kConstructCDarkMushroomFarmRole = reinterpret_cast<OriginalConstructor>(0x0042DB10); /* still original: CDarkMushroomFarmRole from a stream */
const auto kConstructCDarkTempleRole = reinterpret_cast<OriginalConstructor>(0x0042E9A0); /* still original: CDarkTempleRole from a stream */
const auto kConstructCDiggerRole = reinterpret_cast<OriginalConstructor>(0x00447630); /* still original: CDiggerRole from a stream */
const auto kConstructCDonkeyRole = reinterpret_cast<OriginalConstructor>(0x00448110); /* still original: CDonkeyRole from a stream */
const auto kConstructCEcoSector = reinterpret_cast<OriginalConstructor>(0x00498070); /* still original: CEcoSector from a stream */
const auto kConstructCEyeCatcherRole = reinterpret_cast<OriginalConstructor>(0x0042F970); /* still original: CEyeCatcherRole from a stream */
const auto kConstructCFarmBuildingRole = reinterpret_cast<OriginalConstructor>(0x0042FCE0); /* still original: CFarmBuildingRole from a stream */
const auto kConstructCFerryShip = reinterpret_cast<OriginalConstructor>(0x00464F50); /* still original: CFerryShip from a stream */
const auto kConstructCFleeRole = reinterpret_cast<OriginalConstructor>(0x00449CA0); /* still original: CFleeRole from a stream */
const auto kConstructCFreeWorkerRole = reinterpret_cast<OriginalConstructor>(0x0044A240); /* still original: CFreeWorkerRole from a stream */
const auto kConstructCGatherBuildingRole = reinterpret_cast<OriginalConstructor>(0x00430540); /* still original: CGatherBuildingRole from a stream */
const auto kConstructCHJBRole = reinterpret_cast<OriginalConstructor>(0x0044E550); /* still original: CHJBRole from a stream */
const auto kConstructCHouseWorkerRole = reinterpret_cast<OriginalConstructor>(0x0044ED80); /* still original: CHouseWorkerRole from a stream */
const auto kConstructCHunterRole = reinterpret_cast<OriginalConstructor>(0x0044F940); /* still original: CHunterRole from a stream */
const auto kConstructCLandAnimal = reinterpret_cast<OriginalConstructor>(0x00418060); /* still original: CLandAnimal from a stream */
const auto kConstructCLookoutTowerRole = reinterpret_cast<OriginalConstructor>(0x00430CA0); /* still original: CLookoutTowerRole from a stream */
const auto kConstructCManakopter = reinterpret_cast<OriginalConstructor>(0x0046F940); /* still original: CManakopter from a stream */
const auto kConstructCManakopterHallRole = reinterpret_cast<OriginalConstructor>(0x00431530); /* still original: CManakopterHallRole from a stream */
const auto kConstructCMayaCatapult = reinterpret_cast<OriginalConstructor>(0x00464A50); /* still original: CMayaCatapult from a stream */
const auto kConstructCMayaWarShip = reinterpret_cast<OriginalConstructor>(0x0046DBC0); /* still original: CMayaWarShip from a stream */
const auto kConstructCMilitaryBuildingRole = reinterpret_cast<OriginalConstructor>(0x00431D70); /* still original: CMilitaryBuildingRole from a stream */
const auto kConstructCMineRole = reinterpret_cast<OriginalConstructor>(0x00434BB0); /* still original: CMineRole from a stream */
const auto kConstructCMushroomFarmerRole = reinterpret_cast<OriginalConstructor>(0x004505C0); /* still original: CMushroomFarmerRole from a stream */
const auto kConstructCPlant = reinterpret_cast<OriginalConstructor>(0x00411BD0); /* still original: CPlant from a stream */
const auto kConstructCProductionBuildingRole = reinterpret_cast<OriginalConstructor>(0x00435F90); /* still original: CProductionBuildingRole from a stream */
const auto kConstructCResidenceBuildingRole = reinterpret_cast<OriginalConstructor>(0x00437450); /* still original: CResidenceBuildingRole from a stream */
const auto kConstructCRomanCatapult = reinterpret_cast<OriginalConstructor>(0x004645C0); /* still original: CRomanCatapult from a stream */
const auto kConstructCRomanWarShip = reinterpret_cast<OriginalConstructor>(0x0046D890); /* still original: CRomanWarShip from a stream */
const auto kConstructCSettler = reinterpret_cast<OriginalConstructor>(0x004536F0); /* still original: CSettler from a stream */
const auto kConstructCShadowHerb = reinterpret_cast<OriginalConstructor>(0x004121F0); /* still original: CShadowHerb from a stream */
const auto kConstructCSimpleBuildingRole = reinterpret_cast<OriginalConstructor>(0x00438900); /* still original: CSimpleBuildingRole from a stream */
const auto kConstructCSmallTempleRole = reinterpret_cast<OriginalConstructor>(0x00439430); /* still original: CSmallTempleRole from a stream */
const auto kConstructCStone = reinterpret_cast<OriginalConstructor>(0x00412840); /* still original: CStone from a stream */
const auto kConstructCStorageBuildingRole = reinterpret_cast<OriginalConstructor>(0x00439E90); /* still original: CStorageBuildingRole from a stream */
const auto kConstructCAnyWherePileRole = reinterpret_cast<OriginalConstructor>(0x00419320); /* still original: CAnyWherePileRole from a stream */
const auto kConstructCBuildingSitePileRole = reinterpret_cast<OriginalConstructor>(0x00419650); /* still original: CBuildingSitePileRole from a stream */
const auto kConstructCDeliverPileRole = reinterpret_cast<OriginalConstructor>(0x00419850); /* still original: CDeliverPileRole from a stream */
const auto kConstructCProductionPileRole = reinterpret_cast<OriginalConstructor>(0x0041C0F0); /* still original: CProductionPileRole from a stream */
const auto kConstructCStoragePileRole = reinterpret_cast<OriginalConstructor>(0x0041C320); /* still original: CStoragePileRole from a stream */
const auto kConstructCTradePileRole = reinterpret_cast<OriginalConstructor>(0x0041C4E0); /* still original: CTradePileRole from a stream */
const auto kConstructCTradingBuildingRole = reinterpret_cast<OriginalConstructor>(0x0043B4A0); /* still original: CTradingBuildingRole from a stream */
const auto kConstructCTransportShip = reinterpret_cast<OriginalConstructor>(0x00467F10); /* still original: CTransportShip from a stream */
const auto kConstructCTree = reinterpret_cast<OriginalConstructor>(0x00412D00); /* still original: CTree from a stream */
const auto kConstructCTrojanCatapult = reinterpret_cast<OriginalConstructor>(0x00464C50); /* still original: CTrojanCatapult from a stream */
const auto kConstructCTrojanWarShip = reinterpret_cast<OriginalConstructor>(0x0046DD10); /* still original: CTrojanWarShip from a stream */
const auto kConstructCVikingCatapult = reinterpret_cast<OriginalConstructor>(0x004647D0); /* still original: CVikingCatapult from a stream */
const auto kConstructCVikingWarShip = reinterpret_cast<OriginalConstructor>(0x0046D9F0); /* still original: CVikingWarShip from a stream */
const auto kConstructCWarShip = reinterpret_cast<OriginalConstructor>(0x0046CF80); /* still original: CWarShip from a stream */
const auto kConstructCWorkUpBuildingRole = reinterpret_cast<OriginalConstructor>(0x00443DF0); /* still original: CWorkUpBuildingRole from a stream */
const auto kConstructCWorkshopBuildingRole = reinterpret_cast<OriginalConstructor>(0x004429E0); /* still original: CWorkshopBuildingRole from a stream */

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
    return LoadNew(S4R_CSettler_AllocBlock, S4R_CSettler_FreeBlock, 0x68, kConstructCSettler, stream);
}

/* 0x409F20: CPlant, 0x50 bytes */
void *CC_CDECL S4R_Load_CPlant(void *stream)
{
    return LoadNew(kAllocBlock_411D70, S4R_CDecoObjects_FreeBlock, 0x50, kConstructCPlant, stream);
}

/* 0x409F80: CStone, 0x48 bytes */
void *CC_CDECL S4R_Load_CStone(void *stream)
{
    return LoadNew(kAllocBlock_4128F0, S4R_CDecoObjects_FreeBlock, 0x48, kConstructCStone, stream);
}

/* 0x409FE0: CTree, 0x50 bytes */
void *CC_CDECL S4R_Load_CTree(void *stream)
{
    return LoadNew(kAllocBlock_412E70, S4R_CDecoObjects_FreeBlock, 0x50, kConstructCTree, stream);
}

/* 0x40A040: CShadowHerb, 0x50 bytes */
void *CC_CDECL S4R_Load_CShadowHerb(void *stream)
{
    return LoadNew(kAllocBlock_412360, S4R_CDecoObjects_FreeBlock, 0x50, kConstructCShadowHerb, stream);
}

/* 0x40A0A0: CLandAnimal, 0xAC bytes */
void *CC_CDECL S4R_Load_CLandAnimal(void *stream)
{
    return LoadNew(S4R_AllocAnimalBlock, S4R_FreeAnimalBlock, 0xAC, kConstructCLandAnimal, stream);
}

/* 0x40A100: CAnyWherePileRole, 8 bytes (the eight-byte pile roles: the object is the vptr and the word at +4) */
void *CC_CDECL S4R_Load_CAnyWherePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, kConstructCAnyWherePileRole, stream);
}

/* 0x40A160: CBuildingSitePileRole, 8 bytes */
void *CC_CDECL S4R_Load_CBuildingSitePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, kConstructCBuildingSitePileRole, stream);
}

/* 0x40A1C0: CDeliverPileRole, 8 bytes */
void *CC_CDECL S4R_Load_CDeliverPileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, kConstructCDeliverPileRole, stream);
}

/* 0x40A220: CProductionPileRole, 8 bytes */
void *CC_CDECL S4R_Load_CProductionPileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, kConstructCProductionPileRole, stream);
}

/* 0x40A280: CStoragePileRole, 8 bytes */
void *CC_CDECL S4R_Load_CStoragePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 8, kConstructCStoragePileRole, stream);
}

/* 0x40A2E0: CTradePileRole, 0x14 bytes */
void *CC_CDECL S4R_Load_CTradePileRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x14, kConstructCTradePileRole, stream);
}

/* 0x40A340: CWorkUpBuildingRole, 0x190 bytes */
void *CC_CDECL S4R_Load_CWorkUpBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x190, kConstructCWorkUpBuildingRole, stream);
}

/* 0x40A3A0: CAnimalRanchRole, 0x194 bytes */
void *CC_CDECL S4R_Load_CAnimalRanchRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x194, kConstructCAnimalRanchRole, stream);
}

/* 0x40A400: CBarrackRole, 0x190 bytes */
void *CC_CDECL S4R_Load_CBarrackRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x190, kConstructCBarrackRole, stream);
}

/* 0x40A460: CBigTempleRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CBigTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCBigTempleRole, stream);
}

/* 0x40A4C0: CBuildingSiteRole, 0x1C8 bytes */
void *CC_CDECL S4R_Load_CBuildingSiteRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1C8, S4R_CBuildingSiteRole_ConstructFromStream, stream);
}

/* 0x40A520: CMilitaryBuildingRole, 0x1B8 bytes */
void *CC_CDECL S4R_Load_CMilitaryBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B8, kConstructCMilitaryBuildingRole, stream);
}

/* 0x40A580: CCastleRole, 0x1C0 bytes */
void *CC_CDECL S4R_Load_CCastleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1C0, kConstructCCastleRole, stream);
}

/* 0x40A5E0: CDarkTempleRole, 0x1B4 bytes */
void *CC_CDECL S4R_Load_CDarkTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B4, kConstructCDarkTempleRole, stream);
}

/* 0x40A640: CDarkMushroomFarmRole, 0x19C bytes */
void *CC_CDECL S4R_Load_CDarkMushroomFarmRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x19C, kConstructCDarkMushroomFarmRole, stream);
}

/* 0x40A6A0: CEyeCatcherRole, 0x17C bytes */
void *CC_CDECL S4R_Load_CEyeCatcherRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x17C, kConstructCEyeCatcherRole, stream);
}

/* 0x40A700: CFarmBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CFarmBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCFarmBuildingRole, stream);
}

/* 0x40A760: CGatherBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CGatherBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCGatherBuildingRole, stream);
}

/* 0x40A7C0: CLookoutTowerRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CLookoutTowerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCLookoutTowerRole, stream);
}

/* 0x40A820: CManakopterHallRole, 0x198 bytes */
void *CC_CDECL S4R_Load_CManakopterHallRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x198, kConstructCManakopterHallRole, stream);
}

/* 0x40A880: CMineRole, 0x1BC bytes */
void *CC_CDECL S4R_Load_CMineRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1BC, kConstructCMineRole, stream);
}

/* 0x40A8E0: CProductionBuildingRole, 0x1B0 bytes */
void *CC_CDECL S4R_Load_CProductionBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1B0, kConstructCProductionBuildingRole, stream);
}

/* 0x40A940: CResidenceBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CResidenceBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCResidenceBuildingRole, stream);
}

/* 0x40A9A0: CSimpleBuildingRole, 0x180 bytes */
void *CC_CDECL S4R_Load_CSimpleBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x180, kConstructCSimpleBuildingRole, stream);
}

/* 0x40AA00: CSmallTempleRole, 0x184 bytes */
void *CC_CDECL S4R_Load_CSmallTempleRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x184, kConstructCSmallTempleRole, stream);
}

/* 0x40AA60: CStorageBuildingRole, 0x1BC bytes */
void *CC_CDECL S4R_Load_CStorageBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x1BC, kConstructCStorageBuildingRole, stream);
}

/* 0x40AAC0: CTradingBuildingRole, 0x2B4 bytes */
void *CC_CDECL S4R_Load_CTradingBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x2B4, kConstructCTradingBuildingRole, stream);
}

/* 0x40AB20: CWorkshopBuildingRole, 0x19C bytes */
void *CC_CDECL S4R_Load_CWorkshopBuildingRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x19C, kConstructCWorkshopBuildingRole, stream);
}

/* 0x40AB80: CBuilderRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CBuilderRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, kConstructCBuilderRole, stream);
}

/* 0x40ABE0: CCarrierRole, 0x38 bytes */
void *CC_CDECL S4R_Load_CCarrierRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x38, kConstructCCarrierRole, stream);
}

/* 0x40AC40: CDarkGardenerRole, 0x50 bytes */
void *CC_CDECL S4R_Load_CDarkGardenerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x50, kConstructCDarkGardenerRole, stream);
}

/* 0x40ACA0: CDiggerRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CDiggerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, kConstructCDiggerRole, stream);
}

/* 0x40AD00: CDonkeyRole, 0x7C bytes */
void *CC_CDECL S4R_Load_CDonkeyRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x7C, kConstructCDonkeyRole, stream);
}

/* 0x40AD60: CDoorRole, 0x2C bytes */
void *CC_CDECL S4R_Load_CDoorRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x2C, S4R_CDoorRole_Load, stream);
}

/* 0x40ADC0: CFleeRole, 0x2C bytes */
void *CC_CDECL S4R_Load_CFleeRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x2C, kConstructCFleeRole, stream);
}

/* 0x40AE20: CFreeWorkerRole, 0x38 bytes */
void *CC_CDECL S4R_Load_CFreeWorkerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x38, kConstructCFreeWorkerRole, stream);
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
    return LoadNew(NewBlock, DeleteBlock, 0x34, kConstructCHouseWorkerRole, stream);
}

/* 0x40AFA0: CMushroomFarmerRole, 0x30 bytes */
void *CC_CDECL S4R_Load_CMushroomFarmerRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x30, kConstructCMushroomFarmerRole, stream);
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
    return LoadNew(NewBlock, DeleteBlock, 0x30, kConstructCHunterRole, stream);
}

/* 0x40B360: CSquadLeaderRole, 0x74 bytes */
void *CC_CDECL S4R_Load_CSquadLeaderRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x74, S4R_CSquadLeaderRole_Load, stream);
}

/* 0x40B3C0: CCart, 0x140 bytes */
void *CC_CDECL S4R_Load_CCart(void *stream)
{
    return LoadNew(kAllocBlock_460980, S4R_BlockPool_FreeShipPool_4609F0, 0x140, kConstructCCart, stream);
}

/* 0x40B420: CRomanCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CRomanCatapult(void *stream)
{
    return LoadNew(kAllocBlock_464680, S4R_CRomanCatapult_FreeBlock_4646F0, 0xD4, kConstructCRomanCatapult, stream);
}

/* 0x40B480: CMayaCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CMayaCatapult(void *stream)
{
    return LoadNew(kAllocBlock_464B10, S4R_CMayaCatapult_FreeBlock_464B80, 0xD4, kConstructCMayaCatapult, stream);
}

/* 0x40B4E0: CVikingCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CVikingCatapult(void *stream)
{
    return LoadNew(kAllocBlock_464890, S4R_CVikingCatapult_FreeBlock_464900, 0xD4, kConstructCVikingCatapult, stream);
}

/* 0x40B540: CTrojanCatapult, 0xD4 bytes */
void *CC_CDECL S4R_Load_CTrojanCatapult(void *stream)
{
    return LoadNew(kAllocBlock_464D10, S4R_CTrojanCatapult_FreeBlock_464D80, 0xD4, kConstructCTrojanCatapult, stream);
}

/* 0x40B5A0: CFerryShip, 0xD4 bytes */
void *CC_CDECL S4R_Load_CFerryShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_BlockPool_FreeShipPool_4653A0, 0xD4, kConstructCFerryShip, stream);
}

/* 0x40B600: CTransportShip, 0x128 bytes */
void *CC_CDECL S4R_Load_CTransportShip(void *stream)
{
    return LoadNew(S4R_BlockPool_AllocShipPool, S4R_BlockPool_FreeShipPool_468510, 0x128, kConstructCTransportShip, stream);
}

/* 0x40B660: CWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CWarShip(void *stream)
{
    return LoadNew(kAllocBlock_46D100, S4R_CWarShip_FreeBlock_46D170, 0xC4, kConstructCWarShip, stream);
}

/* 0x40B6C0: CRomanWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CRomanWarShip(void *stream)
{
    return LoadNew(kAllocBlock_46D100, S4R_CWarShip_FreeBlock_46D170, 0xC4, kConstructCRomanWarShip, stream);
}

/* 0x40B720: CMayaWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CMayaWarShip(void *stream)
{
    return LoadNew(kAllocBlock_46D100, S4R_CWarShip_FreeBlock_46D170, 0xC4, kConstructCMayaWarShip, stream);
}

/* 0x40B780: CVikingWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CVikingWarShip(void *stream)
{
    return LoadNew(kAllocBlock_46D100, S4R_CWarShip_FreeBlock_46D170, 0xC4, kConstructCVikingWarShip, stream);
}

/* 0x40B7E0: CTrojanWarShip, 0xC4 bytes */
void *CC_CDECL S4R_Load_CTrojanWarShip(void *stream)
{
    return LoadNew(kAllocBlock_46D100, S4R_CWarShip_FreeBlock_46D170, 0xC4, kConstructCTrojanWarShip, stream);
}

/* 0x40B840: CManakopter, 0x94 bytes */
void *CC_CDECL S4R_Load_CManakopter(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x94, kConstructCManakopter, stream);
}

/* 0x40B8A0: CBuildingSupplyPriority, 0x14 bytes */
void *CC_CDECL S4R_Load_CBuildingSupplyPriority(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x14, kConstructCBuildingSupplyPriority, stream);
}

/* 0x40B900: CGoodTransportPriority, 0x64 bytes */
void *CC_CDECL S4R_Load_CGoodTransportPriority(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x64, S4R_CGoodTransportPriority_Read, stream);
}

/* 0x40B960: CEcoSector, 0x3C8 bytes */
void *CC_CDECL S4R_Load_CEcoSector(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x3C8, kConstructCEcoSector, stream);
}

/* 0x40B9C0: CHJBRole, 0x80 bytes */
void *CC_CDECL S4R_Load_CHJBRole(void *stream)
{
    return LoadNew(NewBlock, DeleteBlock, 0x80, kConstructCHJBRole, stream);
}
