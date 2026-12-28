/**
 * @file CInternationalTrader.cpp
 * @brief CInternationalTrader (namespace game::trade): the base-part vptr store (0x4B1180, vtable 0x5D76E8), and the virtual
 *        slots 0 (Load, 0x4B1360) and 1 (Save, 0x4B1560), which walk the table at 0x794F24.
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "CInputProcessor.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/trade/CInternationalTrader.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "io/stream/CMemStream.hpp"

using game::trade::CInternationalTrader;

/* 0x4B1180 (thiscall, no arguments; ret 0): stores the vptr 0x5D76E8 at +0x00 and nothing else */
void CInternationalTrader::SetVtableOnly()
{
    StoreVtable(this, reinterpret_cast<const void *>(kVtable));
}

void CC_THISCALL S4R_CInternationalTrader_SetVtableOnly(CInternationalTrader *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B1340 (thiscall, no arguments; ret 0; returns this): the listing stores +0x08 = 1, then the vptr, then calls
   0x4B1190 (rebuilt as S4R_InitTables4B1190: cdecl, no arguments; its SEH frame is not reproduced), then +0x04 = -1
   and eax = this. The call takes no argument from this object. */
CInternationalTrader *CInternationalTrader::Construct()
{
    version08 = 1;
    vtable = kVtable;
    S4R_InitTables4B1190();
    tradingPlayer = -1;
    return this;
}

CInternationalTrader *CC_THISCALL S4R_CInternationalTrader_Construct(CInternationalTrader *self)
{
    CInternationalTrader *const result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the table at 0x794F24 (begin) and 0x794F28 (end) of the entries */
CInternationalTrader::Entry **TableBegin()
{
    return reinterpret_cast<CInternationalTrader::Entry **>(CInternationalTrader::Table().first);
}

CInternationalTrader::Entry **TableEnd()
{
    return reinterpret_cast<CInternationalTrader::Entry **>(CInternationalTrader::Table().last);
}

/* stream slot 0: read(stream, buffer, count) */
void StreamRead(void *stream, void *buffer, uint32_t count)
{
    static_cast<io::stream::CMemStream *>(stream)->Read(buffer, count);
}

/* stream slot 4: write(stream, buffer, count) */
void StreamWrite(void *stream, const void *buffer, uint32_t count)
{
    static_cast<io::stream::CMemStream *>(stream)->WriteBytes(buffer, count);
}

/* the tail insert of the original (before the sentinel, the same links as msvc6 list::insert): a node from game_new(0x168),
   linked as the original links it, then the record copied to its value. The list's size is left to the caller, as the
   original leaves it (it adds one after each record). */
void InsertRecordLast(msvc6::List<CInternationalTrader::Record> &list, const CInternationalTrader::Record &value)
{
    msvc6::ListNode<CInternationalTrader::Record> *const head = list.head;
    msvc6::ListNode<CInternationalTrader::Record> *last = head->prev;
    msvc6::ListNode<CInternationalTrader::Record> *const node = util::Alloc<msvc6::ListNode<CInternationalTrader::Record>>();
    node->next = head;
    if (last == nullptr)
        last = node;
    node->prev = last;
    head->prev = node;
    last->next = node;
    node->value = value;
}

} /* namespace */

/* 0x4B1360 (stdcall: the object (not read), the stream; ret 8; virtual slot 0). Listing: the tag 0x2D6EBB9B (stream slot 3); the
   version dword, which must be 1 (else the function returns); the count n (signed); then for i in 0..n-1 (the table is read
   again at each i, with no check of the table's size): 9 bytes into the entry's +0x1C; the count of list A is zeroed and read
   (4 bytes), then that many records, each read into a buffer whose first dword is -1 and second dword 0 (the rest zero, then the
   read fills the 0x160 bytes), appended to list A with its size counted up; the count of list B is read into the same variable
   (no zeroing), then its records likewise. At the end the byte 0x794F30 is set to 1. */
void CInternationalTrader::Load(void *object, void *stream)
{
    (void)object;
    static_cast<io::stream::CMemStream *>(stream)->ReadDwordExpect(0x2D6EBB9Bu);
    uint32_t version = 0;
    StreamRead(stream, &version, 4);
    if (version == 1) {
        int32_t n = 0;
        StreamRead(stream, &n, 4);
        for (int32_t i = 0; i < n; ++i) {
            Entry *const entry = TableBegin()[i];
            StreamRead(stream, entry->flagBytes, 9);

            int32_t count = 0;
            StreamRead(stream, &count, 4);
            for (int32_t j = 0; j < count; ++j) {
                Record buffer;
                __builtin_memset(buffer.bytes, 0, sizeof(buffer.bytes));
                *reinterpret_cast<int32_t *>(buffer.bytes) = -1;
                *reinterpret_cast<int32_t *>(buffer.bytes + 4) = 0;
                StreamRead(stream, buffer.bytes, 0x160);
                InsertRecordLast(entry->first, buffer);
                entry->first.size += 1;
            }

            StreamRead(stream, &count, 4);
            for (int32_t j = 0; j < count; ++j) {
                Record buffer;
                __builtin_memset(buffer.bytes, 0, sizeof(buffer.bytes));
                *reinterpret_cast<int32_t *>(buffer.bytes) = -1;
                *reinterpret_cast<int32_t *>(buffer.bytes + 4) = 0;
                StreamRead(stream, buffer.bytes, 0x160);
                InsertRecordLast(entry->second, buffer);
                entry->second.size += 1;
            }
        }
        CInternationalTrader::TableInitialized() = 1;
    }
}

/* 0x4B1560 (stdcall: the object, the stream; ret 8; virtual slot 1). Listing: the tag 0x2D6EBB9B (stream slot 6); the dword at +8
   of the object (its first stack argument; the type is not decoded) is written as the version (slot 4); the count, which is
   (end - begin) >> 2 of the table at 0x794F24 / 0x794F28 (0 when begin is null), is written as a dword; then for each i below the
   count (the table is read again at each i): the 9 bytes at +0x1C, the size of list A (+8) as a dword, the records of list A
   (0x160 bytes each, from each node's value), the size of list B (+0x14) as a dword, and the records of list B. */
void CInternationalTrader::Save(void *object, void *stream)
{
    const uint32_t version = *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(object) + 8);
    static_cast<io::stream::CMemStream *>(stream)->WriteTag(0x2D6EBB9Bu);
    StreamWrite(stream, &version, 4);

    Entry **const begin = TableBegin();
    int32_t count = 0;
    if (begin != nullptr)
        count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(TableEnd()) - reinterpret_cast<uintptr_t>(begin)) >> 2;
    StreamWrite(stream, &count, 4);

    for (int32_t i = 0; i < count; ++i) {
        Entry *const entry = TableBegin()[i];
        StreamWrite(stream, entry->flagBytes, 9);

        uint32_t sizeA = entry->first.size;
        StreamWrite(stream, &sizeA, 4);
        for (msvc6::ListNode<Record> *node = entry->first.head->next; node != entry->first.head; node = node->next)
            StreamWrite(stream, node->value.bytes, 0x160);

        uint32_t sizeB = entry->second.size;
        StreamWrite(stream, &sizeB, 4);
        for (msvc6::ListNode<Record> *node = entry->second.head->next; node != entry->second.head; node = node->next)
            StreamWrite(stream, node->value.bytes, 0x160);
    }
}

/* the hook thunks (stdcall, two stack arguments, ret 8) */
void CC_STDCALL S4R_CInternationalTrader_Load(void *object, void *stream)
{
    CInternationalTrader::Load(object, stream);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CInternationalTrader_Save(void *object, void *stream)
{
    CInternationalTrader::Save(object, stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B1660 / 0x4B1680: the entry table is not checked for the player, nor flagBytes for the offset (as the original) */
void game::trade::CInternationalTrader::SetFlag(uint32_t player, uint32_t offset, uint8_t value)
{
    TableBegin()[player]->flagBytes[offset] = value;
}

void game::trade::CInternationalTrader::ToggleFlag(uint32_t player, uint32_t offset)
{
    uint8_t &flag = TableBegin()[player]->flagBytes[offset];
    flag = (flag == 0) ? 1 : 0;
}

void CC_STDCALL S4R_CInternationalTrader_SetFlag(uint32_t player, uint32_t offset, uint8_t value)
{
    game::trade::CInternationalTrader::SetFlag(player, offset, value);
}

void CC_STDCALL S4R_CInternationalTrader_ToggleFlag(uint32_t player, uint32_t offset)
{
    game::trade::CInternationalTrader::ToggleFlag(player, offset);
}

/* 0x4B16B0 (stdcall; ret 8; eax = the flag byte in al, the offset kept in the upper 24 bits) */
uint32_t game::trade::CInternationalTrader::GetFlag(uint32_t player, uint32_t offset)
{
    const uint8_t flag = TableBegin()[player]->flagBytes[offset];
    return (offset & 0xFFFFFF00u) | flag;
}

uint32_t CC_STDCALL S4R_CInternationalTrader_GetFlag(uint32_t player, uint32_t offset)
{
    return game::trade::CInternationalTrader::GetFlag(player, offset);
}

namespace {

/* the 8-byte pair at an address of the gathered vector (the first dword is not read by the original's loop) */
uint32_t *PairAt(uint32_t address)
{
    return reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
}

/* operator delete (0x5AFEF6, cdecl) of a storage block */
void FreeStorage(uint32_t block)
{
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(block)));
}

} /* namespace */

/* 0x4B0B10 (thiscall, one argument: the object, a building of kind 8, or null; ret 4; returns al). Listing:
   - a null object: 0. The player of the object (byte +0x20 >> 4) is compared with tradingPlayer (the trader's player); when they
     differ the result is 1 and nothing else runs.
   - the first entry is table[tradingPlayer] (the table at 0x794F24); when it is null the result is 0.
   - S4R_CollectByKey4B1C50 (entry, the vector, the object) gathers the 8-byte pairs. When the vector's begin is null or its size
     has no bits above 2 (no pair), the storage is freed and the result is 1.
   - when S4R_TableFlagOr1C24(player) answers nonzero (its al is tested), 0x441EA0 runs on the object's role with the second
     dword of every pair.
   - the loop from index 1 (index 0 is never visited) runs while the index is below the table's count and nothing is matched:
     an entry with index != entry0.skippedIndex, entry0.flagBytes[index] set, and entry_index.flagBytes[player of the object] set, is
     matched by S4R_FindMatchedId4B0CF0 (entry0, entry_index, object); a nonzero id ends the loop.
   - on a match: 0x4419E0 (the role, the id), 0x43E750 (the role, the object, 1), then the object of the id (from the object list)
     must be kind 8 to supply its role, which gets 0x4419E0 (the role, the object's id). A non-building id leaves a null object, and
     the original then reads the role of null (address 0x58, an access violation); this is kept.
   - the storage of the pairs is freed (operator delete) on every path that allocated it, then the result is 1.
   The frame's SEH handler (push -1; push 0x5B69F8; fs:[0]) only restores fs:[0] for the locals: it is not reproduced, as it has no
   catch. The dword stored at the local +0x18 by the original's first loop is never read and is not kept. */
bool CInternationalTrader::ReleaseObject(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return false;
    const uint32_t player = object->Player();
    if (static_cast<uint32_t>(tradingPlayer) != player)
        return true;

    Entry *const entry0 = TableBegin()[tradingPlayer];
    if (entry0 == nullptr)
        return false;

    game::simulation::CBuilding *const building = static_cast<game::simulation::CBuilding *>(object);
    void *const role = building->role;

    game::ecosector::EcoVector pairs{};
    S4R_CollectByKey4B1C50(reinterpret_cast<uint8_t *>(entry0), reinterpret_cast<uint8_t *>(&pairs),
                           reinterpret_cast<uint8_t *>(object));
    if (pairs.begin == 0 || ((pairs.end - pairs.begin) & 0xFFFFFFF8u) == 0) {
        FreeStorage(pairs.begin);
        return true;
    }

    if ((S4R_TableFlagOr1C24(static_cast<uint32_t>(tradingPlayer)) & 0xFFu) != 0) {
        for (uint32_t at = pairs.begin; at != pairs.end; at += 8) {
            const uint32_t second = PairAt(at)[1];
            reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(role)->UpdateShortfallForIndex(second);
        }
    }

    uint32_t matched = 0;
    for (uint32_t index = 1;; ++index) {
        Entry **const table = TableBegin();
        if (table == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(TableEnd()) - reinterpret_cast<uintptr_t>(table)) >> 2;
        if (index >= static_cast<uint32_t>(count))
            break;
        if (index != static_cast<uint32_t>(entry0->skippedIndex) && entry0->flagBytes[index] != 0) {
            Entry *const entryIndex = table[index];
            if (entryIndex->flagBytes[player] != 0) {
                matched = S4R_FindMatchedId4B0CF0(reinterpret_cast<uint8_t *>(entry0), reinterpret_cast<uint8_t *>(entryIndex),
                                                  reinterpret_cast<uint8_t *>(object));
                if (matched != 0)
                    break;
            }
        }
    }

    if (matched != 0) {
        reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(role)->SetWord17EIfZero(matched);
        S4R_CTradingBuildingRole_TryTradeTarget(reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(role), building, 1u); /* 0x43E750 */

        game::simulation::ObjectBase *other = game::simulation::CObjectList::Instance()[matched];
        if (other == nullptr || static_cast<uint8_t>(other->kind) != 8)
            other = nullptr;
        /* a null other reads address 0x58 here, as the original does */
        void *const otherRole = static_cast<game::simulation::CBuilding *>(other)->role;
        reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(otherRole)->SetWord17EIfZero(static_cast<uint32_t>(object->id));
    }

    FreeStorage(pairs.begin);
    return true;
}

uint8_t CC_THISCALL S4R_CInternationalTrader_ReleaseObject(CInternationalTrader *self, game::simulation::ObjectBase *object)
{
    const bool result = self->ReleaseObject(object);
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}
