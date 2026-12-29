/* game/objects/CPile.hpp - the pile object of the shared object table (RTTI CPile, vtable 0x5C3A80), a subtype of ObjectBase with the
   kind ObjectKind::Pile (the byte at +0x0A is 0x10). Its base is the IAnimatedEntity part (vtable 0x5C2530), as CBuilding's.
   The original's constructor stores the IAnimatedEntity vtable through the base part and the pile's own vtable after its
   record fields; the destructor leaves the IAnimatedEntity vtable before ObjectBase::Destruct.

   The role at +0x58 is an IPileRole (the pile role interface, RTTI vtable 0x5C3708). It is owned when the byte at +0x54 is
   set: the owned role is then freed through its slot 19, which is the scalar deleting destructor of IPileRole (0x419410
   stores 0x5C3708 and frees the block with flag 1); the concrete roles (CAnyWherePileRole 0x5C36B4, CStoragePileRole
   0x5C3BCC, ...) have their own scalar deleting destructor at the same slot. The constructor calls the role's slot 9 with
   the pile (a pile role's attach). So the role pointer question of CBuilding (+0x58, see there) has the same shape for
   piles: an owned pointer with a flag. The creator passes the role in.

   The event vector at +0x38 holds 0x18-byte CEntityEvent records (vtable 0x5C2524), as in CBuilding; the record at +0x5C is
   a 0x21-byte sub-record of the original (clear 0x41BBF0, load 0x41BC40, save 0x41BCF0), a CTaskEntryList (game/tasks/CTaskEntryList.hpp).

   Rebuilt here: the creation constructor 0x419AD0, the load constructor 0x419D30, the destructor body 0x419C70, the scalar
   deleting destructor 0x419C50 (slot 2), the pile pool's alloc 0x41A080 (AllocBlock) and free 0x41A0F0 (the pool at 0x68CF60, a util::BlockPool).
   Also rebuilt: the debug dump (slot 1, 0x419EF0, Dump). Kept original: the getter (slot 0, 0x419C40), slots 3 to 24 (their own
   addresses in the vtable), the sub-record save 0x41BCF0 (the clear 0x41BBF0 and the load 0x41BC40 are CTaskEntryList members now), the role factory 0x41B4D0, the cell
   helper 0x401C40 (the cell word), and the cell index 0x472930. The amount helpers 0x41A500 (AddAmount) and 0x41AAE0
   (CountAmount) are rebuilt here, with their nested helpers 0x49DA10 (CEcoSector::AddStock) and 0x4B8E30 and 0x4B8EA0
   (CStatistic::Add and Subtract). See README.md and BUGS.md. */
#ifndef S4R_CPILE_HPP
#define S4R_CPILE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "msvc6_stream.h"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/PileRoleType.hpp"
#include "game/tasks/CTaskEntryList.hpp"

namespace game {
namespace roles {
class IPileRole;
}
}

namespace game::simulation {

class CPile : public ObjectBase {
public:
    /* the most goods a pile holds: the amount (+0x45) plus the room reserved for goods on their way (+0x47) */
    static constexpr int kCapacity = 8;

    /* 0x419AD0 (thiscall, eleven arguments; ret 0x2C): the creation constructor. The base ObjectBase::Construct(id) runs first,
       then the record fields, the vtable, the sub-object, the kind and the position; the cell words are set (0x401C40 with the
       id and the flags), the statistics of the amount (CountAmount, 0x41AAE0), and the role's slot 9 with this. x and y are
       the position, pileKind the kind (+0x44), amount the amount (its low byte at +0x34 and +0x45), roleOwned the owned flag
       (+0x54), role the pile role (+0x58), id the entity id; the four last arguments are stored at +0x4A, +0x49, +0x4C and +0x4E. */
    /* 0x419D10 (thiscall, no arguments; ret 0): virtual slot 25, the pile's work of one tick: when no event was handled
       (ConvertEventIntoGoal), the role's slot 10 gets the pile. */
    void LogicUpdate();

    CPile *Construct(int x, int y, uint8_t pileKind, int amount, uint8_t roleOwned, game::roles::IPileRole *role, int id,
                     uint8_t imageFrame, uint8_t byte49, uint16_t word4C, uint16_t word4E);

    /* 0x419D30 (thiscall, one argument: the stream; ret 4): the load constructor of a pile from a save. The base load 0x4709C0,
       the owned flag and the role are cleared, the sub-object load 0x41BC40, the vtable, the version (must be 1, else the
       invalid-map exception of the original is thrown), then eleven values: seven bytes (read as shorts, their low bytes) at
       +0x44..+0x4A, two shorts at +0x4C and +0x4E, the bool at +0x50 and the ushort at +0x52. The role comes from the factory
       0x41B4D0 with the byte at +0x48, and the owned flag and the old role are handled as in the original. */
    CPile *ConstructForLoad(msvc6::IStream &stream);

    /* 0x419C70 (thiscall, no arguments; ret 0): the destructor body. The vtable becomes CPile's; when the role is owned its slot
       19 runs with 1 (the role is freed); the vtable becomes the IAnimatedEntity's, the CEntityEvent records get their vtable
       and the vector is freed; then ObjectBase::Destruct (0x472570). The original's EH frame (0x5B1F18) is not reproduced. */
    void Destruct();

    /* 0x419C50 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the block goes back to the pile pool (FreeBlock). Returns the object. */
    CPile *ScalarDeleting(unsigned flags);

    /* 0x419EF0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base (0x470B10, the shared base
       save), the sub-object at +0x5C (0x41BCF0, original), then ' ' 1 ' ', the bytes +0x44 to +0x4A as int, the words +0x4C and
       +0x4E as short, the word +0x52 as unsigned short, the bool +0x50 (after +0x52), and the role's slot 1 (the role's dump,
       no NULL check, as the original). The stream is left in eax by the original; not kept. */
    void Dump(msvc6::OStream &os);

    /* 0x41A130 (thiscall, no arguments; ret 0; virtual slot 4): the pile leaves the world. The name is a guess. The cell of the pile
       gets SetCellWord with 0, its step flags become (flags & 0xFA) | 2 and bit 0x2 of its cell flags is cleared. The sub-record
       gets a CEntityEvent (event 9, data0 = the id) through CTaskEntryList::VisitSlot20, then VisitSlot17; the object manager
       unregisters the logic update (managerAnswer, id); and the pile pool's stub 0x41B620 (ret 4, does nothing) gets the id. */
    void ReleaseFromWorld();

    /* 0x419C40 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x627750 (not named yet) */
    int32_t ReturnGlobal627750();
    /* the dword at 0x627750, returned by ReturnGlobal627750; its meaning is not known yet */
    static int32_t &Global627750() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::pile); }

    /* 0x41A5C0 (thiscall, two arguments that are not read; ret 8; a direct call, not a vtable slot): true when the amount byte
       (+0x45) is above the byte at +0x46, that is when one item is available to take (the difference TakeAmount reads).
       The name is a guess. */
    bool HasAvailable(int32_t unused1, int32_t unused2);

    /* 0x41A5D0 (thiscall, one argument; ret 4; virtual slot 6): returns 0 (xor eax,eax). The argument is not read. */
    int32_t ReturnZero(int32_t unused);

    /* 0x41A760 (thiscall, no arguments; plain ret): ((8 - amount byte) * 2 - the reserved room byte at +0x47) * 4000, a signed
       score of the pile's free room. The name is a guess: its one caller (0x49D2EB) divides a shifted value by another one. */
    int32_t RoomScore();

    /* 0x41A5E0 (thiscall, one argument; ret 4; virtual slot 8): a no-op. The name is a guess. */
    void NoOpSlot8(int32_t unused);

    /* 0x41A9E0 (thiscall, one argument; ret 4; virtual slot 18): when the argument is 0, returns the word at +0x52 zero-extended; otherwise returns 0 */
    uint16_t ReturnWord52WhenZero(int32_t arg);

    /* 0x41A980 (thiscall, two arguments: the skip flag, the value; ret 8; virtual slot 17). A nonzero skip flag does nothing.
       With a zero flag and a positive value, the word at +0x52 takes the value and bit 0x20 of field14 is set. Otherwise bit
       0x20 is cleared and, when the word at +0x52 is nonzero, ReleaseTaskLists (0x41A790) runs, the word is cleared and the
       role's slot 15 gets (this, the old word). The name is a guess. */
    void SetWord52OrRelease(int32_t skip, int32_t value);

    /* 0x41A840 (thiscall, one argument: the event; ret 4; virtual slot 27). Event number 7 runs the role's slot 16 and event
       number 8 the role's slot 17, each with (role, this); then bit 31 of field14 is set. The name is a guess. */
    void HandleRoleEvent(const tasks::CEntityEvent *entityEvent);
    /* 0x41A2A0 (thiscall, one argument: the record pointer; ret 4): the pile's 16-byte record for the drawing (four dwords). When
       the kind is not 0, below 0x2B and the amount is not 0, the image helper 0x5865A0 (thiscall on the manager at 0xA32A1C; four
       arguments: the record, the kind, the amount byte, the byte +0x4A; ret 0x10) writes the first two dwords; otherwise they are 0.
       The last two dwords are the words +0x4C and +0x4E, signed. The name is a guess. */
    void WriteImageRecord(int32_t *record);

    /* 0x41A8C0 (thiscall, one argument: the object id; ret 4): the queue step of the pile. 0x41BB10 (original: thiscall on the
       sub-record at +0x5C with the id; ret 4) takes the id out of the sub-record and returns its signed byte. A negative value
       runs TakeClaimed (0x41A490) with -value, a positive one AddFromReserve (0x41A420) with 1. The name is a guess. */
    void QueueStep(int objectId);

    /* 0x41A890 (thiscall, one argument: the object id; ret 4; virtual slot 16): the queue step of the pile, a variant of QueueStep.
       0x41BB10 (original, thiscall on the sub-record at +0x5C with the id) gives a signed value. A negative value runs
       ReleaseClaimed (0x41A620) with -value; a positive one ReleaseReserve (0x41A670). The name is a guess. */
    void QueueStepSlot16(int32_t objectId);

    /* 0x41A420 (thiscall, one argument: the count; ret 4): moves up to count items from the reserved room (the byte at +0x47)
       into the amount. The count is cut to 8 - amount (the amount is set to 8 when it is above 8), to the byte at +0x47, and
       nothing happens when that is not positive. The amount grows, the byte at +0x47 drops, CountAmount(count, 0) runs, and the
       role's slot 2 gets (this, count). The role is not checked for NULL (as the original). The name is a guess. */
    void AddFromReserve(int count);

    /* 0x41A490 (thiscall, one argument: the count; ret 4): takes up to count items of the amount, cut to the amount byte (+0x45)
       and to the claimed byte (+0x46). Both bytes drop by the taken count, CountAmount(-taken, 0) runs, the role's slot 3 gets
       (this, 1), and when the amount byte is then zero the claimed byte is cleared and the role's slot 4 gets this. No check
       that the count is positive (the original has none; the callers pass a positive count). The name is a guess. */
    void TakeClaimed(int count);

    /* 0x41A620 (thiscall, one argument: the count; ret 4): for min(count, claimed byte at +0x46) items, the claimed byte goes down
       by one and the role's slot 6 gets this. Nothing when the count is not positive. The name is a guess. */
    void ReleaseClaimed(int count);

    /* 0x41A670 (thiscall, no arguments; ret 0): the reserved room byte (+0x47) goes down by one and the role's slot 8 gets this
       (the callee pops its argument, so this function's ret is 0). The name is a guess. */
    void ReleaseReserve();

    /* 0x41A650 (thiscall, no arguments; ret 0): the reverse of ReleaseReserve: the reserved room byte (+0x47) goes up by one and
       the role's slot 7 gets this. The slot's eax is not used by the only caller's caller. The name is a guess. */
    void AddReserve();

    /* 0x41A950 (thiscall, one argument: the object id; ret 4): an entry goes into the sub-record, TaskList().Add (0x41BAC0: flag
       1, this pile's id, the object id, amount 1), then AddReserve. No caller reads eax. The name is a guess. */
    void AddReserveEntry(int objectId);

    /* 0x41A900 (thiscall, one argument; ret 4; virtual slot 28): the sub-record list (+0x5C) is visited with the argument
       (CTaskEntryList::VisitSlot20, 0x41BB60). The name is a guess. */
    void VisitSubRecordSlot20(uint32_t arg);

    /* 0x419C20 (thiscall, no arguments; ret 0): virtual slot 15, returns the pile kind (the byte at +0x44) */
    uint32_t GetPileKind();

    /* 0x419C30 (thiscall, no arguments; ret 0): virtual slot 10, returns the low byte of the amount (the byte at +0x45) */
    uint32_t GetAmountByte();

    /* 0x41A230 (thiscall, no arguments; ret 0): virtual slot 5. Zeroes the record table at 0x732C98 (0xB4 dwords). When the pile
       kind (+0x44) is not zero and below 0x2B and the amount byte (+0x45) is not zero, GfxGetObjectImage3 (0x586540, the manager
       at 0xA32A1C) fills the table with job = kind, dir = amount byte, frame = the byte at +0x4A; then the byte at +0x0A goes to
       0x732F60 and (field14 & 0x80100) == 0x100 to 0x732F62. Returns the table address. The name is a guess. */
    DrawRecord *StepAndDraw();

    /* 0x41A500 (thiscall, one argument: the count; ret 4): adds up to count items to the pile. The room is 8 - reservedRoomCount - amountByte;
       the count is cut to it (no add when the count is not positive or the room is none), amountByte grows, CountAmount(count, 0)
       runs, and the role's slot 2 gets (this, count). Returns the count added. The role is not checked for NULL (as the original). */
    int AddAmount(int count);

    /* 0x41A560 (thiscall, one argument: the count; ret 4): takes up to count items out of the pile, the reverse of AddAmount.
       The available count is the amount byte at +0x45 less the byte at +0x46; no take when the count is not positive or nothing
       is available. The amount byte drops, CountAmount(-count, 0) runs, the role's slot 3 gets (this, 1), and when the amount
       byte is then zero, the byte at +0x46 is cleared and the role's slot 4 gets this. Used by the house worker (0x44F3D0)
       for the take of one item. The role is not checked for NULL (as the original). */
    void TakeAmount(int count);

    /* 0x41A400 (thiscall, one argument: an owner's id; ret 4): the object of that id (CObjectList) gets this pile's id through
       its virtual slot 29 (a building appends it to its list, see CBuilding). The slot's eax is not kept (the original does not
       use it). */
    void GivePileToOwner(uint32_t ownerId);

    /* 0x41A320 (thiscall, one stack argument: the role type; ret 4; returns eax): replaces the pile's role. When the word at +0x52 is
       not 0, the object of that id (CObjectList) gets this pile's id through its virtual slot 16. The new role comes from the factory
       CreatePileRole (0x41B2D0, rebuilt). When the new role differs from the old one, the old one is freed through its slot 19 with 1
       when the owned flag (+0x54) is set and the old role is not null; the owned flag then becomes (new role is not null). When both
       are the same, the owned flag is set to 1 only when the new role is not null. The new role's slot 9 gets this pile, and the eax of
       that call is returned (the callers pass it on, so the result is not void). The original's EH frame only guards the owned flag
       while an exception unwinds, with no catch: it is not reproduced. The original's test of the pile's own address against the
       stack guard can never hold, so it is not reproduced either. The name is a guess. */
    uint32_t ReplaceRole(unsigned roleType);

    /* 0x41A5F0 (thiscall, one stack argument: the count; ret 4; a direct call, not a vtable slot): for each of the count items the
       byte at +0x46 goes up by one (8 bits) and the role's virtual slot 5 gets this. The name is a guess (the byte is the number of
       items claimed by a worker, see TakeAmount). */
    void ReserveItems(int count);

    /* 0x41A910 (thiscall, three arguments: the object id, the amount, the flag; ret 0xC): an entry goes into the sub-record,
       TaskList().Add (0x41BAC0: the flag, this pile's id, the object id and the negated amount), then ReserveItems(amount).
       The name is a guess. */
    void AddEntry(int objectId, int amount, int flag);

    /* 0x41ABD0 (thiscall, one stack argument: the sector index; ret 4): the pile leaves the sector. The role's slot 13 gets (this,
       sector) and CountAmount(-amount, sector) runs. Called by CEcoSectorManager::ReassignSector. Void: no caller reads eax. */
    void LeaveSector(int sector);
    /* 0x41AB70 (thiscall, one stack argument: the sector index; ret 4): the pile joins the sector. The kind (+0x44) becomes
       CellRecordMap::Find(GetPileKind(), the owner's dword of the sector's owner), then the role's slot 12 gets (this, sector) and
       CountAmount(amount, sector) runs. */
    void EnterSector(int sector);
    /* 0x41AC00 (thiscall, two stack arguments: from, to; ret 8): CountAmount(-amount, from), CountAmount(amount, to), then the role's
       slot 14 gets (this, from, to). Called by CEcoSectorManager::ReassignSector. */
    void MoveBetweenSectors(int from, int to);

    /* 0x41AA70 (thiscall, one stack argument: the kind; ret 4): the pile's kind change. Returns false, and does nothing, when the
       kind is not in 1..0x2A or is the current kind (GetPileKind, the virtual slot 15). Otherwise: ReleaseTaskLists, the old amount
       is read, RemoveIfListed (cell 0), CountAmount(-old amount, 0) with the old kind, the kind is stored at +0x44, CountAmount(old
       amount, 0) with the new kind, and AddToCellList(-1, 0) when flag50 is set. Returns true. The bool is the al of the original;
       the bits above it in eax are left by the callees and are not reproduced (see CPile.cpp). The name is a guess. */
    bool ChangeKindTo(int kind);
    /* 0x41C050 (static: the pile is the first stack argument and ecx is not read; two stack arguments; ret 8): the pile's kind
       change, ChangeKindTo. Returns 0 or 1 (the original returns the whole eax of 0x41AA70, see ChangeKindTo). Called by the
       any-where role's slot 18 (0x4195B0) and by the trade role's 0x41CA50, which reads al. The name is a guess. */
    static uint32_t ChangeKind(CPile *pile, int kind);

    /* 0x41AAE0 (thiscall, two arguments: the amount, the sector index; ret 8): the pile's statistics of the amount. A zero amount
       does nothing. With a sector index not above 0 the sector is the one of the pile's cell: the cell's object id (the word at
       0x9A4124[cell]) gives the TileRecord whose ecoSector is the index into the sector table 0x7798A4; index 0 or
       less there ends the call. The sector's stock of the pile kind (CEcoSector::AddStock, 0x49DA10) gets the amount, then the
       statistics of the sector's owner get the amount: CStatistic::Add for a positive amount, Subtract of -amount otherwise. */
    void CountAmount(int amount, int sector);

    /* 0x41AA00 (thiscall, no arguments; ret 0): the pile's eco sector gets the pile. The tile word of the pile's cell selects its
       TileRecord; the record's eco sector index selects the sector (slots[index] of the manager) and, when the amount byte (+0x45)
       is above the claimed byte (+0x46), that sector's ProducePile(this) runs. Void: see CPile.cpp (the only caller reads no eax). */
    void RequestProduction();

    /* 0x41A0F0 (cdecl, one argument: the block; ret 0): the pile pool's free. The pool at 0x68CF60 has a util::BlockPool
       (the free head at +0x10, the debug flag at +0x14); with its debug flag the block is checked first (0x588910, kept
       original), then it goes to the free head. */
    static void FreeBlock(void *block);

    /* 0x41A080 (cdecl, one argument: the size; ret 0): the pile pool's alloc, the twin of FreeBlock. A nonzero size larger than the
       block size throws "Sizes mismatch." (the original's exception, not reproduced as a throw: see CPile.cpp); an empty free list
       is refilled (0x5888A0), the head is taken, and with the pool's debug flag the block is marked (0x5888E0) and the marked
       pointer returned. The result is the block as taken from the list (no NULL check, as the original). */
    static void *AllocBlock(int size);

    /* 0x402DB0 (cdecl, one argument: the object id; ret 0): the id when the object at that id is a pile (kind
       ObjectKind::Pile), else 0. The shared object table is read with the id as its index (no range check, as the original). */
    static unsigned IdIfPile(unsigned id);
    /* 0x401C40 (cdecl, two arguments: the cell index, the object id; ret 0): SetCellWord. Writes the id (as a word) to the object
       store (0x6829A4) at the cell. A positive id sets the cell flags 0x7 in 0x681E04 and 0x2 in 0x681CF0; otherwise the flags
       become (flags & 0xFA) | 2 and bit 0x2 of 0x681CF0 is cleared. Static. */
    static void SetCellWord(unsigned cell, int id);

    /* the fields, by the original's offsets; the names come from the code that reads or writes them */
    uint8_t  byte24;                 /* +0x24: zeroed by the constructor */
    uint8_t  byte25;                 /* +0x25: zeroed by the constructor */
    uint16_t word26;                 /* +0x26: zeroed by the constructor */
    uint16_t word28;                 /* +0x28: zeroed by the constructor */
    uint16_t word2A;                 /* +0x2A: zeroed by the constructor */
    uint32_t dword2C;                /* +0x2C: zeroed by the constructor */
    int      managerAnswer;          /* +0x30: the object manager's answer (ObjectBase::RegisterForLogicUpdate); -1 at construction */
    uint8_t  amountLow;              /* +0x34: the low byte of the amount. In the original this is the event vector's allocator byte, but CPile keeps the byte as data, so the vector is not a msvc6::Vector here (its alloc byte would be written by the amount) */
    void    *eventsBegin;            /* +0x38: the CEntityEvent records (0x18 bytes each, vtable 0x5C2524) */
    void    *eventsEnd;              /* +0x3C */
    void    *eventsCap;              /* +0x40 */
    uint8_t  pileKind;               /* +0x44: the pile kind (the statistics index of 0x41AAE0) */
    uint8_t  amountByte;             /* +0x45: the low byte of the amount */
    uint8_t  claimedItemCount;       /* +0x46: items claimed for taking: ReserveItems adds one per item, TakeClaim and TakeAmount clear it; available = amountByte - this */
    uint8_t  reservedRoomCount;      /* +0x47: room reserved for incoming items: AddReserve adds one, ReleaseReserve takes one; room = 8 - this - amountByte */
    PileRoleType roleType;           /* +0x48: the role's type, the argument of the role factory 0x41B4D0 (zeroed by the constructor) */
    uint8_t  byte49;                 /* +0x49: the constructor's ninth argument */
    uint8_t  imageFrame;             /* +0x4A: the constructor's eighth argument; the frame passed to the image helper 0x5865A0 (WriteImageRecord, StepAndDraw) */
    uint16_t word4C;                 /* +0x4C: the constructor's tenth argument (a short in the save) */
    uint16_t word4E;                 /* +0x4E: the constructor's eleventh argument (a short in the save) */
    uint8_t  flag50;                 /* +0x50: a bool of the save (set by the load only) */
    uint8_t  pad51;                  /* +0x51 */
    uint16_t linkedObjectId;         /* +0x52: id of the object linked to the pile (CObjectList): SetWord52OrRelease sets it, ReplaceRole notifies that object through slot 16 */
    uint8_t  roleOwned;              /* +0x54: nonzero when the role object belongs to the pile (freed through its slot 19) */
    game::roles::IPileRole *role;    /* +0x58: the pile role object (IPileRole, see above) */
    game::tasks::CTaskEntryList subRecord; /* +0x5C..+0x7C: the sub-record (8 entries and the count) */
};

static_assert(offsetof(CPile, word2A) == 0x2A, "word2A");
static_assert(offsetof(CPile, managerAnswer) == 0x30, "managerAnswer");
static_assert(offsetof(CPile, amountLow) == 0x34, "amountLow");
static_assert(offsetof(CPile, eventsBegin) == 0x38, "eventsBegin");
static_assert(offsetof(CPile, eventsCap) == 0x40, "eventsCap");
static_assert(offsetof(CPile, pileKind) == 0x44, "pileKind");
static_assert(offsetof(CPile, amountByte) == 0x45, "amountByte");
static_assert(offsetof(CPile, claimedItemCount) == 0x46, "claimedItemCount");
static_assert(offsetof(CPile, roleType) == 0x48, "roleType");
static_assert(offsetof(CPile, byte49) == 0x49, "byte49");
static_assert(offsetof(CPile, imageFrame) == 0x4A, "imageFrame");
static_assert(offsetof(CPile, word4C) == 0x4C, "word4C");
static_assert(offsetof(CPile, word4E) == 0x4E, "word4E");
static_assert(offsetof(CPile, flag50) == 0x50, "flag50");
static_assert(offsetof(CPile, linkedObjectId) == 0x52, "linkedObjectId");
static_assert(offsetof(CPile, roleOwned) == 0x54, "roleOwned");
static_assert(offsetof(CPile, role) == 0x58, "role");
static_assert(offsetof(CPile, subRecord) == 0x5C, "subRecord");

}

/* the hook entries (thiscall unless noted) */
game::simulation::CPile *CC_THISCALL S4R_CPile_Construct(game::simulation::CPile *self, int x, int y, uint8_t pileKind, int amount,
                                                         uint8_t roleOwned, game::roles::IPileRole *role, int id, uint8_t imageFrame,
                                                         uint8_t byte49, uint16_t word4C, uint16_t word4E);
game::simulation::CPile *CC_THISCALL S4R_CPile_ConstructForLoad(game::simulation::CPile *self, void *stream);
void CC_THISCALL S4R_CPile_LogicUpdate(game::simulation::CPile *self);
void CC_THISCALL S4R_CPile_Destruct(game::simulation::CPile *self);
game::simulation::CPile *CC_THISCALL S4R_CPile_ScalarDeleting(game::simulation::CPile *self, unsigned flags);
int32_t CC_THISCALL S4R_CPile_ReturnGlobal627750(game::simulation::CPile *self);
int32_t CC_THISCALL S4R_CPile_ReturnZero(game::simulation::CPile *self, int32_t unused); /* 0x41A5D0 */
int32_t CC_THISCALL S4R_CPile_RoomScore(game::simulation::CPile *self); /* 0x41A760 (thiscall, no arguments, plain ret) */
int32_t CC_THISCALL S4R_CPile_HasAvailable(game::simulation::CPile *self, int32_t unused1, int32_t unused2); /* 0x41A5C0 (ret 8) */
void CC_THISCALL S4R_CPile_NoOpSlot8(game::simulation::CPile *self, int32_t unused); /* 0x41A5E0 */
void CC_THISCALL S4R_CPile_QueueStepSlot16(game::simulation::CPile *self, int32_t objectId); /* 0x41A890 */
int32_t CC_THISCALL S4R_CPile_ReturnWord52WhenZero(game::simulation::CPile *self, int32_t arg); /* 0x41A9E0 */
void CC_THISCALL S4R_CPile_VisitSubRecordSlot20(game::simulation::CPile *self, uint32_t arg); /* 0x41A900 */
uint32_t CC_THISCALL S4R_CPile_GetPileKind(game::simulation::CPile *self);
uint32_t CC_THISCALL S4R_CPile_GetAmountByte(game::simulation::CPile *self);
void CC_CDECL S4R_CPile_FreeBlock(void *block);
void *CC_CDECL S4R_CPile_AllocBlock(int size);
unsigned CC_CDECL S4R_CPile_IdIfPile(unsigned id);
int CC_THISCALL S4R_CPile_AddAmount(game::simulation::CPile *self, int count);
void CC_THISCALL S4R_CPile_TakeAmount(game::simulation::CPile *self, int count);
void CC_THISCALL S4R_CPile_CountAmount(game::simulation::CPile *self, int amount, int sector);
void CC_THISCALL S4R_CPile_SetWord52OrRelease(game::simulation::CPile *self, int32_t skip, int32_t value); /* 0x41A980 */
void CC_THISCALL S4R_CPile_HandleRoleEvent(game::simulation::CPile *self, const game::tasks::CEntityEvent *entityEvent); /* 0x41A840 */
game::simulation::DrawRecord *CC_THISCALL S4R_CPile_StepAndDraw(game::simulation::CPile *self); /* 0x41A230 (slot 5) */
void CC_CDECL S4R_CPile_SetCellWord(unsigned cell, int id); /* 0x401C40 (ret 0) */
void CC_THISCALL S4R_CPile_WriteImageRecord(game::simulation::CPile *self, int32_t *record); /* 0x41A2A0 (ret 4) */
void CC_THISCALL S4R_CPile_QueueStep(game::simulation::CPile *self, int objectId); /* 0x41A8C0 (ret 4) */
void CC_THISCALL S4R_CPile_Dump(game::simulation::CPile *self, void *stream); /* 0x419EF0 (ret 4) */
void CC_THISCALL S4R_CPile_ReleaseFromWorld(game::simulation::CPile *self); /* 0x41A130 (ret 0; slot 4) */
void CC_THISCALL S4R_CPile_GivePileToOwner(game::simulation::CPile *self, uint32_t ownerId); /* 0x41A400 (ret 4) */
uint32_t CC_THISCALL S4R_CPile_ReplaceRole41A320(game::simulation::CPile *self, unsigned roleType); /* 0x41A320 (ret 4; returns eax) */
void CC_THISCALL S4R_CPile_AddEntry(game::simulation::CPile *self, int objectId, int amount, int flag); /* 0x41A910 (ret 0xC) */
uint32_t CC_THISCALL S4R_CPile_ChangeKind(void *unusedEcx, game::simulation::CPile *pile, int kind); /* 0x41C050 (static; ret 8) */
bool CC_THISCALL S4R_CPile_ChangeKindTo(game::simulation::CPile *self, int kind); /* 0x41AA70 (ret 4) */
void CC_THISCALL S4R_CPile_ReserveItems(game::simulation::CPile *self, int count); /* 0x41A5F0 (ret 4) */
void CC_THISCALL S4R_CPile_AddFromReserve(game::simulation::CPile *self, int count); /* 0x41A420 (ret 4) */
void CC_THISCALL S4R_CPile_TakeClaimed(game::simulation::CPile *self, int count); /* 0x41A490 (ret 4) */
void CC_THISCALL S4R_CPile_RequestProduction(game::simulation::CPile *self); /* 0x41AA00 (ret 0) */
void CC_THISCALL S4R_CPile_ReleaseClaimed(game::simulation::CPile *self, int count); /* 0x41A620 (ret 4) */
void CC_THISCALL S4R_CPile_ReleaseReserve(game::simulation::CPile *self); /* 0x41A670 (ret 0) */
void CC_THISCALL S4R_CPile_AddReserve(game::simulation::CPile *self); /* 0x41A650 (ret 0) */
void CC_THISCALL S4R_CPile_AddReserveEntry(game::simulation::CPile *self, int objectId); /* 0x41A950 (ret 4) */
void CC_THISCALL S4R_CPile_LeaveSector(game::simulation::CPile *self, int sector); /* 0x41ABD0 (ret 4) */
void CC_THISCALL S4R_CPile_EnterSector(game::simulation::CPile *self, int sector); /* 0x41AB70 (ret 4) */
void CC_THISCALL S4R_CPile_MoveBetweenSectors(game::simulation::CPile *self, int from, int to); /* 0x41AC00 (ret 8) */

#endif
