/* game/CGroupMgr.cpp - the indexing slots 3 and 4 of CGroupMgr (0x474650, 0x474680), see game/CGroupMgr.hpp */
#include "s4.h"
#include "game/CGroupMgr.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::SettlerKind;

/* the entries are 204 bytes (0xCC) apart from +0x68 */
int32_t CGroupMgr::ValueAt68(uint32_t a, uint32_t b)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC);
}

uint8_t *CGroupMgr::AddressAt6C(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this) + 0x6C + EntryIndex(a, b) * 0xCC;
}

int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t value = self->ValueAt68(a, b);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b)
{
    uint8_t *address = self->AddressAt6C(a, b);
    S4R_NO_TAIL_JUMP();
    return address;
}

/* the flags are one byte each at +4 (99 of them); the entries follow from +0x68 */
void CGroupMgr::DrainEntry(uint32_t a, uint32_t b)
{
    uint8_t *entry = reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    while (*count > 0) {
        int32_t old = *count;
        uint16_t word = *reinterpret_cast<uint16_t *>(entry + 2 + 2 * old);
        typedef void(CC_THISCALL * Fn)(CGroupMgr *, uint32_t, uint32_t, uint32_t);
        reinterpret_cast<Fn>(VFUNC(this, 6))(this, a, b, word);
        if (*count >= old)
            --*count;
        if (*count <= 0)
            break;
    }
}

void CGroupMgr::Load(CGroupMgr *group, io::stream::CMemStream *ar)
{
    typedef void(CC_THISCALL * ClearFn)(void *);
    reinterpret_cast<ClearFn>(VFUNC(group, 2))(group);
    ar->ReadDwordExpect(0x3257F159);
    ar->ReadIndex(1, 1);
    ar->ReadIndex(10, 10);
    ar->ReadIndex(100, 100);
    uint8_t *base = reinterpret_cast<uint8_t *>(group);
    for (uint32_t g = 0; g < 9; ++g) {
        for (uint32_t i = 0; i < 11; ++i) {
            uint32_t idx = EntryIndex(g, i);
            base[4 + idx] = static_cast<uint8_t>(ar->ReadIndex(0, 0xFF));
            uint8_t *entry = base + 0x68 + idx * 0xCC;
            int32_t *count = reinterpret_cast<int32_t *>(entry);
            uint32_t words = ar->ReadIndex(0, 0x64);
            for (uint32_t k = 0; k < words; ++k) {
                uint16_t word = static_cast<uint16_t>(ar->ReadIndex(0, 0xFFFF));
                *reinterpret_cast<uint16_t *>(entry + 4 + 2 * *count) = word;
                *count += 1;
            }
        }
    }
    ar->ReadDwordExpect(0x3257F151);
}

void CGroupMgr::Save(CGroupMgr *group, io::stream::CMemStream *ar)
{
    ar->WriteTag(0x3257F159);
    ar->WriteDword(1);
    ar->WriteDword(10);
    ar->WriteDword(100);
    uint8_t *base = reinterpret_cast<uint8_t *>(group);
    for (uint32_t g = 0; g < 9; ++g) {
        for (uint32_t i = 0; i < 11; ++i) {
            uint32_t idx = EntryIndex(g, i);
            ar->WriteDword(base[4 + idx]);
            uint8_t *entry = base + 0x68 + idx * 0xCC;
            int32_t count = *reinterpret_cast<int32_t *>(entry);
            ar->WriteDword(static_cast<uint32_t>(count));
            for (int32_t k = 0; k < count; ++k)
                ar->WriteDword(*reinterpret_cast<uint16_t *>(entry + 4 + 2 * k));
        }
    }
    ar->WriteTag(0x3257F151);
}

bool CGroupMgr::AddWord(uint32_t group, uint32_t index, uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return false;
    if (table->OwnerPlayer() != group)
        return false;
    uint32_t bit = 1u << index;
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    typedef uint32_t(CC_THISCALL * ResultFn)(void *, uint32_t);
    typedef void(CC_THISCALL * VoidFn)(void *, uint32_t);
    uint32_t mask = reinterpret_cast<MaskFn>(VFUNC(table, 21))(table);
    if ((bit & mask) != 0)
        return false;

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint32_t idx = EntryIndex(group, index);
    uint8_t *entry = self + 0x68 + idx * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    if (*count >= 0x64)
        return false;

    bool special = table->settlerKind == SettlerKind::Squadleader && (static_cast<uint8_t>(table->kind) & 1) != 0;
    if (!special) {
        uint32_t result = reinterpret_cast<ResultFn>(VFUNC(table, 23))(table, bit);
        if ((bit & result) == 0)
            return false;
    } else {
        uint8_t *flag = self + 4 + idx;
        if ((*flag & 1) != 0)
            return false;
        if (mask != 0)
            return false;
        reinterpret_cast<VoidFn>(VFUNC(table, 22))(table, (index << 12) | bit);
        int32_t words = *count;
        for (int32_t i = 0; i < words; ++i) {
            uint16_t word = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i);
            void *other = objects[word];
            if (other != nullptr)
                reinterpret_cast<VoidFn>(VFUNC(other, 23))(other, 0x800);
        }
        *flag = static_cast<uint8_t>(*flag | 1);
    }

    int32_t n = *count;
    *reinterpret_cast<uint16_t *>(entry + 4 + 2 * n) = static_cast<uint16_t>(kind);
    *count = n + 1;
    return true;
}

bool CGroupMgr::RemoveWord(uint32_t group, uint32_t index, uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return false;
    if (table->OwnerPlayer() != group)
        return false;
    uint32_t bit = 1u << index;
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    if ((bit & reinterpret_cast<MaskFn>(VFUNC(table, 21))(table)) == 0)
        return false;

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint32_t idx = EntryIndex(group, index);
    uint8_t *entry = self + 0x68 + idx * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    uint16_t want = static_cast<uint16_t>(kind);
    if (*count > 0) {
        int32_t i = 0;
        bool found = false;
        for (; i < *count; ++i) {
            if (*reinterpret_cast<uint16_t *>(entry + 4 + 2 * i) == want) {
                found = true;
                break;
            }
        }
        if (found) {
            int32_t last = *count - 1;
            *count = last;
            if (i < last)
                *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i) = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * last);
        }
    }

    bool special = table->settlerKind == SettlerKind::Squadleader && (static_cast<uint8_t>(table->kind) & 1) != 0;
    if (!special) {
        typedef void(CC_THISCALL * SlotFn)(void *, uint32_t);
        reinterpret_cast<SlotFn>(VFUNC(table, 24))(table, bit);
        return true;
    }
    typedef void(CC_THISCALL * EndFn)(void *, uint32_t);
    reinterpret_cast<EndFn>(VFUNC(table, 22))(table, 0);
    self[4 + idx] = static_cast<uint8_t>(self[4 + idx] & 0xFE);
    int32_t n = *count;
    for (int32_t i = 0; i < n; ++i) {
        uint16_t word = *reinterpret_cast<uint16_t *>(entry + 4 + 2 * i);
        void *other = objects[word];
        if (other != nullptr)
            reinterpret_cast<EndFn>(VFUNC(other, 24))(other, 0x800);
    }
    return true;
}

void CGroupMgr::ProcessTable(uint32_t kind)
{
    game::simulation::CObjectList &objects = game::simulation::CObjectList::Instance();
    game::simulation::ObjectBase *table = objects[kind];
    if (table == nullptr)
        return;
    uint32_t group = table->OwnerPlayer();
    typedef uint32_t(CC_THISCALL * MaskFn)(void *);
    uint32_t mask = reinterpret_cast<MaskFn>(VFUNC(table, 21))(table);
    typedef void(CC_THISCALL * SlotFn)(CGroupMgr *, uint32_t, uint32_t, uint32_t);
    for (uint32_t i = 1; i <= 10; ++i) {
        if (mask & (1u << i))
            reinterpret_cast<SlotFn>(VFUNC(this, 6))(this, group, i, kind);
    }
    typedef void(CC_THISCALL * EndFn)(void *, uint32_t);
    reinterpret_cast<EndFn>(VFUNC(table, 22))(table, 0);
}

void CGroupMgr::ClearEntries()
{
    uint8_t *base = reinterpret_cast<uint8_t *>(this);
    for (uint32_t k = 0; k < 0x63; ++k)
        base[4 + k] = 0;
    for (uint32_t k = 0; k < 99; ++k)
        *reinterpret_cast<int32_t *>(base + 0x68 + k * 0xCC) = 0;
}

int32_t CGroupMgr::FlagBit0(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this)[4 + EntryIndex(a, b)] & 1;
}

void CC_THISCALL S4R_CGroupMgr_ClearEntries(CGroupMgr *self)
{
    self->ClearEntries();
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CGroupMgr_FlagBit0(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t bit = self->FlagBit0(a, b);
    S4R_NO_TAIL_JUMP();
    return bit;
}

void CC_THISCALL S4R_CGroupMgr_DrainEntry(CGroupMgr *self, uint32_t a, uint32_t b)
{
    self->DrainEntry(a, b);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGroupMgr_ProcessTable(CGroupMgr *self, uint32_t kind)
{
    self->ProcessTable(kind);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CGroupMgr_RemoveWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind)
{
    bool removed = self->RemoveWord(group, index, kind);
    S4R_NO_TAIL_JUMP();
    return removed;
}

bool CC_THISCALL S4R_CGroupMgr_AddWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind)
{
    bool added = self->AddWord(group, index, kind);
    S4R_NO_TAIL_JUMP();
    return added;
}

void CC_STDCALL S4R_CGroupMgr_Load(CGroupMgr *group, io::stream::CMemStream *ar)
{
    CGroupMgr::Load(group, ar);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CGroupMgr_Save(CGroupMgr *group, io::stream::CMemStream *ar)
{
    CGroupMgr::Save(group, ar);
    S4R_NO_TAIL_JUMP();
}
