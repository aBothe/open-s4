/* game/objects/CVehicle_ConstructCreated.cpp - the base constructor of a new vehicle (CVehicle::ConstructCreated, 0x468F60).
   The sentinel of the list at +0x98 is allocated here with the operator new 0x5B0242 (the original calls the list's
   constructor 0x46ACB0 with two null links, which gives the same self-linked node). The original's SEH frame (handler 0x5B406C)
   is not reproduced: nothing in the body throws except an allocation failure. */
#include "game/CPlayerManager.hpp"
#include "msvc6.h"
#include "game/objects/CVehicle.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/objects/VehicleTypeData.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CGameClock.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/movement/CWalking.hpp"
#include "resources/CGfxManager.hpp"
#include "util/CRandom.hpp"

namespace {

/* the vtable of CVehicle (0x5CA9AC) */
const uintptr_t kVehicleVtable = 0x005CA9ACu;
/* the offset of the shared game random (util::CRandom) in the clock object at 0xA32A04 */
constexpr uintptr_t kClockRandomOffset = 0x4Cu;

/* the first job of a vehicle of the type: the job word goes to +0x26 and the frame count of the job to +0x69, from the
   graphics manager (0x586070 and 0x586100) with the art index and the type word */
void SetFirstJobOfType(game::simulation::CVehicle &vehicle, uint32_t artIndex, uint32_t typeWord)
{
    resources::CGfxManager *const graphics = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxVehicleFirstJob(graphics, static_cast<int>(artIndex), static_cast<int>(typeWord));
    vehicle.gfxJob = static_cast<uint16_t>(job);
    const uint32_t frames = S4R_GfxFrames30(resources::CGfxManager::Current(), static_cast<int>(artIndex),
                                            static_cast<uint16_t>(job));
    vehicle.gfxFrameCount = static_cast<uint8_t>(frames);
}

/* the original's assignment of the temporary {owned, walker} to the pair at +0x50 (the owned byte) and +0x54 (the walker) of the
   entity: a different old walker that is owned is released through its virtual slot 14 with 1 first */
void AssignWalker(game::simulation::MovingEntity &entity, bool owned, game::movement::CWalking *walker)
{
    if (entity.walker == walker) {
        if (owned)
            entity.walkerOwned = 1;
    } else {
        if (entity.walkerOwned != 0 && entity.walker != nullptr)
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(entity.walker, 14))(entity.walker, 1u);
        entity.walkerOwned = owned ? 1 : 0;
    }
    entity.walker = walker;
}

} /* namespace */

/* 0x468F60 (thiscall, seven stack arguments: x, y, player, id, type, heading, finished; ret 0x1C; returns this): the base
   constructor of a new vehicle (CShip, CWheeler). With `finished` (its low byte) not 0 the counters are reset and the object
   is registered for the logic update; otherwise the type's flags are set on the unfinished vehicle. A heading of -1 takes a
   random one (the shared random of the clock object, (seed >> 16) % 6). The id is passed to MovingEntity::Construct. */
game::simulation::CVehicle::CVehicle(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading,
                                     uint32_t finished)
    : MovingEntity(static_cast<int>(id))
{
    InitialiseCreated(x, y, player, id, type, heading, finished);
}

void game::simulation::CVehicle::InitialiseCreated(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type,
                                                   int32_t heading, uint32_t finished)
{
    const uint8_t finishedByte = static_cast<uint8_t>(finished);

    flags6E = 0;
    progressScale = 0.0f;
    /* the byte at +0x88 is the allocator byte of the record list (msvc6::Vector), set to the finished flag by the original */
    tasks.alloc = finishedByte;
    tasks.first = nullptr;
    tasks.last = nullptr;
    tasks.end = nullptr;

    /* the object list at +0x98: its first byte, then the sentinel (self-linked, as the list's constructor 0x46ACB0 makes it), count 0 */
    *reinterpret_cast<uint8_t *>(&idList.unused0) = finishedByte;
    using AllocFn = void *(CC_CDECL *)(uint32_t);
    const AllocFn allocate = reinterpret_cast<AllocFn>(s4r_slot_crt_new);
    ObjectIdList::Node *const sentinelNode = static_cast<ObjectIdList::Node *>(allocate(12u));
    sentinelNode->next = sentinelNode;
    sentinelNode->prev = sentinelNode;
    idList.sentinel = sentinelNode;
    idList.count = 0;

    /* the art index of the player is the race of its player record (see CreateVehicle.cpp) */
    const uint32_t artIndex = static_cast<uint32_t>(game::CPlayerManager::Info(static_cast<int>(player)).race);
    playerAndRace = static_cast<uint8_t>((player << 4) | artIndex);
    this->type = static_cast<uint16_t>(type);
    typeData = &game::simulation::VehicleTypeData::At(static_cast<uint32_t>(type & 0xFFFFu) + 6u * artIndex);
    kind = static_cast<ObjectKind>(typeData->kind08);

    /* the heading byte: a random one for -1 (the shared random at [clock] + 0x4C), else the low byte of the argument */
    uint8_t headingByte;
    if (heading == -1) {
        util::CRandom &sharedRandom = *reinterpret_cast<util::CRandom *>(
            reinterpret_cast<uint8_t *>(game::CGameClock::Current()) + kClockRandomOffset);
        headingByte = static_cast<uint8_t>((sharedRandom.Step() >> 16) % 6u);
    } else {
        headingByte = static_cast<uint8_t>(heading);
    }
    this->heading = static_cast<game::map::Heading>(headingByte);

    const uint32_t packedPosition = static_cast<uint32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
    pos = game::map::MapPosition(static_cast<int>(packedPosition));
    action = static_cast<game::EntityAction>(10);

    if (finishedByte != 0) {
        ResetCounters();
        SetFirstJobOfType(*this, artIndex, static_cast<uint16_t>(type));
        RegisterForLogicUpdate(0x10);
    } else {
        flags = static_cast<ObjectFlags>(static_cast<uint32_t>(flags) | typeData->flags28 | 0x2030100u);
    }

    stepRemaining = 0;
    health = static_cast<uint8_t>(typeData->hitpoints);
    SetFirstJobOfType(*this, artIndex, static_cast<uint16_t>(type));
    flags = static_cast<ObjectFlags>(static_cast<uint32_t>(flags) | typeData->flags10);

    const uint8_t playerNibble = static_cast<uint8_t>(Player());
    game::movement::CWalking *const newWalker = game::movement::CWalking::Create(
        static_cast<int>(typeData->walkerKind14), static_cast<int>(playerNibble));
    AssignWalker(*this, newWalker != nullptr, newWalker);
    walker->CallSetPosition(-1, 0);

    flags64 = 8;
    turnDistance = 0;
    turnState = 0;
    kindByte = 0;
    gfxFrameCounter = 0;
    stepDivisor6A = typeData->walkSteps;
    ammoCount = 0;
    taskCursor = 0;
    taskLoopStart = 0;
    readyAtTick = 0;
    /* the original's copy loop over the record list never runs (its compare is always equal); the list ends where it starts */
    tasks.last = tasks.first;
}

/* the hook entry (thiscall; seven stack arguments; ret 0x1C) */
game::simulation::CVehicle *CC_THISCALL S4R_CVehicle_ConstructCreated(game::simulation::CVehicle *self, int32_t x, int32_t y,
                                                                      uint32_t player, uint32_t id, uint32_t type,
                                                                      int32_t heading, uint32_t finished)
{
    /* a base constructor: the derived constructors are C++ now, so only the hook reaches this; it keeps the binary's vtable */
    self->MovingEntity::Construct(static_cast<int>(id));
    self->StoreExeVtable(kVehicleVtable);
    self->InitialiseCreated(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();
    return self;
}
