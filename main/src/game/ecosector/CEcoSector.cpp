/**
 * @file CEcoSector.cpp
 * @brief CEcoSector, CMapObject
 * @details
 *   CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot
 */

/* CEcoSector.cpp - CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/objects/CMapObject.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/map/HexDistance.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;
using game::ecosector::CEcoSector;
using game::simulation::CMapObject;
using game::simulation::MovingEntity;

static_assert(offsetof(CEcoSector, owner) == 0x12, "CEcoSector layout");
static_assert(offsetof(CEcoSector, slotHead) == 0xAA, "CEcoSector layout");

/* ------------------------------------------------------------------------ */
/* CEcoSector                                                                */
/* ------------------------------------------------------------------------ */

/* 0x49A7C0 (ret 4) */
int CEcoSector::FirstId(int slot) { return slotHead[slot]; }

/* 0x49A730 (ret 8).
   bug of the original kept: an invalid object gives a null pointer which is written through */
void CEcoSector::Push(int slot, unsigned id)
{
    game::simulation::MovingEntity *obj = (game::simulation::MovingEntity *)game::simulation::CMapObject::Valid(id);
    obj->previousListId = 0;
    unsigned head = slotHead[slot];
    if (head)
        ((game::simulation::MovingEntity *)game::simulation::CObjectList::Instance()[head])->previousListId = (uint16_t)id;
    obj->nextListId = (uint16_t)head;
    slotHead[slot] = (uint16_t)id;
    obj->AddFlag(ObjectFlags::InCellList);
}

/* 0x49B4E0 (thiscall, two stack arguments, ret 8): the walk over ownerIdPairs in index order. The byte size (end - begin) must have a bit above
   2 set (so 0 to 7 bytes give -1; the test is the original's mask of 0xFFFFFFF8). The count is the byte size shifted right by 3 (signed),
   compared as unsigned with the index, so a negative count ends the walk at once. */
int32_t CEcoSector::FindPairV1A8(uint32_t owner, uint32_t id)
{
    const uint32_t begin = ownerIdPairs.begin;
    if (begin == 0)
        return -1;
    if (((ownerIdPairs.end - begin) & 0xFFFFFFF8u) == 0)
        return -1;
    uint32_t index = 0;
    for (;;) {
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(ownerIdPairs.end - begin) >> 3);
        if (index >= count)
            return -1;
        const uint32_t *pair = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin)) + index * 2;
        if (pair[0] == owner && pair[1] == id)
            return static_cast<int32_t>(index);
        ++index;
    }
}

/* 0x49AD10 (thiscall, ret 8). See the header. The index comes from FindPairV1A8 (0x49B4E0). The copy loop of the original runs zero
   steps (its start equals its end) and is left out. */
uint8_t CEcoSector::RemovePairV1A8(uint32_t owner, uint32_t id)
{
    const int32_t index = FindPairV1A8(owner, id);
    if (index == -1)
        return 0;
    const uint32_t begin = ownerIdPairs.begin;
    const int32_t count = (begin == 0) ? 0 : static_cast<int32_t>(ownerIdPairs.end - begin) >> 3;
    uint32_t *words = reinterpret_cast<uint32_t *>(begin);
    /* the last pair (count - 1) takes the place of the removed one */
    words[index * 2] = words[count * 2 - 2];
    words[index * 2 + 1] = words[count * 2 - 1];
    ownerIdPairs.end -= 8;
    return 1;
}

/* 0x49B550 (thiscall, three stack arguments: owner, id, value; ret 0xC; returns eax). The records of ownerIdValueRecords are 12 bytes; their count is
   the signed byte size divided by 12 (0 gives -1 at once, a null begin too). The count is compared with the index as unsigned. The
   record's three dwords are compared with owner, id and value in that order; the first match gives its index. */
int32_t CEcoSector::FindTripleV1B8(uint32_t owner, uint32_t id, uint32_t value)
{
    constexpr uint32_t kRecordSize = 12;
    const uint32_t begin = ownerIdValueRecords.begin;
    if (begin == 0)
        return -1;
    const int32_t count = static_cast<int32_t>(ownerIdValueRecords.end - begin) / 12;
    if (count == 0)
        return -1;
    uint32_t index = 0;
    for (;;) {
        if (index >= static_cast<uint32_t>(count))
            return -1;
        const uint32_t *record = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin + kRecordSize * index));
        if (record[0] == owner && record[1] == id && record[2] == value)
            return static_cast<int32_t>(index);
        ++index;
    }
}

/* 0x49B010 (thiscall, three stack arguments: owner, id, value; ret 0xC; returns al). The index of the triple comes from FindTripleV1B8
   (0x49B550); when it is -1 nothing runs and al is 0. Else the last record takes the index's place and the end of ownerIdValueRecords goes back by one
   record. The copy loop of the original starts at the end and runs zero steps, so it is left out. The record is read through the begin
   (+4) and the end (+8) of ownerIdValueRecords. */
bool CEcoSector::RemoveTripleV1B8(uint32_t owner, uint32_t id, uint32_t value)
{
    const int32_t index = FindTripleV1B8(owner, id, value);
    if (index == -1)
        return false;
    const uint32_t begin = ownerIdValueRecords.begin;
    uint32_t count = 0;
    if (begin != 0)
        count = static_cast<uint32_t>(static_cast<int32_t>(ownerIdValueRecords.end - begin) / 12);
    /* the last record (count - 1) takes the place of the removed one */
    uint32_t *const last = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(begin + 12u * count - 12u));
    uint32_t *const dst = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(begin + 12u * static_cast<uint32_t>(index)));
    dst[0] = last[0];
    dst[1] = last[1];
    dst[2] = last[2];
    ownerIdValueRecords.end -= 12;
    return true;
}

/* 0x49A7E0 (ret 4) */
void CEcoSector::Remove(unsigned id)
{
    game::simulation::MovingEntity *obj = (game::simulation::MovingEntity *)game::simulation::CObjectList::Instance()[id];
    uint16_t prev = obj->previousListId, next = obj->nextListId;
    if (prev)
        ((game::simulation::MovingEntity *)game::simulation::CObjectList::Instance()[prev])->nextListId = next;
    else
        slotHead[obj->type] = next;
    if (next)
        ((game::simulation::MovingEntity *)game::simulation::CObjectList::Instance()[next])->previousListId = prev;
    obj->nextListId = 0;
    obj->previousListId = 0;
    obj->RemoveFlag(ObjectFlags::InCellList);
}

/* 0x49DA10 (ret 8): the stock word of the kind gets the amount; a sum below zero is stored as 0 (the sign of the 32-bit sum).
   Only the kinds 1 to 0x2A count here: kind 0 and the kinds from 0x2B on are left alone (the original's test is "kind > 0 and
   kind < 0x2B"); the word is not checked for the upper limit (0xFFFF). */
void CEcoSector::AddStock(int kind, int amount)
{
    if (kind > 0 && kind < 0x2B) {
        int sum = (int)stock[kind] + amount;
        stock[kind] = (uint16_t)(sum < 0 ? 0 : sum);
    }
}

/* 0x49DA50 (thiscall, two stack arguments: the kind and the amount; ret 8): AddStock for words302 (+0x302). Same test and clamp. */
void CEcoSector::AddToWords302(int kind, int amount)
{
    if (kind > 0 && kind < 0x2B) {
        int sum = (int)words302[kind] + amount;
        words302[kind] = (uint16_t)(sum < 0 ? 0 : sum);
    }
}

/* 0x49A860 (thiscall, one stack argument: the object id; ret 4): a settler (kind 1) of the id leaves its slot, and the Word24 entry
   of its type loses one. The type is read after Remove, as the original does; a missing object does nothing. */
void CEcoSector::RemoveSettlerFromSlot(unsigned id)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || object->kind != game::simulation::ObjectKind::Settler)
        return;
    Remove(id);
    AddToWord24(static_cast<int>(object->type), -1);
}

/* 0x49A900 (thiscall, one argument: the index, ret 4): Word24. The word of the index in the table at +0x24, zero-extended. */
uint32_t CEcoSector::Word24(int index)
{
    return words24[index];
}

uint32_t CC_THISCALL S4R_CEcoSector_Word24(CEcoSector *self, int index)
{
    return self->Word24(index);
}

/* 0x49A910 (thiscall, two arguments: the index and the amount; ret 8): the word of the index in the table at +0x24 gets the
   amount. A sum below zero is stored as 0 (the sign of the 32-bit sum), a sum above 0xFFFF as 0xFFFF (the original's signed
   compare with 0xFFFF). The constructor zero-fills the table (words24). */
void CEcoSector::AddToWord24(int index, int amount)
{
    int sum = (int)words24[index] + amount;
    if (sum < 0)
        sum = 0;
    else if (sum > 0xFFFF)
        sum = 0xFFFF;
    words24[index] = (uint16_t)sum;
}

/* 0x49C2C0 (thiscall, one argument: the key, ret 4): KeyValueByte. The table at 0x64FFE0 (8-byte entries, key then value; the
   first zero key ends it). The index of the first entry whose key is the argument (or of the zero-key entry), its value is the
   slot; a value of -1 gives 0, otherwise the signed byte at +0x2A9 + slot of this sector. */
int32_t CEcoSector::KeyValueByte(uint32_t key)
{
    const SectorKeyEntry *const table = KeyValueTable();
    uint32_t index = 0;
    if (table[0].key != 0) {
        for (;;) {
            if (table[index].key == key)
                break;
            ++index;
            if (table[index].key == 0)
                break;
        }
    }
    const int32_t slot = static_cast<int32_t>(table[index].slot);
    if (slot == -1)
        return 0;
    return keyValueSectorBytes[slot];
}

int32_t CC_THISCALL S4R_CEcoSector_KeyValueByte(CEcoSector *self, uint32_t key)
{
    const int32_t result = self->KeyValueByte(key);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49BF00 (thiscall, two stack arguments: the key and the value; ret 8): KeyedSectorByte. The table at 0x64FFB0 is scanned as in
   KeyValueByte, and the last key read stays in eax (the match, or 0). A slot of -1 returns that key. Otherwise the clamp
   0x49BCF0 (thiscall, the word, the byte and the value; ret 0xC) gets the word at 0x72CDD8 + 4 * (67 * owner + the key) and the
   signed byte at +0x2A4 + slot; its result is stored as a byte and returned in full. */
/* 0x49BCF0 (thiscall, three stack arguments: the word, the byte and the amount; ret 0xC; this is not used): the amount clamped
   into the byte's range. A zero amount gives 0 and 100 gives 99; a positive one gives byte + amount below 100 (else 99); a
   negative one gives byte + amount while word + byte + amount is not negative, else -word (the sign of the 32-bit sum). */
int32_t CEcoSector::ClampStep(uint32_t word, int32_t byteValue, int32_t amount)
{
    if (amount == 0)
        return 0;
    if (amount == 100)
        return 99;
    if (amount > 0) {
        const int32_t sum = amount + byteValue;
        return sum < 100 ? sum : 99;
    }
    const int32_t total = static_cast<int32_t>(word + static_cast<uint32_t>(byteValue) + static_cast<uint32_t>(amount));
    if (total >= 0)
        return byteValue + amount;
    return static_cast<int32_t>(0u - word);
}

int32_t CEcoSector::KeyedSectorByte(uint32_t key, int32_t value)
{
    const SectorKeyEntry *const table = KeyedSectorTable();
    uint32_t lastKey = table[0].key;
    uint32_t index = 0;
    if (lastKey != 0) {
        for (;;) {
            if (lastKey == key)
                break;
            ++index;
            lastKey = table[index].key;
            if (lastKey == 0)
                break;
        }
    }
    const int32_t slot = static_cast<int32_t>(table[index].slot);
    if (slot == -1)
        return static_cast<int32_t>(lastKey);
    const uint32_t word = game::ai::CAIMain::PlayerKindCounter(67 * static_cast<uint32_t>(owner) + table[index].key);
    int8_t *const byteSlot = keyedSectorBytes + slot;
    const int32_t result = ClampStep(word, *byteSlot, value);
    *byteSlot = static_cast<int8_t>(result);
    return result;
}

int32_t CC_THISCALL S4R_CEcoSector_KeyedSectorByte(CEcoSector *self, uint32_t key, int32_t value)
{
    const int32_t result = self->KeyedSectorByte(key, value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49DAE0 (thiscall, no arguments; ret 0): StepEachSlot. All seven words are read before the first call, as the original
   loads them into registers first. The deficit for key 3 is max(0, 5 - Word24(3)) capped at stock[18] (+0x2D0), and the deficit
   for key 2 is max(0, 5 - Word24(2)) capped at stock[31] (+0x2EA) (signed compares, as the original). KeyValueStep(3, deficitKey3)
   runs when it is > 0, then KeyValueStep(2, deficitKey2) when it is > 0. */
void CEcoSector::StepEachSlot()
{
    const int32_t word20 = this->word20;
    const int32_t settlerSlotCount = this->settlerSlotCount;
    const int32_t slotLimit = words24[1];          /* Word24(1), +0x26 */
    const int32_t word28 = words24[2];             /* Word24(2), +0x28: the level of key 2 (a guess) */
    const int32_t word2A = words24[3];             /* Word24(3), +0x2A: the level of key 3 (a guess) */
    const int32_t stockCapKey3 = stock[18];        /* +0x2D0: the stock word that caps the step for key 3 (index 18) */
    const int32_t stockCapKey2 = stock[31];        /* +0x2EA: the stock word that caps the step for key 2 (index 31) */

    if (slotLimit - settlerSlotCount - word20 <= 0)
        return;

    int32_t deficitKey3 = (word2A < 5) ? 5 - word2A : 0;
    int32_t deficitKey2 = (word28 < 5) ? 5 - word28 : 0;
    if (deficitKey3 > stockCapKey3)
        deficitKey3 = stockCapKey3;
    if (deficitKey2 > stockCapKey2)
        deficitKey2 = stockCapKey2;

    if (deficitKey3 > 0)
        KeyValueStep(3, deficitKey3);
    if (deficitKey2 > 0)
        KeyValueStep(2, deficitKey2);
}

/* 0x49C310 (thiscall, two stack arguments: the key and the value; ret 8): KeyValueStep. The scan of KeyValueByte on the table at
   0x64FFE0; a slot of -1 returns the last key read (eax as the original leaves it). Otherwise the clamp gets Word24(key), the
   signed byte at +0x2A9 + slot and the value; its result is stored as a byte at +0x2A9 + slot and returned in full. */
int32_t CEcoSector::KeyValueStep(uint32_t key, int32_t value)
{
    const SectorKeyEntry *const table = KeyValueTable();
    uint32_t lastKey = table[0].key;
    uint32_t index = 0;
    if (lastKey != 0) {
        for (;;) {
            if (lastKey == key)
                break;
            ++index;
            lastKey = table[index].key;
            if (lastKey == 0)
                break;
        }
    }
    const int32_t slot = static_cast<int32_t>(table[index].slot);
    if (slot == -1)
        return static_cast<int32_t>(lastKey);
    const uint32_t word = Word24(static_cast<int>(key));
    int8_t *const byteSlot = keyValueSectorBytes + slot;
    const int32_t result = ClampStep(word, *byteSlot, value);
    *byteSlot = static_cast<int8_t>(result);
    return result;
}

/* 0x49C370 (thiscall, two stack arguments: the mode and the value; ret 8): StepMode. The word at +0x20 (zero-extended) plus the
   value is the next word: at most 5 gives 5, at least 0x3E7 gives 0x3E7 (both return the mode); otherwise the next word is
   stored, or Word24(1) when it is above Word24(1), and Word24(1) is returned. Modes 2 and 3 return KeyValueStep (the mode as the
   key); any other mode returns the mode. */
int32_t CEcoSector::StepMode(int32_t mode, int32_t value)
{
    if (mode == 1) {
        const int32_t next = static_cast<int32_t>(word20) + value;
        if (next <= 5) {
            word20 = 5;
            return mode;
        }
        if (next >= 0x3E7) {
            word20 = 0x3E7;
            return mode;
        }
        const int32_t limit = static_cast<int32_t>(Word24(1));
        word20 = static_cast<uint16_t>(next > limit ? limit : next);
        return limit;
    }
    if (mode == 2 || mode == 3)
        return KeyValueStep(static_cast<uint32_t>(mode), value);
    return mode;
}

int32_t CC_THISCALL S4R_CEcoSector_StepMode(CEcoSector *self, int32_t mode, int32_t value)
{
    const int32_t result = self->StepMode(mode, value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEcoSector_KeyValueStep(CEcoSector *self, uint32_t key, int32_t value)
{
    const int32_t result = self->KeyValueStep(key, value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x497D90 (ret 0): the class word of CEcoSector, the value that start-up stores in the global 0x64FFF8 */
uint32_t CEcoSector::ClassWord() { return CEcoSector::ClassWordGlobal(); }

/* 0x49E210 (thiscall, no arguments; ret 0): ReleaseV198Entries. Each 16-byte record of wordArrayRecords frees its pointer at +4 (the free is
   called even for zero) and its words +4, +8 and +0xC are zeroed; then the array (begin) is freed and the three words of wordArrayRecords
   are zeroed. The free is the CRT's (0x5AFEF6). */
void CEcoSector::ReleaseV198Entries(EcoVector &entries)
{
    typedef void (CC_CDECL *FreeFn)(void *);
    const FreeFn freeBlock = reinterpret_cast<FreeFn>(EXE_ADDRESS(0x005AFEF6));
    uint8_t *record = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(entries.begin));
    uint8_t *recordsEnd = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(entries.end));
    for (; record != recordsEnd; record += 0x10) {
        uint32_t *words = reinterpret_cast<uint32_t *>(record);
        freeBlock(reinterpret_cast<void *>(static_cast<uintptr_t>(words[1])));
        words[1] = 0;
        words[2] = 0;
        words[3] = 0;
    }
    freeBlock(reinterpret_cast<void *>(static_cast<uintptr_t>(entries.begin)));
    entries.begin = 0;
    entries.end = 0;
    entries.capacity = 0;
}

void CC_THISCALL S4R_CEcoSector_ReleaseV198Entries(game::ecosector::EcoVector *entries)
{
    game::ecosector::CEcoSector::ReleaseV198Entries(*entries);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x49AAA0 (thiscall, ret 4): PopV198Word, the last word of the index-th record of wordArrayRecords (see CEcoSector.hpp) */
uint32_t CEcoSector::PopV198Word(uint32_t index)
{
    EcoVector *const record = reinterpret_cast<EcoVector *>(static_cast<uintptr_t>(wordArrayRecords.begin) + static_cast<uintptr_t>(index) * 0x10);
    if (record->begin == 0)
        return 0;
    if (((record->end - record->begin) & ~1u) == 0)
        return 0;
    const uintptr_t last = static_cast<uintptr_t>(record->end) - 2;
    const uint32_t word = *reinterpret_cast<const uint16_t *>(last);
    record->end = static_cast<uint32_t>(last);
    return word;
}

/* 0x49AAA0 (thiscall, ret 4): the hook of CEcoSector::PopV198Word */
uint32_t CC_THISCALL S4R_CEcoSector_PopV198Word(game::ecosector::CEcoSector *self, uint32_t index)
{
    const uint32_t r = self->PopV198Word(index);
    S4R_NO_TAIL_JUMP();
    return r;
}

int CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot) { return self->FirstId(slot); }
uint32_t CC_THISCALL S4R_CEcoSector_ClassWord(CEcoSector *self) { return self->ClassWord(); }
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id) { self->Push(slot, id); }
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id) { self->Remove(id); }
uint8_t CC_THISCALL S4R_CEcoSector_RemovePairV1A8(CEcoSector *self, uint32_t owner, uint32_t id)
{
    const uint8_t result = self->RemovePairV1A8(owner, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_CEcoSector_RemoveTripleV1B8(CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value)
{
    const uint8_t result = self->RemoveTripleV1B8(owner, id, value) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEcoSector_FindTripleV1B8(CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value)
{
    const int32_t index = self->FindTripleV1B8(owner, id, value);
    S4R_NO_TAIL_JUMP();
    return index;
}

int32_t CC_THISCALL S4R_CEcoSector_FindPairV1A8(CEcoSector *self, uint32_t owner, uint32_t id)
{
    const int32_t index = self->FindPairV1A8(owner, id);
    S4R_NO_TAIL_JUMP();
    return index;
}
void CC_THISCALL S4R_CEcoSector_AddStock(CEcoSector *self, int kind, int amount) { self->AddStock(kind, amount); }
void CC_THISCALL S4R_CEcoSector_AddToWords302(CEcoSector *self, int kind, int amount) { self->AddToWords302(kind, amount); }
void CC_THISCALL S4R_CEcoSector_RemoveSettlerFromSlot(CEcoSector *self, unsigned id) { self->RemoveSettlerFromSlot(id); }

/* 0x49D9B0 (thiscall, two stack arguments: the kind and the part; ret 8). A kind outside 1 to 0x2A (signed) gives 0. Part 0 is the
   stock word (+0x2AC), part 1 the word at +0x302, and any other part the sum of the two, zero-extended like the original's xor/mov ax. */
uint32_t CEcoSector::KindWordSum(int kind, uint32_t part)
{
    if (kind <= 0 || kind >= 0x2B) {
        return 0;
    }
    if (part == 0) {
        return stock[kind];
    }
    if (part == 1) {
        return words302[kind];
    }
    return static_cast<uint32_t>(words302[kind]) + static_cast<uint32_t>(stock[kind]);
}

uint32_t CC_THISCALL S4R_CEcoSector_KindWordSum(CEcoSector *self, int kind, uint32_t part)
{
    const uint32_t result = self->KindWordSum(kind, part);
    S4R_NO_TAIL_JUMP();
    return result;
}
void CC_THISCALL S4R_CEcoSector_AddToWord24(CEcoSector *self, int index, int amount)
{
    self->AddToWord24(index, amount);
    S4R_NO_TAIL_JUMP();
}

/* 0x49A790 (thiscall, slot and id; ret 8): Push, then AddToWord24(slot, 1) */
void CEcoSector::PushCounted(int slot, unsigned id)
{
    Push(slot, id);
    AddToWord24(slot, 1);
}
void CC_THISCALL S4R_CEcoSector_PushCounted(CEcoSector *self, int slot, unsigned id)
{
    self->PushCounted(slot, id);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoVector_Count48(const game::ecosector::EcoVector *self)
{
    return self->Count48();
}

void CC_THISCALL S4R_CEcoSector_StepEachSlot(game::ecosector::CEcoSector *self)
{
    self->StepEachSlot();
}

/* The building role of an object: +0x58 of a building (kind 8, ObjectKind::Building). For any other object (or none) the original
   reads the dword at address 0x58 (its eax is zero there), which faults; the port reads the same address. */
static game::roles::IBuildingRole *BuildingRoleOf(game::simulation::ObjectBase *obj)
{
    if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building)
        return static_cast<game::simulation::CBuilding *>(obj)->role;
    return *reinterpret_cast<game::roles::IBuildingRole *volatile *>(static_cast<uintptr_t>(0x58u));
}

/* 0x49B360 (thiscall, one argument: the pile; ret 4; returns eax; see the header). The loop keeps bestId (esi in the original),
   bestOwner (the pair's first dword of the best candidate) and bestDistance (starts at 0xFFFF, compared as signed). The pile's kind
   is read by its virtual slot 15 (no arguments) each time the original reads it. The role's slot 14 is called as the original
   does; the storage role's FindIdWithStateZero (0x43ADA0) and SetPileKindAndState (0x43AD30, given (the kind, bestId)) are the
   rebuilt members of that role. */
uint32_t game::ecosector::CEcoSector::FindForPile(game::simulation::CPile *pile)
{
    using PileKindFn = uint32_t (CC_THISCALL *)(void *);
    uint32_t bestId = 0;
    uint32_t bestOwner = 0;
    int32_t bestDistance = 0xFFFF;
    uint32_t i = 0;
    for (;;) {
        const uint32_t begin = ownerKeyPairs.begin;
        if (begin == 0)
            break;
        const int32_t count = static_cast<int32_t>(ownerKeyPairs.end - begin) >> 3;
        if (i >= static_cast<uint32_t>(count))
            break;
        const uint32_t *const pairs = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin));
        const uint32_t pileKind = static_cast<game::simulation::ObjectBase *>(pile)->CallSlot15();
        if (pairs[i * 2 + 1] != pileKind) {
            ++i;
            continue;
        }
        const uint32_t owner = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(ownerKeyPairs.begin))[i * 2];
        game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[owner];
        game::roles::IBuildingRole *const role = BuildingRoleOf(obj);
        const uint32_t pileKind2 = static_cast<game::simulation::ObjectBase *>(pile)->CallSlot15();
        uint32_t found = role->CallSlot14(pileKind2);
        if (found == 0)
            found = static_cast<game::roles::buildings::CStorageBuildingRole *>(role)->FindIdWithStateZero();
        if (found == 0) {
            ++i;
            continue;
        }
        game::simulation::ObjectBase *const other = game::simulation::CObjectList::Instance()[found];
        const uint32_t pilePos = static_cast<uint32_t>(static_cast<int>(pile->pos));
        const int32_t px = static_cast<int32_t>(pilePos & 0xFFFFu);
        const int32_t py = static_cast<int32_t>(pilePos) >> 16;
        const uint32_t otherPos = static_cast<uint32_t>(static_cast<int>(other->pos));
        const int32_t ox = static_cast<int32_t>(otherPos & 0xFFFFu);
        const int32_t oy = static_cast<int32_t>(otherPos) >> 16;
        const int32_t distance = game::map::HexDistance(ox - px, oy - py);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestId = found;
            bestOwner = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(ownerKeyPairs.begin))[i * 2];
        }
        ++i;
    }

    if (bestId == 0)
        return bestId;
    if (FindPairV1A8(bestOwner, bestId) == -1)
        return bestId;
    RemovePairV1A8(bestOwner, bestId);
    const uint32_t pileKind3 = static_cast<game::simulation::ObjectBase *>(pile)->CallSlot15();
    AddTripleV1B8(bestOwner, bestId, pileKind3);
    game::roles::IBuildingRole *const ownerRole = BuildingRoleOf(game::simulation::CObjectList::Instance()[bestOwner]);
    const uint32_t pileKind4 = static_cast<game::simulation::ObjectBase *>(pile)->CallSlot15();
    static_cast<game::roles::buildings::CStorageBuildingRole *>(ownerRole)->SetPileKindAndState(static_cast<uint8_t>(pileKind4), bestId);
    return bestId;
}

uint32_t CC_THISCALL S4R_CEcoSector_FindForPile49B360(game::ecosector::CEcoSector *self, game::simulation::CPile *pile)
{
    const uint32_t result = self->FindForPile(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the pile of an object id: the object of the id when its kind is a pile (0x10), else null (the original's test order) */
static game::simulation::CPile *PileOfObjectId(uint32_t id)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 0x10)
        return nullptr;
    return static_cast<game::simulation::CPile *>(obj);
}

/* 0x41B630 (stdcall, three stack arguments: the first pile id, x, y; ret 0xC; ecx unused; static). See the header. The original's SEH
   frame only unwinds the locals and has no catch: it is not reproduced. */
uint32_t game::ecosector::CEcoSector::NearestPileInChain(uint32_t id, int32_t x, int32_t y)
{
    if (id == 0)
        return 0;
    uint32_t result = 0;
    uint32_t bestDistance = 0xFFFFFFFFu;
    uint32_t currentId = id;
    game::simulation::CPile *pile = PileOfObjectId(currentId);
    while (pile != nullptr) {
        if (pile->GetAmountByte() != pile->claimedItemCount) {
            uint32_t distance = static_cast<uint32_t>(game::map::HexDistance(x - pile->pos.X(), y - pile->pos.Y()));
            game::roles::IPileRole *const role = pile->role;
            /* virtual slot 11 of the pile's role (pile, &distance); the distance may be changed by it */
            role->CallNoOpSlot11(pile, &distance);
            if (distance < bestDistance) {
                bestDistance = distance;
                result = currentId;
            }
        }
        currentId = pile->word2A;
        if (currentId == 0)
            break;
        pile = PileOfObjectId(currentId);
    }
    return result;
}

/* 0x41B630 (stdcall, three stack arguments; ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoSector_NearestPileInChain(uint32_t id, int32_t x, int32_t y)
{
    const uint32_t result = game::ecosector::CEcoSector::NearestPileInChain(id, x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49D980 (thiscall, one argument: the pile; ret 4). The original's eax is not kept: no caller reads it. */
void game::ecosector::CEcoSector::ProducePile(game::simulation::CPile *pile)
{
    if (pile == nullptr)
        return;
    const uint32_t found = FindForPile(pile);
    if (found == 0)
        return;
    ProduceEntry(static_cast<uint32_t>(pile->id), found);
}

void CC_THISCALL S4R_CEcoSector_ProducePile49D980(game::ecosector::CEcoSector *self, game::simulation::CPile *pile)
{
    self->ProducePile(pile);
    S4R_NO_TAIL_JUMP();
}

/* 0x49B780 (thiscall, two stack arguments: the pile's id (pileId) and the target's id (targetId); ret 8; bool in al). The original's EH frame
   (handler 0x5B5F48, FuncInfo 0x612CC8 with no try block) is not reproduced: its unwind action only covers the event record, which
   has no destructor. 0x41A950 (the target's list append) is CPile::AddReserveEntry. */
bool game::ecosector::CEcoSector::ProduceEntry(uint32_t pileId, uint32_t targetId)
{
    if (pileId == targetId || pileId == 0 || targetId == 0)
        return false;
    game::simulation::ObjectBase *const pileObj = game::simulation::CObjectList::Instance()[pileId];
    const int32_t packed = static_cast<int32_t>(pileObj->pos);
    const int32_t x = static_cast<int32_t>(static_cast<uint32_t>(packed) & 0xFFFFu);
    const int32_t y = packed >> 16;
    const uint32_t found = static_cast<uint32_t>(NearestFlagged(1, x, y));
    if (found == 0)
        return false;
    Remove(found);

    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    event.event = 10;
    event.type = 0;
    event.data0 = 0;
    event.data1 = static_cast<int>(pileId);
    event.data2 = static_cast<int>(targetId);
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[found];
    static_cast<game::simulation::ObjectBase *>(target)->CallPostEvent(&event);

    static_cast<game::simulation::CPile *>(pileObj)->AddEntry(static_cast<int>(found), 1, 2);
    static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[targetId])->AddReserveEntry(static_cast<int>(found));
    return true;
}

uint8_t CC_THISCALL S4R_CEcoSector_ProduceEntry49B780(game::ecosector::CEcoSector *self, uint32_t pileId, uint32_t targetId)
{
    const uint8_t result = self->ProduceEntry(pileId, targetId) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49DA90 (thiscall, one stack argument: a byte; ret 4). Word24(1) (the word at +0x26) is compared (signed) with settlerSlotCount + word20,
   plus limitMargin when the argument is nonzero; the result is true when the word is above that sum. */
uint8_t game::ecosector::CEcoSector::ExceedsLimit(uint8_t withLimitMargin)
{
    int32_t sum = static_cast<int32_t>(settlerSlotCount) + static_cast<int32_t>(word20);
    if (withLimitMargin != 0)
        sum += static_cast<int32_t>(limitMargin);
    return static_cast<int32_t>(Word24(1)) > sum ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CEcoSector_ExceedsLimit(game::ecosector::CEcoSector *self, uint8_t withLimitMargin)
{
    const uint8_t result = self->ExceedsLimit(withLimitMargin);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49A8A0 (thiscall, two stack arguments: the object id and the kind; ret 8). The role of the settler is read at +0x64 (CSettler::role);
   the original calls its virtual slot 29 with the kind and drops the answer. */
void game::ecosector::CEcoSector::MoveToSlot(uint32_t id, int32_t kind)
{
    Remove(id);
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    game::roles::ISettlerRole *const role = static_cast<game::simulation::CSettler *>(obj)->role;
    ((void (CC_THISCALL *)(void *, int32_t))VFUNC(role, 29))(role, kind);
    ++settlerSlotCount;
}

void CC_THISCALL S4R_CEcoSector_MoveToSlot(game::ecosector::CEcoSector *self, uint32_t id, int32_t kind)
{
    self->MoveToSlot(id, kind);
    S4R_NO_TAIL_JUMP();
}

/* 0x49A8D0 (thiscall, one stack argument: the object id; ret 4). The counterpart of MoveToSlot: the role of the object (CSettler::role at
   +0x64, read as MoveToSlot reads it) gets virtual slot 29 with 0 (the answer is dropped), then settlerSlotCount goes down by one when it is not
   zero. The original's eax is not kept: no caller reads it. */
void game::ecosector::CEcoSector::LeaveSlot(uint32_t id)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    game::roles::ISettlerRole *const role = static_cast<game::simulation::CSettler *>(obj)->role;
    ((void (CC_THISCALL *)(void *, int32_t))VFUNC(role, 29))(role, 0);
    if (settlerSlotCount != 0)
        --settlerSlotCount;
}

void CC_THISCALL S4R_CEcoSector_LeaveSlot(game::ecosector::CEcoSector *self, uint32_t id)
{
    self->LeaveSlot(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x49B870 (thiscall, three stack arguments: the slot, x and y; ret 0xC). The slot's chain is walked from FirstId, each object's next
   id is the word at +0x2A (MovingEntity::nextListId). Only objects with flag 0x1000 count. The distance is game::map::HexDistance of
   (x - objX, y - objY), x in the low word of the position and y in the high word (signed); a smaller distance replaces the best. */
int32_t game::ecosector::CEcoSector::NearestFlagged(int32_t slot, int32_t x, int32_t y)
{
    uint32_t bestDistance = 0xFFFFFFFFu;
    int32_t best = 0;
    uint32_t id = static_cast<uint32_t>(FirstId(slot));
    while (id != 0) {
        game::simulation::MovingEntity *const obj = static_cast<game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id]);
        if (obj->HasFlag(ObjectFlags::Working)) {
            const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
            const int32_t objX = static_cast<int32_t>(packed & 0xFFFFu);
            const int32_t objY = static_cast<int32_t>(packed) >> 16;
            const uint32_t distance = static_cast<uint32_t>(game::map::HexDistance(x - objX, y - objY));
            if (distance < bestDistance) {
                bestDistance = distance;
                best = static_cast<int32_t>(id);
            }
        }
        id = obj->nextListId;
    }
    return best;
}

int32_t CC_THISCALL S4R_CEcoSector_NearestFlagged(game::ecosector::CEcoSector *self, int32_t slot, int32_t x, int32_t y)
{
    const int32_t result = self->NearestFlagged(slot, x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49B8F0 (thiscall, two stack arguments: the object id and the kind; ret 8). The original calls CellOfPoint4C (0x420290) on the object
   and drops the result: that is a pure computation, so it is left out. The object's position goes to NearestFlagged (the kind is the
   slot); a found object leaves its slot (Remove), takes the id (ObjectBase::GiveOwnIdTo) and gets the event 1 (data0 the id, the other
   data words zero) through its virtual slot 20. Returns the found id, or 0 when none. */
uint32_t game::ecosector::CEcoSector::ClaimNearest(uint32_t objectId, int32_t kind)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[objectId];
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const int32_t found = NearestFlagged(kind, static_cast<int32_t>(packed & 0xFFFFu), static_cast<int32_t>(packed) >> 16);
    if (found == 0)
        return 0;
    const uint32_t foundId = static_cast<uint32_t>(found);
    Remove(foundId);
    game::simulation::CObjectList::Instance()[foundId]->GiveOwnIdTo(objectId);

    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    event.event = 1;
    event.type = 0;
    event.data0 = static_cast<int>(objectId);
    event.data1 = 0;
    event.data2 = 0;
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[foundId];
    static_cast<game::simulation::ObjectBase *>(target)->CallPostEvent(&event);
    return foundId;
}

uint32_t CC_THISCALL S4R_CEcoSector_ClaimNearest(game::ecosector::CEcoSector *self, uint32_t objectId, int32_t kind)
{
    const uint32_t result = self->ClaimNearest(objectId, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49C5D0 (thiscall, two stack arguments: the object id and the plan's link index; ret 8): see CEcoSector.hpp. The original's SEH frame
   (fs:[0], the unwind action 0x5B5FF0 that only destroys the event) is not reproduced; the event is a local here. */
int32_t game::ecosector::CEcoSector::DeliverNearest(uint32_t objectId, uint32_t linkIndex)
{
    game::simulation::ObjectBase *const source = game::simulation::CObjectList::Instance()[objectId];
    const uint32_t link = words130[linkIndex];
    const uint32_t sourcePos = static_cast<uint32_t>(static_cast<int>(source->pos));
    const int32_t found = S4R_CEcoSector_NearestPileInChain(
        link, static_cast<int32_t>(sourcePos & 0xFFFFu), static_cast<int32_t>(sourcePos) >> 16); /* 0x41B630 */
    if (found <= 0)
        return -1;

    game::simulation::ObjectBase *const candidate = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(found)];
    const uint32_t candidatePos = static_cast<uint32_t>(static_cast<int>(candidate->pos));
    const int32_t nearest = NearestFlagged(1, static_cast<int32_t>(candidatePos & 0xFFFFu), static_cast<int32_t>(candidatePos) >> 16);
    if (nearest == 0)
        return -1;

    const uint32_t nearestId = static_cast<uint32_t>(nearest);
    Remove(nearestId);
    static_cast<game::simulation::CPile *>(candidate)->AddEntry(static_cast<int>(nearestId), 1, 2);
    ((void(CC_THISCALL *)(void *, int32_t))VFUNC(source, 41))(source, static_cast<int32_t>(nearestId));

    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    event.event = 0xB;
    event.type = 0;
    event.data0 = 1;
    event.data1 = found;
    event.data2 = static_cast<int>(objectId);
    game::simulation::ObjectBase *const target = game::simulation::CObjectList::Instance()[nearestId];
    static_cast<game::simulation::ObjectBase *>(target)->CallPostEvent(&event);
    return nearest;
}

int32_t CC_THISCALL S4R_CEcoSector_DeliverNearest(game::ecosector::CEcoSector *self, uint32_t objectId, uint32_t linkIndex)
{
    const int32_t result = self->DeliverNearest(objectId, linkIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::ecosector {

/* the 44-byte records of the table at 0x72E148 (index kind + 70 * the low nibble of the building's +0x20): byte +5 of the record at
   index is the pile kind the settler must fetch from (0 for none). The index is the original's 11 * index dwords, so 44 * index bytes. */
static uint8_t RequiredPileKind(uint32_t index)
{
    return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0072E14Du) + 44u * index));
}

/* posts an entity event (the event record of the original: vtable 0x5C2524, then the event, the type 0 and the three data words) */
static void PostEntityEvent(game::simulation::ObjectBase *target, int eventNumber, int data0, int data1, int data2)
{
    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    event.event = eventNumber;
    event.type = 0;
    event.data0 = data0;
    event.data1 = data1;
    event.data2 = data2;
    target->CallPostEvent(&event);
}

/* 0x49B9B0 (thiscall, two stack arguments: the building's id and the kind; ret 8; returns eax). The original's EH frame (handler
   0x5B5F98, FuncInfo 0x612D18) has three unwind actions that only run the constructor body of the event record (it stores the
   vtable 0x5C2524): with no destructor to run, the event is a plain local here. The original's CellOfPoint4C call (0x420290) only
   reads the building and its result is dropped, so it is left out. */
uint32_t CEcoSector::SendForBuilding(uint32_t buildingId, int32_t kind)
{
    /* a kind with a nonzero class byte sends nothing */
    if (game::simulation::TypeByteTable::Entries()[kind] != 0)
        return 0;
    game::simulation::ObjectBase *const building = game::simulation::CObjectList::Instance()[buildingId];
    const uint32_t buildingPos = static_cast<uint32_t>(static_cast<int>(building->pos));
    const int32_t bx = static_cast<int32_t>(buildingPos & 0xFFFFu);
    const int32_t by = static_cast<int32_t>(buildingPos) >> 16;

    /* the nearest flagged object of the kind's slot leaves it, takes the building's id and gets event 1 */
    const int32_t nearest = NearestFlagged(kind, bx, by);
    if (nearest != 0) {
        const uint32_t nearestId = static_cast<uint32_t>(nearest);
        Remove(nearestId);
        game::simulation::CObjectList::Instance()[nearestId]->GiveOwnIdTo(buildingId);
        PostEntityEvent(game::simulation::CObjectList::Instance()[nearestId], 1, static_cast<int>(buildingId), 0, 0);
        return nearestId;
    }

    const uint8_t playerAndRace = building->playerAndRace;
    const int32_t buildingOwner = playerAndRace >> 4;
    const int32_t limit = static_cast<int32_t>(Word24(1));
    if (static_cast<int32_t>(word20) >= limit) {
        /* the sector has no room: the message for the local player only (kinds 2 and 3 are left out) */
        if (kind == 2 || kind == 3)
            return 0;
        if (buildingOwner == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(0x99B, buildingOwner, bx, by);
        return 0;
    }

    const uint32_t nibble = static_cast<uint32_t>(playerAndRace) & 0xFu;
    const uint8_t requiredPile = RequiredPileKind(static_cast<uint32_t>(kind) + 70u * nibble);
    if (requiredPile == 0) {
        /* no pile needed: the nearest object of slot 1 moves to the kind's slot */
        const int32_t candidate = NearestFlagged(1, bx, by);
        if (candidate == 0) {
            if (buildingOwner == game::CPlayerManager::LocalPlayer()) {
                game::CTextMsgHandler::ShowMessageAt(0x99B, buildingOwner, bx, by);
            }
            /* the original returns 0 here too: it reads back the stack slot of the kind, which the search above set to 0 */
            return 0;
        }
        const uint32_t candidateId = static_cast<uint32_t>(candidate);
        MoveToSlot(candidateId, kind);
        game::simulation::CObjectList::Instance()[candidateId]->GiveOwnIdTo(buildingId);
        PostEntityEvent(game::simulation::CObjectList::Instance()[candidateId], 0x16, kind, static_cast<int>(buildingId), 0);
        return candidateId;
    }

    /* a pile is needed: the pile nearest to the building in the chain of the link word, then the nearest object of slot 1 to it */
    const uint32_t link = words130[requiredPile];
    const uint32_t pileId = NearestPileInChain(link, bx, by);
    if (pileId != 0) {
        game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileId];
        const uint32_t pilePos = static_cast<uint32_t>(static_cast<int>(pile->pos));
        const int32_t fetch = NearestFlagged(1, static_cast<int32_t>(pilePos & 0xFFFFu), static_cast<int32_t>(pilePos) >> 16);
        if (fetch == 0)
            return 0;
        const uint32_t fetchId = static_cast<uint32_t>(fetch);
        MoveToSlot(fetchId, kind);
        static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileId])->AddEntry(static_cast<int>(fetchId), 1, 2);
        game::simulation::CObjectList::Instance()[fetchId]->GiveOwnIdTo(buildingId);
        PostEntityEvent(game::simulation::CObjectList::Instance()[fetchId], 0x17, kind, static_cast<int>(pileId), static_cast<int>(buildingId));
        return fetchId;
    }
    /* no pile: the message for the sector's owner, with the building's owner as the parameter */
    if (static_cast<int32_t>(owner) == game::CPlayerManager::LocalPlayer())
        ShowEventMessage(static_cast<int32_t>(buildingId), kind, bx, by, buildingOwner);
    return 0;
}

/* 0x49BD40 (stdcall, five stack arguments; ret 0x14). The jump table at 0x49BD58 (index bytes at 0x49BE94, targets at 0x49BE70)
   maps kind - 4 to a case; every case calls 0x4F5E80 (cdecl) as ShowMessageAt(id, param, x, y) and then returns.
   Case targets: 0x49BDB3 -> 0x995, 0x49BE4E -> 0x139, 0x49BD89 -> 0x996 (skipped when guard == 3), 0x49BDD2 -> 0x997,
   0x49BE10 -> 0x998, 0x49BDF1 -> 0x999, 0x49BE2F -> 0x99A, 0x49BD5F -> 0x99C (skipped when guard == 2). The table index
   bytes map kind - 4 = 0 to 0x995, 4 to 0x139, 14 to 0x996, 21 to 0x997, 23 to 0x998, 24 to 0x999, 25 to 0x99A, 27 to 0x99C. */
void CEcoSector::ShowEventMessage(int32_t id, int32_t guard, int32_t x, int32_t y, int32_t param)
{
    /* the first argument is the building's id (SendForBuilding passes it there; the switch reads it as the original does) */
    const uint32_t k = static_cast<uint32_t>(id) - 4u;
    if (k > 0x1Bu)
        return;
    switch (k) {
    case 0x00: game::CTextMsgHandler::ShowMessageAt(0x995, param, x, y); break;
    case 0x04: game::CTextMsgHandler::ShowMessageAt(0x139, param, x, y); break;
    case 0x0E:
        if (guard != 3)
            game::CTextMsgHandler::ShowMessageAt(0x996, param, x, y);
        break;
    case 0x15: game::CTextMsgHandler::ShowMessageAt(0x997, param, x, y); break;
    case 0x17: game::CTextMsgHandler::ShowMessageAt(0x998, param, x, y); break;
    case 0x18: game::CTextMsgHandler::ShowMessageAt(0x999, param, x, y); break;
    case 0x19: game::CTextMsgHandler::ShowMessageAt(0x99A, param, x, y); break;
    case 0x1B:
        if (guard != 2)
            game::CTextMsgHandler::ShowMessageAt(0x99C, param, x, y);
        break;
    default: break;
    }
}

/* 0x49A700 (thiscall, no arguments; ret 0): cellCount goes up by one. 4 bytes and padding; the sector manager calls this directly. */
void CEcoSector::IncrementCellCount()
{
    ++cellCount;
}

/* 0x49A710 (thiscall, no arguments; ret 0): cellCount goes down by one. 4 bytes and padding. */
void CEcoSector::DecrementCellCount()
{
    --cellCount;
}

} /* namespace game::ecosector */

/* 0x49B9B0 (thiscall, two stack arguments; ret 8) */
uint32_t CC_THISCALL S4R_CEcoSector_SendForBuilding(game::ecosector::CEcoSector *self, uint32_t buildingId, int32_t kind)
{
    const uint32_t result = self->SendForBuilding(buildingId, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49BD40 (stdcall, five stack arguments; ret 0x14) */
void CC_STDCALL S4R_CEcoSector_ShowEventMessage(int32_t id, int32_t guard, int32_t x, int32_t y, int32_t param)
{
    game::ecosector::CEcoSector::ShowEventMessage(id, guard, x, y, param);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoSector_IncrementCellCount(game::ecosector::CEcoSector *self) /* 0x49A700 */
{
    self->IncrementCellCount();
}

void CC_THISCALL S4R_CEcoSector_DecrementCellCount(game::ecosector::CEcoSector *self) /* 0x49A710 */
{
    self->DecrementCellCount();
}
