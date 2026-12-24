/**
 * @file AddToOwnerBucket.cpp
 * @brief game::simulation::AddToOwnerBucket (0x46BD00), the add side of RemoveFromOwnerBucket (0x46C3A0).
 * @details
 *   0x46BD00 (thiscall on the owner table at 0x731EF8, six stack arguments; ret 0x18). The arguments come from the workshop
 *   (CWorkshopBuildingRole, 0x443110 state 3): pairA and pairB are the footprint point, owner the player, counterKindArg the
 *   field17C of the caller (0x406 means none and counts as kind 5), productKind the kind of the building and weightFlag
 *   (1 in the caller; the low byte decides: non-zero gives weight 1, zero gives weight 2).
 *   Steps: the object is created by 0x46BDC0 (cdecl, six stack arguments, the id in eax; not rebuilt, called by address with
 *   the same arguments). A zero id returns 0 at once. Otherwise the uint16 counter at +0x1C of the table with index
 *   3 * (kind + 6 * owner) + weight is increased, the object is put at the head of the bucket with InsertIntoBucket (the
 *   table is the self of the bucket code; eax holds the counter's address in the original, unread), and the statistic gets one more of (owner, kind)
 *   through CStatistic::AddToTableB68AndB80 on the global at 0x795938.
 *   Not reproduced: the EH frame of the original is not present in 0x46BD00 (it has none). 0x46BDC0 keeps its own frame.
 */
#include "msvc6.h"
#include "game/simulation/BucketUnlink.hpp"
#include "game/simulation/AddToOwnerBucket.hpp"
#include "game/statistics/CStatistic.hpp"

namespace game::simulation {

namespace {

/* the counter array of the table (uint16 words) starts at +0x1C; three weights per (kind, owner) pair */
constexpr uint32_t kCounterArrayOffset = 0x1C;
constexpr uint32_t kWeightsPerKind = 3;
constexpr uint32_t kKindsPerOwner = 6;
/* the caller's "no counter kind" value, and the kind it counts as */
constexpr uint32_t kNoCounterKind = 0x406;
constexpr uint32_t kDefaultCounterKind = 5;

using CreateObjectFn = uint32_t(CC_CDECL *)(uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t counterKindArg,
                                             uint32_t productKind, uint32_t weightFlag);

}

/* 0x46BD00 (thiscall, six stack arguments; ret 0x18) */
uint32_t AddToOwnerBucket(void *self, uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t counterKindArg,
                          uint32_t productKind, uint32_t weightFlag)
{
    const uint32_t counterKind = (counterKindArg == kNoCounterKind) ? kDefaultCounterKind : counterKindArg;

    const uint32_t id = reinterpret_cast<CreateObjectFn>(0x0046BDC0)(pairA, pairB, owner, counterKindArg, productKind,
                                                                    weightFlag);
    if (id == 0)
        return 0;

    const uint32_t weight = (static_cast<uint8_t>(weightFlag) != 0) ? 1u : 2u;
    const uint32_t index = kWeightsPerKind * (counterKind + kKindsPerOwner * owner) + weight;
    uint16_t *counter = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + kCounterArrayOffset) + index;
    ++*counter;

    InsertIntoBucket(self, owner, counterKind, id);
    game::statistics::CStatistic::Instance().AddToTableB68AndB80(owner, counterKind, 1);
    return id;
}

}

CC_THISCALL uint32_t S4R_AddToOwnerBucket(void *self, uint32_t pairA, uint32_t pairB, uint32_t owner,
                                          uint32_t counterKindArg, uint32_t productKind, uint32_t weightFlag)
{
    const uint32_t id = game::simulation::AddToOwnerBucket(self, pairA, pairB, owner, counterKindArg, productKind, weightFlag);
    S4R_NO_TAIL_JUMP();
    return id;
}
