/* game/simulation/FlyingEntityBuckets.hpp - the flying entities by owner and sub-kind (the object at 0x732BC0; the name is a guess from the
   use: the save writes it as the flying entity chunk, SaveGameWriter::SaveFlyingEntities).

   Layout: 18 buckets. The head of bucket i (an object id, 0 = none) is the dword at +4 + 4 * i; its count is the dword at
   +0x4C + 4 * i (the count is decremented by 0x46F540, not rebuilt). The bucket of an entity is word +0x0C + 2 * owner, where
   the owner is the high nibble of the byte at +0x20. Each object's next id in its bucket is the word at +0x2A. */
#ifndef S4R_GAME_FLYINGENTITYBUCKETS_HPP
#define S4R_GAME_FLYINGENTITYBUCKETS_HPP

#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "msvc6.h"

namespace io {
class CMapFile;
}

namespace game {
namespace simulation {

class FlyingEntityBuckets {
public:
    /* the object at 0x732BC0 (the original's global) */
    static FlyingEntityBuckets &Instance() { alignas(4) static uint8_t storage[0x94]; return *reinterpret_cast<FlyingEntityBuckets *>(storage); }
    /* +0: the id of the last spawned flying entity. Set by Spawn and by Load (the last object read). Read by the Lua native
       SetFlyingTarget (it targets that entity) and by AddSettlerWithEvent (data0 of its event). */
    uint32_t lastSpawnedId;
    uint32_t heads[18];  /* +4 */
    uint32_t counts[18]; /* +0x4C */

    /* 0x46F4C0 (thiscall: this is the list; five stack arguments: owner, sub, x, y, mask; ret 0x14): the nearest object of
       the bucket (owner + 2 * sub, see the header) to the position (x, y): the distance is game::map::HexDistance of the
       differences to the object's position (the low word of +0x18 is x, the high word y). An object is taken when its
       flags word (+0x50) has a bit of the mask, or when the mask is 0. A nearer object wins; equal distances keep the first.
       Returns the id of the nearest object, or 0 when the bucket is empty or no object is taken. */
    int FindNearest(int owner, int sub, int x, int y, unsigned mask);

    /* 0x46F3F0 (thiscall: this is the list; three stack arguments: owner, sub, id; ret 0xC): links the object id at the head of
       the bucket owner + 2 * sub: its previous id (word +0x28) becomes 0, the old head's previous id becomes id (when there was a
       head), its next id (word +0x2A) becomes the old head, and the head becomes id. The count is not changed here. The original's
       eax at the ret is the old head; the callers (the savegame load and Spawn) read no value. */
    void Insert(int owner, int sub, uint32_t id);

    /* 0x46F440 (thiscall: this is the list; three stack arguments: owner, sub, id; ret 0xC): unlinks the object id from the
       bucket owner + 2 * sub. Its previous id (word +0x28) is joined to its next id (word +0x2A); when it was the head, the
       head becomes the next id. Both of its links are then cleared. The count is not changed here (0x46F540). The id is not
       checked, as in the original. The objects are read through CObjectList. */
    void Remove(int owner, int sub, uint32_t id);

    /* 0x46F540 (thiscall: this is the list; one stack argument: the id; ret 4): the count of the object's bucket goes down by one
       (the bucket is sub + 2 * owner, with sub the word +0x0C of the object and owner the high nibble of its byte +0x20), then
       Remove runs with the same owner, sub and id. */
    void RemoveCounted(uint32_t id);

    /* 0x46F350 (thiscall, one stack argument: the id; ret 4; returns the eax of CMapObjectMgr::Kill): RemoveCountedAndKill (the name is a
       guess). See FlyingEntityBuckets_RemoveCountedAndKill.cpp. */
    uint32_t RemoveCountedAndKill(uint32_t id);

    /* 0x46EDE0 (thiscall: this is the list; no arguments; ret 0): zeroes the 18 heads (+4) and the 18 counts (+0x4C). The
       dword at +0 is not touched. */
    void ClearBuckets();

    /* 0x46EDD0 (thiscall, no arguments; ret 0; eax = this): ClearBuckets on the list, then the list itself is returned. It is the
       body of ClearGlobal (0x46EDC0 jumps to it with the global in ecx). */
    FlyingEntityBuckets *ClearBucketsReturnSelf();

    /* 0x46EDC0 (cdecl, no arguments; ret 0; returns the global 0x732BC0): clears the buckets of the global list (ClearBuckets, 0x46EDE0)
       and returns the global. Static: the object is the global itself. */
    static FlyingEntityBuckets *ClearGlobal();
    /* 0x46F280 (thiscall: this is the list; five stack arguments: kind, lo, hi, owner, flag; ret 0x14; returns al). A new id comes from
       CObjectList::AllocId first, also when the kind is not 1 (then false is returned). For kind 1: a 0x94-byte block is allocated
       (operator new) and built by CManakopter::Construct (0x46F6C0, thiscall, four arguments: id, lo, hi, owner; ret 0x10) when the allocation
       succeeds. Then the id goes to lastSpawnedId, is inserted into the bucket owner + 2 by Insert (0x46F3F0), the bucket's count
       goes up by one, and when flag is nonzero the AI manager (the pointer at 0x65F01C) gets its virtual slot 11 with (0x14, owner, id, 0).
       Returns true. The EH frame of the original only frees the block when the constructor throws; it is not reproduced. The name is a guess. */
    bool Spawn(int kind, uint32_t lo, uint32_t hi, int owner, uint8_t flag);

    /* 0x46F030 (thiscall: this is the list; one stack argument: the CMapFile; ret 4): the flying entities chunk 0xA8 of a save.
       ClearBuckets, then the objects (count, then each object read by the registry: Insert into owner = high nibble of +0x20,
       sub = word +0x0C, id = word +0x08; lastSpawnedId = that id), then the 18 heads and the 18 counts as ints. A stream failure
       (ios_base::failure) is caught and traced as "output defect". Implemented in FlyingEntityBuckets_Load.cpp. */
    void Load(io::CMapFile &file);
#if S4R_PLAYER_MANACOPTERS

    /* not in the original (the cheat "!manacopter"): true when an entity of the sub-kind, of any owner, is less
       than the hex distance away from (x, y) */
    bool IsNear(int sub, int x, int y, int distance);
#endif
};

}
}

/* the hook entry: thiscall, the list in ecx, five stack arguments (ret 0x14) */
int CC_THISCALL S4R_FlyingEntityBuckets_FindNearest(game::simulation::FlyingEntityBuckets *self, int owner, int sub, int x, int y,
                                                    unsigned mask);
/* the hook entry of Insert: thiscall, the list in ecx, three stack arguments (ret 0xC; 0x46F3F0) */
void CC_THISCALL S4R_FlyingEntityBuckets_Insert(game::simulation::FlyingEntityBuckets *self, int owner, int sub, uint32_t id);
/* the hook entry of Remove: thiscall, the list in ecx, three stack arguments (ret 0xC; 0x46F440) */
void CC_THISCALL S4R_FlyingEntityBuckets_Remove(game::simulation::FlyingEntityBuckets *self, int owner, int sub, uint32_t id);
/* the hook entry of RemoveCounted: thiscall, the list in ecx, one stack argument (ret 4; 0x46F540) */
void CC_THISCALL S4R_FlyingEntityBuckets_RemoveCounted(game::simulation::FlyingEntityBuckets *self, uint32_t id);
/* the hook entry of RemoveCountedAndKill: thiscall, the list in ecx, one stack argument (ret 4; 0x46F350) */
uint32_t CC_THISCALL S4R_FlyingEntityBuckets_RemoveCountedAndKill(game::simulation::FlyingEntityBuckets *self, uint32_t id);
/* the hook entry of ClearBuckets: thiscall, the list in ecx, no stack arguments (ret 0; 0x46EDE0) */
void CC_THISCALL S4R_FlyingEntityBuckets_ClearBuckets(game::simulation::FlyingEntityBuckets *self);
/* the hook entry of ClearGlobal: cdecl, no arguments (ret 0; 0x46EDC0); returns the global list */
game::simulation::FlyingEntityBuckets *CC_CDECL S4R_FlyingEntityBuckets_ClearGlobal();
/* the hook entry of the body of ClearGlobal: thiscall, the list in ecx, no stack arguments (ret 0; 0x46EDD0); eax = the list */
game::simulation::FlyingEntityBuckets *CC_THISCALL S4R_FlyingEntityBuckets_ClearBucketsReturnSelf(game::simulation::FlyingEntityBuckets *self);
/* the hook entry of Spawn: thiscall, the list in ecx, five stack arguments (ret 0x14; 0x46F280) */
uint8_t CC_THISCALL S4R_FlyingEntityBuckets_Spawn(game::simulation::FlyingEntityBuckets *self, int kind, uint32_t lo, uint32_t hi, int owner, uint8_t flag);

/* the hook entry of Load: thiscall, the list in ecx, one stack argument (ret 4; 0x46F030) */
void CC_THISCALL S4R_FlyingEntityBuckets_Load(game::simulation::FlyingEntityBuckets *self, io::CMapFile *file);

#endif
