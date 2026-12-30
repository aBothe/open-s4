/* game/ecosector/CEcoBlockQueue.cpp - CEcoBlockQueue: Reset (0x4F6BD0, zeroes the struct and returns this), IsEmpty (0x4F6C70,
   head == tail), Init (0x4F6C00, the constructor), FindStart (0x4F6F00, the start scan over the passable cells), OwnsEntryChain
   (0x4F6FC0, the record-chain check), and NextCell (0x4F6C90, the BFS step: pops the head cell and enqueues its passable, unvisited
   neighbours), with their thunks. FindStart and OwnsEntryChain are reached only through Init. */
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/map/Landscape.hpp"

namespace game::ecosector {

namespace {

constexpr uint32_t kEntryFlagLinked = 0x08000000u;

/* the per-owner table, CEcoSectorManager::slots (a sector pointer per id; the sector's owner byte is the bit shift) */
/* the map size global both block counts are read from */

/* the passability bit of an owner: (1 << s) >> 1 for the shift s of the table entry's owner byte (the low byte of the result,
   as the tests use it). False when the owner has no entry (the original returns early there). */
inline bool OwnerPassableBit(uint32_t owner, uint8_t &bit)
{
    const game::ecosector::CEcoSector *const entry = game::ecosector::CEcoSectorManager::Instance().slots[owner];
    if (entry == nullptr)
        return false;
    const uint8_t shift = entry->owner;
    bit = static_cast<uint8_t>(static_cast<int32_t>(1u << (shift & 31)) >> 1);
    return true;
}

} /* namespace */

/* 0x4F6BD0 (thiscall, ret 0): the original clears 0x284 dwords (0xA10 bytes) from this and returns this in eax */
CEcoBlockQueue *CEcoBlockQueue::Reset()
{
    uint32_t *words = reinterpret_cast<uint32_t *>(this);
    for (uint32_t i = 0; i < 0x284; ++i)
        words[i] = 0;
    return this;
}

/* 0x4F6C70 (thiscall, ret 0): the queue is empty when head equals tail */
bool CEcoBlockQueue::IsEmpty() const
{
    return head == tail;
}

/* 0x4F6C00 (thiscall, ret 4): stores the owner, the block counts ((size + 15) / 16 of the global, signed as the original),
   scans for the start (FindStart), queues the start as the first entry and clears the visited marks. */
void CEcoBlockQueue::Init(uint32_t ownerValue)
{
    owner = ownerValue;
    const int32_t size = game::map::Landscape::Get().Size();
    blocksX = static_cast<uint8_t>(size / 16);
    blocksY = static_cast<uint8_t>(size / 16);
    FindStart();
    head = 0;
    tail = 0;
    queue[0] = start;
    tail = (tail + 1) & 0x3FF;
    for (uint32_t i = 0; i < 0x80; ++i)
        visited[i] = 0;
}

/* 0x4F6F00 (thiscall, ret 0): cells are visited column by column (x outer over blocksX, y inner over blocksY). A cell whose
   passability byte has the owner's bit and whose entry word belongs to the owner's chain (OwnsEntryChain) becomes the start,
   packed as (y << 8) + x. The start is left unchanged when no cell matches or the owner has no entry. */
void CEcoBlockQueue::FindStart()
{
    uint8_t bit = 0;
    if (!OwnerPassableBit(owner, bit))
        return;
    for (uint32_t x = 0; x < blocksX; ++x) {
        for (uint32_t y = 0; y < blocksY; ++y) {
            const uint32_t cell = (y << 6) + x;
            if ((game::map::CTiling::BlockOwnerByte(2 * cell) & bit) == 0)
                continue;
            const uint32_t value = game::map::CTiling::BlockTileHead(cell);
            if (OwnsEntryChain(value)) {
                start = static_cast<uint16_t>((y << 8) + x);
                return;
            }
        }
    }
}

/* 0x4F6FC0 (thiscall, one stack argument, ret 4): walks the record chain from entry (TileRecord::nextId,
   0 ends the chain). Returns false at a record whose flags dword has bit 0x08000000, and true at the first record whose
   ecoSector equals the owner. */
bool CEcoBlockQueue::OwnsEntryChain(uint32_t entry) const
{
    const game::map::TileRecord *record = &::game::map::TileRecord::At(entry);
    if (record->Flags() & kEntryFlagLinked)
        return false;
    for (;;) {
        if (record->EcoSector() == owner)
            return true;
        const uint16_t next = record->NextId();
        if (next == 0)
            return false;
        record = &::game::map::TileRecord::At(next);
        if (record->Flags() & kEntryFlagLinked)
            return false;
    }
}

/* 0x4F6C90 (thiscall, ret 0): with the owner's bit, pops the head cell (x = low byte, y = high byte of the word) and visits its
   four neighbours in the order +x, -x, +y, -y, each only when in range (+x below blocksX, -x from 0, +y below blocksY, -y from 0).
   Returns the popped word zero-extended, or -1 when the owner has no entry or the queue is empty. */
int32_t CEcoBlockQueue::NextCell()
{
    uint8_t bit = 0;
    if (!OwnerPassableBit(owner, bit))
        return -1;
    if (IsEmpty())
        return -1;
    const uint32_t popped = queue[head];
    head = (head + 1) & 0x3FF;
    const uint32_t x = popped & 0xFF;
    const uint32_t y = (popped >> 8) & 0xFF;
    if (x + 1 < blocksX)
        VisitNeighbour(x + 1, y, bit);
    if (x >= 1)
        VisitNeighbour(x - 1, y, bit);
    if (y + 1 < blocksY)
        VisitNeighbour(x, y + 1, bit);
    if (y >= 1)
        VisitNeighbour(x, y - 1, bit);
    return static_cast<int32_t>(popped);
}

/* one neighbour of NextCell (0x4F6C90 inlines this four times): the cell is enqueued when it is passable for the owner and not
   yet visited; the visited bit is set in every case. */
void CEcoBlockQueue::VisitNeighbour(uint32_t x, uint32_t y, uint8_t passBit)
{
    const uint32_t cell = (y << 6) + x;
    const bool passable = (game::map::CTiling::BlockOwnerByte(2 * cell) & passBit) != 0;
    uint8_t *row = reinterpret_cast<uint8_t *>(visited) + y * 8 + (x >> 3);
    const uint8_t visitBit = static_cast<uint8_t>(1u << (x & 7));
    if (passable && (*row & visitBit) == 0) {
        queue[tail] = static_cast<uint16_t>((y << 8) + x);
        tail = (tail + 1) & 0x3FF;
    }
    *row = static_cast<uint8_t>(*row | visitBit);
}

/* 0x4F6BF0 (thiscall, ret 0): the destructor body. The original is a bare ret, so nothing is released. */
void CEcoBlockQueue::DtorBody()
{
}

} /* namespace game::ecosector */

/* 0x4F6BD0 (thiscall, ret 0): returns self, as the original leaves it in eax */
game::ecosector::CEcoBlockQueue *CC_THISCALL S4R_CEcoBlockQueue_Reset(game::ecosector::CEcoBlockQueue *self)
{
    return self->Reset();
}

/* 0x4F6C70 (thiscall, ret 0) */
bool CC_THISCALL S4R_CEcoBlockQueue_IsEmpty(const game::ecosector::CEcoBlockQueue *self)
{
    return self->IsEmpty();
}

/* 0x4F6C00 (thiscall, ret 4) */
void CC_THISCALL S4R_CEcoBlockQueue_Init(game::ecosector::CEcoBlockQueue *self, uint32_t ownerValue)
{
    self->Init(ownerValue);
}

/* 0x4F6BF0 (thiscall, ret 0): the destructor body (CEcoBlockQueue::DtorBody) */
void CC_THISCALL S4R_CEcoBlockQueue_DtorBody(game::ecosector::CEcoBlockQueue *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F6F00 (thiscall, ret 0) */
void CC_THISCALL S4R_CEcoBlockQueue_FindStart(game::ecosector::CEcoBlockQueue *self)
{
    self->FindStart();
}

/* 0x4F6FC0 (thiscall, ret 4) */
bool CC_THISCALL S4R_CEcoBlockQueue_OwnsEntryChain(const game::ecosector::CEcoBlockQueue *self, uint32_t entry)
{
    return self->OwnsEntryChain(entry);
}

/* 0x4F6C90 (thiscall, ret 0) */
int32_t CC_THISCALL S4R_CEcoBlockQueue_NextCell(game::ecosector::CEcoBlockQueue *self)
{
    return self->NextCell();
}
