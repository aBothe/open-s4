/* game/roles/buildings/CDarkTempleRole.hpp - the dark temple's building role (RTTI CDarkTempleRole, vtable 0x5C540C), see
   game/roles/IBuildingRole.hpp for the shared layer. The object is 0x1B4 bytes at least (the last field is at +0x1B0; the
   factory is not found yet, so the size is not confirmed).
   Rebuilt here: the type id (slot 0), the scalar deleting destructor (slot 2) and its body 0x42E960, the footprint setter
   (slot 7, 0x42EC30), the constant slots 10, 11, 13, 14, 28, and the empty slots 17, 22, 23.
   Rebuilt: the dump (slot 1, 0x42EAF0). Still original (see the .cpp): the constructor (0x42E7F0) and the stream constructor (0x42E9A0),
   Also rebuilt: slot 3 (0x42ED30), slot 5 (0x42F540, the base step and the building image), slot 6 (0x42EC90, the reset) and
   slot 19 (0x42F440).
   The base slots (4, 8, 9, 12, 15, 16, 18, 20, 21, 24 to 27, 29 to 31) are the IBuildingRole ones. */
#ifndef S4R_CDARKTEMPLEROLE_HPP
#define S4R_CDARKTEMPLEROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CDarkTempleRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
class ObjectBase;
}
}

namespace game {
namespace roles {
namespace buildings {

class CDarkTempleRole final : public IBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CDarkTempleRole() {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void RunStep(game::simulation::CBuilding *building) override { Slot3(reinterpret_cast<game::simulation::ObjectBase *>(building)); }
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetTypeEntry(reinterpret_cast<game::simulation::CBuilding *>(object)); }
    uint8_t VirtualSlot10() override { return ReturnTrueSlot10() ? 1 : 0; }
    uint8_t VirtualSlot11() override { return ReturnTrueSlot11() ? 1 : 0; }
    uint32_t VirtualSlot13(int32_t value) override { return static_cast<uint32_t>(ReturnFalseSlot13(static_cast<int>(value))); }
    uint32_t VirtualSlot14(int32_t value) override { return static_cast<uint32_t>(ReturnFalseSlot14(static_cast<int>(value))); }
    uint32_t VirtualSlot17(uint32_t value) override { NoOpSlot17(static_cast<int>(value)); return 0; }
    uint8_t VirtualSlot19(game::simulation::ObjectBase *object, uint32_t id) override { return Slot19(object, id) ? 1 : 0; }
    void VirtualSlot22(game::simulation::ObjectBase *object, int32_t value) override { NoOpSlot22(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(value)); }
    uint32_t HandleEvent(game::simulation::ObjectBase *object, game::tasks::CEntityEvent *event) override { NoOpSlot23(static_cast<int>(reinterpret_cast<uintptr_t>(object)), static_cast<int>(reinterpret_cast<uintptr_t>(event))); return 0; }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::darkTempleRole; } /* the role's type id (slot 0) */
    /* 0x42E900 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628AA4) */
    int TypeId() override;

    /* 0x42E8F0 (thiscall, no arguments; ret 0): virtual slot 28, the dark temple's kind number (0x12). The name is a guess from
       the slot's use: nothing in the rebuilt code reads it */
    int Kind();

    /* 0x42E940 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs Destruct;
       with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). Returns the object. */
    CDarkTempleRole *ScalarDeleting(unsigned flags);

    /* 0x42E960 (thiscall, no arguments; ret 0): the destructor body. Frees the int list at +0x1A8, clears its three pointers and
       stores the vptr of IBuildingRole (0x5C4244). */
    ~CDarkTempleRole() override;

    /* 0x42E9A0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
       runs first; the unwind action of the rest (state 0) is the base vptr store (0x41D840). See the .cpp */
    CDarkTempleRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x42E7D0 (thiscall, no arguments; ret 0; returns this): the constructor of a new dark temple (the base 0x428D10, the vptr 0x5C540C,
       the mode byte 0 and the vector pointers, then the one-time index and entry tables; CDarkTempleRole_Construct.cpp) */
    explicit CDarkTempleRole(Created created);

    /* 0x42EAF0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x429070, IBuildingRole::Dump),
       then " 1 ", the six counters (+0x180), the fields +0x198, +0x19C and +0x1A0 (ints), the count of the int vector at +0x1A8
       (unsigned; 0 when the vector is null) and each of its ints. */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x42F540 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. See the .cpp */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x42ED30 (thiscall, one argument: the object; ret 4): virtual slot 3. Clears bit 0x800000 of the object's flags when it is
       set, else bit 0x200000. Runs 0x42EEE0 on the object. Then, when the item vector is not empty: the last item (an object id)
       gets the role's typeKey as its position, the cell word table (0x681E08) gets the role's targetId at typeKey, the object
       gets bit 0x100 and its slot 28 gets the goal table's answer (kind and type); the vector loses its last item (the copy
       loop moves nothing). Then 0x42EFF0 on the object, 0x42F650 on the object and RegisterForLogicUpdate(0x1F). The
       original's eax at the ret is the one of 0x4767E0 (inside RegisterForLogicUpdate) and is not ported. */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x42EFF0 (thiscall, one argument: the temple object; ret 4; not virtual; no caller reads eax): called by slot 3. Enemy
       settlers on the temple's land around it are cursed at random; how many and how far grows with the number of the player's
       buildings of type 0x31. The name is a guess. */
    void CurseEnemies(game::simulation::ObjectBase *obj);

    /* 0x42F360 (four arguments, ret 0x10; ecx is not read, so static): min(count * 3, 40) effects 0x4E at random cells of the
       ring table tableIdx around (x, y); every count-th one has the parameter 0x30. The name is a guess. */
    static void SpawnCurseSparks(int32_t count, int32_t x, int32_t y, uint32_t tableIdx);

    /* 0x42F440 (thiscall, two arguments: the object and an id; ret 8; returns true): virtual slot 19. The object of the id has
       the type 0x34, 0x35 or 0x37; other types change nothing. 0x37 and 0x35 clear bit 0x100 of the object's flags and kill
       it (0x476070 with the id and 0); 0x35 first calls the AI manager's slot 12 with the owner player. 0x37 first adds one
       to removedType37Count. "The object" here is the one of the id. 0x34 clears the cell word of that object's cell (0x681E08), copies
       the argument's position into it and inserts the id into the vector at +0x1A4. 0x35 and 0x37 call 0x42A660 (the argument
       and the id) before their kill. */
    bool Slot19(game::simulation::ObjectBase *obj, uint32_t id);

    /* 0x42EC90 (thiscall, one argument: the object; ret 4): virtual slot 6. The base step 0x42A160, then byte +0x1D is set to 1,
       the key at +0x17C is the building's first point (+0x48) plus 0x10001, the six counters, +0x198, +0x1A0 are cleared, +0x19C
       is set to -1024, the list end is set to its begin (the original copy loop is empty), and 0x470C70(obj, 0x1F) runs. */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x42EC30 (thiscall, one argument: the building; ret 4): virtual slot 7. Sets the building type entry at +0x178 (the table at
       0x68CFB0; the index is 83 times the low nibble of the building's byte at +0x20, plus its word at +0x0C; an entry is 848 bytes)
       and the key at +0x17C from the building's first point (+0x48). */
    void SetTypeEntry(game::simulation::CBuilding *building);

    /* 0x42EEE0 (thiscall, one argument: the object; ret 4; not virtual): picks an index of the six counters from +0x198 and
       spends one unit of the player's counter for it; returns the original's eax at each exit (see the .cpp) */
    uint32_t ChooseAndSpendCounter(game::simulation::ObjectBase *obj);

    /* 0x42F630 (thiscall, one argument: the building; ret 4; not virtual): 0x42EE30 for the building's player and the kinds 0x35
       and 0; returns its eax */
    uint32_t SearchPlayerKind35(game::simulation::ObjectBase *building);

    /* 0x42E610 (thiscall, two arguments: the building and the settler id; ret 8; not virtual): the building's virtual slot 29 (0x74)
       gets the settler id (the call that GiveOwnIdTo makes; the callee cleans its argument), then counters[3] (+0x18C) goes up by
       one. Returns the new counter (the original's eax); SettlerTakesBuilding does not read it. */
    int32_t CountVisit(game::simulation::ObjectBase *building, uint32_t settlerId);

    /* 0x42EE30 (thiscall, three arguments: the player, the kind and the flag; ret 0xC; not virtual): places a settler of the kind at
       the cell of typeKey (+0x17C, x low word, y high word). The cell's object word selects a record at 0x9040FC; its low word is the
       key. IsPlaceable (0x457D50; x, y and 0) decides; when it is false, FindPlaceNear (0x457DE0: x and y by pointer,
       the key, 0x22) decides, and false there returns 0. Then CSettlers::AddSettler (0x4551D0) with (x, y, player, kind, flag). Its
       eax is the result (the caller SearchPlayerKind35 returns it). */
    uint32_t PlaceSettler(uint32_t player, uint32_t kind, uint32_t flag);

    /* 0x457D50 (stdcall, three stack arguments: x, y and owner; ret 0xC; the answer is al; static): the cell (x, y) is on the map
       (both coordinates below the width), is not blocked (bit 0 of CellFlags) and has no cell word. An owner other than 0 must be
       the owning player of the cell's tile (the territory word of the cell, TileRecord::OwningPlayer). */
    static bool IsPlaceable(uint32_t x, uint32_t y, uint32_t owner);

    /* 0x457DE0 (stdcall, four stack arguments: x and y by pointer, key and mask; ret 0x10; the answer is al; static): the ring of
       CellOffsetTable steps 0 .. NeighbourLastStep() is tried from (*x, *y); a cell with no bit of mask | 1 in its flags, no cell
       word, and the sector of its tile equal to key is taken and written to *x and *y. A key of -1 means the sector of the start
       cell's tile (TileIds). A key that is not positive (signed) gives false. */
    static bool FindPlaceNear(uint32_t *x, uint32_t *y, uint32_t key, uint32_t mask);

    /* 0x42F650 (stdcall-like, one argument: the object; ret 4; static): the settlers of the object's player (kind 0x37) get the
       virtual calls described in the .cpp; returns the original's eax */
    static uint32_t NotifyOwnerSettlers(game::simulation::ObjectBase *obj);

    /* 0x42F580 (thiscall, two arguments: the index, 1 to 0x42, and the value; ret 8; void; not virtual). The byte table at
       0x72C2E4 gives the counter k of the index (0 means none). The value 10000 and more loses 10000 and resets the counter; -100
       and less resets it; 100 and more sets it to 100; otherwise the counter (100 at most) gets the value added, is clamped to 0
       below and to 99 from 100 on. See the .cpp */
    void UpdateCounter(int32_t index, int32_t value);

    /* 0x42E910 and 0x42E920 (thiscall, no arguments; ret 0): virtual slots 10 and 11, return true (mov al, 1) */
    bool ReturnTrueSlot10();
    bool ReturnTrueSlot11();

    /* 0x42E8B0 and 0x42E8C0 (thiscall, one argument; ret 4): virtual slots 13 and 14, return false */
    bool ReturnFalseSlot13(int unused);
    bool ReturnFalseSlot14(int unused);

    /* 0x42E8D0 (thiscall, one argument; ret 4): virtual slot 17, empty */
    void NoOpSlot17(int unused);

    /* 0x42E8E0 and 0x42E930 (thiscall, two arguments; ret 8): virtual slots 22 and 23, empty */
    void NoOpSlot22(int a, int b);
    void NoOpSlot23(int a, int b);

    /* the fields after the base (IBuildingRole ends at 0x178) */
    ::game::buildings::BuildingFootprint *typeEntry;        /* +0x178: the building type's entry of the table at 0x68CFB0 (set by SetTypeEntry) */
    uint32_t  typeKey;          /* +0x17C: the key from the building's first point (set by SetTypeEntry, see the .cpp) */
    int32_t   counters[6];      /* +0x180: six counters, cleared by slot 6 (not rebuilt); printed by the dump */
    /* the three ints below are named from the rebuilt code (the evidence is in the .cpp): the cursor of the six counters
       (the search starts there and a failed spend keeps it), the tick of the last spend of counter 1 (a 30-tick wait),
       and the count of the type 0x37 objects that Slot19 removes */
    int32_t   counterCursor;         /* +0x198: cleared by slot 6 (not rebuilt); printed by the dump */
    int32_t   counterOneSpentTick;   /* +0x19C: set to -1024 by slot 6 (not rebuilt); printed by the dump */
    int32_t   removedType37Count;    /* +0x1A0: cleared by slot 6 (not rebuilt); printed by the dump, counted by slot 19 */
    uint8_t   mode;             /* +0x1A4: the std::allocator byte of the int vector (the stream constructor stores 0, see ConstructForLoad) */
    uint8_t   pad1A5[3];
    int32_t  *itemsBegin;       /* +0x1A8: a vector of ints (begin, end and capacity); freed by the destructor body */
    int32_t  *itemsEnd;         /* +0x1AC */
    int32_t  *itemsCap;         /* +0x1B0 */
};

static_assert(offsetof(CDarkTempleRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CDarkTempleRole, typeKey) == 0x17C, "typeKey");
static_assert(offsetof(CDarkTempleRole, counters) == 0x180, "counters");
static_assert(offsetof(CDarkTempleRole, counterCursor) == 0x198, "counterCursor");
static_assert(offsetof(CDarkTempleRole, counterOneSpentTick) == 0x19C, "counterOneSpentTick");
static_assert(offsetof(CDarkTempleRole, removedType37Count) == 0x1A0, "removedType37Count");
static_assert(offsetof(CDarkTempleRole, mode) == 0x1A4, "mode");
static_assert(offsetof(CDarkTempleRole, itemsBegin) == 0x1A8, "itemsBegin");
static_assert(offsetof(CDarkTempleRole, itemsEnd) == 0x1AC, "itemsEnd");
static_assert(offsetof(CDarkTempleRole, itemsCap) == 0x1B0, "itemsCap");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CDarkTempleRole_TypeId(game::roles::buildings::CDarkTempleRole *self);
int CC_THISCALL S4R_CDarkTempleRole_Kind(game::roles::buildings::CDarkTempleRole *self);
game::roles::buildings::CDarkTempleRole *CC_THISCALL S4R_CDarkTempleRole_ScalarDeleting(game::roles::buildings::CDarkTempleRole *self, unsigned flags);
void CC_THISCALL S4R_CDarkTempleRole_Destruct(game::roles::buildings::CDarkTempleRole *self);
void CC_THISCALL S4R_CDarkTempleRole_Dump(game::roles::buildings::CDarkTempleRole *self, void *stream);
void CC_THISCALL S4R_CDarkTempleRole_SetTypeEntry(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building);
uint8_t CC_THISCALL S4R_CDarkTempleRole_ReturnTrueSlot10(game::roles::buildings::CDarkTempleRole *self);
uint8_t CC_THISCALL S4R_CDarkTempleRole_ReturnTrueSlot11(game::roles::buildings::CDarkTempleRole *self);
bool CC_STDCALL S4R_CDarkTempleRole_IsPlaceable(uint32_t x, uint32_t y, uint32_t owner); /* 0x457D50 */
bool CC_STDCALL S4R_CDarkTempleRole_FindPlaceNear(uint32_t *x, uint32_t *y, uint32_t key, uint32_t mask); /* 0x457DE0 */
uint8_t CC_THISCALL S4R_CDarkTempleRole_ReturnFalseSlot13(game::roles::buildings::CDarkTempleRole *self, int unused);
uint8_t CC_THISCALL S4R_CDarkTempleRole_ReturnFalseSlot14(game::roles::buildings::CDarkTempleRole *self, int unused);
void CC_THISCALL S4R_CDarkTempleRole_NoOpSlot17(game::roles::buildings::CDarkTempleRole *self, int unused);
void CC_THISCALL S4R_CDarkTempleRole_NoOpSlot22(game::roles::buildings::CDarkTempleRole *self, int a, int b);
void CC_THISCALL S4R_CDarkTempleRole_NoOpSlot23(game::roles::buildings::CDarkTempleRole *self, int a, int b);
void CC_THISCALL S4R_CDarkTempleRole_StepAndDraw(game::roles::buildings::CDarkTempleRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x42F540 */
void CC_THISCALL S4R_CDarkTempleRole_Slot6(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj); /* 0x42EC90 */
void CC_THISCALL S4R_CDarkTempleRole_UpdateCounter(game::roles::buildings::CDarkTempleRole *self, int32_t index, int32_t value); /* 0x42F580 */
void CC_THISCALL S4R_CDarkTempleRole_CurseEnemies(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj); /* 0x42EFF0 */
void CC_STDCALL S4R_CDarkTempleRole_SpawnCurseSparks(int32_t count, int32_t x, int32_t y, uint32_t tableIdx); /* 0x42F360 (ret 0x10) */
void CC_THISCALL S4R_CDarkTempleRole_Slot3(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj); /* 0x42ED30 */
uint8_t CC_THISCALL S4R_CDarkTempleRole_Slot19(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj, uint32_t id); /* 0x42F440 */
uint32_t CC_THISCALL S4R_CDarkTempleRole_ChooseAndSpendCounter(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj); /* 0x42EEE0 */
uint32_t CC_THISCALL S4R_CDarkTempleRole_SearchPlayerKind35(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *building); /* 0x42F630 */
uint32_t CC_STDCALL S4R_CDarkTempleRole_NotifyOwnerSettlers(game::simulation::ObjectBase *obj); /* 0x42F650 (stdcall, ret 4) */
int32_t CC_THISCALL S4R_CDarkTempleRole_CountVisit(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *building, uint32_t settlerId); /* 0x42E610 (ret 8) */
uint32_t CC_THISCALL S4R_CDarkTempleRole_PlaceSettler(game::roles::buildings::CDarkTempleRole *self, uint32_t player, uint32_t kind, uint32_t flag); /* 0x42EE30 (ret 0xC) */
game::roles::buildings::CDarkTempleRole *CC_THISCALL S4R_CDarkTempleRole_ConstructForLoad(game::roles::buildings::CDarkTempleRole *self, void *stream); /* 0x42E9A0 (ret 4) */
game::roles::buildings::CDarkTempleRole *CC_THISCALL S4R_CDarkTempleRole_Construct(game::roles::buildings::CDarkTempleRole *self); /* 0x42E7D0 (ret 0) */

#endif
