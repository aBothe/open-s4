/**
 * @file CBuilding.cpp
 * @brief CBuilding (namespace game::simulation, a subtype of ObjectBase; vtable 0x5C464C; replaces the older guess `Building.hpp`, the RTTI name is CBuilding and the size 0x68)
 * @details
 *   `src/game/objects/CBuilding.cpp` (with `CBuilding.hpp`)
 *   the creation constructor 0x41EBB0 (seven arguments; base ObjectBase::Construct, vtable, the allocator bytes of the event vector and the list (MSVC6 std::vector and the ObjectIdList), from the id's low byte, the footprint from the table at 0x68CFB0, the trace line through 0x41EDD0, the position, the owner's byte, the state, the registration 0x526010, the role's slot 6), the load constructor 0x41EFF0 (base load 0x4709C0 by address and list load ObjectIdList::Load 0x47A340, version 1, three ints, a ushort, the type, the role from the factory 0x425A40, the owned flag, the after-load step 0x41F880), the destructor body 0x41EE60 (the list erased through 0x420500, the owned role's slot 2, the event vector, ObjectBase::Destruct) and the scalar deleting destructor 0x41EDF0 (slot 2; the block goes to the building pool). Still original: the after-load step 0x41F880, the helpers 0x420490, 0x4204B0, 0x420500, 0x4709C0, the role factory 0x425A40, the type tests 0x426310, 0x426340, 0x4262E0, the registration 0x526010, the trace ring's next entry 0x41EDD0, and the creator 0x424750 (a caller of the creation constructor; the loader's factory 0x409D40 is rebuilt in game/persistence/LoadFactories.cpp). Checked: build, checkrets (1154 hooks, 0 mismatches), Romans 1 seed trace identical with the six hooks left out (7 of 7 lines), and a mutant (position + 1 in the constructor) changes all 7 trace lines, so the seed sees the constructor's output. Hit log in Romans 1: the constructor and the scalar deleting destructor 19 times each. Save and load: `savetest.ps1 -Name saveR`, then `loadtest.ps1 -Save saveR`: the load constructor ran 19 times (hit log), no exception lines, the loaded mission shows its buildings and settlers (`load-game.png`). Not reached: the destructor's own thunk (the scalar deleting destructor calls it directly in C++, so its path is covered through slot 2 only). The role question is in CBuilding.hpp and docs/open-points.md.
 */

/*
 * CBuilding.cpp - CBuilding (CBuilding.hpp): the creation constructor 0x41EBB0, the load constructor 0x41EFF0, the destructor body
 * 0x41EE60 and the scalar deleting destructor 0x41EDF0 (slot 2). The slot 4 and the
 * after-load step 0x41F880 stay original, as do the helpers that the bodies call by address (see the macros below).
 */
#include "game/cheats/ChatCheats.hpp"
#include "game/CEffects.hpp"
#include "game/map/TileRecord.hpp"
#include "game/RttiTypes.hpp"
#include "game/objects/CPile.hpp"
#include "game/GoodKind.hpp"
#include "game/roles/TypedBuildingRole.hpp"
#include "s4.h"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/simulation/ObjectIdList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "msvc6_stream.h"
#include "game/EntityConstants.hpp"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "util/CTraceRing.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/CTiling.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/map/Landscape.hpp"
#include "engine/CellKind.hpp"
#include "CInputProcessor.hpp"
#include "msvc6/MsvcListHead.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/buildings/CLookoutTowerRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "game/roles/buildings/CDarkMushroomFarmRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;
using game::buildings::BuildingFootprint;
using game::buildings::CBuildingLists;
using game::persistence::ThrowInvalidEntityVersion;
using game::tasks::CEntityEvent;

namespace game::simulation {

#define CBUILDING_VTBL        ((void *)0x005C464Cu)     /* CBuilding */
#define BUILDING_TRACE_FORMAT ("CBuilding::CBuilding(): entity id %u, player %u, building type %u, position (%i, %i)") /* "CBuilding::CBuilding(): entity id %u, player %u, building type %u, position (%i, %i)" */

namespace {

/* the global dword that the event code copies into a RemoveEvent41FBA0 as its vtable word (0x5C10A8) */
const uint32_t &CEvnEventVtableGlobal() { return GAME_VAR(const uint32_t, 0x005C10A8u); }

/* the screen-value recording of 0x470E50 (the names are guesses from its reads and writes): the player the pick is for,
   the colour mode, the saved colour, the visible rectangle, and the u16 vector of the picked building ids */
const uint32_t &ScreenValuePlayer() { return GAME_VAR(const uint32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x38))); }
const int32_t &ScreenValueMode() { return GAME_VAR(const int32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x64))); }
uint32_t &ScreenValueSavedColour() { return GAME_VAR(uint32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x4C))); }
const int32_t &ScreenValueMinX() { return GAME_VAR(const int32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x3C))); }
const int32_t &ScreenValueMinY() { return GAME_VAR(const int32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x40))); }
const int32_t &ScreenValueMaxX() { return GAME_VAR(const int32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x44))); }
const int32_t &ScreenValueMaxY() { return GAME_VAR(const int32_t, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x48))); }
uint8_t *&ScreenValueBegin() { return GAME_VAR(uint8_t *, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x58))); }
uint8_t *&ScreenValueEnd() { return GAME_VAR(uint8_t *, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x5C))); }
uint8_t *&ScreenValueCapacityEnd() { return GAME_VAR(uint8_t *, reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x60))); }

}

/* The calls to the original helpers, each with its original address and convention (the base load is in EntityConstants.hpp). */
/* The list helpers at 0x4204B0 (msvc6::S4R_MsvcListHead_Init) and 0x420500 (msvc6::S4R_MsvcListHead_Erase) are called below by name. */
/* 0x426310 is CBuilding::IsTypeGroupA and 0x4262E0 is CBuilding::StateTest (static members, see the header); 0x426340 is
   CBuilding::IsTypeGroupB */
/* 0x526010 is CWalking::Reregister (S4R_CWalking_Reregister) */
/* 0x41F880 is CBuilding::AfterLoadStep (S4R_CBuilding_AfterLoadStep) */

/* The flag bits of the field14 word (+0x14) that the building code tests or sets (the original's numbers). */

/* The draw record that StepAndDraw fills. The object classes share these addresses (CDecoObject, CPile, CStone, CShip, CCart and
   CWheeler write the same globals in their step); the names are the uses seen here (see CBuilding.hpp). */
/* The two flags that run the screen-value recording (0x470E50) before the draw: CShip and CCart name them flags A and B. */

/* 0x41EBB0 (thiscall, seven arguments; ret 0x1C): the creation constructor (see CBuilding.hpp). The original's order is kept
   except for the vtable, which is stored right after the base construct (no virtual call runs in between). The id is passed by
   address, as the original does: the allocator bytes are its low byte (the value the original passes; not a flag). */
CBuilding *CBuilding::Construct(int x, int y, int type, int player, uint8_t roleOwnedArg, game::roles::IBuildingRole *roleArg, int id)
{
    ObjectBase::Construct(id);
    byte24 = 0;
    byte25 = 0;
    word26 = 0;
    prevInList = 0;
    nextInList = 0;
    lastStepTick = 0;
    managerAnswer = -1;
    StoreExeVtable(CBUILDING_VTBL);
    /* the event vector's init (the original's helper 0x420490, inlined): the allocator byte is the id's low byte, then zeroed
       pointers. This is the constructor's own write of the allocator object; no generic vector code writes it. */
    events.alloc = (uint8_t)id;
    events.first = 0;
    events.last  = 0;
    events.end   = 0;
    roleOwned = roleOwnedArg;
    role = roleArg;
    msvc6::S4R_MsvcListHead_Init(reinterpret_cast<msvc6::MsvcListHead *>(&objects), reinterpret_cast<const uint8_t *>(&id));
    buildingType = (uint8_t)type;
    byte45 = 0;
    word46 = 0;
    point48 = 0;
    point4C = 0;
    point50 = 0;

    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = BUILDING_TRACE_FORMAT;
        entry->a = (unsigned)id;
        entry->b = (unsigned)player;
        entry->c = (unsigned)type;
        entry->d = (unsigned)x;
        entry->e = (unsigned)y;
    }

    pos = game::map::MapPosition::Pack(x, y);

    SetPlayer(player);
    SetRace(static_cast<game::RaceKind>(game::CPlayerManager::Info(player).race));

    /* the footprint: two points from the table record (signed bytes at +0x26..+0x29); each point is x, y packed as in pos */
    const int8_t *record = reinterpret_cast<const int8_t *>(game::roles::buildings::BuildingTypeEntry(type + static_cast<unsigned>(Race()) * 83u));
    point48 = (int)record[0x28] + x + ((int)record[0x29] + y) * 0x10000;
    int second = x + ((int)record[0x27] + y) * 0x10000 + (int)record[0x26];
    point4C = second;
    point50 = second;

    /* the state word (+0x0C): 0x20 or 0x1F for the two type tests, else the type itself */
    unsigned state = (unsigned)type;
    if (CBuilding::IsTypeGroupA(type))
        state = 0x20;
    else if (IsTypeGroupB(static_cast<unsigned>(type)))
        state = 0x1F;
    this->type = (uint16_t)state;
    kind = ObjectKind::Building;
    this->AddFlag(ObjectFlags::Visible | ObjectFlags::Working);
    if (CBuilding::StateTest(state))
        this->AddFlag(ClassValue(game::simulation::ObjectClass::Building));

    reinterpret_cast<game::movement::CWalking *>(this)->Reregister();
    /* the role's slot 6 with this (no null check, as the original: the caller always passes a role) */
    ((void (CC_THISCALL *)(void *, CBuilding *))VFUNC(role, 6))(role, this);
    return this;
}

/* 0x41EFF0 (thiscall, one argument: the stream; ret 4): the load constructor (see CBuilding.hpp). The base load and the list
   load come first, then the vtable, the version (1), three ints (+0x48, +0x4C, +0x50), the ushort (+0x46), the type (a short,
   the low byte goes to +0x44), and the role: the factory of the second short's byte; the owned flag and the old role are
   handled as the original does (same role: the flag is set when it is not NULL; another role: the old one is freed when owned). */
CBuilding *CBuilding::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<game::simulation::IAnimatedEntity *>(this)->LoadBase(&stream);
    roleOwned = 0;
    role = 0;
    objects.Load(stream);
    StoreExeVtable(CBUILDING_VTBL);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        ThrowInvalidEntityVersion();
    stream >> (&point48);
    stream >> (&point4C);
    stream >> (&point50);
    stream >> (&word46);
    short typeWord = 0;
    stream >> (&typeWord);
    buildingType = (uint8_t)typeWord;
    short roleWord = 0;
    stream >> (&roleWord);
    game::roles::IBuildingRole *newRole = LoadRole(&stream, (unsigned)((uint8_t)roleWord));

    game::roles::IBuildingRole *oldRole = role;
    bool haveRole = newRole != 0;
    if (oldRole == newRole) {
        if (haveRole)
            roleOwned = 1;
    } else {
        if (roleOwned != 0 && oldRole != 0)
            oldRole->CallScalarDeleting(1);
        roleOwned = haveRole ? 1 : 0;
    }
    role = newRole;
    AfterLoadStep();
    return this;
}

/* 0x41EE60 (thiscall, no arguments; ret 0): the destructor body (see CBuilding.hpp). The vtable becomes CBuilding's; the list at
   +0x5C is emptied (each node erased, then the head freed); the owned role gets its slot 2 with 1; the CEntityEvent records get
   their vtable and the vector is freed; then ObjectBase::Destruct. The original's intermediate store of the IAnimatedEntity
   vtable (0x5C2530) is not repeated: no virtual call can see it. */
void CBuilding::Destruct()
{
    StoreExeVtable(CBUILDING_VTBL);

    void *head = objects.sentinel;
    void *node = *(void **)head;
    while (node != head) {
        void *next = *(void **)node;
        void *out = 0;
        msvc6::S4R_MsvcListHead_Erase(reinterpret_cast<msvc6::MsvcListHead *>(&objects), reinterpret_cast<msvc6::MsvcListNode **>(&out),
                                      reinterpret_cast<msvc6::MsvcListNode *>(node));
        node = next;
    }
    CALL_OPERATOR_DELETE(head);
    objects.sentinel = nullptr;
    objects.count = 0;

    if (roleOwned != 0 && role != 0)
        role->CallScalarDeleting(1);

    for (CEntityEvent *record = events.first; record != events.last; record++)
        ::new (record) CEntityEvent;
    CALL_OPERATOR_DELETE(events.first);
    events.first = 0;
    events.last  = 0;
    events.end   = 0;

    ObjectBase::Destruct();
}

/* 0x41EDF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct, and with bit 0 of
   the flags the block goes back to the building pool. Returns the object (eax). */
CBuilding *CBuilding::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CBuildingLists::FreeBlock(this);
    return this;
}

}

/* the hook entries (thiscall) */
game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_Construct(game::simulation::CBuilding *self, int x, int y, int type, int player,
                                                                 uint8_t roleOwned, game::roles::IBuildingRole *role, int id)
{
    return self->Construct(x, y, type, player, roleOwned, role, id);
}

game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_ConstructForLoad(game::simulation::CBuilding *self, void *stream)
{
    return self->ConstructForLoad(*(msvc6::IStream *)stream);
}

void CC_THISCALL S4R_CBuilding_Destruct(game::simulation::CBuilding *self) { self->Destruct(); }

game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_ScalarDeleting(game::simulation::CBuilding *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

namespace game::simulation {

#define BUILDING_ROLE_SLOT_STEP 3   /* the building role's slot 3: the role's step of the tick */

/* 0x41F880 (thiscall, no arguments; ret 0): a kind-1 building with word +0x0C 0x2F calls the tiling object's virtual slot 5 with
   (x - 2, y + 1); a kind-2 building with word +0x0C 0x30 calls it with (x - 2, y + 4); others do nothing. The kind is the low
   nibble of byte +0x20. x is the low word of the position (unsigned), y its high word (signed). */
void CBuilding::AfterLoadStep()
{
    const game::RaceKind kindNibble = Race();
    if (kindNibble == game::RaceKind::Vikings && this->buildingKind == BuildingKind::Guardtowerbig) {
        game::map::CTiling *tiling = game::map::CTiling::Current();
        tiling->ClearExcludedCellRing(static_cast<int32_t>(pos.x) - 2, pos.Y() + 1);
    } else if (kindNibble == game::RaceKind::Mayans && this->buildingKind == BuildingKind::Castle) {
        game::map::CTiling *tiling = game::map::CTiling::Current();
        tiling->ClearExcludedCellRing(static_cast<int32_t>(pos.x) - 2, pos.Y() + 4);
    }
}

namespace {

/* the CEvn_Event that the original builds on its stack for SendAMessage (0x24 bytes) */
struct RemoveEvent41FBA0 {
    uint32_t vtable;     /* +0x00: the CEvn_Event vtable (the global at 0x5C10A8) */
    uint32_t type;       /* +0x04: 0x38 */
    uint32_t hallKind;   /* +0x08: the high nibble of the building's byte +0x20 */
    uint32_t zero;       /* +0x0C */
    uint32_t value;      /* +0x10: the dword at the pointer stored at engine + 0x18, or 0 */
    uint8_t  flag;       /* +0x14 */
    uint8_t  pad[3];
    uint32_t sehPrev;    /* +0x18: the SEH chain head at entry (the original keeps its frame record in this stack slot) */
    uint32_t reserved1C; /* +0x1C: not written by the original's event code */
    int32_t  pending;    /* +0x20: 0 before the send, -1 after */
};
static_assert(sizeof(RemoveEvent41FBA0) == 0x24, "RemoveEvent41FBA0 size");

/* the function pointer at vtable slot `slot` of obj (the slots are dwords, slot n at +4n) */
uintptr_t VSlot41FBA0(const void *obj, uint32_t slot)
{
    return *reinterpret_cast<const uintptr_t *>(*reinterpret_cast<const uintptr_t *>(obj) + 4u * slot);
}

uint32_t SehHead41FBA0()
{
    uint32_t head = 0;
    __asm__ volatile("movl %%fs:0, %0" : "=r"(head));
    return head;
}

} // namespace

/* 0x41FBA0 (thiscall, one stack argument: the low byte of value; ret 4). The removal step; see the header. The game state
   at 0x7B65C0 is read without a null check, as the original reads it. The original's SEH frame is not modelled. */
uint32_t CBuilding::RemoveFromMap(uint8_t value)
{
    const uint32_t x = static_cast<uint32_t>(pos.x) & 0xFFFFu;
    const int32_t  y = pos.Y();
    const uint32_t hallX = Player();
    bool eventPath = false;

    const uint8_t *game = reinterpret_cast<const uint8_t *>(game::CGameSettings::Current());
    if (this->buildingKind == BuildingKind::Fortress && *reinterpret_cast<const uint32_t *>(game + 0x2B8) == 0xBu) {
        const uint32_t state = *reinterpret_cast<const uint32_t *>(game + 0x2B4);
        eventPath = state == 0xFu || state == 4u;
    }

    if (eventPath) {
        RemoveEvent41FBA0 ev = {};
        ev.vtable   = CEvnEventVtableGlobal();
        ev.type     = 0x38u;
        ev.hallKind = hallX;
        ev.zero     = 0u;
        const uint32_t engine = reinterpret_cast<uintptr_t>(engine::IEventEngine::Current());
        uint32_t value32 = 0u;
        if (engine != 0u) {
            const uint32_t link = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(engine) + 0x18u);
            if (link != 0u) {
                value32 = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(link));
            }
        }
        ev.value    = value32;
        ev.flag     = 0u;
        ev.sehPrev  = SehHead41FBA0();
        ev.pending  = 0;
        /* SendAMessage of the event engine (a RemoveEvent41FBA0, not a CEvn_Event); the answer is not used */
        reinterpret_cast<engine::IEventEngine *>(static_cast<uintptr_t>(engine))->SendRawEvent(&ev);
        ev.vtable  = CEvnEventVtableGlobal();
        ev.pending = -1;
        uint32_t *table = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(&game::CPlayerManager::GameData(hallX)) + 4u);
        const uint32_t kK = 0x536034CFu;
        *table = ((*table - kK) | 1u) + kK;
    } else {
        /* the cell entry of a kind-8 building is cleared */
        const uint32_t cell = CellIndex();
        const uint16_t *grid = game::map::Landscape::Get().CellWords();
        const uint32_t id = grid[cell];
        if (static_cast<int32_t>(id) > 0 && CObjectList::KindEightIdOrZero(id) != 0u) {
            const uint32_t again = CellIndex();
            uint16_t *writable = game::map::Landscape::Get().CellWords();
            writable[again] = 0;
        }
        FootprintWalk();

        /* the effect of the removal (the effects' slot 4): the size of the building selects the constants */
        uint32_t first  = 0x4Du;
        uint32_t second = 0x5Au;
        if (this->buildingKind != BuildingKind::Mushroomfarm) {
            const uint32_t index = 83u * static_cast<unsigned>(Race()) + this->type;
            const uint8_t *type = game::roles::buildings::BuildingTypeEntry(index);
            const int32_t area = (static_cast<int8_t>(type[0x37]) - static_cast<int8_t>(type[0x36]))
                               * (static_cast<int8_t>(type[0x35]) - static_cast<int8_t>(type[0x34]));
            first  = area < 0x5A ? 0x3Fu : 0x3Du;
            second = area < 0x5A ? 0x5Bu : 0x5Au;
        }
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(static_cast<int32_t>(first), static_cast<int32_t>(second),
                                                                         static_cast<int32_t>(x), y, 0, 0, 0);
    }

    /* the role's slot 25 with this object, then the map cell word (kinds other than 3) */
    ((void(CC_THISCALL *)(void *, void *))VSlot41FBA0(role, 25))(role, this);
    if (Race() != game::RaceKind::DarkTribe) {
        const uint32_t cell = static_cast<uint32_t>(CellOfPoint4C());
        const uint16_t w = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t h = game::map::TileRecord::At(w).EcoSector();
        void *owner = game::ecosector::CEcoSectorManager::Instance().slots[h];
        static_cast<game::ecosector::CEcoSector *>(owner)->CleanUpBuildingNeed(static_cast<uint32_t>(id));
    }

    /* the message for the active player's hall kind */
    if (hallX == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer())) {
        game::CTextMsgHandler::ShowMessageAt(0x9A6, static_cast<int>(hallX), static_cast<int>(x), static_cast<int>(y)); /* 0x4F5E80 */
    }

    byte25 = value;
    if (!eventPath) {
        game::simulation::CMapObjectMgr::Current()->Kill(static_cast<uint32_t>(id), 0);
    }
    /* the role's slot 11 result is the eax the original leaves at its ret 4 (the last call of every path) */
    const uint32_t eax = ((uint32_t(CC_THISCALL *)(void *))VSlot41FBA0(role, 11))(role);
    byte25 = 0;
    return eax;
}
/* 0x41F570 (thiscall, no arguments; ret 0). The footprint of the building, in the type record's lists (the record of its
   kind and type): pass 1 (the list at +0x304) marks A |= 7 and B |= 2; pass 2 (+0x2D4) marks B |= 8, and when the building
   state test holds for word +0x0C, B |= 0x80 and virtual slot 0x1C of the object at 0x5F916C (col, row, the high nibble of
   byte +0x20); pass 3 (+0x2F4) calls slot 0x0C (col, row) for each cell; pass 4 (+0x334, only when byte +6 is set) calls
   slot 0x10 (col, row) for each cell, MSB first. Row = high word of the position minus the type's Y origin, plus the
   1-based index in the list; col = low word minus the type's X origin, plus 31 minus the bit. The cell index is
   row * stride + col. Ends with AfterLoadStep. The original's SEH frame is not modelled. */
void CBuilding::MarkFootprint()
{
    const uint32_t kindIndex = 83u * static_cast<unsigned>(Race()) + buildingType;
    const uint8_t *type = game::roles::buildings::BuildingTypeEntry(kindIndex);
    const int32_t originX = static_cast<int8_t>(type[0]);
    const int32_t originY = static_cast<int8_t>(type[1]);
    const int32_t posX = static_cast<int32_t>(pos.x) & 0xFFFF;
    const int32_t posY = static_cast<int32_t>(pos.Y());
    const uint32_t stride = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint8_t *cellA = game::map::Landscape::Get().StepFlags();
    uint8_t *cellB = game::map::Landscape::Get().CellFlags();

    /* the list of masks at type + off (begin) and + off + 4 (end); row r is 1-based, zero masks count */
    auto forEachRow = [&](uint32_t off, auto &&fn) {
        const uint32_t begin = *reinterpret_cast<const uint32_t *>(type + off);
        const uint32_t end   = *reinterpret_cast<const uint32_t *>(type + off + 4);
        uint32_t r = 0;
        for (uint32_t p = begin; p != end; p += 4) {
            ++r;
            const uint32_t mask = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(p));
            if (mask != 0u) {
                fn(static_cast<int32_t>(posY - originY + static_cast<int32_t>(r) - 1), mask);
            }
        }
    };
    const auto cellOf = [&](int32_t row, int32_t col) {
        return static_cast<uint32_t>(row) * stride + static_cast<uint32_t>(col);
    };
    const auto colOf = [&](int c) { return posX - originX + 31 - c; };
    const auto objectG = [&]() { return game::map::CTiling::Current(); };
    const auto slot = [](void *obj, uint32_t offset) {
        return *reinterpret_cast<const uintptr_t *>(*reinterpret_cast<const uintptr_t *>(obj) + offset);
    };

    /* pass 1: A |= 7, B |= 2 */
    forEachRow(0x304u, [&](int32_t row, uint32_t mask) {
        for (int c = 31; c >= 0; --c) {
            if (((mask >> c) & 1u) == 0u) continue;
            const uint32_t i = cellOf(row, colOf(c));
            cellA[i] |= 7u;
            cellB[i] |= 2u;
        }
    });

    /* pass 2: B |= 8; for the state test, B |= 0x80 and slot 0x1C (col, row, nibble) */
    forEachRow(0x2D4u, [&](int32_t row, uint32_t mask) {
        for (int c = 31; c >= 0; --c) {
            if (((mask >> c) & 1u) == 0u) continue;
            const int32_t col = colOf(c);
            const uint32_t i = cellOf(row, col);
            cellB[i] |= 8u;
            if (StateTest(this->type)) {
                cellB[i] |= 0x80u;
                void *g = objectG();
                ((void(CC_THISCALL *)(void *, int32_t, int32_t, uint32_t))slot(g, 0x1Cu))(g, col, row, Player());
            }
        }
    });

    /* pass 3: slot 0x0C (col, row) for each cell */
    forEachRow(0x2F4u, [&](int32_t row, uint32_t mask) {
        for (int c = 31; c >= 0; --c) {
            if (((mask >> c) & 1u) == 0u) continue;
            void *g = objectG();
            ((void(CC_THISCALL *)(void *, int32_t, int32_t))slot(g, 0x0Cu))(g, colOf(c), row);
        }
    });

    /* pass 4 (only when byte +6 of the type is set): slot 0x10 (col, row) for each cell, most significant bit first */
    if (type[6] != 0) {
        forEachRow(0x334u, [&](int32_t row, uint32_t mask) {
            while (mask != 0u) {
                int msb = 31;
                while (((mask >> msb) & 1u) == 0u) --msb;
                mask &= ~(1u << msb);
                void *g = objectG();
                ((void(CC_THISCALL *)(void *, int32_t, int32_t))slot(g, 0x10u))(g, colOf(msb), row);
            }
        });
    }
    AfterLoadStep();
}
/* 0x41FE40 (thiscall, no arguments; ret 0). The walk block of the two walks is seven dwords with the offsets of 0x420250:
   [0] vector pointer, [1] x base, [2] y base, [3] current element, [4] next index, [5] running column, [6] row.
   Pass 1 (list +0x2D4): for each row (row = Yhi-Y0+i) and each set bit, col = Xlo-X0+31-bit; cell ops on A, B and D; the
   vtable call 0x14 (col, row). Then, when byte +6 of the type is set: walk 1 (list +0x330) calls vtable 0x14 (kind above 8)
   or 0x18 (otherwise) per cell; walk 2 (list +0x340) calls vtable 0x18 with walk 1's last (col, row) and clears B of its own
   cell. The exit clears the flag bit 0x1000 of the cell (Yhi+s8[+0x2B], Xlo+s8[+0x2A]). The original's SEH frame is not
   modelled. */
void CBuilding::FootprintWalk()
{
    const uint8_t *s = game::roles::buildings::BuildingTypeEntry(83u * static_cast<unsigned>(Race()) + buildingType);
    const int32_t x0 = static_cast<int8_t>(s[0]);
    const int32_t y0 = static_cast<int8_t>(s[1]);
    const int32_t xlo = static_cast<int32_t>(pos.x) & 0xFFFF;
    const int32_t yhi = pos.Y();
    const int32_t stride = static_cast<int32_t>(static_cast<uint32_t>(game::map::Landscape::Get().Size()));
    uint8_t *cellA = game::map::Landscape::Get().StepFlags();
    uint8_t *cellB = game::map::Landscape::Get().CellFlags();
    const uint16_t *grid2 = game::map::Landscape::Get().ObjectStore();
    uint16_t *flags = game::map::Landscape::Get().ShipWords();
    /* the lookup 0x402DB0 (cdecl, one argument) and the object of CObjectList by index */
    const auto lookup = [](uint32_t v) { return game::simulation::CPile::IdIfPile(v); };
    const auto objectOf = [](uint32_t index) {
        return static_cast<void *>(game::simulation::CObjectList::Instance()[index]);
    };
    const auto slotOf = [](const void *obj, uint32_t offset) {
        return *reinterpret_cast<const uintptr_t *>(*reinterpret_cast<const uintptr_t *>(obj) + offset);
    };
    const auto globalObject = []() { return game::map::CTiling::Current(); };

    /* pass 1: the list at +0x2D4, one row per element (row = Yhi-Y0 plus the element's index) */
    const game::buildings::BuildingFootprint *const footprint = reinterpret_cast<const game::buildings::BuildingFootprint *>(s);
    const uint32_t listBegin = footprint->siteMask.begin;
    const uint32_t listEnd = footprint->siteMask.end;
    if (listBegin != listEnd) {
        int32_t row = yhi - y0 - 1;
        for (uint32_t p = listBegin; p != listEnd; p += 4) {
            ++row;
            const uint32_t mask = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(p));
            if (mask == 0u) continue;
            const int32_t base = xlo - x0;
            for (int bit = 31; bit >= 0; --bit) {
                if (((mask >> bit) & 1u) == 0u) continue;
                const int32_t col = base + (31 - bit);
                const uint32_t cell = static_cast<uint32_t>(row * stride + col);
                cellA[cell] = static_cast<uint8_t>((cellA[cell] & 7u) | 0x50u);
                cellA[cell] = static_cast<uint8_t>((cellA[cell] & 0xFAu) | 2u);
                cellB[cell] = static_cast<uint8_t>(cellB[cell] & 0xC5u);
                if (grid2[cell] != 0 && lookup(grid2[cell]) != 0) {
                    const uint32_t occupantId = grid2[cell] != 0 ? lookup(grid2[cell]) : 0u;
                    void *occupant = objectOf(occupantId);
                    const int32_t r = reinterpret_cast<int32_t(CC_THISCALL *)(void *)>(slotOf(occupant, 0x28))(occupant);
                    if (r > 0) {
                        cellA[cell] = static_cast<uint8_t>(cellA[cell] | 7u);
                        cellB[cell] = static_cast<uint8_t>(cellB[cell] | 2u);
                    }
                }
                void *g = globalObject();
                reinterpret_cast<void(CC_THISCALL *)(void *, int32_t, int32_t)>(slotOf(g, 0x14))(g, col, row);
            }
        }
    }

    /* the walks run only when byte +6 of the type is set */
    if (footprint->isWaterKind == 0) return;

    /* walk 1: the list at +0x330 */
    uint32_t b1[7] = {};
    b1[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&footprint->mask330));
    b1[1] = static_cast<uint32_t>(xlo - x0 - 1);
    b1[2] = static_cast<uint32_t>(yhi - y0);
    S4R_FootprintBlockInit420250(b1);
    for (;;) {
        if (b1[3] == 0u) {
            const uint32_t count = S4R_VectorCount420470(reinterpret_cast<void *>(static_cast<uintptr_t>(b1[0])));
            if (b1[4] >= count) break;
            b1[6] += 1u;
            b1[5] = b1[1];
            const uint32_t begin = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(b1[0] + 4u));
            const uint32_t elem = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin + 4u * b1[4]));
            b1[4] += 1u;
            b1[3] = elem;
            if (elem == 0u) continue;
        }
        uint32_t elem = b1[3];
        int32_t c = static_cast<int32_t>(b1[5]);
        while ((elem & 0x80000000u) == 0u) {
            elem <<= 1;
            ++c;
        }
        const int32_t col = c + 1;
        const int32_t row = static_cast<int32_t>(b1[6]);
        elem <<= 1;
        b1[3] = elem;
        b1[5] = static_cast<uint32_t>(col);
        const uint32_t cell = static_cast<uint32_t>(row * stride + col);
        void *g = globalObject();
        if (engine::IsLandKind(game::map::Landscape::Get().KindAt(cell))) {
            reinterpret_cast<void(CC_THISCALL *)(void *, int32_t, int32_t)>(slotOf(g, 0x14))(g, col, row);
            if (grid2[cell] != 0 && lookup(grid2[cell]) != 0) {
                cellA[cell] = static_cast<uint8_t>(cellA[cell] | 7u);
                cellB[cell] = static_cast<uint8_t>((cellB[cell] & 0xC7u) | 2u);
            } else {
                cellA[cell] = static_cast<uint8_t>((cellA[cell] & 0xFAu) | 2u);
                cellB[cell] = static_cast<uint8_t>(cellB[cell] & 0xC5u);
            }
        } else {
            reinterpret_cast<void(CC_THISCALL *)(void *, int32_t, int32_t)>(slotOf(g, 0x18))(g, col, row);
            flags[cell] = static_cast<uint16_t>(flags[cell] & 0xEFFFu);
            cellB[cell] = static_cast<uint8_t>(cellB[cell] & 0xF7u);
        }
    }

    /* walk 2: the list at +0x340; its cells are called with walk 1's last column and row */
    b1[3] = 0u;
    uint32_t b2[7] = {};
    b2[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&footprint->mask340));
    b2[1] = static_cast<uint32_t>(xlo - x0 - 1);
    b2[2] = static_cast<uint32_t>(yhi - y0);
    S4R_FootprintBlockInit420250(b2);
    for (;;) {
        if (b2[3] == 0u) {
            bool exhausted = false;
            for (;;) {
                const uint32_t begin = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(b2[0] + 4u));
                if (begin == 0u) { exhausted = true; break; }
                const uint32_t end = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(b2[0] + 8u));
                const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2);
                if (b2[4] >= count) { exhausted = true; break; }
                b2[6] += 1u;
                b2[5] = b2[1];
                const uint32_t elem = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin + 4u * b2[4]));
                b2[4] += 1u;
                b2[3] = elem;
                if (elem != 0u) break;
            }
            if (exhausted) break;
        }
        uint32_t elem = b2[3];
        int32_t c = static_cast<int32_t>(b2[5]);
        while ((elem & 0x80000000u) == 0u) {
            elem <<= 1;
            ++c;
        }
        const int32_t col2 = c + 1;
        const int32_t row2 = static_cast<int32_t>(b2[6]);
        elem <<= 1;
        b2[3] = elem;
        b2[5] = static_cast<uint32_t>(col2);
        const uint32_t cell2 = static_cast<uint32_t>(row2 * stride + col2);
        void *g = globalObject();
        reinterpret_cast<void(CC_THISCALL *)(void *, int32_t, int32_t)>(slotOf(g, 0x18))(g, static_cast<int32_t>(b1[5]), static_cast<int32_t>(b1[6]));
        cellB[cell2] = static_cast<uint8_t>(cellB[cell2] & 0xF7u);
    }

    /* the exit: the flag bit 0x1000 of the cell at (Yhi+s8[+0x2B], Xlo+s8[+0x2A]) */
    const int32_t finalCol = xlo + footprint->testDx;
    const int32_t finalRow = yhi + footprint->testDy;
    const uint32_t finalCell = static_cast<uint32_t>(finalRow * stride + finalCol);
    flags[finalCell] = static_cast<uint16_t>(flags[finalCell] & 0xEFFFu);
}

/* 0x41FA60 (thiscall, no arguments; ret 0; the eax is the result of the role's virtual slot 11; the callers that jump to
   0x41FA60 return that eax). The removal of a building by the network command 0x138A (CNetInputProcessor); the name is a
   guess. The cell's word (the map at 0x681E08, the cell from CellIndex) names an object: when that object is of kind 8
   the cell's word is cleared (the object is looked up again). Then the role's slot 25 (ReleaseTarget) gets this, FootprintWalk
   runs, and the role's slot 24 (DepositGoods) gets this. The footprint record (0x68CFB0, the race * 83 + type word at +0x0C,
   0x350 bytes) gives an area of (r+0x37 - r+0x36) * (r+0x35 - r+0x34) on signed bytes: below 0x5A the logic's sub object
   (+0x24 of CLogic::Current()) gets slot 4 with (0x3E, 3, x, y, 0, 0, 0), else with (0x3C, 2, x, y, 0, 0, 0); x is the low
   word of the position and y the high word, signed. Unless the race is 3, the cell's record (CellOfPoint4C gives the cell,
   the cell's word the record, the high word of the record's dword at +4 the sector index into the table at 0x7798A4) gets
   CleanUpBuildingNeed with the id (+0x08). The object manager (0xA32A2C) kills the id (Kill, 0). Then the role's slot 11
   answers. The original's EH frame is not reproduced (no catch block). */
uint32_t CBuilding::Demolish()
{
    const uint16_t cellWord = game::map::Landscape::Get().CellWords()[CellIndex()];
    if (cellWord != 0 && game::simulation::CObjectList::KindEightIdOrZero(cellWord) != 0)
        game::map::Landscape::Get().CellWords()[CellIndex()] = 0;

    role->CallReleaseTarget(this);
    FootprintWalk();
    role->CallDepositGoods(this);

    const uint8_t *rec = game::roles::buildings::BuildingTypeEntry(83u * static_cast<uint32_t>(Race()) + type);
    const int area = (static_cast<int8_t>(rec[0x37]) - static_cast<int8_t>(rec[0x36]))
                   * (static_cast<int8_t>(rec[0x35]) - static_cast<int8_t>(rec[0x34]));
    const uint32_t kind = area < 0x5A ? 0x3Eu : 0x3Cu;
    const uint32_t kindCount = area < 0x5A ? 3u : 2u;
    const uint32_t packedPos = *reinterpret_cast<const uint32_t *>(&pos);
    const uint32_t x = packedPos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packedPos) >> 16;
    void *logic = static_cast<void *>(game::simulation::CLogic::Current());
    void *sub = *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(logic) + 0x24);
    reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t)>(VFUNC(sub, 4))(
        sub, kind, kindCount, x, y, 0u, 0u, 0u);

    if (static_cast<unsigned>(Race()) != 3u) {
        const int32_t cell = CellOfPoint4C();
        const uint16_t record = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t sectorIndex = game::map::TileRecord::At(record).EcoSectorIndex();
        game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
        sector->CleanUpBuildingNeed(static_cast<uint32_t>(id));
    }

    game::simulation::CMapObjectMgr *mgr = game::simulation::CMapObjectMgr::Current();
    mgr->Kill(static_cast<uint32_t>(id), 0);

    void *const r = role;
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(r, 11))(r);
}

/* 0x4203B0 */
void CBuilding::LogicUpdate()
{
    if (!ConvertEventIntoGoal())
        role->CallStep(this);
}

}

/* 0x41F880 */
void CC_THISCALL S4R_CBuilding_AfterLoadStep(game::simulation::CBuilding *self)
{
    self->AfterLoadStep();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CBuilding_LogicUpdate(game::simulation::CBuilding *self)
{
    self->LogicUpdate();
}

/* 0x41EDA0 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x628180 */
int32_t game::simulation::CBuilding::ReturnGlobal628180()
{
    return Global628180();
}

int32_t CC_THISCALL S4R_CBuilding_ReturnGlobal628180(game::simulation::CBuilding *self)
{
    const int32_t result = self->ReturnGlobal628180();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x420300 (thiscall, one argument: the value; ret 4; not virtual). Port of the original; no EH frame. When the script manager's
   count at +0x4A0 is above zero, FireEvent(0x11, type word, value, 1) runs. The role at +0x58 then gets its virtual slot 17 with
   the value, and that call's eax is returned (the original's last instruction before ret 4 is that call). */
uint32_t game::simulation::CBuilding::ReleaseToRole(uint32_t value)
{
    game::script::CGameScriptManager *manager = game::script::CGameScriptManager::OfGameRun();
    if (*reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(manager) + 0x4A0) > 0)
        manager->FireEvent(0x11, static_cast<int32_t>(type), static_cast<int32_t>(value), 1);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t))VFUNC(role, 17))(role, value);
}

uint32_t CC_THISCALL S4R_CBuilding_ReleaseToRole420300(game::simulation::CBuilding *self, uint32_t value)
{
    const uint32_t result = self->ReleaseToRole(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x420400 (thiscall, one argument: the flag; ret 4; virtual slot 18): 0 when the flag is nonzero, else the word at +0x46 */
uint16_t game::simulation::CBuilding::ReturnWord46WhenZero(int32_t flag)
{
    if (flag != 0)
        return 0;
    return word46;
}

int32_t CC_THISCALL S4R_CBuilding_ReturnWord46WhenZero(game::simulation::CBuilding *self, int32_t flag)
{
    const int32_t result = self->ReturnWord46WhenZero(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CBuilding_CellOfPoint4C(game::simulation::CBuilding *self)
{
    const int32_t result = self->CellOfPoint4C();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4202D0: thunk to CBuilding::CellRecordHighWord (thiscall, plain ret) */
uint32_t CC_THISCALL S4R_CBuilding_CellRecordHighWord(game::simulation::CBuilding *self)
{
    const uint32_t result = self->CellRecordHighWord();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CBuilding_NotifyListWhere(game::simulation::CBuilding *self, int32_t value, void *object)
{
    self->NotifyListWhere(value, object);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CBuilding_SubHealthByRole(game::simulation::CBuilding *self, int32_t damage)
{
    self->SubHealthByRole(damage);
    S4R_NO_TAIL_JUMP();
}

/* 0x41F160 (thiscall, one argument: the stream; ret 4; virtual slot 1): see CBuilding::Save. */
void CC_THISCALL S4R_CBuilding_Save(game::simulation::CBuilding *self, void *stream)
{
    self->Save(*reinterpret_cast<msvc6::OStream *>(stream));
    S4R_NO_TAIL_JUMP();
}

/* 0x41F270 (thiscall, no arguments; ret 0; virtual slot 3): see CBuilding::Refresh. */
void CC_THISCALL S4R_CBuilding_Refresh(game::simulation::CBuilding *self)
{
    self->Refresh();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CBuilding_RecordOnScreenValue(game::simulation::CBuilding *self)
{
    self->RecordOnScreenValue();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CBuilding_PostEvent(game::simulation::CBuilding *self, const game::tasks::CEntityEvent *event)
{
    self->PostEvent(event);
    S4R_NO_TAIL_JUMP();
}

/* 0x41F2B0 (thiscall, no arguments; ret 0; virtual slot 4): see the header. The original's SEH frame guards the stack CEntityEvent,
   which has no destructor of its own in the rebuilt code, so the rebuilt function keeps no frame. The name is a guess. */
void game::simulation::CBuilding::RemoveFromWorld()
{
    /* CWalking::UnregisterIfListed (0x526040, cdecl, one argument: the object) */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(this));

    /* the cell's building word is cleared when bit 24 of the flags (field14) is set */
    if (this->HasFlag(ObjectFlags::UnderConstruction))
    {
        const uint32_t cell = CellIndex();                       /* ObjectBase::CellIndex (0x472930, ret 0) */
        uint16_t *const cellWords = game::map::Landscape::Get().ObjectStore();
        cellWords[cell] = 0;
    }

    /* the event: event 9, type 0, the id word, the byte at +0x25 (byte25; the meaning is not known) and 0 */
    game::tasks::CEntityEvent event;
    event.event = 9;
    event.type = 0;
    event.data0 = static_cast<int>(id);
    event.data1 = static_cast<int>(byte25);
    event.data2 = 0;

    /* the object list: each object gets the event (its slot 20, PostEvent), then the list is cleared */
    objects.NotifyEach(reinterpret_cast<uint32_t>(&event));
    game::simulation::NotifyObjectIdsAndClear(&objects);

    /* the object of the id at +0x46 (word46, CObjectList) gets its virtual slot 16 with the id word */
    if (word46 != 0)
    {
        ObjectBase *const object = game::simulation::CObjectList::Instance()[word46];
        void **const objectVtbl = static_cast<void **>(object->VtablePointer());
        reinterpret_cast<void(CC_THISCALL *)(void *, int)>(objectVtbl[0x40 / 4])(object, static_cast<int>(id));
    }

    /* the object manager (0xA32A2C) unregisters the logic update: the slot is the manager's answer (managerAnswer), the id the word +8 */
    game::simulation::CMapObjectMgr *const manager = game::simulation::CMapObjectMgr::Current();
    manager->UnregisterFromLogicUpdate(managerAnswer, static_cast<int>(id));

    /* the id leaves the count of its role (0x424A40 on the table at 0x6E4F80, one argument: the id word) */
    game::buildings::CBuildingLists::Instance().Remove(static_cast<uint32_t>(id));

    /* the AI manager (g_pAI at 0x65F01C) gets its slot 11 (the event call, CAIMain::Event): type 4, the owner (playerAndRace >> 4), the id word, 0 */
    void *const ai = game::ai::CAIMain::Current();
    void **const aiVtbl = *reinterpret_cast<void ***>(ai);
    reinterpret_cast<void(CC_THISCALL *)(void *, int, int, int, int)>(aiVtbl[0x2C / 4])(
        ai, 4, Player(), static_cast<int>(id), 0);
}

/* 0x41F2B0 (thiscall, no arguments; ret 0; virtual slot 4): see CBuilding::RemoveFromWorld. */
void CC_THISCALL S4R_CBuilding_RemoveFromWorld(game::simulation::CBuilding *self)
{
    self->RemoveFromWorld();
    S4R_NO_TAIL_JUMP();
}

/* 0x41F8E0 (thiscall, no arguments; ret 0; virtual slot 5): see CBuilding::StepAndDraw. */
CC_THISCALL game::simulation::DrawRecord *S4R_CBuilding_StepAndDraw(game::simulation::CBuilding *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x420420 (thiscall, one argument: the damage; ret 4; virtual slot 8): see the header. The role's count (slot 27) of the damage
   lowers the health; at zero the role's slot 29 and 0x41FBA0 run (unless bit 0x20000000 of serial is set). */
void game::simulation::CBuilding::SubHealthByRole(int32_t damage)
{
    /* not in the original (the cheat "!god"): before the role's slot 27, which also adjusts the garrison to the health */
    if (game::cheats::ChatCheats::HasGodMode(*this))
        return;
    void *const roleObject = role;
    void **const roleVtbl = *reinterpret_cast<void ***>(roleObject);
    const int32_t n = reinterpret_cast<int32_t(CC_THISCALL *)(void *, int32_t)>(roleVtbl[27])(roleObject, damage);
    if (n <= 0)
        return;
    if (n < static_cast<int32_t>(health)) {
        health = static_cast<uint8_t>(health - n);
        return;
    }
    health = 0;
    if ((static_cast<uint32_t>(serial) & 0x20000000u) != 0)
        return;
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(roleVtbl[29])(roleObject, this);
    RemoveFromMap(0);
}

/* 0x420390 (thiscall, two arguments: the value, the object; ret 8; virtual slot 30): the list walk ObjectIdList::NotifyWhere (0x47A270,
   rebuilt) on the object list at +0x5C with the same two arguments. */
void game::simulation::CBuilding::NotifyListWhere(int32_t value, void *object)
{
    objects.NotifyWhere(static_cast<uint32_t>(value), object);
}

/* 0x41F270 (thiscall, no arguments; ret 0; virtual slot 3): see the header. The name is a guess. */
void game::simulation::CBuilding::Refresh()
{
    ClearFlagBits9And10();
    reinterpret_cast<game::movement::CWalking *>(this)->Reregister();
    void *const roleObject = role;
    void **const roleVtbl = *reinterpret_cast<void ***>(roleObject);
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(roleVtbl[7])(roleObject, this);
    const uint8_t *object = static_cast<const game::roles::TypedBuildingRole *>(role)->typeRecord;
    if (object == nullptr || object[6] == 0 || this->HasNoFlag(ObjectFlags::Bit25))
        return;
    static_cast<game::roles::TypedBuildingRole *>(role)->MarkMaskCells(this);
}

/* 0x470E50 (thiscall, no arguments; ret 0): see the header. The name is a guess. */
void game::simulation::CBuilding::RecordOnScreenValue()
{
    if ((Player()) != ScreenValuePlayer())
        return;

    const int32_t mode = ScreenValueMode();
    uint32_t mask = 0x00FF0000u;
    if (mode == 1)
        mask = 0x00FFFF00u;
    else if (mode == 2)
        mask = 0x00FFFFFFu;

    const uint32_t colour = game::CInputProcessor::ObjectValue(reinterpret_cast<const uint8_t *>(this));
    const uint32_t saved = ScreenValueSavedColour();
    if (HasNoFlag(ObjectFlags::Selectable) && kind != ObjectKind::Building)
        return;

    if (mode == 0)
    {
        const uint32_t colourHi = colour & 0x00FF0000u;
        const uint32_t savedHi = saved & 0x00FF0000u;
        if (colourHi < savedHi)
            return;
        if (colourHi == savedHi && ((colour ^ saved) & 0x0000FF00u) != 0)
            return;
    }
    else if ((colour & mask) != (saved & mask))
        return;

    const uint32_t word18 = static_cast<uint32_t>(static_cast<int>(pos));
    int32_t x = -1;
    int32_t y = -1;
    const int32_t visible = engine::IGfxEngine::GetScreenOffsetsByMapIndices(
        static_cast<int32_t>(word18 & 0xFFFFu), static_cast<int32_t>(word18) >> 16, x, y);
    if (visible == 0)
        return;

    if (x < ScreenValueMinX() || x > ScreenValueMaxX())
        return;
    if (y < ScreenValueMinY() || y > ScreenValueMaxY())
        return;

    if (DrawRecord::PickFlagB() == 0)
        ScreenValueSavedColour() = colour;

    /* u16 vector (begin, end, capacity end); insertion is always at the end */
    const uint16_t value = id;
    uint8_t *&begin = ScreenValueBegin();
    uint8_t *&end = ScreenValueEnd();
    uint8_t *&capacityEnd = ScreenValueCapacityEnd();

    if (capacityEnd - end >= 2)
    {
        *reinterpret_cast<uint16_t *>(end) = value;
        end += 2;
        return;
    }

    const uint32_t oldCount = (begin != nullptr) ? static_cast<uint32_t>(end - begin) / 2u : 0u;
    const uint32_t growBy = oldCount > 1u ? oldCount : 1u;
    const uint32_t newCount = oldCount + growBy;
    uint8_t *const fresh = static_cast<uint8_t *>(msvc6::OperatorNew(newCount * 2u));

    uint8_t *dst = fresh;
    for (const uint8_t *src = begin; src != end; src += 2, dst += 2)
        *reinterpret_cast<uint16_t *>(dst) = *reinterpret_cast<const uint16_t *>(src);
    *reinterpret_cast<uint16_t *>(dst) = value;

    msvc6::OperatorDelete(begin);
    begin = fresh;
    end = fresh + oldCount * 2u + 2u;
    capacityEnd = fresh + newCount * 2u;
}

/* the element copy of the original's copy-construct 0x471830 (dst, src): the payload +4..+0x14 and the vptr */
static void CopyEventRecord(game::tasks::CEntityEvent *dst, const game::tasks::CEntityEvent *src)
{
    game::tasks::CEntityEvent::ConstructCopy(dst, src);
}

/* 0x471130 (thiscall, one argument: the event; ret 4; virtual slot 20): see the header. The name is a guess. */
void game::simulation::CBuilding::PostEvent(const game::tasks::CEntityEvent *event)
{
    /* the sync trace entry: the format 0x62C6FC, this word (id) at +8, the event number and the type of the event */
    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr)
    {
        entry->format = "SetEvent(): id %u, event %u, type %u";
        entry->a = id;
        entry->b = static_cast<unsigned>(event->event);
        entry->c = static_cast<unsigned>(event->type);
    }

    if (this->HasNoFlag(ObjectFlags::OnUpdateList))
        RegisterForLogicUpdate(1);

    /* push_back at the end: the insertion point is always the end, so the shift and tail copies of the original are empty */
    if (events.end - events.last >= 1)
    {
        CopyEventRecord(events.last, event);
        ++events.last;
        return;
    }

    /* grow: size + max(size, 1) elements; the old elements are copied, then the new one, then the old range is destroyed
       (vtable 0x5C2524 written, as 0x471410 does) and the old buffer is deleted. The event may point into the old buffer, so it is read
       only after the old elements are copied. */
    const uint32_t size = (events.first != nullptr) ? static_cast<uint32_t>(events.last - events.first) : 0u;
    const uint32_t growBy = size > 1u ? size : 1u;
    const uint32_t newCount = size + growBy;
    game::tasks::CEntityEvent *const fresh = reinterpret_cast<game::tasks::CEntityEvent *>(
        static_cast<uint8_t *>(msvc6::OperatorNew(newCount * 0x18u)));

    game::tasks::CEntityEvent *out = fresh;
    for (game::tasks::CEntityEvent *src = events.first; src != events.last; ++src, ++out)
        CopyEventRecord(out, src);
    CopyEventRecord(out, event);
    ++out;

    for (game::tasks::CEntityEvent *p = events.first; p != events.last; ++p)
        ::new (p) game::tasks::CEntityEvent;
    msvc6::OperatorDelete(events.first);

    events.first = fresh;
    events.last = out;
    events.end = fresh + newCount;
}

/* 0x41F8E0 (thiscall, no arguments; ret 0; virtual slot 5): see the header. The name is a guess. */
game::simulation::DrawRecord *game::simulation::CBuilding::StepAndDraw()
{
    DrawRecord &record = DrawRecord::Instance();
    DrawRecord::RecordPickIfRequested(this);
    record.word58 = 0;
    record.progress = 0;
    /* the role's slot 5 (the building roles' StepAndDraw) fills the record with this building's image */
    void **const roleVtbl = *reinterpret_cast<void ***>(role);
    reinterpret_cast<void(CC_THISCALL *)(void *, void *, void *)>(roleVtbl[5])(role, this, &record);
    record.SetKindAndVisibility(static_cast<uint8_t>(kind), flags);
    record.selectionMark = HasFlag(ObjectFlags::Selected) ? game::simulation::SelectionMark::Building : game::simulation::SelectionMark::None;
    return &record;
}

/* 0x41F160 (thiscall, one argument: the stream; ret 4; virtual slot 1): see the header. */
void game::simulation::CBuilding::Save(msvc6::OStream &stream)
{
    S4R_MovingEntity_WriteBase(reinterpret_cast<game::simulation::MovingEntity *>(this), &stream);
    WriteObjectIds(&objects, stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << point48 << ' ';
    stream << ' ' << point4C << ' ';
    stream << ' ' << point50 << ' ';
    stream << ' ' << static_cast<uint16_t>(word46) << ' ';
    stream << ' ' << static_cast<int32_t>(buildingType) << ' ';
    void *const roleObject = role;
    void **const roleVtbl = *reinterpret_cast<void ***>(roleObject);
    const uint8_t roleByte = reinterpret_cast<uint8_t(CC_THISCALL *)(void *)>(roleVtbl[28])(roleObject);
    stream << ' ' << static_cast<int32_t>(roleByte) << ' ';
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(roleVtbl[1])(roleObject, &stream);
}

/* 0x420290 (thiscall, no arguments; ret 0): the cell index of point4C. The row is the high word read as signed (sar 16), the
   column the low word (and 0xFFFF); the cell is row * width + column, with the width from the global at 0x6829A8. */
int32_t game::simulation::CBuilding::CellOfPoint4C() const
{
    const uint32_t point = static_cast<uint32_t>(point4C);
    const int32_t row = static_cast<int32_t>(point) >> 16;
    const uint32_t column = point & 0xFFFFu;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    return static_cast<int32_t>(static_cast<uint32_t>(row) * width + column);
}

/* 0x4202D0 (thiscall, no arguments; plain ret): the high word of the dword at +4 of the tile record (20 bytes, from 0x9040F8)
   of the cell from CellOfPoint4C; the cell's word is the record index from the table at 0x681DFC. The name is a guess. */
uint32_t game::simulation::CBuilding::CellRecordHighWord() const
{
    const int32_t cell = CellOfPoint4C();
    const uint16_t *const cellWords = game::map::Landscape::Get().TileIds();
    const uint32_t index = cellWords[cell];
    const game::map::TileRecord &record = game::map::TileRecord::At(index);
    return record.EcoSectorIndex();
}

/* 0x4203D0 (thiscall, two arguments: the flag, the value; ret 8; virtual slot 17): when the flag is zero, the low word of the value goes to +0x46, and bit 0x20 of the word at +0x14 is set when the value is above zero, else cleared */
void game::simulation::CBuilding::SetWord46WhenZero(int32_t flag, int32_t value)
{
    if (flag != 0)
        return;
    word46 = static_cast<uint16_t>(value);
    if (value > 0)
        this->AddFlag(ObjectFlags::Bit5);
    else
        this->RemoveFlag(ObjectFlags::Bit5);
}

void CC_THISCALL S4R_CBuilding_SetWord46WhenZero(game::simulation::CBuilding *self, int32_t flag, int32_t value)
{
    self->SetWord46WhenZero(flag, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x420380 (thiscall, one argument: the value; ret 4; virtual slot 31): the object list at +0x5C gets NotifyEach with the value */
void game::simulation::CBuilding::NotifyIds(int32_t value)
{
    objects.NotifyEach(static_cast<uint32_t>(value));
}

void CC_THISCALL S4R_CBuilding_NotifyIds(game::simulation::CBuilding *self, int32_t value)
{
    self->NotifyIds(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x420360 (thiscall, one argument: the value; ret 4; virtual slot 16): RemoveIdAndNotify on the list at +0x5C, then virtual slot 31 of the role at +0x58 with (this, value) */
void game::simulation::CBuilding::RemoveIdAndNotifyRole(int32_t value)
{
    objects.RemoveIdAndNotify(static_cast<uint32_t>(value));
    void *const roleObject = role;
    void **const vtbl = *reinterpret_cast<void ***>(roleObject);
    typedef void (CC_THISCALL *Slot31Fn)(void *self, void *building, int32_t value);
    reinterpret_cast<Slot31Fn>(reinterpret_cast<uintptr_t>(vtbl[31]))(roleObject, this, value);
}

void CC_THISCALL S4R_CBuilding_RemoveIdAndNotifyRole(game::simulation::CBuilding *self, int32_t value)
{
    self->RemoveIdAndNotifyRole(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x42A660 (stdcall-like: the building and the id as two stack arguments; ret 8; ecx is not read): the id leaves the object list at
   +0x5C through RemoveIdAndNotify (0x47A140, rebuilt, thiscall on the list with one argument). No check of the building, as the original. */
void game::simulation::CBuilding::RemoveIdFromObjects(CBuilding *building, uint32_t id)
{
    building->objects.RemoveIdAndNotify(id);
}

/* the hook entry of 0x42A660 (stdcall: two stack arguments; ret 8) */
void CC_STDCALL S4R_CBuilding_RemoveIdFromObjects_42A660(game::simulation::CBuilding *building, uint32_t id)
{
    game::simulation::CBuilding::RemoveIdFromObjects(building, id);
    S4R_NO_TAIL_JUMP();
}

/* 0x41ED90 (thiscall, no arguments; ret 0; virtual slot 28): the role's base step: virtual slot 4 of the role with this; its result is returned */
int32_t game::simulation::CBuilding::RoleBaseStep()
{
    void *const roleObject = role;
    void **const vtbl = *reinterpret_cast<void ***>(roleObject);
    typedef int32_t (CC_THISCALL *Slot4Fn)(void *self, void *building);
    return reinterpret_cast<Slot4Fn>(reinterpret_cast<uintptr_t>(vtbl[4]))(roleObject, this);
}

int32_t CC_THISCALL S4R_CBuilding_RoleBaseStep(game::simulation::CBuilding *self)
{
    const int32_t result = self->RoleBaseStep();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41EDB0 (thiscall, one argument: the event; ret 4; virtual slot 27, HandleEvent): virtual slot 23 of the role at +0x58 with (this, event); its result is returned */
int32_t game::simulation::CBuilding::HandleEventInRole(const game::tasks::CEntityEvent *event)
{
    void *const roleObject = role;
    void **const vtbl = *reinterpret_cast<void ***>(roleObject);
    typedef int32_t (CC_THISCALL *Slot23Fn)(void *self, void *building, const void *event);
    return reinterpret_cast<Slot23Fn>(reinterpret_cast<uintptr_t>(vtbl[23]))(roleObject, this, event);
}

int32_t CC_THISCALL S4R_CBuilding_HandleEventInRole(game::simulation::CBuilding *self, const game::tasks::CEntityEvent *event)
{
    const int32_t result = self->HandleEventInRole(event);
    S4R_NO_TAIL_JUMP();
    return result;
}

void game::simulation::CBuilding::FillGoodPiles()
{
    for (ObjectIdList::Node *node = objects.sentinel->next; node != objects.sentinel; node = node->next) {
        ObjectBase *const object = CObjectList::Instance()[node->id];
        if (object == NULL || object->kind != ObjectKind::Pile)
            continue;
        CPile *const pile = static_cast<CPile *>(object);
        if (static_cast<::game::GoodKind>(pile->pileKind) == ::game::GoodKind::NoGood)
            continue;
        if (pile->roleType == PileRoleType::Production || pile->roleType == PileRoleType::Deliver)
            pile->AddAmount(CPile::kCapacity);
    }
}

/* 0x420340 (thiscall, one argument: the id; ret 4; virtual slot 29): the list at +0x5C gets the id, and the value is the word +8 of this building */
void game::simulation::CBuilding::AppendIdNode(int32_t objectId)
{
    objects.AppendIdAndNotify(static_cast<uint32_t>(id), static_cast<uint32_t>(objectId));
}

void CC_THISCALL S4R_CBuilding_AppendIdNode(game::simulation::CBuilding *self, int32_t id)
{
    self->AppendIdNode(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x4202B0 (thiscall, no arguments; ret 0): the footprint point (+0x48) as a cell index: the signed high word times the map width
   (the dword at 0x6829A8), plus the low word */
uint32_t game::simulation::CBuilding::FootprintCellIndex()
{
    const int32_t point = point48;
    const int32_t width = game::map::Landscape::Get().Size();
    return static_cast<uint32_t>((point >> 16) * width + static_cast<int32_t>(point & 0xFFFF));
}

uint32_t CC_THISCALL S4R_CBuilding_FootprintCellIndex(game::simulation::CBuilding *self)
{
    const uint32_t r = self->FootprintCellIndex();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4262E0 (cdecl, one argument: the type index; ret 0): the record at 0x68CFB0 + index * 0x350; its byte +0x1DD is 0x0A or 0x0F */
bool game::simulation::CBuilding::StateTest(unsigned typeIndex)
{
    const uint8_t kindByte = BuildingFootprint::At(typeIndex).kind;
    return kindByte == 0x0A || kindByte == 0x0F;
}

bool CC_CDECL S4R_CBuilding_StateTest(unsigned typeIndex)
{
    const bool r = game::simulation::CBuilding::StateTest(typeIndex);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x425A40 (cdecl, two arguments: the stream, the building type; ret 0): the building role loader (see CBuilding.hpp). The
   jump table of the original has 22 entries (types 0..0x15); the entries below are the classes of the types, in order (their
   RTTI names: CBuildingSiteRole, CSimpleBuildingRole, CWorkUpBuildingRole,
   CAnimalRanchRole, CProductionBuildingRole, CWorkshopBuildingRole, CGatherBuildingRole, CMineRole, CFarmBuildingRole,
   CLookoutTowerRole, CMilitaryBuildingRole, CBarrackRole, CStorageBuildingRole, CTradingBuildingRole, CResidenceBuildingRole,
   CCastleRole, CSmallTempleRole, CBigTempleRole, CDarkTempleRole, CEyeCatcherRole, CDarkMushroomFarmRole, CManakopterHallRole).
   Every case reads the object with the persistence reader 0x4088D0 and casts it with __RTDynamicCast; the rebuilt classes have no
   runtime type data, so the type id is compared (a work-up role may be a ranch, a military role a castle), and a wrong class
   throws the invalid-map object (the original throws bad_cast). The original's default
   (a type above 0x15) runs the throw code at 0x425CD0 (ThrowUnknownRoleType) without reading the stream. */
/* 0x425CD0 (cdecl, no arguments; ret 0; does not return): the exception object has only the vtable 0x5C1B88 (what 0x404200
   stores) and is thrown with the throw info 0x60C650, as IAnimatedEntity does for the same exception. */
void game::simulation::CBuilding::ThrowUnknownRoleType()
{
    struct {
        void *vtbl;
    } exception = {INVALID_MAP_EXCEPTION_VTBL};
    CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
}

game::roles::IBuildingRole *game::simulation::CBuilding::LoadRole(void *stream, unsigned type)
{
    using namespace game::roles::buildings;
    const int kRoleTypeIds[22] = {
        CBuildingSiteRole::GlobalTypeId(),
        CSimpleBuildingRole::GlobalTypeId(),
        CWorkUpBuildingRole::GlobalTypeId(),
        CAnimalRanchRole::GlobalTypeId(),
        CProductionBuildingRole::GlobalTypeId(),
        CWorkshopBuildingRole::GlobalTypeId(),
        CGatherBuildingRole::GlobalTypeId(),
        CMineRole::GlobalTypeId(),
        CFarmBuildingRole::GlobalTypeId(),
        CLookoutTowerRole::GlobalTypeId(),
        CMilitaryBuildingRole::GlobalTypeId(),
        CBarrackRole::GlobalTypeId(),
        CStorageBuildingRole::GlobalTypeId(),
        CTradingBuildingRole::GlobalTypeId(),
        CResidenceBuildingRole::GlobalTypeId(),
        CCastleRole::GlobalTypeId(),
        CSmallTempleRole::GlobalTypeId(),
        CBigTempleRole::GlobalTypeId(),
        CDarkTempleRole::GlobalTypeId(),
        CEyeCatcherRole::GlobalTypeId(),
        CDarkMushroomFarmRole::GlobalTypeId(),
        CManakopterHallRole::GlobalTypeId(),
    };
    if (type > 0x15u) {
        /* the original's default: a throw (0x425CD0, rebuilt as ThrowUnknownRoleType); it does not return */
        ThrowUnknownRoleType();
        return nullptr;
    }
    void *const object = S4R_PersistenceRegistry_ReadObject(stream);
    game::roles::IBuildingRole *const role = static_cast<game::roles::IBuildingRole *>(object);
    if (role != nullptr) {
        const int id = role->TypeId();
        const bool derived = (type == 2u && id == CAnimalRanchRole::GlobalTypeId())
                          || (type == 10u && id == CCastleRole::GlobalTypeId());
        if (id != kRoleTypeIds[type] && !derived)
            ThrowUnknownRoleType();
    }
    return role;
}

/* 0x425A40 (cdecl, two arguments; ret 0): the thunk */
game::roles::IBuildingRole *CC_CDECL S4R_CBuilding_LoadRole(void *stream, unsigned type)
{
    game::roles::IBuildingRole *const r = game::simulation::CBuilding::LoadRole(stream, type);
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x425CD0 (cdecl, no arguments; ret 0; does not return): the thunk */
void CC_CDECL S4R_CBuilding_ThrowUnknownRoleType(void)
{
    game::simulation::CBuilding::ThrowUnknownRoleType();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
/* 0x41FBA0 (thiscall, one stack argument; ret 4) */
uint32_t CC_THISCALL S4R_CBuilding_RemoveFromMap41FBA0(game::simulation::CBuilding *self, uint32_t value)
{
    const uint32_t eax = self->RemoveFromMap(static_cast<uint8_t>(value));
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return eax;
}
/* 0x41F570 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CBuilding_MarkFootprint41F570(game::simulation::CBuilding *self)
{
    self->MarkFootprint();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
/* 0x420250 (thiscall; ecx = the walk block; no stack arguments; ret 0). Initialises the block used by the footprint walk of
   0x41FE40: copies the x (+4) and y (+8) values to +0x14 and +0x18, then, when the vector at +0 is not empty, stores its first
   element at +0x0C; otherwise 0. Sets the next index at +0x10 to 1. Does not walk the list (the caller does). */
void CC_THISCALL S4R_FootprintBlockInit420250(void *block)
{
    uint8_t *b = static_cast<uint8_t *>(block);
    const uint8_t *vec = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(*reinterpret_cast<const uint32_t *>(b)));
    *reinterpret_cast<uint32_t *>(b + 0x14) = *reinterpret_cast<const uint32_t *>(b + 4);
    *reinterpret_cast<uint32_t *>(b + 0x18) = *reinterpret_cast<const uint32_t *>(b + 8);
    const uint32_t begin = *reinterpret_cast<const uint32_t *>(vec + 4);
    const uint32_t end   = *reinterpret_cast<const uint32_t *>(vec + 8);
    const int32_t  count = begin == 0u ? 0 : static_cast<int32_t>(end - begin) >> 2;
    if (count != 0) {
        *reinterpret_cast<uint32_t *>(b + 0x10) = 1u;
        *reinterpret_cast<uint32_t *>(b + 0xC) = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin));
    } else {
        *reinterpret_cast<uint32_t *>(b + 0xC) = 0u;
        *reinterpret_cast<uint32_t *>(b + 0x10) = 1u;
    }
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
/* 0x41FE40 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CBuilding_FootprintWalk41FE40(game::simulation::CBuilding *self)
{
    self->FootprintWalk();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x41FA60 (thiscall, no arguments; ret 0): the thunk; the result is the eax of the slot 11 call */
uint32_t CC_THISCALL S4R_CBuilding_Demolish(game::simulation::CBuilding *self)
{
    const uint32_t result = self->Demolish();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}
