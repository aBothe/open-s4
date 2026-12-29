/* game/simulation/CPileManager.hpp - the pile manager at 0x68CF60 (a guess: the original's source file is MapObjects\Pile\PileMgr.cpp and the
   log line is "Load PileMgr"; there is no RTTI). Its first part is the pile block pool (a util::BlockPool, see CPile.cpp:
   the free head at +0x10, the debug flag at +0x14). The creation counter at +0x18 lies in the pool's padding: the pool code
   does not read or write it. The callers pass this object as ecx (the global at 0x68CF60; two callers pass a pointer that they
   were given, so the method takes any object of this layout).
   Rebuilt here: the creation 0x41B1D0 (Create). Its nested helpers are rebuilt too: the pool alloc 0x41A080 (CPile::AllocBlock),
   the role factory 0x41B2D0 (PileRoleFactory.hpp) and the owned-pair transfer 0x41BA20 (PileRoleOwner). The object id
   allocator 0x475F50 (ObjectIds, rebuilt), the CPile constructor 0x419AD0 (rebuilt) and operator new 0x5B0242 (the game's heap,
   boundary) are called as they are. */
#ifndef S4R_CPILEMANAGER_HPP
#define S4R_CPILEMANAGER_HPP

#include "msvc6.h"

/* CPileManager.cpp */

namespace io { class CMapFile; }

namespace game::simulation {

class CPileManager {
public:
    /* the object at 0x68CF60 (the pile manager; a singleton at a fixed address, see the Globals rule) */
    static CPileManager *Instance() { alignas(4) static uint8_t storage[0x20]{}; return reinterpret_cast<CPileManager *>(storage); }

    /* 0x41B1D0 (thiscall, nine arguments; ret 0x24): the creation of a pile. Returns 0 when the creation counter is at its cap
       (kPileCreationCap); otherwise the counter goes up, the role of roleKind is made by the factory (PileRoleFactory.hpp), an
       object id is allocated (0x475F50), and a pile block of 0x80 bytes is taken from the pool (CPile::AllocBlock). With a block
       the role's ownership moves to the new pile (PileRoleOwner::MoveFrom) and the pile is constructed (CPile::Construct, 11
       arguments: x, y, pileKind, amount, the owned role, the id, byte4A, byte49, word4C, word4E). When the owned role is still
       with the creation (no block, or no construction) its slot 19 runs with 1, and the role is freed. Returns the object id
       (not the pile): the id is returned also when the block was not taken (a bug of the original, see BUGS.md). The original's
       EH frame (handler 0x5B2063, no catch) is not reproduced: an exception in the constructor does not free the owned role. */
    int Create(int x, int y, uint8_t pileKind, int amount, unsigned roleKind, uint8_t byte4A, uint8_t byte49, uint16_t word4C,
               uint16_t word4E);

    /* 0x41B6F0 (thiscall, four arguments; ret 0x10): places `count` goods of kind `value` around (x, y). The spiral of cell offsets
       is walked (CPileManager_Deposit.cpp): a pile of the value with room (up to eight goods) takes them; otherwise a new pile is
       created on a free cell with Create. The callers pass count 1 (the carrier's and the hunter's walk marks, the thief's
       carried goods). A count of 0 does nothing. The original's writes to the cells and piles are kept as they are. */
    void DepositNear(int x, int y, int value, int count);

    /* 0x41B1C0 (thiscall, no argument; plain ret): sets the creation counter to 0. The CLogic destructor body (0x4B2730) calls
       it on this object (the pile manager at 0x68CF60) before the static objects after it are destroyed. */
    void ClearCreations();

    /* 0x41B5E0 (thiscall, one argument: the id; ret 4; the result is the eax of the kill): a zero id returns 0 at once. Otherwise
       the creation counter goes down by one and CMapObjectMgr::Kill (0x476070, thiscall on the global at 0xA32A2C, arguments id
       and 0) runs; its eax is returned. The name is a guess. The code at 0x41B600 is the same (see CPileManager.cpp). */
    uint32_t KillPile(uint32_t id);

    /* 0x41B620 (thiscall that never reads ecx; one stack argument: the id; ret 4): a stub of the pile pool. It does nothing with
       the id. Static: the object is not read. */
    static void IgnoreId(uint32_t id);

    /* 0x41AF30 (thiscall, one stack argument: the chunk file; ret 4): loads the piles of a save (chunk 0xA3, the text of
       SaveGameWriter::SavePiles); each pile read raises the creation counter. */
    void Load(io::CMapFile &file);

    /* 0x41B940 (thiscall, two stack arguments: the chunk file and a value the body never reads; ret 8): creates a pile for each
       record of chunk 9 (8-byte records: word x, word y, byte kind, byte amount, byte flag; the role kind is 3 when the flag is 0xFE,
       else 2) with Create. The chunk is found by CMapFile::FindChunk (0x4043E0, id 9). The name is a guess. Returns the record
       count when it is positive, else the chunk's record pointer (the eax the original leaves). */
    uint32_t LoadStartPiles(io::CMapFile &file, unsigned unusedArgument);

    /* +0x00..+0x17: the pile block pool (util::BlockPool, see CPile.cpp; not a member of this class) */
    uint8_t  poolBytes[0x18];
    /* +0x18: the number of piles created so far (the counter of Create, capped at kPileCreationCap; a signed compare in the original) */
    int      creations;
    /* +0x1C: zeroed by the constructor (0x41AD20); use not known */
    uint32_t field1C;

    /* 0x41AD20 (thiscall, no arguments; ret 0; returns this): the constructor. The pool gets blocks of 0x80 bytes, 0x20 per chunk, no
       debug (0x588820 on the pool at +0); creations and +0x1C are zeroed. */
    CPileManager *Construct();
};

static_assert(offsetof(CPileManager, creations) == 0x18, "creations");
static_assert(offsetof(CPileManager, field1C) == 0x1C, "field1C");

}

/* the hook entry (thiscall, nine stack arguments) */
game::simulation::CPileManager *CC_THISCALL S4R_CPileManager_Construct(game::simulation::CPileManager *self); /* 0x41AD20 (ret 0; returns self) */
int CC_THISCALL S4R_CPileManager_Create(game::simulation::CPileManager *self, int x, int y, uint8_t pileKind, int amount,
                                        unsigned roleKind, uint8_t byte4A, uint8_t byte49, uint16_t word4C, uint16_t word4E);
void CC_THISCALL S4R_CPileManager_DepositNear(game::simulation::CPileManager *self, int x, int y, int value, int count);
void CC_THISCALL S4R_CPileManager_ClearCreations(game::simulation::CPileManager *self); /* 0x41B1C0 (ret 0) */
uint32_t CC_THISCALL S4R_CPileManager_KillPile(game::simulation::CPileManager *self, uint32_t id); /* 0x41B5E0 (ret 4) */
uint32_t CC_THISCALL S4R_CPileManager_KillPile_41B600(game::simulation::CPileManager *self, uint32_t id); /* 0x41B600 (ret 4) */
void CC_STDCALL S4R_CPileManager_IgnoreId_41B620(uint32_t id); /* 0x41B620 (ret 4) */
void CC_THISCALL S4R_CPileManager_Load(game::simulation::CPileManager *self, io::CMapFile *file); /* 0x41AF30 (ret 4) */
uint32_t CC_THISCALL S4R_CPileManager_LoadStartPiles(game::simulation::CPileManager *self, io::CMapFile *file, unsigned unusedArgument); /* 0x41B940 (ret 8) */

#endif
