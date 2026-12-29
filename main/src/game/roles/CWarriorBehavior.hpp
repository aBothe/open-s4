/* game/roles/CWarriorBehavior.hpp - CWarriorBehavior (RTTI vtable 0x5CC704): the warrior behaviour, a mixin sub-object.
   The soldier's role (CSoldierRole) embeds it at its +0x30; the catapult and the warship embed their own mixins (see
   docs/open-points.md, section 3.5). The mixin is 0x18 bytes (the soldier's +0x48 follows it). Its virtual slot 0 is
   Init (0x47B350); slots 1 to 4 are pure (0x5B037A) in this vtable, and the soldier's live vtable 0x5C9664 replaces
   them with its own overrides. The field +4 points into a table of 100-byte records at 0x778A68 (one per warrior
   state), not to a vtable. The field names come from the code of Init; the owners of the fields are not known. */
#ifndef S4R_CWARRIORBEHAVIOR_HPP
#define S4R_CWARRIORBEHAVIOR_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

namespace game::simulation {
class ObjectBase;
}

namespace game {
namespace roles {

class CWarriorBehavior {
public:
    CWarriorBehavior() {}

    /* The virtual table (RTTI 0x5CC704), in the original's slot order; slots 1 to 4 are pure there, and the soldier roles
       implement them. The catapult's and the warship's mixins have tables of their own, which their constructors store. */
    virtual void VirtualInit(game::simulation::ObjectBase *obj, int targetArgument, unsigned flagsArgument) /* 0 */
    {
        Init(obj, targetArgument, flagsArgument);
    }
    virtual uint32_t VirtualSlot1(game::simulation::ObjectBase *settler) = 0;                                /* 1 */
    virtual uint32_t VirtualSlot2(game::simulation::ObjectBase *settler) = 0;                                /* 2 */
    virtual uint32_t VirtualSlot3(game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t engageMode) = 0; /* 3 */
    virtual void VirtualSlot4(game::simulation::ObjectBase *settler) = 0;                                    /* 4 */

    /* 0x47B320 (thiscall, no arguments; ret 0; returns this): the constructor. Stores the
       record table start 0x778A68 at +4, and zeroes the fields +8 to +0x14. */
    CWarriorBehavior *Construct();

    /* 0x47B350 (thiscall, three arguments: the object, the target id (or the second argument), the flags; ret 0xC):
       the virtual slot 0. Sets the record, the target and the flags from the object and the arguments, then sends
       the state to the object's notify slot (see CWarriorBehavior.cpp). */
    __attribute__((noinline)) void Init(game::simulation::ObjectBase *obj, int target, unsigned flags);
    /* vtable slot 0 (Init, 0x47B350; thiscall, three stack arguments: the object, the target, the flags; ret 0xC). The
       catapult and warship mixins (CCatapultMixin, CWarShipMixin) have the same slot 0 in all their vtables, so their callers
       reinterpret the mixin as this class and call here. The vtable route stays for S4REBUILD_SKIP. */
    void CallInit(game::simulation::ObjectBase *obj, int target, unsigned flags)
    {
        S4R_COUNT_WRAPPER(CWarriorBehavior_Init);
        if (S4R_WRAPPER_VIRTUAL(CWarriorBehavior_Init)) {
            ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, unsigned))VFUNC(this, 0))(this, obj, target, flags);
            return;
        }
        Init(obj, target, flags);
    }

    /* 0x47D3B0 (thiscall on the mixin, two stack arguments: the settler and the entry object; ret 8; returns al): the target test
       of the warrior (and of the catapult and the warship mixins, which share its layout: not verified here). The record's dword
       at +0x14 and the search mask of the settler's player decide it; see CWarriorBehavior.cpp. */
    bool Accepts(game::simulation::ObjectBase *settler, game::simulation::ObjectBase *entry);

    /* 0x47B630 (cdecl core, two stack arguments: the entry, the record mask; plain ret; returns al): the entry test of Accepts
       without the settler's player mask. An entry of type 1 and kind 0x40 passes with its flag Bit25; otherwise its class nibble
       (flags & 0xF) and its flags with the bits 0x2030100 inverted make a mask that must not meet the record mask. */
    static bool EntryPasses(const game::simulation::ObjectBase *entry, uint32_t recordMask);

    /* 0x47B570 (thiscall on the mixin, two stack arguments: the settler, the target id; ret 8; returns al; name is a guess): the
       target is in reach of the settler. The id 0 fails. The target's player bit must be in the settler's search mask, the entry
       must pass EntryPasses with the record mask, and the hex distance of the two positions must lie in [record +0x1C, record +0x20
       plus one when the target's kind is 4]. */
    bool InReach(game::simulation::ObjectBase *settler, uint32_t targetId);

    /* 0x47B510 (stdcall, one stack argument: the object; ret 4; returns al as a bool; static; name is a guess): the block byte of
       the object's position (0x832829, two bytes per block, index block x + (block y << 6)) shares a bit with the search mask of
       the object's player (0x807724). */
    static bool BlockFlagForPlayer(const game::simulation::ObjectBase *obj);

    /* 0x47B4C0 (stdcall, one stack argument: the object; ret 4; returns al as a bool; static; name is a guess): the influence of
       the object's block (nine shorts a block at 0x820324, block = x + 64 * y, entry 0) is above the same block's entry of the
       object's team (the team table 0x8076DC by player): true when word[9 * block] - word[9 * block + team] > 0 (signed). */
    static bool BlockInfluenceAboveTeam(const game::simulation::ObjectBase *obj);

    /* 0x47B780 (thiscall on the mixin, three stack arguments: the settler, the tick, the flags; ret 0xC; returns eax, which the
       callers 0x459ebc and 0x45be13 hand on): the behaviour's step, by `mode`. The flag 0x10 stops the search for a new target.
       The name is a guess. */
    uint32_t Step(game::simulation::ObjectBase *settler, uint32_t tick, uint32_t stepFlags);

    /* 0x47A5F0 (cdecl, no arguments; plain ret; static; the static initializer of the record table 0x778A68, called once at
       start-up through the entry 0x47A5E0; defined in CWarriorBehavior_RecordInit.cpp) */
    static void InitRecordTable();
    /* 0x778A68: the 21 records of 100 bytes that InitRecordTable fills */
    static uint8_t *RecordStorage() { alignas(4) static uint8_t storage[21 * 100]; return storage; }

    static constexpr uint8_t kFarEnemy = 0x02; /* stateFlags: the enemy came from the far search */

    /* the table that `record` points into: the handlers of a warrior state, called with the mixin as this */
    struct Record {
        uint8_t(CC_THISCALL *canSearch)(CWarriorBehavior *, game::simulation::ObjectBase *);               /* +0x00 */
        uint8_t(CC_THISCALL *keepsTarget)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t);   /* +0x04 */
        int32_t(CC_THISCALL *findNear)(CWarriorBehavior *, game::simulation::ObjectBase *);                /* +0x08 */
        int32_t(CC_THISCALL *findFar)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t *);     /* +0x0C */
        uint32_t engageArg;  /* +0x10: the third argument of the mixin's virtual slot 3 */
        uint32_t refusedClasses; /* +0x14: the mask of EntryPasses: a target whose class or flags meet a set bit is refused */
        int32_t  range18;    /* +0x18: added with 1 to the own range for the follow test of mode 7 */
        int32_t  level1C;    /* +0x1C: above 1 the far search has the second try 0x47CE60; InReach reads it as the minimum distance */
        int32_t  range20;    /* +0x20: the maximum distance of InReach (plus one for a target of kind 4); name is a guess */
        int32_t  farRange;   /* +0x24: the radius of the far searches; name is a guess */
        int32_t  classPriority[15]; /* +0x28: the worth of a target by its ObjectClass; the searches take the highest.
                                       A class 15 would read the next record, as in the original */
    };

    /* the handlers of the records (CWarriorBehavior_Search.cpp); each is thiscall on the mixin in the game. The searches
       return the target's object id (0 or -1 for none). */
    static bool AlwaysSearches();                                                          /* 0x47B550, 0x47B560 */
    static bool NeverKeepsTarget();                                                        /* 0x47B760, 0x47B770 */
    bool KeepsTargetOrPatient(game::simulation::ObjectBase *settler, uint32_t targetId);   /* 0x47B6A0 */
    int32_t FindNearTarget(game::simulation::ObjectBase *settler);                         /* 0x47C0C0 */
    int32_t FindRangedTarget(game::simulation::ObjectBase *settler);                       /* 0x47C3F0 */
    int32_t FindRangedOrFlyingTarget(game::simulation::ObjectBase *settler);               /* 0x47C2B0 */
    int32_t FindNearPatientOrTarget(game::simulation::ObjectBase *settler);                /* 0x47C5C0 */
    int32_t FindNearBuildingOrRanged(game::simulation::ObjectBase *settler);               /* 0x47C6A0 */
    int32_t FindAdjacentBuilding(game::simulation::ObjectBase *settler);                   /* 0x47C930 */
    int32_t FindFarTarget(game::simulation::ObjectBase *settler, uint32_t *outPos);        /* 0x47CAA0 */
    int32_t FindFarOrFlyingTarget(game::simulation::ObjectBase *settler, uint32_t *outPos); /* 0x47C950 */
    int32_t FindFarPatientOrTarget(game::simulation::ObjectBase *settler, uint32_t *outPos); /* 0x47CC20 */
    int32_t FindFarBuildingOrTarget(game::simulation::ObjectBase *settler, uint32_t *outPos); /* 0x47CE10 */
    int32_t FindFarBuilding(game::simulation::ObjectBase *settler, uint32_t *outPos);      /* 0x47CE40 */
    /* 0x47CE60 (thiscall, the settler and the out position; ret 8): the second try of the far search (the step calls it when
       FindFarTarget finds nothing and the record's +0x1C is above 1). The ring of radius +0x1C - 1 is scanned for an enemy; one
       random draw follows a hit, and the cell six steps away in the drawn direction is searched with the neighbour walk up to the
       word 0x66E5CE for a tile whose sector word matches the settler's cell. The out position is (y << 16) + x. 0 for none. */
    int32_t FindSecondFarTarget(game::simulation::ObjectBase *settler, uint32_t *outPos);
    /* 0x47C6D0 (cdecl) and 0x47C7A0 (cdecl): the building helpers of the searches */
    static int32_t FindBuildingTarget(game::simulation::ObjectBase *settler, int32_t radius, int32_t reach,
                                      uint32_t classFilter, uint32_t *outPos);
    static bool RateApproachCells(int32_t x, int32_t y, int32_t reach, const game::simulation::ObjectBase *building,
                                  int32_t *best, uint32_t *outPos);

    /* +0x00: the vtable pointer */
    uint8_t *record;      /* +0x04: the record of the warrior state (100 bytes each, table 0x778A68) */
    uint8_t mode;         /* +0x08: the mode (0 default, 1, 4, 5 special, 6, 7) */
    uint8_t stateFlags;   /* +0x09: zero after Init; Step sets kFarEnemy for a target from the far search */
    uint16_t enemyId;     /* +0x0A: the enemy Step found (0 none); the low word of the target in the special mode after Init */
    int target;           /* +0x0C: the second argument (or -1 without the flag bits 0x700000) */
    uint32_t flags;       /* +0x10: the flags of the argument, with the owner's high nibble (byte +0x20 >> 4) */
    uint32_t searchTick;  /* +0x14: zero after Init; Step searches again from this tick on */
};

static_assert(sizeof(CWarriorBehavior) == 0x18, "the mixin is 0x18 bytes");
static_assert(sizeof(CWarriorBehavior::Record) == 100, "a warrior state record is 100 bytes");
static_assert(offsetof(CWarriorBehavior::Record, farRange) == 0x24, "farRange");
static_assert(offsetof(CWarriorBehavior::Record, classPriority) == 0x28, "classPriority");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CWarriorBehavior, record) == 0x04, "record");
static_assert(offsetof(CWarriorBehavior, mode) == 0x08, "mode");
static_assert(offsetof(CWarriorBehavior, enemyId) == 0x0A, "enemyId");
static_assert(offsetof(CWarriorBehavior, target) == 0x0C, "target");
static_assert(offsetof(CWarriorBehavior, flags) == 0x10, "flags");
static_assert(offsetof(CWarriorBehavior, searchTick) == 0x14, "searchTick");
#pragma clang diagnostic pop

}
}

/* the hook entries (thiscall) */
game::roles::CWarriorBehavior *CC_THISCALL S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self);
uint32_t CC_THISCALL S4R_CWarriorBehavior_Step(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              uint32_t tick, uint32_t stepFlags); /* 0x47B780 (ret 0xC) */
void CC_THISCALL S4R_CWarriorBehavior_Init(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj,
                                           int target, unsigned flags);
bool CC_THISCALL S4R_CWarriorBehavior_Accepts(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              game::simulation::ObjectBase *entry); /* 0x47D3B0 (ret 8) */
bool CC_THISCALL S4R_CWarriorBehavior_InReach(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              uint32_t targetId); /* 0x47B570 (ret 8) */
bool CC_STDCALL S4R_CWarriorBehavior_BlockFlagForPlayer(const game::simulation::ObjectBase *obj); /* 0x47B510 (ret 4) */
bool CC_STDCALL S4R_CWarriorBehavior_BlockInfluenceAboveTeam(const game::simulation::ObjectBase *obj); /* 0x47B4C0 (ret 4) */
void CC_CDECL S4R_CWarriorBehavior_InitRecordTable(); /* 0x47A5F0 (entry 0x47A5E0; cdecl, no arguments; ret 0) */

/* the record handlers (CWarriorBehavior_Search.cpp): ret 4 with one stack argument, ret 8 with two */
uint8_t CC_THISCALL S4R_CWarriorBehavior_AlwaysSearches(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_CWarriorBehavior_NeverKeepsTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId);
uint8_t CC_THISCALL S4R_CWarriorBehavior_KeepsTargetOrPatient(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindRangedTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindRangedOrFlyingTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearPatientOrTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindNearBuildingOrRanged(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindAdjacentBuilding(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarOrFlyingTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarPatientOrTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarBuildingOrTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindFarBuilding(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos);
int32_t CC_THISCALL S4R_CWarriorBehavior_FindSecondFarTarget(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t *outPos); /* 0x47CE60 (ret 8) */
int32_t CC_CDECL S4R_CWarriorBehavior_FindBuildingTarget(game::simulation::ObjectBase *settler, int32_t radius, int32_t reach, uint32_t classFilter, uint32_t *outPos); /* 0x47C6D0 */
uint8_t CC_CDECL S4R_CWarriorBehavior_RateApproachCells(int32_t x, int32_t y, int32_t reach, game::simulation::ObjectBase *building, int32_t *best, uint32_t *outPos); /* 0x47C7A0 */

#endif
