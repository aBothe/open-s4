/* game/objects/CManakopter.hpp - the manakopter, a flying unit (vtable 0x5CBBE4, RTTI CManakopter; not the manakopter hall's role).
   Its damage is the virtual slot 8 (0x46FE90): an amount above the global at 0x732C68 takes the excess from the health, a
   smaller one takes 1. The global is not named yet (it is read as an int). */
#ifndef S4R_CMANAKOPTER_HPP
#define S4R_CMANAKOPTER_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6.h"
#include "msvc6_vector.h"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "game/tasks/CEntityEvent.hpp"

namespace msvc6 { class OStream; class IStream; }

namespace game::simulation {

class CManakopter : public ObjectBase {
public:
    /* the dword at 0x732C78: the health takes it when it is below 256 (the name is a guess from that use) */
    static int32_t &HealthSource() { return ::game::ai::config::CAIConfigInt::DTManakopterHitpointsVar().m_value; }
    /* one entry of the settler list at +0x64: 12 bytes (the stride of the delete step's loop). The serial and the id are read
       by Delete; the field at +8 is not read there. */
    struct SettlerEntry {
        uint32_t serial;   /* +0: compared with the settler's serial (ObjectBase::serial) */
        uint32_t id;       /* +4: the settler's id, the index of CObjectList */
        uint32_t field08;  /* +8: not read by Delete (meaning not known) */
    };

    uint8_t      pad24[0x34 - 0x24];
    /* +0x34: the events waiting for the entity (0x18-byte CEntityEvent records; the allocator byte is at +0x34). Only the
       destructor body reads it here: it clears the records and frees the buffer. */
    msvc6::Vector<tasks::CEntityEvent> events;
    uint8_t      pad44[0x48 - 0x44];
    uint32_t     eventValue48;  /* +0x48: the argument of the event sender's slot 9 in Delete (meaning not known) */
    uint16_t     cellX4C;   /* +0x4C: compared with the x of the position by Slot25 (meaning not known) */
    uint16_t     cellY4E;   /* +0x4E: compared with the y of the position by Slot25 (meaning not known) */
    uint16_t     flags50;   /* +0x50: Slot28 clears bit 1 and sets bit 2; Slot25 tests bit 0 (meaning not known) */
    uint8_t      pad52[2];
    ObjectIdList walkers;   /* +0x54: the walker list (12 bytes) */
    uint32_t     listHeader;    /* +0x60: the first field of the settler list; Delete does not read it */
    SettlerEntry *listBegin;    /* +0x64: the settler list's first entry (null when none) */
    SettlerEntry *listEnd;      /* +0x68: the settler list's end (one past the last entry) */
    uint32_t     field6C;       /* +0x6C: zeroed by the destructor body; not read elsewhere (meaning not known) */
    uint32_t     eventValue70;  /* +0x70: the argument of the event sender's slot 9 in Delete (meaning not known) */
    uint32_t     eventValue74;  /* +0x74: the argument of the event sender's slot 9 in Delete (meaning not known) */
    uint32_t     field78;       /* +0x78: not named yet (the debug dump writes it as an int) */
    uint32_t     field7C;       /* +0x7C: not named yet (the debug dump writes it as an int) */
    uint32_t     field80;       /* +0x80: not named yet (the debug dump writes it as an int) */
    int32_t      spriteOffsetX; /* +0x84: signed; the sprite's x offset from its cell (PlayerManacopters reads it; the sender gets it as a float); Slot25 compares it with -10 */
    int32_t      spriteOffsetY; /* +0x88: signed; the sprite's y offset from its cell (negative while it flies: PlayerManacopters lifts the sprite by its negation); Slot25 compares it with -50, -200 and changes it by 5 */
    uint32_t     soundHandle8C; /* +0x8C: the sound that Delete stops second (CSoundManager::StopSample) */
    uint32_t     soundHandle90; /* +0x90: the sound that Delete stops first (CSoundManager::StopSample) */

    /* 0x46FAF0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. IFlyingEntity::Dump (0x46EB10, called on
       this) first, then ' ' 2u ' ', the count of the settler list (unsigned; 12-byte entries from +0x64 to +0x68), each entry
       (serial, id, field08 as int), then +0x70 and +0x74 (unsigned) and the dwords +0x78, +0x7C, +0x80, +0x84, +0x88, +0x8C and
       +0x90 (int). Each item is written as ' ' value ' '. */
    void Dump(msvc6::OStream &stream);

    /* 0x46F6C0 (thiscall, four stack arguments: id, lo, hi, owner; ret 0x10; returns this): the constructor of a manakopter in a block
       from operator new (FlyingEntityBuckets::Spawn, kind 1). The base constructor 0x46E880 (IFlyingEntity::ConstructBase, rebuilt) runs first
       with (id, 0x6E, lo, hi); then the list fields, the vtable, the owner nibble, the event sender's slots 20, 20, 21, 21 and 14, the
       fields 0x78..0x88, the type, the health (the global 0x732C78 capped at 250), the flags, the position (hi << 16) + lo, the sound
       handles -1, then ObjectBase's 0x472A70 (RegisterIfFlag25) and 0x470C70 (RegisterForLogicUpdate, 10). The EH frame of the original
       only guards the construction: it is not reproduced. The original's eax (this) is not read by the callers. */
    CManakopter *Construct(int id, uint32_t lo, uint32_t hi, uint32_t owner);

    /* 0x46F940 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (the factory's stream case). The
       base load IFlyingEntity::ConstructForLoad (0x46EA50) first; its unwind action is IFlyingEntity::DestructBody (0x46E990). Then the
       passenger list at +0x60 (its allocator byte is stored as 0), the vptr 0x5CBBE4 and the version (a dword, must be 2; else the
       invalid-map exception). Then the count of the settler list and one record of three ints per count, then the values +0x70 and +0x74
       (unsigned) and +0x78 to +0x90 (int), then ObjectBase::RegisterIfFlag25 (0x472A70). */
    CManakopter *ConstructForLoad(msvc6::IStream &stream);

    /* 0x46FD40 (thiscall, no arguments; ret 0): virtual slot 4 of CManakopter 0x5CBBE4, the delete step (the name is a guess).
       Traces "Manakopter: Delete for %i called!" with the id, then walks the settler list from its last entry: a settler (kind 1)
       whose serial matches the entry is killed (CMapObjectMgr::Kill with 0) and the entry is dropped; the list is then emptied
       (its end becomes the value that 0x4708E0 returns for begin). Then the event sender (CLogic::Current()->+0x24) gets slot 9
       with eventValue48, eventValue70 and eventValue74; the sound manager stops soundHandle90 and soundHandle8C; the sender's
       slot 4 gets (0x72, 0x65, the position's low word, its high word, 0, 0, 0) and 0x46EC80 runs on this (IFlyingEntity::DetachAllObservers). */
    void Delete();

    /* 0x46FEC0 (thiscall, no arguments; ret 0): virtual slot 25 of CManakopter 0x5CBBE4 (the name is a guess). One step of the
       flyer: returns at once when the object is out of action (flag 0x04000000). The event sender's slot 13 gives the new
       position (y << 16 | x), which is stored and passed to the old position's map update (0x526060). The flag 4 of the cell
       copies the byte at 0x732C78 into the health. Then the moves towards the words at +0x4C and +0x4E, the sound (0x63 or 0x64)
       and the sender's slot 21, 22 and 23 calls, with the object manager (RegisterForLogicUpdate) at each step. The full
       flow is in the .cpp. */
    void Slot25();

    /* 0x46FE90 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8 of CManakopter 0x5CBBE4. */
    void TakeDamage(int amount);

    /* 0x46F830 (no arguments; ret): virtual slot 0 of CManakopter. Returns the dword at 0x0062C650 (set by the game at start-up). */
    uint32_t TypeId();

    /* 0x470590 (thiscall, no arguments; ret): virtual slot 5 of CManakopter. Returns 0. */
    int ReturnZero();

    /* 0x46EC40 (thiscall, one argument; ret 4): virtual slot 16 of CManakopter. Calls RemoveFromWalkerList with the argument,
       then virtual slot 30 of this with the same argument. */
    void Slot16(uint32_t arg);

    /* 0x470570 (thiscall, one argument; ret 4): virtual slot 28 of CManakopter. Sets bit 2 and clears bit 1 of the word at +0x50,
       then calls AddToWalkerList with the argument. */
    void Slot28(uint32_t arg);

    /* 0x46EC20 (thiscall, one argument: the id; ret 4): appends the id to the walker list at +0x54 (AppendIdAndNotify; the value is
       the word +8 of this manakopter). */
    void AddToWalkerList(uint32_t id);

    /* 0x46EC70 (thiscall, one argument: the id; ret 4): removes the id from the walker list at +0x54 (RemoveIdAndNotify). */
    void RemoveFromWalkerList(uint32_t id);

    /* 0x46F840 (thiscall, one argument, flags; ret 4): virtual slot 2 of CManakopter 0x5CBBE4, the scalar deleting destructor. It
       runs DestructBody on this, and when bit 0 of flags is set it frees the object through 0x5AFEF6 (cdecl). It returns this.
       The same shape as CWheeler::DeletingDestructor. */
    CManakopter *DeletingDestructor(unsigned flags);

    /* 0x46F860 (thiscall, no arguments; ret 0): the destructor body. It frees the settler list (+0x64), empties the walker list
       (+0x54, through MsvcListHead::Erase), clears the events (+0x34) and runs ObjectBase::Destruct last. It sets the vtables of
       the flying part (0x5CB9BC) and of the moving part (0x5C2530) on the way. Its EH frame (no try block) is not reproduced. */
    void DestructBody();

    /* 0x46EC60 (thiscall, one argument; ret 4): virtual slot 29 of CManakopter. Passes the argument to ObjectIdList::NotifyEach
       on the walker list at +0x54, which calls virtual slot 20 of each walker with the argument. The name is a guess. */
    void NotifyWalkers(uint32_t arg);

    /* 0x46E960 (thiscall, one argument; ret 4): virtual slot 30 of CManakopter. The body is empty; the argument is ignored. */
    void Slot30(uint32_t arg);
};

/* ObjectBase has a union, so the class is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CManakopter, events) == 0x34, "events");
static_assert(offsetof(CManakopter, field6C) == 0x6C, "field6C");
static_assert(offsetof(CManakopter, eventValue48) == 0x48, "eventValue48");
static_assert(offsetof(CManakopter, cellX4C) == 0x4C, "cellX4C");
static_assert(offsetof(CManakopter, cellY4E) == 0x4E, "cellY4E");
static_assert(offsetof(CManakopter, flags50) == 0x50, "flags50");
static_assert(offsetof(CManakopter, walkers) == 0x54, "walkers");
static_assert(offsetof(CManakopter, listHeader) == 0x60, "listHeader");
static_assert(offsetof(CManakopter, listBegin) == 0x64, "listBegin");
static_assert(offsetof(CManakopter, listEnd) == 0x68, "listEnd");
static_assert(offsetof(CManakopter, eventValue70) == 0x70, "eventValue70");
static_assert(offsetof(CManakopter, eventValue74) == 0x74, "eventValue74");
static_assert(offsetof(CManakopter, soundHandle8C) == 0x8C, "soundHandle8C");
static_assert(offsetof(CManakopter, soundHandle90) == 0x90, "soundHandle90");
#pragma clang diagnostic pop
static_assert(sizeof(ObjectIdList) == 0x0C, "the walker list is 12 bytes");
static_assert(sizeof(CManakopter::SettlerEntry) == 0x0C, "a settler entry is 12 bytes");

}

/* the hook entries (thiscall; ret 0 and ret 4) */
CC_THISCALL void S4R_CManakopter_Delete(game::simulation::CManakopter *self); /* 0x46FD40, ret 0 */
void CC_THISCALL S4R_CManakopter_DestructBody(game::simulation::CManakopter *self); /* 0x46F860, ret 0 */
void CC_THISCALL S4R_CManakopter_Dump(game::simulation::CManakopter *self, msvc6::OStream *stream); /* 0x46FAF0 (slot 1), ret 4 */
CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self);
CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self);
void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_Slot28(game::simulation::CManakopter *self, uint32_t arg);
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_DeletingDestructor(game::simulation::CManakopter *self, unsigned flags);
void CC_THISCALL S4R_CManakopter_NotifyWalkers(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_Slot30(game::simulation::CManakopter *self, uint32_t arg);
void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount);
void CC_THISCALL S4R_CManakopter_Slot25(game::simulation::CManakopter *self); /* 0x46FEC0, ret 0 */
void CC_THISCALL S4R_CManakopter_AddToWalkerList(game::simulation::CManakopter *self, uint32_t id);
void CC_THISCALL S4R_CManakopter_RemoveFromWalkerList(game::simulation::CManakopter *self, uint32_t id);
/* the hook entry of Construct: thiscall, four stack arguments (ret 0x10; 0x46F6C0) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_Construct(game::simulation::CManakopter *self, int id, uint32_t lo, uint32_t hi,
                                                                     uint32_t owner);
/* the hook entry of ConstructForLoad (0x46F940: thiscall, one stack argument: the stream; ret 4; returns this) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_ConstructForLoad(game::simulation::CManakopter *self, void *stream);

#endif
