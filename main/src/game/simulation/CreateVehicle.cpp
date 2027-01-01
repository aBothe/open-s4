/**
 * @file CreateVehicle.cpp
 * @brief game::simulation::CreateVehicle (0x46BDC0): the factory of vehicles, called by AddToOwnerBucket (0x46BD00).
 * @details
 *   The original (cdecl, six stack arguments pairA, pairB, owner, kindArg, productKind, weightFlag; the id in eax):
 *   - kindArg 0x406 means kind 5. The owner's record word at 0x7D19B4 + 0x30 * owner is read: it is the sub kind of kinds 1 and 4.
 *   - The object id comes from the object list (0x475F50, cdecl, no arguments) before anything else.
 *   - The leaf is picked by kind and sub kind. Each leaf allocates a block (cdecl, one size argument), then runs the
 *     constructor (thiscall on the block, seven stack arguments, ret 0x1C): (pairA, pairB, owner, id, kind, productKind, weightFlag). Kind 5 passes
 *     kindArg itself as its kind, the others the mapped kind. A null block skips the constructor.
 *   - A kind or sub kind with no leaf: the debug report (BBSupportDbgReport, "The program can't use this vehicle at the
 *     moment!", line 0x2D2 of VehicleMgr.cpp); a breakpoint when it answers 1. The id is returned.
 *   - The unwind actions of the original free the block of their leaf (the release of the leaf) when the constructor throws.
 *   The leaves, from the listing (block size, allocator, constructor, release):
 *     kind 1, sub 0 / 1 / 2 / 4: 0xC4, 0x46D100, 0x46D800 / 0x46D950 / 0x46DB20 / 0x46DC80, 0x46D170
 *     kind 2: 0xD4, 0x465330, 0x464E40, 0x4653A0
 *     kind 3: 0x128, 0x4684A0, 0x467E40, 0x468510
 *     kind 4, sub 0 / 1 / 2 / 4: 0xD4, 0x464680 / 0x464890 / 0x464B10 / 0x464D10, 0x464530 / 0x464730 / 0x4649B0 / 0x464BC0,
 *       0x4646F0 / 0x464900 / 0x464B80 / 0x464D80
 *     kind 5: 0x140, 0x460980, 0x45F860, 0x4609F0 (the constructor gets the raw kindArg)
 *   The guard of a leaf is dismissed once its constructor has returned: the original leaves its state set and returns, so
 *   nothing is released after a normal return.
 */
#include "game/CPlayerManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "BBSupportImports.h"
#include "game/simulation/CreateVehicle.hpp"
#include "util/BlockPool.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CRomanCatapult.hpp"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/CMayaCatapult.hpp"
#include "game/objects/CTrojanCatapult.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CRomanWarShip.hpp"
#include "game/objects/CVikingWarShip.hpp"
#include "game/objects/CMayaWarShip.hpp"
#include "game/objects/CTrojanWarShip.hpp"

namespace game::simulation {

namespace {

using AllocFn = void *(CC_CDECL *)(uint32_t);
using ReleaseFn = void(CC_CDECL *)(void *);
using CtorFn = void *(CC_THISCALL *)(void *self, uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t id, uint32_t kind,
                                     uint32_t productKind, uint32_t weightFlag);

/* the object list's id allocator (0x475F50, cdecl, no arguments; the id or -1) */

/* the owners' records: 0x30 bytes each from 0x7D19B4; the first word of a record is the sub kind of kinds 1 and 4 */

/* kindArg 0x406 is the "no kind" value, and it counts as kind 5 */
constexpr uint32_t kNoKind = 0x406u;
constexpr uint32_t kDefaultKind = 5u;

/* the debug report of the default leaf: the message, the file (VehicleMgr.cpp) and the line 0x2D2 */
const char *const kReportMessage = "The program can't use this vehicle at the moment!";
const char *const kReportFile = "MapObjects\\VehicleMgr.cpp";
constexpr uint32_t kReportLine = 0x2D2u;

struct Args {
    uint32_t pairA;
    uint32_t pairB;
    uint32_t owner;
    uint32_t id;
    uint32_t productKind;
    uint32_t weightFlag;
};

struct Leaf {
    uint32_t size;
    AllocFn alloc;
    CtorFn ctor;
    ReleaseFn release;
};

Leaf MakeLeaf(uint32_t size, AllocFn alloc, CtorFn ctor, ReleaseFn release)
{
    return Leaf{size, alloc, ctor, release};
}

/* the leaf of a kind and a sub kind; false when the original has none (the default path) */
bool FindLeaf(uint32_t kind, uint32_t sub, Leaf &leaf)
{
    const AllocFn kShipAlloc = reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool); /* 0x46D100: the block pool of the warships (0xC4 bytes) */
    const ReleaseFn kShipRelease = reinterpret_cast<ReleaseFn>(&S4R_CWarShip_FreeBlock_46D170); /* 0x46D170 */
    switch (kind) {
    case 1:
        switch (sub) {
        case 0:
            leaf = MakeLeaf(0xC4, kShipAlloc, reinterpret_cast<CtorFn>(&S4R_CRomanWarShip_Construct) /* 0x46D800 */, kShipRelease);
            return true;
        case 1:
            leaf = MakeLeaf(0xC4, kShipAlloc, reinterpret_cast<CtorFn>(&S4R_CVikingWarShip_Construct) /* 0x46D950 */, kShipRelease);
            return true;
        case 2:
            leaf = MakeLeaf(0xC4, kShipAlloc, reinterpret_cast<CtorFn>(&S4R_CMayaWarShip_Construct) /* 0x46DB20 */, kShipRelease);
            return true;
        case 4:
            leaf = MakeLeaf(0xC4, kShipAlloc, reinterpret_cast<CtorFn>(&S4R_CTrojanWarShip_Construct) /* 0x46DC80 */, kShipRelease);
            return true;
        default:
            return false;
        }
    case 2:
        leaf = MakeLeaf(0xD4, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x465330 */, reinterpret_cast<CtorFn>(&S4R_CFerryShip_Construct) /* 0x464E40 */, reinterpret_cast<ReleaseFn>(&S4R_BlockPool_FreeShipPool_4653A0) /* 0x4653A0 */);
        return true;
    case 3:
        leaf = MakeLeaf(0x128, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x4684A0 */, reinterpret_cast<CtorFn>(&S4R_CTransportShip_Construct) /* 0x467E40 */, reinterpret_cast<ReleaseFn>(&S4R_BlockPool_FreeShipPool_468510) /* 0x468510 */);
        return true;
    case 4:
        switch (sub) {
        case 0:
            leaf = MakeLeaf(0xD4, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x464680 */, reinterpret_cast<CtorFn>(&S4R_CRomanCatapult_Construct) /* 0x464530 */, reinterpret_cast<ReleaseFn>(&S4R_CRomanCatapult_FreeBlock_4646F0) /* 0x4646F0 */);
            return true;
        case 1:
            leaf = MakeLeaf(0xD4, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x464890 */, reinterpret_cast<CtorFn>(&S4R_CVikingCatapult_Construct) /* 0x464730 */, reinterpret_cast<ReleaseFn>(&S4R_CVikingCatapult_FreeBlock_464900) /* 0x464900 */);
            return true;
        case 2:
            leaf = MakeLeaf(0xD4, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x464B10 */, reinterpret_cast<CtorFn>(&S4R_CMayaCatapult_Construct) /* 0x4649B0 */, reinterpret_cast<ReleaseFn>(&S4R_CMayaCatapult_FreeBlock_464B80) /* 0x464B80 */);
            return true;
        case 4:
            leaf = MakeLeaf(0xD4, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x464D10 */, reinterpret_cast<CtorFn>(&S4R_CTrojanCatapult_Construct) /* 0x464BC0 */, reinterpret_cast<ReleaseFn>(&S4R_CTrojanCatapult_FreeBlock_464D80) /* 0x464D80 */);
            return true;
        default:
            return false;
        }
    case 5:
        leaf = MakeLeaf(0x140, reinterpret_cast<AllocFn>(&S4R_BlockPool_AllocShipPool) /* 0x460980 */, reinterpret_cast<CtorFn>(&S4R_CCart_ConstructCreated) /* 0x45F860 */, reinterpret_cast<ReleaseFn>(&S4R_BlockPool_FreeShipPool_4609F0) /* 0x4609F0 */);
        return true;
    default:
        return false;
    }
}

/* allocates the leaf's block and constructs the object on it; the block is released when the constructor throws. A null
 * block gives no object. The result is the id in every case. */
uint32_t BuildOne(const Leaf &leaf, const Args &args, uint32_t ctorKind)
{
    void *const block = leaf.alloc(leaf.size);
    if (block == nullptr)
        return args.id;
    msvc6::UnwindGuard releaseBlock([&] { leaf.release(block); });
    leaf.ctor(block, args.pairA, args.pairB, args.owner, args.id, ctorKind, args.productKind, args.weightFlag);
    releaseBlock.Dismiss();
    return args.id;
}

} // namespace

/* 0x46BDC0 (cdecl, six stack arguments; ret) */
uint32_t CreateVehicle(uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t kindArg, uint32_t productKind, uint32_t weightFlag)
{
    const uint32_t kind = (kindArg == kNoKind) ? kDefaultKind : kindArg;
    const uint32_t sub = static_cast<uint32_t>(::game::CPlayerManager::Info(static_cast<int>(owner)).race);

    const uint32_t id = static_cast<uint32_t>(S4R_CObjectList_AllocId());
    const Args args{pairA, pairB, owner, id, productKind, weightFlag};

    Leaf leaf{};
    if (!FindLeaf(kind, sub, leaf)) {
        /* the report of the original: a breakpoint when it answers 1 */
        const int answer = BBSupportDbgReport(1, reinterpret_cast<const char *>(kReportFile), kReportLine,
                                              reinterpret_cast<const char *>(kReportMessage));
        if (answer == 1)
            __asm__ volatile("int3");
        return id;
    }

    /* kind 5 hands the raw argument to its constructor; the other kinds hand the mapped kind */
    const uint32_t ctorKind = (kind == 5u) ? kindArg : kind;
    return BuildOne(leaf, args, ctorKind);
}

} // namespace game::simulation

/* the hook entry of 0x46BDC0 (cdecl, six stack arguments; ret; the id in eax) */
uint32_t CC_CDECL S4R_CreateVehicle_46BDC0(uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t kindArg, uint32_t productKind,
                                           uint32_t weightFlag)
{
    const uint32_t id = game::simulation::CreateVehicle(pairA, pairB, owner, kindArg, productKind, weightFlag);
    S4R_NO_TAIL_JUMP();
    return id;
}
