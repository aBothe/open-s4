/*
 * CBuilding.cpp - CBuilding (CBuilding.hpp): the creation constructor 0x41EBB0, the load constructor 0x41EFF0, the destructor body
 * 0x41EE60 and the scalar deleting destructor 0x41EDF0 (slot 2). The save (slot 1, 0x41F160), the slots 0, 3, 4, 5 and the
 * after-load step 0x41F880 stay original, as do the helpers that the bodies call by address (see the macros below).
 */
#include "s4.h"
#include "game/CBuilding.hpp"
#include "game/CObjectLists.hpp"
#include "game/SaveStream.hpp"
#include "util/CTraceRing.hpp"

namespace game::simulation {

#define CBUILDING_VTBL        ((void *)0x005C464C)     /* CBuilding */
#define CENTITYEVENT_VTBL     ((void *)0x005C2524)     /* CEntityEvent: the element vtable of the event vector (+0x38) */
#define BUILDING_TRACE_FORMAT ((const char *)0x006281A0) /* "CBuilding::CBuilding(): entity id %u, player %u, building type %u, position (%i, %i)" */
#define BUILDING_TABLE_BASE   0x0068CFB0               /* the footprint table: 0x350-byte records by (type, low nibble of byte20) */
#define BUILDING_PLAYER_TABLE 0x007D19B4               /* a dword per player (stride 0x30): its low byte goes into byte20 */
#define TRACE_RING            GAME_VAR(util::CTraceRing *, 0x0065D588)   /* the sync trace ring (CTraceRing.hpp) */
#define BUILDING_EXCEPTION_VTBL ((void *)0x005C1B88)   /* the vtable of the exception object of a bad building version */
#define BUILDING_EXCEPTION_INFO ((const void *)0x0060C650)

/* The calls to the original helpers, each with its original address and convention. */
/* 0x4709C0 (thiscall, one argument: the stream; ret 4): the base load of the object (the IAnimatedEntity part) */
#define CALL_BASE_LOAD(self, stream)      ((void (CC_THISCALL *)(void *, void *))0x004709C0)((self), (stream))
/* 0x47A340 (thiscall, one argument: the stream; ret 4): the load of the list at +0x5C */
#define CALL_LIST_LOAD(list, stream)      ((void (CC_THISCALL *)(void *, void *))0x0047A340)((list), (stream))
/* 0x420490 (thiscall, one argument: a reference to a byte; ret 4): the event vector (std::vector) at +0x34: the allocator byte, then three zeroed pointers */
#define CALL_EVENT_VECTOR_INIT(self, ref) ((void (CC_THISCALL *)(void *, const void *))0x00420490)((self), (ref))
/* 0x4204B0 (thiscall, one argument: a reference to a byte; ret 4): the list (std::list) at +0x5C: the allocator byte, a self-linked head node, size 0 */
#define CALL_LIST_INIT(list, ref)         ((void (CC_THISCALL *)(void *, const void *))0x004204B0)((list), (ref))
/* 0x420500 (thiscall, two arguments: the out pointer, the node; ret 8): erases one node of the list (the next pointer goes to out) */
#define CALL_LIST_ERASE(list, out, node)  ((void (CC_THISCALL *)(void *, void **, void *))0x00420500)((list), (out), (node))
/* 0x41EDD0 (thiscall, no arguments; ret 0; the ring in ecx): the next trace entry, NULL when tracing is off */
#define CALL_TRACE_NEXT(ring)             ((util::STraceEntry *(CC_THISCALL *)(void *))0x0041EDD0)((ring))
/* 0x426310 and 0x426340 (cdecl, one argument: the building type; ret 0): two tests of the building type (meaning not known) */
#define CALL_TYPE_TEST_A(type)            ((bool (CC_CDECL *)(unsigned))0x00426310)((type))
#define CALL_TYPE_TEST_B(type)            ((bool (CC_CDECL *)(unsigned))0x00426340)((type))
/* 0x4262E0 (cdecl, one argument: the state; ret 0): a test of the state word, which adds 0xC to the flags */
#define CALL_STATE_TEST(state)            ((bool (CC_CDECL *)(unsigned))0x004262E0)((state))
/* 0x526010 (cdecl, one argument: this; ret 0): the registration after the footprint (kept original) */
#define CALL_REGISTER(self)               ((void (CC_CDECL *)(void *))0x00526010)((self))
/* 0x41F880 (thiscall, no arguments; ret 0): the step after the role is set on a load (kept original) */
#define CALL_AFTER_LOAD(self)             ((void (CC_THISCALL *)(void *))0x0041F880)((self))
/* 0x425A40 (cdecl, two arguments: the stream, the building type; ret 0): the building role factory (type -> role object, or NULL) */
#define CALL_ROLE_FACTORY(stream, type)   ((game::roles::IBuildingRole *(CC_CDECL *)(void *, unsigned))0x00425A40)((stream), (type))
/* 0x5AFEF6 (cdecl, one argument: the block; ret 0): operator delete */
#define CALL_DELETE(block)                ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

/* the building version check: _CxxThrowException (0x5B0280, stdcall) with the exception object and the throw info of the original.
   The EH frame of the original is not reproduced, as in the other constructors. */
static void __attribute__((noinline)) ThrowBuildingVersion()
{
    void *exception = BUILDING_EXCEPTION_VTBL;
    ((void (CC_STDCALL *)(void *, const void *))0x005B0280)(&exception, BUILDING_EXCEPTION_INFO);
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* 0x41EDD0 through the ring: the next entry, or NULL when tracing is off */
static util::STraceEntry *TraceNextEntry()
{
    return CALL_TRACE_NEXT(TRACE_RING);
}

/* 0x41EBB0 (thiscall, seven arguments; ret 0x1C): the creation constructor (see CBuilding.hpp). The original's order is kept
   except for the vtable, which is stored right after the base construct (no virtual call runs in between). The id is passed by
   address, as the original does: the allocator bytes are its low byte (the value the original passes; not a flag). */
CBuilding *CBuilding::Construct(int x, int y, int type, int player, uint8_t roleOwnedArg, game::roles::IBuildingRole *roleArg, int id)
{
    ObjectBase::Construct(id);
    byte24 = 0;
    byte25 = 0;
    word26 = 0;
    word28 = 0;
    nextInList = 0;
    dword2C = 0;
    managerAnswer = -1;
    vtbl = CBUILDING_VTBL;
    CALL_EVENT_VECTOR_INIT(&eventsAllocator, &id);
    roleOwned = roleOwnedArg;
    role = roleArg;
    CALL_LIST_INIT(&listAllocator, &id);
    buildingType = (uint8_t)type;
    byte45 = 0;
    word46 = 0;
    point48 = 0;
    point4C = 0;
    point50 = 0;

    if (util::STraceEntry *entry = TraceNextEntry()) {
        entry->format = BUILDING_TRACE_FORMAT;
        entry->a = (unsigned)id;
        entry->b = (unsigned)player;
        entry->c = (unsigned)type;
        entry->d = (unsigned)x;
        entry->e = (unsigned)y;
    }

    pos = (int)((unsigned)y << 16) + x;

    /* byte20: the high nibble is the player, and the low byte is the player's table byte (the original's OR of the two) */
    uint8_t owner = (uint8_t)(player << 4);
    byte20 = (uint8_t)((byte20 & 0xF) | owner);
    owner = (uint8_t)(owner | (uint8_t)GAME_VAR(uint32_t, BUILDING_PLAYER_TABLE + player * 0x30));
    byte20 = owner;

    /* the footprint: two points from the table record (signed bytes at +0x26..+0x29); each point is x, y packed as in pos */
    const int8_t *record = (const int8_t *)(uintptr_t)(BUILDING_TABLE_BASE + (intptr_t)(type + (owner & 0xF) * 0x53) * 0x350);
    point48 = (int)record[0x28] + x + ((int)record[0x29] + y) * 0x10000;
    int second = x + ((int)record[0x27] + y) * 0x10000 + (int)record[0x26];
    point4C = second;
    point50 = second;

    /* the state word (+0x0C): 0x20 or 0x1F for the two type tests, else the type itself */
    unsigned state = (unsigned)type;
    if (CALL_TYPE_TEST_A(type))
        state = 0x20;
    else if (CALL_TYPE_TEST_B(type))
        state = 0x1F;
    word0C = (uint16_t)state;
    kind = ObjectKind::Building;
    field14 |= 0x1100;
    if (CALL_STATE_TEST(state))
        field14 |= 0xC;

    CALL_REGISTER(this);
    /* the role's slot 6 with this (no null check, as the original: the caller always passes a role) */
    ((void (CC_THISCALL *)(void *, CBuilding *))VFUNC(role, 6))(role, this);
    return this;
}

/* 0x41EFF0 (thiscall, one argument: the stream; ret 4): the load constructor (see CBuilding.hpp). The base load and the list
   load come first, then the vtable, the version (1), three ints (+0x48, +0x4C, +0x50), the ushort (+0x46), the type (a short,
   the low byte goes to +0x44), and the role: the factory of the second short's byte; the owned flag and the old role are
   handled as the original does (same role: the flag is set when it is not NULL; another role: the old one is freed when owned). */
CBuilding *CBuilding::ConstructForLoad(void *stream)
{
    CALL_BASE_LOAD(this, stream);
    roleOwned = 0;
    role = 0;
    CALL_LIST_LOAD(&listAllocator, stream);
    vtbl = CBUILDING_VTBL;

    unsigned version = 0;
    LOAD_UINT(stream, &version);
    if (version != 1)
        ThrowBuildingVersion();
    LOAD_INT(stream, &point48);
    LOAD_INT(stream, &point4C);
    LOAD_INT(stream, &point50);
    LOAD_USHORT(stream, &word46);
    short typeWord = 0;
    LOAD_SHORT(stream, &typeWord);
    buildingType = (uint8_t)typeWord;
    short roleWord = 0;
    LOAD_SHORT(stream, &roleWord);
    game::roles::IBuildingRole *newRole = CALL_ROLE_FACTORY(stream, (unsigned)((uint8_t)roleWord));

    game::roles::IBuildingRole *oldRole = role;
    bool haveRole = newRole != 0;
    if (oldRole == newRole) {
        if (haveRole)
            roleOwned = 1;
    } else {
        if (roleOwned != 0 && oldRole != 0)
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(oldRole, 2))(oldRole, 1);
        roleOwned = haveRole ? 1 : 0;
    }
    role = newRole;
    CALL_AFTER_LOAD(this);
    return this;
}

/* 0x41EE60 (thiscall, no arguments; ret 0): the destructor body (see CBuilding.hpp). The vtable becomes CBuilding's; the list at
   +0x5C is emptied (each node erased, then the head freed); the owned role gets its slot 2 with 1; the CEntityEvent records get
   their vtable and the vector is freed; then ObjectBase::Destruct. The original's intermediate store of the IAnimatedEntity
   vtable (0x5C2530) is not repeated: no virtual call can see it. */
void CBuilding::Destruct()
{
    vtbl = CBUILDING_VTBL;

    void *head = listHead;
    void *node = *(void **)head;
    while (node != head) {
        void *next = *(void **)node;
        void *out = 0;
        CALL_LIST_ERASE(&listAllocator, &out, node);
        node = next;
    }
    CALL_DELETE(head);
    listHead = 0;
    listSize = 0;

    if (roleOwned != 0 && role != 0)
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 2))(role, 1);

    uint8_t *record = (uint8_t *)eventsBegin;
    uint8_t *end = (uint8_t *)eventsEnd;
    for (; record != end; record += 0x18)
        *(void **)record = CENTITYEVENT_VTBL;
    CALL_DELETE(eventsBegin);
    eventsBegin = 0;
    eventsEnd = 0;
    eventsCap = 0;

    ObjectBase::Destruct();
}

/* 0x41EDF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct, and with bit 0 of
   the flags the block goes back to the object pool. Returns the object (eax). */
CBuilding *CBuilding::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CObjectLists::FreeBlock(this);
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
    return self->ConstructForLoad(stream);
}

void CC_THISCALL S4R_CBuilding_Destruct(game::simulation::CBuilding *self) { self->Destruct(); }

game::simulation::CBuilding *CC_THISCALL S4R_CBuilding_ScalarDeleting(game::simulation::CBuilding *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}
