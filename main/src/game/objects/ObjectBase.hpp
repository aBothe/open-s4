/* game/objects/ObjectBase.hpp - the base of the objects of the shared object table (no class of its own in the original:
   a guess from the constructor 0x4724C0, vtable 0x5CBEE0). The walkers and the animals start with this part too. */
#ifndef S4R_OBJECTBASE_HPP
#define S4R_OBJECTBASE_HPP

#include "msvc6.h"
#include "game/RaceKind.hpp"
#include "msvc6_stream.h"
#include "game/simulation/ObjectProperties.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/SettlerKind.hpp"
#include "game/objects/VehicleKind.hpp"
#include "game/objects/AnimalKind.hpp"
#include "game/objects/DecoKind.hpp"
#include "game/BuildingKind.hpp"
#include "msvc6_vector.h"
#include "game/tasks/CEntityEvent.hpp"
#include "WrapperTrace.hpp"

namespace game::ai::taskforce {
class CAITaskForceMember;
}

namespace game::simulation {

struct DrawRecord;

class ObjectBase {
public:
    /* The virtual table, in the order of the original's (IEntity, 0x5CBEE0, 25 slots; bodies in ObjectBase_Slots.cpp).
       IAnimatedEntity adds slots 25 to 27, IDecoObject slot 28. The classes that are not converted yet do not override:
       they write their vtable of the binary over the vptr (StoreExeVtable), and these calls go through it. */
    virtual int SaveClassId();                              /* 0: the class word a save writes (StampValue, 0x40C510) */
    virtual void WriteSaveRecord(msvc6::OStream &stream);   /* 1: Save, 0x472720 */
    virtual ~ObjectBase() {}                                /* 2: the deleting destructor (0x472550) */
    virtual void ClearSelectionMarks();                     /* 3: 0x472840 */
    virtual void EntitySlot4();                             /* 4: 0x40D6D0 */
    virtual DrawRecord *UpdateImage();                      /* 5: the draw record; pure in the original */
    virtual unsigned ApplyHealing(int amount);              /* 6: 0x472890 */
    virtual void ApplyAttack(int first, int value);         /* 7: 0x472910 */
    virtual void ApplyDamage(int amount);                   /* 8: 0x4728D0 */
    virtual void EntitySlot9(int value);                    /* 9: 0x40D6E0 */
    virtual unsigned HitPoints();                           /* 10: 0x472A60 */
    virtual unsigned EntitySlot11();                        /* 11: 0x472A50 */
    virtual void EntitySlot12(int first, int second);       /* 12: 0x472950 */
    virtual void PlaceAt(int position);                     /* 13: 0x472960 */
    virtual void TakeOffMap();                              /* 14: 0x4729B0 */
    virtual unsigned EntitySlot15();                        /* 15: 0x40D6F0 */
    virtual void EntitySlot16(int value);                   /* 16: 0x472A00 */
    virtual void EntitySlot17(int first, int second);       /* 17: 0x472A10 */
    virtual unsigned EntitySlot18(int value);               /* 18: 0x472A20 */
    virtual void RegisterCellIfFlagged();                   /* 19: 0x472A70 */
    virtual uint32_t ReceiveEvent(void *event);             /* 20: 0x472540 */
    virtual unsigned EntitySlot21();                        /* 21: 0x40D700 */
    virtual unsigned EntitySlot22(int value);               /* 22: 0x40D710 */
    virtual unsigned EntitySlot23(int value);               /* 23: 0x40D720 */
    virtual unsigned EntitySlot24(int value);               /* 24: 0x40D730 */

    /* the object's memory is the game's */
    static void operator delete(void *block) { game_delete(block); }

    /* for the classes that still use a vtable of the binary: the vptr is written and read as the original does */
    void StoreExeVtable(const void *vtable) { __builtin_memcpy(static_cast<void *>(this), &vtable, sizeof(vtable)); }
    void StoreExeVtable(uint32_t address) { StoreExeVtable(reinterpret_cast<const void *>(address)); }
    void *VtablePointer() const
    {
        void *vtable;
        __builtin_memcpy(&vtable, static_cast<const void *>(this), sizeof(vtable));
        return vtable;
    }

    /* +0x00 up to the fields as the registry's view (ObjectProperties.hpp) */
    ObjectProperties &Properties() { return *reinterpret_cast<ObjectProperties *>(this); }

    /* 0x4724C0 (thiscall, one argument: the id): the fields, the vtable, and the registration in the object table
       (serial number set) */
    ObjectBase *Construct(int id);

    /* 0x470C70 (thiscall, one argument; ret 4): the dword at +0x30 gets the object manager's answer for (arg, id) */
    void RegisterForLogicUpdate(int arg);

    /* 0x470CA0 (thiscall, no arguments): the object manager's 0x476940 releases the task at +0x30, then +0x30 = -1 */
    void UnregisterFromLogicUpdate();

    /* 0x4729F0 (fastcall: the object in ecx; ret 0): the object's slot 14 (UnregisterAndHold) unless its flag 0x8000
       (the dword at +0x14) is set */
    void UnregisterUnlessHeld();

    /* 0x472930 (thiscall, no arguments; ret 0): the cell index of the position (+0x18: x low word, y high word) */
    unsigned CellIndex();

    /* 0x472720 (thiscall, one argument: the stream; ret 4): virtual slot 1, the object's record in a save (ObjectBase_Save.cpp) */
    void Save(msvc6::OStream &stream);

    /* 0x472610 (thiscall, one argument: the stream; ret 4): the loader constructor, the reverse of Save (ObjectBase_Load.cpp):
       id, word0C, pos, then the bytes health, kind and playerAndRace, field14 and serial; the object is registered in the table
       without a new serial (0x475FE0 with flag 0). Returns this. */
    ObjectBase *Load(void *stream);

    /* 0x472850 (thiscall, one argument; ret 4): aiMember gets the new owned object; the old one is released (0x507EE0) and freed
       (ObjectBase_Members.cpp) */
    void ReplaceAiMember(ai::taskforce::CAITaskForceMember *value);

    /* 0x454700 (thiscall on this, one argument: the object index; ret 4; not virtual): the object at the index gets this object's
       id (the word at +0x08) through its virtual slot 29 (0x74); returns the eax of that call (ObjectBase_Events.cpp). */
    uint32_t GiveOwnIdTo(uint32_t objectIndex);

    /* the class's vtable in the binary */
    static void *Vtable() { return reinterpret_cast<void *>(0x005CBEE0u); }
    /* the global that slot 0 (StampValue) returns */
    static int &Stamp() { static int stamp; return stamp; } /* 0x6829F0 */
    /* the attacker of the damage that is being dealt: NotifyWithValue (slot 7) sets it around SubHealth (slot 8), which gives it
       to CMapObjectMgr::Kill; 0 otherwise */
    static int &Attacker() { static int attacker; return attacker; } /* 0x732F68 */

    /* 0x472A30 (thiscall, no arguments; ret 0): the object manager at 0x62C8DC gets this object's id in its slot 7
       (ObjectBase_Members.cpp; the callers are the role release paths) */
    void ReleaseIdInManager();

    /* the virtual slots (ObjectBase_Slots.cpp); slot 1 is the object's Save, kept original, slot 5 a CRT thunk */
    /* 0x408740 (thiscall, one argument: the stream; ret 4): the stamp of an object in a save: slot 0 (StampValue, through the
       vtable), then a space, that value as an unsigned int (the import 0x5C14E4), and a space. The saves of other classes (the ecosector, the roles, CEntityTask)
       call it on objects that are not ObjectBase too; it only uses the vtable. */
    void WriteStamp(msvc6::OStream &stream);
    int StampValue();                                   /* 0x40C510, slot 0 */
    ObjectBase *ScalarDeleting(unsigned flags);         /* 0x472550, slot 2 */
    void Destruct();                                    /* 0x472570, the destructor body */
    void ClearFlagBits9And10();                         /* 0x472840, slot 3 */
    void NoOp();                                        /* 0x40D6D0, slot 4 */
    unsigned AddHealth(int amount);                     /* 0x472890, slot 6 */
    __attribute__((noinline)) void NotifyWithValue(int first, int value);         /* 0x472910, slot 7 */
    void SubHealth(int amount);                         /* 0x4728D0, slot 8 */
    void NoOp4(int unused);                             /* 0x40D6E0, slot 9 */
    unsigned GetHealth();                               /* 0x472A60, slot 10 */
    unsigned ReturnZero();                              /* 0x472A50, slot 11 */
    void NoOp8(int a, int b);                           /* 0x472950, slot 12 */
    __attribute__((noinline)) void SetPosAndRegister(int p);                      /* 0x472960, slot 13 */
    __attribute__((noinline)) void UnregisterAndHold();                           /* 0x4729B0, slot 14 */
    /* 0x526010 (cdecl, the CWalking registration): unregister if listed, then register at +0x18. The cell-list header
       (+0x18 position, +0x1C links) is the same in ObjectBase and CWalking, so the settlers register through here. */
    void Reregister();
    unsigned ReturnZero15();                            /* 0x40D6F0, slot 15 */
    void NoOp4b(int unused);                            /* 0x472A00, slot 16 */
    void NoOp8b(int a, int b);                          /* 0x472A10, slot 17 */
    unsigned ReturnZero4(int unused);                   /* 0x472A20, slot 18 */
    void RegisterIfFlag25();                            /* 0x472A70, slot 19 */
    void NoOp4c(int unused);                            /* 0x472540, slot 20 */
    unsigned ReturnZero21();                            /* 0x40D700, slot 21 */
    unsigned ReturnZero22(int unused);                  /* 0x40D710, slot 22 */
    unsigned ReturnZero23(int unused);                  /* 0x40D720, slot 23 */
    unsigned ReturnZero24(int unused);                  /* 0x40D730, slot 24 */
    /* slot 25, LogicUpdate (the game's trace says so): the object's work of one tick. ObjectBase has none (the slot is pure in
       IMovingEntity); CMapObjectMgr::LogicUpdate calls it for each object on the tick's list. The classes: CAnimal 0x4138E0,
       CDecoObject 0x40DAF0 (nothing), CSettler 0x454510, CBuilding 0x4203B0, the vehicles 0x46A1C0, CManakopter 0x46FEC0, CPile
       0x419D10, CStone 0x412A00, CTree 0x412FB0. */
    void CallLogicUpdate() { reinterpret_cast<void (CC_THISCALL *)(ObjectBase *)>(VFUNC(this, 25))(this); }

    /* slot 8, SubHealth, or the class's override of it */
    void CallSubHealth(int amount) { ApplyDamage(amount); }

    /* virtual slot dispatch by hook name (the rebuilt body of the same slot keeps the plain name, so the wrapper takes the Run
       prefix): slot 0 StampValue, 2 the deleting destructor (flags: 1 deletes), 4 NoOp, 9 NoOp4, 10 GetHealth, 15 ReturnZero15,
       19 RegisterIfFlag25, 20 the event entry (PostEvent in the vehicles and buildings, NoOp4c in ObjectBase), 21 ReturnZero21 */
    int CallStampValue() { return SaveClassId(); }
    void CallScalarDeleting(unsigned flags)
    {
        if ((flags & 1) != 0)
            delete this;
        else
            this->~ObjectBase();
    }
    void CallNoOp() { EntitySlot4(); }
    void CallNoOp4(int unused) { EntitySlot9(unused); }
    unsigned CallGetHealth() { return HitPoints(); }
    unsigned CallSlot15() { return EntitySlot15(); }
    void CallRegisterIfFlag25() { RegisterCellIfFlagged(); }
    uint32_t CallPostEvent(void *event) { return ReceiveEvent(event); }
    unsigned CallReturnZero21() { return EntitySlot21(); }

    /* the settler's slots (the vtable of CSettler, 0x5C8238), called by the roles on a settler: slot 6 AddHealthCapped (thiscall,
       one argument; ret 4), slot 13 SetPosAndRegister (ret 4), slot 14 UnregisterAndHold (ret 0), slot 28 SetGoal (thiscall, two
       arguments: the goal result, the word; ret 8). Named Call<Name> where the rebuilt body of the same name is a CSettler method. */
    void CallAddHealthCapped(int32_t amount) { ApplyHealing(amount); }
    void CallSetPosAndRegister(int32_t value)
    {
        S4R_COUNT_WRAPPER(ObjectBase_SetPosAndRegister);
        if (S4R_WRAPPER_VIRTUAL(ObjectBase_SetPosAndRegister))
            PlaceAt(value);
        else
            SetPosAndRegister(value);
    }
    void CallUnregisterAndHold()
    {
        S4R_COUNT_WRAPPER(ObjectBase_UnregisterAndHold);
        if (S4R_WRAPPER_VIRTUAL(ObjectBase_UnregisterAndHold))
            TakeOffMap();
        else
            UnregisterAndHold();
    }
    /* vtable slot 16 (the release notification of an object: NoOp4b in ObjectBase, NotifyObjectReleased in the vehicles;
       thiscall, one argument: the id; ret 4). The roles call it on the objects of the object table with the settler's id. */
    void CallNotifyObjectReleased(int id) { EntitySlot16(id); }
    void CallSetGoal(int goal, unsigned word) { reinterpret_cast<void (CC_THISCALL *)(ObjectBase *, int, unsigned)>(VFUNC(this, 28))(this, goal, word); }
    /* vtable slot 7 (NotifyWithValue, 0x472910; thiscall, two stack arguments; ret 8): one body in the family (vtcmp) */
    void CallNotifyWithValue(uint32_t first, uint32_t value) /* slot 7: the only body */
    {
        S4R_COUNT_WRAPPER(ObjectBase_NotifyWithValue);
        if (S4R_WRAPPER_VIRTUAL(ObjectBase_NotifyWithValue))
            ApplyAttack(static_cast<int>(first), static_cast<int>(value));
        else
            NotifyWithValue(static_cast<int>(first), static_cast<int>(value));
    }
    /* vtable slot 14 (UnregisterAndHold; thiscall, no arguments; ret 0): one body in the family (vtcmp), so it is called directly */
    void CallUnregisterAndHoldVirtual() /* slot 14: the only body (vtcmp DIRECT) */
    {
        S4R_COUNT_WRAPPER(ObjectBase_UnregisterAndHoldVirtual);
        if (S4R_WRAPPER_VIRTUAL(ObjectBase_UnregisterAndHoldVirtual))
            TakeOffMap();
        else
            UnregisterAndHold();
    }
    /* vtable slot 27 (HandleEvent; thiscall, one stack argument (the event); ret 4): the entity's pending event goes to the handler */
    void CallHandleEvent(game::tasks::CEntityEvent *event) { reinterpret_cast<void (CC_THISCALL *)(ObjectBase *, game::tasks::CEntityEvent *)>(VFUNC(this, 27))(this, event); }

    /* 0x470CD0 (thiscall, no arguments; ret 0; named after the game's trace line): the events of the event vector are taken off
       the front one by one, bit 31 of field14 is cleared, the trace line is written and slot 27 (HandleEvent) gets the event.
       True when the last handler left bit 31 clear; false when there was no event. The vector is at +0x34 in MovingEntity
       (`events`), CBuilding (`events`) and CPile (whose first byte is its amountLow); ObjectBase itself ends at 0x24, so the
       function reads it by that offset, as the original does for all three. ObjectBase_Events.cpp */
    bool ConvertEventIntoGoal();

    /* +0x30: the update list of CMapObjectMgr the object is in, -1 for none. Past ObjectBase: MovingEntity (logicUpdateSlot),
       CBuilding and CPile (managerAnswer) and CDecoObject hold it at the same offset, and the shared functions read it here. */
    int &LogicUpdateSlot() { return *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(this) + 0x30); }

    /* the flag dword. HasFlag: any of the bits is set; HasNoFlag: none is. */
    bool HasFlag(ObjectFlags f) const { return (flags & f) != ObjectFlags{}; }
    bool HasNoFlag(ObjectFlags f) const { return (flags & f) == ObjectFlags{}; }
    void AddFlag(ObjectFlags f) { flags |= f; }
    void RemoveFlag(ObjectFlags f) { flags &= ~f; }
    /* the low nibble of the flags; the meaning of the values is not known */
    ObjectClass FlagClass() const { return ClassOf(flags); }

    /* playerAndRace in halves: the owning player, and the race */
    unsigned Player() const { return playerAndRace >> 4; }
    RaceKind Race() const { return static_cast<RaceKind>(playerAndRace & 0x0F); }
    void SetPlayer(unsigned player) { playerAndRace = static_cast<uint8_t>((player << 4) | (playerAndRace & 0x0F)); }
    void SetRace(RaceKind race)
    {
        playerAndRace = static_cast<uint8_t>((playerAndRace & 0xF0) | static_cast<uint8_t>(race));
    }
    static constexpr uint32_t kNotListed = 0xFFFF;
    bool IsListed() const { return cellLinks != kNotListed; }

    /* The fields, after the vptr. The registry view (Properties, ObjectProperties.hpp) is the same bytes, so a settler or
       an animal can be handed to the registry as its header (ObjectProperties.hpp lists which of these bytes CWalking uses
       for another meaning: SHARED BY TWO TYPES). */
    int       serial;     /* +0x04: set by the registration */
    uint16_t  id;         /* +0x08 */
    ObjectKind kind;      /* +0x0A: the object's kind (see ObjectKind) */
    /* +0x0C: the type within `kind`. Use the view of the object's kind; `type` is for code that does not depend on
       it (table indexes, save and load, calls into the original). A building's vehicle halls and shipyards of the
       tribes are stored as Vehiclehall and Shipyard; its exact type is CBuilding::buildingType */
    union {
        uint16_t     type;
        SettlerKind  settlerKind;
        BuildingKind buildingKind;
        VehicleKind  vehicleKind;
        AnimalKind   animalKind;
        DecoKind     decoKind;
    };
    ai::taskforce::CAITaskForceMember *aiMember; /* +0x10: the object's AI record, owned (made by 0x508400); null when none */
    ObjectFlags flags;    /* +0x14 */
    map::MapPosition pos;      /* +0x18: the position in whole cells (game/map/MapPosition.hpp) */
    /* +0x1C: the links of the object's cell list (CWalking); together 0xFFFF (kNotListed) when not listed */
    union {
        uint32_t cellLinks;
        struct {
            uint16_t prevId;
            uint16_t nextId;
        };
    };
    uint8_t   playerAndRace; /* +0x20: the owner player (high nibble) and the race (low nibble) */
    /* +0x21: health. A unit's current health. Settlers are capped by the per-type table at 0x72E14A (the
       "Hitpoints" value) and tower doors by the MaxTowerDoorHealth global at 0x72C3E8. Written by SubHealth
       (0x4728D0: the damage, the death handler 0x476070 at zero) and AddHealth (0x472890); read by GetHealth
       (0x472A60, the script's GetHealth command reads it for vehicles). Trade piles and stones reuse the byte
       as their stock or count (CTradePileRole, the stone's slot 10), so for them it is not health. */
    uint8_t   health;
    uint8_t   pad22[0x24 - 0x22];
};

static_assert(sizeof(ObjectBase) == 0x24, "object base size");
static_assert(offsetof(ObjectBase, id) == 0x08, "id");
static_assert(offsetof(ObjectBase, kind) == 0x0A, "kind");
static_assert(offsetof(ObjectBase, type) == 0x0C, "type");
static_assert(offsetof(ObjectBase, flags) == 0x14, "flags");
static_assert(offsetof(ObjectBase, pos) == 0x18, "pos");
static_assert(offsetof(ObjectBase, serial) == 0x04, "serial: the first member after the vptr");

}

/* the hook entry (thiscall, one argument) */
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_Construct(game::simulation::ObjectBase *self, int id);
uint8_t CC_THISCALL S4R_ObjectBase_ConvertEventIntoGoal(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_RegisterForLogicUpdate(game::simulation::ObjectBase *self, int arg);
void CC_THISCALL S4R_ObjectBase_UnregisterFromLogicUpdate(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_UnregisterUnlessHeld(game::simulation::ObjectBase *self);
unsigned CC_THISCALL S4R_ObjectBase_CellIndex(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_Save(game::simulation::ObjectBase *self, void *stream);
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_Load(game::simulation::ObjectBase *self, void *stream);
void CC_THISCALL S4R_ObjectBase_ReplaceAiMember(game::simulation::ObjectBase *self, game::ai::taskforce::CAITaskForceMember *value);
uint32_t CC_THISCALL S4R_ObjectBase_GiveOwnIdTo(game::simulation::ObjectBase *self, uint32_t objectIndex); /* 0x454700 (ret 4) */
void CC_THISCALL S4R_ObjectBase_ReleaseIdInManager(game::simulation::ObjectBase *self);
int CC_THISCALL S4R_ObjectBase_StampValue(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_WriteStamp(game::simulation::ObjectBase *self, void *stream);
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_ScalarDeleting(game::simulation::ObjectBase *self, unsigned flags);
void CC_THISCALL S4R_ObjectBase_Destruct(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_ClearFlagBits9And10(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_NoOp(game::simulation::ObjectBase *self);
unsigned CC_THISCALL S4R_ObjectBase_AddHealth(game::simulation::ObjectBase *self, int amount);
void CC_THISCALL S4R_ObjectBase_NotifyWithValue(game::simulation::ObjectBase *self, int first, int value);
void CC_THISCALL S4R_ObjectBase_SubHealth(game::simulation::ObjectBase *self, int amount);
void CC_THISCALL S4R_ObjectBase_NoOp4(game::simulation::ObjectBase *self, int unused);
unsigned CC_THISCALL S4R_ObjectBase_GetHealth(game::simulation::ObjectBase *self);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_NoOp8(game::simulation::ObjectBase *self, int a, int b);
void CC_THISCALL S4R_ObjectBase_SetPosAndRegister(game::simulation::ObjectBase *self, int p);
void CC_THISCALL S4R_ObjectBase_UnregisterAndHold(game::simulation::ObjectBase *self);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero15(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_NoOp4b(game::simulation::ObjectBase *self, int unused);
void CC_THISCALL S4R_ObjectBase_NoOp8b(game::simulation::ObjectBase *self, int a, int b);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero4(game::simulation::ObjectBase *self, int unused);
void CC_THISCALL S4R_ObjectBase_RegisterIfFlag25(game::simulation::ObjectBase *self);
void CC_THISCALL S4R_ObjectBase_NoOp4c(game::simulation::ObjectBase *self, int unused);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero21(game::simulation::ObjectBase *self);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero22(game::simulation::ObjectBase *self, int unused);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero23(game::simulation::ObjectBase *self, int unused);
unsigned CC_THISCALL S4R_ObjectBase_ReturnZero24(game::simulation::ObjectBase *self, int unused);
/* 0x44B4D0 (stdcall, one argument: the object; ret 4; returns ax): game::objects::ObjectStoreWordAtAnchor (the name is a guess) */
uint16_t CC_STDCALL S4R_ObjectStoreWordAtAnchor(game::simulation::ObjectBase *obj);
/* 0x459140 (thiscall on the target, two stack arguments: the source object and a record entry index; ret 8; returns al):
   game::objects::WalkNeighbourCallbacks (the name is a guess) */
bool CC_THISCALL S4R_WalkNeighbourCallbacks(game::simulation::ObjectBase *self, game::simulation::ObjectBase *source, int32_t index);

#endif
