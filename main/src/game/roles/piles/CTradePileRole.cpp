/* game/roles/piles/CTradePileRole.cpp - CTradePileRole (CTradePileRole.hpp): 0x41C480 (constructor), 0x41C4A0 (TypeId),
   0x41C8D0 (slot 4), 0x41CC90 (slot 5), 0x41CCD0 (slot 6), 0x41CD10 (slot 7), 0x41CD20 (slot 8), 0x41C630 (slot 9, Attach),
   0x41CB90 (slot 12), 0x41CBE0 (slot 13), 0x41C9B0 (slot 16), 0x41CA00 (slot 17), 0x41C4B0 (slot 19, the scalar deleting
   destructor), 0x41CB60 (State), 0x41CB80 (Counter), 0x41CB70 (SetCounter).
   0x41C780 (slot 2), 0x41C830 (slot 3), 0x41C660 (slot 10), 0x41CC50 (slot 14), 0x41C950 (slot 15), 0x41CA50 (slot 18).
   0x41C5A0 (slot 1, Dump: IPileRole::Dump, then ' ' 2 ' ', state, counter and amountTaken as int).
   Also rebuilt: the load constructor (0x41C4E0).
   The pile helpers 0x41A690, 0x41A6F0 and 0x41A790, the sector lookup 0x4202D0, 0x49AB10 and the object tables are the original's. */
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CBuilding.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::CObjectList;

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */

/* the pile's virtual slot 10 is CPile::GetAmountByte (0x419C30, ret 0; the byte at +0x45). The helpers below call it as "GetHealth" */
#define PILE_VT_GETBYTE21(p)  ((p)->CallGetHealth())
/* the pile's virtual slot 15 (offset 0x3C; no arguments, ret 0) */
#define PILE_VT_15(p)         ((p)->CallSlot15())

/* the trade states compared by the functions (the value of State()) */
#define TRADE_STATE_1  1
#define TRADE_STATE_2  2
#define TRADE_STATE_3  3
#define TRADE_STATE_4  4
#define TRADE_STATE_0  0

/* the object kind word of a table entry that the slot 4 step looks for */
#define TRADE_ENTRY_KIND_WORD 0x22

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x41C480 (thiscall, no arguments; ret 0): the constructor */
void CTradePileRole::Construct()
{
    savedWord = 0;
    amountTaken = 0;
    state = 0;
    counter = 0;
}

/* 0x41C4A0 (thiscall, no arguments; ret 0) */
int CTradePileRole::TypeId()
{
    return CTradePileRole::GlobalTypeId();
}

/* 0x41C8D0 (thiscall, one argument: the pile; ret 4): the base step replacement of the trade role (slot 4) */
void CTradePileRole::Slot4(game::simulation::CPile *pile)
{
    if (Counter() != 0)
        return;
    if (pile->reservedRoomCount != 0)
        return;
    if (pile->flag50 != 0) {
        S4R_RemoveFromCellList(pile, 0, 0);
        pile->flag50 = 0;
    }
    state = TRADE_STATE_0;
    int index = pile->linkedObjectId;               /* zero-extended ushort at +0x52 */
    pile->pileKind = 0;                     /* mov byte [edi+0x44], 0 (the pile's kind byte is cleared here, see CPile.hpp) */
    if (index <= 0)
        return;
    game::simulation::ObjectBase *entry = reinterpret_cast<game::simulation::ObjectBase *>(CObjectList::Instance()[index]);
    if (entry->type != TRADE_ENTRY_KIND_WORD)
        return;
    uint32_t sectorIndex = reinterpret_cast<game::simulation::CBuilding *>(entry)->CellRecordHighWord();
    static_cast<game::ecosector::CEcoSector *>(reinterpret_cast<void **>(game::ecosector::CEcoSectorManager::Instance().slots)[sectorIndex])->AddPairV1A8(index, pile->id);
}

/* 0x41CC90 (thiscall, one argument: the pile; ret 4): slot 5 */
void CTradePileRole::Slot5(game::simulation::CPile *pile)
{
    if (State() != TRADE_STATE_2)
        return;
    if (PILE_VT_GETBYTE21(pile) != pile->claimedItemCount)
        return;
    if (pile->flag50 == 0)
        return;
    S4R_RemoveFromCellList(pile, 0, 0);
    pile->flag50 = 0;
}

/* 0x41CCD0 (thiscall, one argument: the pile; ret 4): slot 6 */
void CTradePileRole::Slot6(game::simulation::CPile *pile)
{
    if (State() != TRADE_STATE_2)
        return;
    if (PILE_VT_GETBYTE21(pile) != pile->claimedItemCount)
        return;
    if (pile->flag50 != 0)
        return;
    S4R_AddToCellList(pile, 0, 0);
    pile->flag50 = 1;
}

/* 0x41CD10 (thiscall, one argument, not read; ret 4): slot 7 */
void CTradePileRole::Slot7(game::simulation::CPile *pile)
{
    (void)pile;
    if (static_cast<int32_t>(counter) > 0)
        counter = counter - 1;
}

/* 0x41CD20 (thiscall, one argument: the pile; ret 4): slot 8 */
void CTradePileRole::Slot8(game::simulation::CPile *pile)
{
    int32_t current = static_cast<int32_t>(counter);
    uint32_t reservedRoomCount = pile->reservedRoomCount;
    uint32_t got = PILE_VT_GETBYTE21(pile);
    int32_t limit = game::simulation::CPile::kCapacity - static_cast<int32_t>(reservedRoomCount) - static_cast<int32_t>(got);
    if (current < limit)
        counter = static_cast<uint32_t>(current + 1);
}

/* 0x41C630 (thiscall, one argument: the pile; ret 4): slot 9, the attach (the interface attach is not called) */
uint32_t CTradePileRole::Attach(game::simulation::CPile *pile)
{
    savedWord = pile->id;
    pile->roleType = game::simulation::PileRoleType::Trade;
    pile->word2A = 0;
    pile->word28 = 0;
    pile->flag50 = 0;
    state = 0;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pile));
}

/* 0x41CB90 (thiscall, two arguments: the pile, the value; ret 8): slot 12 */
void CTradePileRole::Slot12(game::simulation::CPile *pile, int value)
{
    if (State() != TRADE_STATE_1)
        return;
    if (static_cast<int>(PILE_VT_GETBYTE21(pile)) <= static_cast<int>(pile->claimedItemCount))
        return;
    if (pile->flag50 != 0)
        return;
    int amount = static_cast<int>(PILE_VT_GETBYTE21(pile)) - static_cast<int>(pile->claimedItemCount);
    S4R_AddToCellList(pile, static_cast<uint32_t>(amount), static_cast<uint32_t>(value));
    pile->flag50 = 1;
}

/* 0x41CBE0 (thiscall, two arguments: the pile, the value; ret 8; returns false): slot 13 */
uint8_t CTradePileRole::Slot13(game::simulation::CPile *pile, int value)
{
    if (State() == TRADE_STATE_1) {
        if (PILE_VT_GETBYTE21(pile) == pile->claimedItemCount && pile->flag50 != 0) {
            S4R_RemoveFromCellList(pile, 0, 0);
            pile->flag50 = 0;
        }
    }
    if (State() == TRADE_STATE_2) {
        int got = static_cast<int>(PILE_VT_GETBYTE21(pile));
        S4R_RemoveFromCellList(pile, static_cast<uint32_t>(got), static_cast<uint32_t>(value));
        pile->flag50 = 0;
    }
    return 0;
}

/* 0x41C9B0 (thiscall, one argument: the pile; ret 4): slot 16 */
void CTradePileRole::Slot16(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    if (State() != TRADE_STATE_1)
        return;
    if (static_cast<int>(PILE_VT_GETBYTE21(pile)) <= 0)
        return;
    if (pile->flag50 != 0)
        return;
    S4R_AddToCellList(pile, static_cast<uint32_t>(static_cast<int>(PILE_VT_GETBYTE21(pile))), 0);
    pile->flag50 = 1;
}

/* 0x41CA00 (thiscall, one argument: the pile; ret 4): slot 17 */
void CTradePileRole::Slot17(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    if (State() == TRADE_STATE_1 && pile->flag50 != 0) {
        S4R_RemoveFromCellList(pile, static_cast<uint32_t>(static_cast<int>(PILE_VT_GETBYTE21(pile))), 0);
        pile->flag50 = 0;
    }
    pile->RegisterForLogicUpdate(1);
}

/* the object of CObjectList entry id (0x738A4C, one pointer per object id) */
static game::simulation::ObjectBase *ListEntry(uint32_t id)
{
    return reinterpret_cast<game::simulation::ObjectBase *>(CObjectList::Instance()[static_cast<int>(id)]);
}

/* the word at +0x58 of an entry: the object its functions run on. A null entry reads address 0x58 and faults, as the original */
static void *EntryObject58(game::simulation::ObjectBase *entry)
{
    return static_cast<game::simulation::CPile *>(entry)->role;
}

/* the eco sector of a cell: the cell word at 0x681DFC selects a tile record of 20 bytes at 0x9040FC; the high word of the
   record's first dword is the sector */
static uint32_t SectorOfCell(uint32_t cell)
{
    uint32_t record = game::map::Landscape::Get().TileIds()[cell];
    return game::map::TileRecord::At(record).EcoSectorIndex();
}

/* 0x41C780 (thiscall, two arguments: the pile, the value; ret 8): slot 2 */
void CTradePileRole::Slot2(game::simulation::CPile *pile, uint32_t value)
{
    uint32_t s = State();
    if (s == TRADE_STATE_1 || s == TRADE_STATE_3) {
        game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
        uint32_t result = PILE_VT_15(pile);
        static_cast<game::simulation::CBuilding *>(entry)->ReleaseToRole(result);
    }
    if (State() == TRADE_STATE_2) {
        game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
        uint32_t kindWord = entry->type;
        uint32_t result = PILE_VT_15(pile);
        game::script::CGameScriptManager *manager = game::script::CGameScriptManager::OfGameRun();
        if (manager->handlers[17].count > 0)   /* the script manager's count of event 0x11 */
            manager->FireEvent(0x11, static_cast<int32_t>(kindWord), static_cast<int32_t>(result), 1);
        if (PILE_VT_GETBYTE21(pile) - value == static_cast<uint32_t>(pile->claimedItemCount) && pile->flag50 == 0) {
            S4R_AddToCellList(pile, 1, 0);
            pile->flag50 = 1;
        }
    }
}

/* 0x41C830 (thiscall, two arguments: the pile and an argument that is not read; ret 8): slot 3 */
void CTradePileRole::Slot3(game::simulation::CPile *pile, uint32_t ignored)
{
    (void)ignored;
    if (State() == TRADE_STATE_1) {
        game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
        if (entry == nullptr || static_cast<uint8_t>(entry->kind) != 8)
            entry = nullptr;                       /* a building is kind 8; the original reads +0x58 of null here and faults */
        void *object = EntryObject58(entry);
        uint32_t result = PILE_VT_15(pile);
        static_cast<game::roles::buildings::CTradingBuildingRole *>(object)->NoOpStub(result);
        if (PILE_VT_GETBYTE21(pile) == 0 && Counter() == 0 && pile->reservedRoomCount == 0) {
            if (pile->flag50 != 0) {
                S4R_RemoveFromCellList(pile, 0, 0);
                pile->flag50 = 0;
            }
            state = TRADE_STATE_0;
            pile->pileKind = 0;
        }
    }
    if (state == TRADE_STATE_4) {
        if (static_cast<int32_t>(PILE_VT_GETBYTE21(pile)) <= 0) {
            amountTaken = 0;
            state = TRADE_STATE_0;
            pile->pileKind = 0;
        }
    }
}

/* 0x41C660 (thiscall, one argument: the pile; ret 4): slot 10 */
void CTradePileRole::Slot10(game::simulation::CPile *pile)
{
    uint32_t s = State();
    if (s == TRADE_STATE_1 || s == TRADE_STATE_3) {
        if (pile->flag50 == 0) {
            if (Counter() != 0) {
                uint32_t sector = SectorOfCell(pile->CellIndex());
                uint16_t index = pile->linkedObjectId;
                game::simulation::ObjectBase *entry = ListEntry(index);
                if (entry == nullptr || static_cast<uint8_t>(entry->kind) != 8)
                    entry = nullptr;               /* the original reads +0x14 of null here and faults */
                if (entry->HasFlag(game::simulation::ObjectFlags::Working)) {
                    void *target = game::ecosector::CEcoSectorManager::Instance().slots[sector];
                    uint32_t result = PILE_VT_15(pile);
                    static_cast<game::ecosector::CEcoSector *>(target)->PushToKindQueue(index, result);
                }
            }
            pile->RegisterForLogicUpdate(0x1F);
        }
    }
    if (State() == TRADE_STATE_2) {
        game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
        if (entry != nullptr && static_cast<uint8_t>(entry->kind) == 8 && entry->type != 0x22
            && entry->HasFlag(game::simulation::ObjectFlags::Working)
            && static_cast<int32_t>(PILE_VT_GETBYTE21(pile)) - static_cast<int32_t>(pile->claimedItemCount) >= 1) {
            game::ecosector::CEcoSector *target = game::ecosector::CEcoSectorManager::Instance().slots[SectorOfCell(pile->CellIndex())];
            target->ProducePile(pile);
        }
        pile->RegisterForLogicUpdate(0x1F);
    }
}

/* 0x41CC50 (thiscall, three arguments: the pile, cellA, cellB; ret 0xC): slot 14 (the eax at the return is not kept) */
void CTradePileRole::Slot14(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    IPileRole::Slot14(pile, cellA, cellB);
    game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
    if (entry->type == 0x22)
        static_cast<game::roles::buildings::CTradingBuildingRole *>(EntryObject58(entry))->MovePileCells(pile, cellA, cellB);
}

/* 0x41C950 (thiscall, two arguments: the pile, the object id; ret 8): slot 15. Returns the eax of 0x41A320 (its tail is the call) */
uint32_t CTradePileRole::Slot15(game::simulation::CPile *pile, uint32_t id)
{
    if (static_cast<int32_t>(id) > 0) {
        game::simulation::ObjectBase *entry = ListEntry(id);
        if (entry->type == 0x22)
            static_cast<game::roles::buildings::CStorageBuildingRole *>(EntryObject58(entry))->ClearListedPile(pile->id);
    }
    if (pile->flag50 == 1) {
        uint32_t health = PILE_VT_GETBYTE21(pile);
        if (static_cast<int32_t>(health) > 0) {
            S4R_RemoveFromCellList(pile, health, 0);
            pile->flag50 = 0;
        }
    }
    return pile->ReplaceRole(3);
}

/* 0x41CA50 (thiscall, two arguments: the pile, the value; ret 8; returns the low byte of 0x41C050): slot 18 */
uint8_t CTradePileRole::Slot18(game::simulation::CPile *pile, uint32_t value)
{
    uint32_t result = PILE_VT_15(pile);
    uint8_t answer = static_cast<uint8_t>(game::simulation::CPile::ChangeKind(static_cast<game::simulation::CPile *>(pile), static_cast<int>(value)));
    game::simulation::ObjectBase *entry = ListEntry(pile->linkedObjectId);
    if (entry->type == 0x22)
        static_cast<game::roles::buildings::CTradingBuildingRole *>(EntryObject58(entry))->PileIndexStep(pile->id, result, value);
    else if (entry->type == 0x21)
        static_cast<game::roles::buildings::CTradingBuildingRole *>(EntryObject58(entry))->AddCounterToTable180(pile->id, result, value);
    return answer;
}

/* 0x41CB60 (thiscall, no arguments; ret 0) */
uint32_t CTradePileRole::State()
{
    return state;
}

/* 0x41CB80 (thiscall, no arguments; ret 0) */
uint32_t CTradePileRole::Counter()
{
    return counter;
}

/* 0x41CB70 (thiscall, one argument: the value; ret 4) */
void CTradePileRole::SetCounter(uint32_t value)
{
    counter = value;
}

/* 0x41CD50 (thiscall, three stack arguments: count, index, pile; ret 0xC; returns the amount taken). The index is not read by the
   original. A null pile returns count. Otherwise the amount is the pile's slot 10 value minus amountTaken (read before the call); a
   nonpositive amount returns 0; else amountTaken takes the amount (or the count, when the count is the smaller) and that is returned. */
int32_t CTradePileRole::TakeAmountFromPile(int32_t count, int32_t index, game::simulation::ObjectBase *pile)
{
    (void)index;
    if (pile == nullptr)
        return count;
    const uint32_t old = amountTaken;
    const int32_t amount = static_cast<int32_t>(pile->CallGetHealth()) - static_cast<int32_t>(old);
    if (amount <= 0)
        return 0;
    if (amount < count) {
        amountTaken = old + static_cast<uint32_t>(amount);
        return amount;
    }
    amountTaken = old + static_cast<uint32_t>(count);
    return count;
}

/* 0x41CAC0 (thiscall, one argument: the new state; ret 4). See CTradePileRole.hpp. The second part reads the pile again, as the
   original does; the amount getter (slot 10) only reads a byte, so the amount of the first part is reused in the first part only. */
void CTradePileRole::SetState(uint32_t value)
{
    if (state == TRADE_STATE_4)
        amountTaken = 0;
    state = value;

    if (value == TRADE_STATE_1 || value == TRADE_STATE_3) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *>(ListEntry(savedWord));
        if (pile->flag50 != 0) {
            const uint32_t amount = PILE_VT_GETBYTE21(pile);
            if (static_cast<int>(amount) > static_cast<int>(pile->claimedItemCount)) {
                S4R_RemoveFromCellList(pile, amount, 0);
                pile->flag50 = 0;
            }
        }
    }
    if (state == TRADE_STATE_2) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *>(ListEntry(savedWord));
        if (PILE_VT_GETBYTE21(pile) != 0 && pile->flag50 == 0) {
            S4R_AddToCellList(pile, 1, 0);
            pile->flag50 = 1;
        }
    }
}

/* 0x41CDA0 (thiscall, no arguments; ret 0): the field at +0x10 (amountTaken) */
uint32_t CTradePileRole::Field10()
{
    return amountTaken;
}

/* 0x41C5A0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base's dump, then ' ' 2 ' ', then
   each of the dwords state (+0x08), counter (+0x0C) and amountTaken (+0x10) as a signed int, each with a space before and after */
void CTradePileRole::Dump(io::stream::TextWriter &os)
{
    IPileRole::Dump(os);
    os << ' '; os << 2u; os << ' ';
    os << ' '; os << static_cast<int>(state); os << ' ';
    os << ' '; os << static_cast<int>(counter); os << ' ';
    os << ' '; os << static_cast<int>(amountTaken); os << ' ';
}

/* 0x41C4E0 (thiscall, one argument: the stream; ret 4; returns this): see CTradePileRole.hpp */
CTradePileRole *CTradePileRole::ConstructForLoad(io::stream::TextReader &stream)
{
    LoadBase(stream);
    amountTaken = 0;

    unsigned version = 0;
    stream >> (&version);
    if (version == 0)
        game::persistence::ThrowInvalidEntityVersion();
    int32_t value = 0;
    stream >> (&value);
    state = static_cast<uint32_t>(value);
    stream >> (&value);
    counter = static_cast<uint32_t>(value);
    if (version != 1) {
        stream >> (&value);
        amountTaken = static_cast<uint32_t>(value);
    }
    return this;
}

}
}
}

CC_THISCALL void S4R_CTradePileRole_Construct(game::roles::piles::CTradePileRole *self)
{
    self->game::roles::piles::CTradePileRole::Construct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CTradePileRole_TypeId(game::roles::piles::CTradePileRole *self)
{
    auto result = self->game::roles::piles::CTradePileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Slot4(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot4(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot5(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot5(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot6(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot6(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot7(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot7(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot8(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot8(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CTradePileRole_Attach(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CTradePileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Slot12(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value)
{
    self->game::roles::piles::CTradePileRole::Slot12(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CTradePileRole_Slot13(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, int value)
{
    auto result = self->game::roles::piles::CTradePileRole::Slot13(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Slot16(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot17(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot2(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t value)
{
    self->game::roles::piles::CTradePileRole::Slot2(pile, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot3(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t ignored)
{
    self->game::roles::piles::CTradePileRole::Slot3(pile, ignored);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot10(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CTradePileRole::Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradePileRole_Slot14(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    self->game::roles::piles::CTradePileRole::Slot14(pile, cellA, cellB);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CTradePileRole_Slot15(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t id)
{
    auto result = self->game::roles::piles::CTradePileRole::Slot15(pile, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CTradePileRole_Slot18(game::roles::piles::CTradePileRole *self, game::simulation::CPile *pile, uint32_t value)
{
    auto result = self->game::roles::piles::CTradePileRole::Slot18(pile, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41C4B0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the compiler's
   (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CTradePileRole *S4R_CTradePileRole_ScalarDeleting(game::roles::piles::CTradePileRole *self, uint8_t flags)
{
    self->game::roles::piles::CTradePileRole::~CTradePileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL uint32_t S4R_CTradePileRole_State(game::roles::piles::CTradePileRole *self)
{
    auto result = self->game::roles::piles::CTradePileRole::State();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CTradePileRole_Counter(game::roles::piles::CTradePileRole *self)
{
    auto result = self->game::roles::piles::CTradePileRole::Counter();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_SetCounter(game::roles::piles::CTradePileRole *self, uint32_t value)
{
    self->game::roles::piles::CTradePileRole::SetCounter(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x41CD50 (thiscall, three stack arguments; ret 0xC) */
CC_THISCALL int32_t S4R_CTradePileRole_TakeAmountFromPile(game::roles::piles::CTradePileRole *self, int32_t count, int32_t index, game::simulation::ObjectBase *pile)
{
    const int32_t result = self->game::roles::piles::CTradePileRole::TakeAmountFromPile(count, index, pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_SetState(game::roles::piles::CTradePileRole *self, uint32_t value)
{
    self->game::roles::piles::CTradePileRole::SetState(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CTradePileRole_Field10(game::roles::piles::CTradePileRole *self)
{
    auto result = self->game::roles::piles::CTradePileRole::Field10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CTradePileRole_Dump(game::roles::piles::CTradePileRole *self, void *stream)
{
    self->game::roles::piles::CTradePileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CTradePileRole *S4R_CTradePileRole_ConstructForLoad(game::roles::piles::CTradePileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CTradePileRole *result = new (self) game::roles::piles::CTradePileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
