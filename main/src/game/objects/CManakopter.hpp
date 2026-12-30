/* game/objects/CManakopter.hpp - the manakopter, a flying unit (RTTI CManakopter, the exe's vtable 0x5CBBE4; not the manakopter
   hall's role), a C++ class derived from IFlyingEntity.
   Its damage is the virtual slot 8 (0x46FE90): an amount above the global at 0x732C68 takes the excess from the health, a
   smaller one takes 1. The global is not named yet (it is read as an int). */
#ifndef S4R_CMANAKOPTER_HPP
#define S4R_CMANAKOPTER_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6.h"
#include "game/objects/IFlyingEntity.hpp"

namespace io::stream { class TextReader; class TextWriter; }

namespace game::simulation {

class CManakopter : public IFlyingEntity {
public:
    /* the dword at 0x732C78: the health takes it when it is below 256 (the name is a guess from that use) */
    static int32_t &HealthSource() { return ::game::ai::config::CAIConfigInt::DTManakopterHitpointsVar().m_value; }

    /* the virtual slots that differ from IFlyingEntity's (the exe's vtable 0x5CBBE4) */
    int SaveClassId() override { return static_cast<int>(TypeId()); }         /* 0: 0x46F830 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override { Dump(stream); }   /* 1: 0x46FAF0 */
    void EntitySlot4() override { Delete(); }                                 /* 4: 0x46FD40 */
    DrawRecord *UpdateImage() override { return nullptr; }                    /* 5: 0x470590 */
    void ApplyDamage(int amount) override { TakeDamage(amount); }             /* 8: 0x46FE90 */
    void TickLogic() override { Slot25(); }                                   /* 25: 0x46FEC0 */
    void AddToWalkerList(uint32_t id) override;                               /* 28: 0x470570 (Slot28) */

    /* the fields past IFlyingEntity. Of its fields: effectEntry is the effect that Delete releases and Slot25 moves,
       targetX and targetY the target cell, flags bit 0 is tested by Slot25, eventValue70 and eventValue74 two more effects,
       the passengers are the settlers on board. */
    int32_t      spriteOffsetX; /* +0x84: signed; the sprite's x offset from its cell (PlayerManacopters reads it; the sender gets it as a float); Slot25 compares it with -10 */
    int32_t      spriteOffsetY; /* +0x88: signed; the sprite's y offset from its cell (negative while it flies: PlayerManacopters lifts the sprite by its negation); Slot25 compares it with -50, -200 and changes it by 5 */
    uint32_t     soundHandle8C; /* +0x8C: the sound that Delete stops second (CSoundManager::StopSample) */
    uint32_t     soundHandle90; /* +0x90: the sound that Delete stops first (CSoundManager::StopSample) */

    /* 0x46FAF0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. IFlyingEntity::Dump (0x46EB10, called on
       this) first, then ' ' 2u ' ', the count of the settler list (unsigned; 12-byte entries from +0x64 to +0x68), each entry
       (serial, id, field08 as int), then +0x70 and +0x74 (unsigned) and the dwords +0x78, +0x7C, +0x80, +0x84, +0x88, +0x8C and
       +0x90 (int). Each item is written as ' ' value ' '. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x46F6C0 (thiscall, four stack arguments: id, lo, hi, owner; ret 0x10): the creation constructor of a manakopter in a
       block from operator new (FlyingEntityBuckets::Spawn, kind 1). The base constructor 0x46E880 with (id, 0x6E, lo, hi);
       then the list fields, the owner nibble, the event sender's slots 20, 20, 21, 21 and 14, the fields 0x78..0x88, the type,
       the health (the global 0x732C78 capped at 250), the flags, the position (hi << 16) + lo, the sound handles -1, then
       ObjectBase's 0x472A70 (RegisterIfFlag25) and 0x470C70 (RegisterForLogicUpdate, 10). */
    CManakopter(int id, uint32_t lo, uint32_t hi, uint32_t owner);

    /* 0x46F940 (thiscall, one stack argument: the stream; ret 4): the load constructor (the factory's stream case). The base load
       0x46EA50 first. Then the passenger list at +0x60 (its allocator byte is stored as 0) and the version (a dword, must be 2;
       else the invalid-map exception). Then the count of the settler list and one record of three ints per count, then the values
       +0x70 and +0x74 (unsigned) and +0x78 to +0x90 (int), then ObjectBase::RegisterIfFlag25 (0x472A70). */
    explicit CManakopter(io::stream::TextReader &stream);

    /* 0x46F860 (the destructor body; slot 2 is 0x46F840): the passenger list is freed; ~IFlyingEntity empties the list at
       +0x54, ~IAnimatedEntity clears the events and runs ObjectBase::Destruct. */
    ~CManakopter() override;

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
};

static_assert(sizeof(CManakopter) == 0x94, "CManakopter size");
static_assert(offsetof(CManakopter, spriteOffsetX) == 0x84, "spriteOffsetX");
static_assert(offsetof(CManakopter, soundHandle8C) == 0x8C, "soundHandle8C");
static_assert(offsetof(CManakopter, soundHandle90) == 0x90, "soundHandle90");

}

/* the hook entries (thiscall; ret 0 and ret 4) */
CC_THISCALL void S4R_CManakopter_Delete(game::simulation::CManakopter *self); /* 0x46FD40, ret 0 */
void CC_THISCALL S4R_CManakopter_DestructBody(game::simulation::CManakopter *self); /* 0x46F860, ret 0 */
void CC_THISCALL S4R_CManakopter_Dump(game::simulation::CManakopter *self, io::stream::TextWriter *stream); /* 0x46FAF0 (slot 1), ret 4 */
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
