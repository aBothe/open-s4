/* game/ecosector/CEcoBlockQueue.cpp - CEcoBlockQueue::Reset (0x4F6BD0), IsEmpty (0x4F6C70), Init (0x4F6C00), FindStart (0x4F6F00),
   OwnsEntryChain (0x4F6FC0) and NextCell (0x4F6C90), with their thunks. */
#include "game/ecosector/CEcoBlockQueue.hpp"

namespace game::ecosector {

namespace {

/* the 20-byte entry records at 0x9040F8 (the flags dword at +0, the owner word at +4 (high half), the next index word at +0xE) */
constexpr uint32_t kEntryRecords = 0x009040F8u;
constexpr uint32_t kEntryRecordSize = 20u;
constexpr uint32_t kEntryFlagLinked = 0x08000000u;

/* the per-owner table at 0x7798A4 (a pointer per owner; the pointed record's byte at +0x12 is the bit shift) */
constexpr uint32_t kOwnerTable = 0x007798A4u;
/* the passability bits: one byte per two cells at 0x832828 + 2 * ((y << 6) + x) */
constexpr uint32_t kPassableBits = 0x00832828u;
/* the cell entry words at 0x83DC2C + 4 * ((y << 6) + x) */
constexpr uint32_t kCellEntries = 0x0083DC2Cu;
/* the map size global both block counts are read from */
constexpr uint32_t kMapSizeGlobal = 0x006829A8u;

inline const uint8_t *EntryRecord(uint32_t index)
{
    return reinterpret_cast<const uint8_t *>(kEntryRecords + index * kEntryRecordSize);
}

/* the passability bit of an owner: (1 << s) >> 1 for the shift s at +0x12 of the owner's table entry (the low byte of the result,
   as the tests use it). False when the owner has no entry (the original returns early there). */
inline bool OwnerPassableBit(uint32_t owner, uint8_t &bit)
{
    const uint8_t *entry = reinterpret_cast<const uint8_t *const *>(kOwnerTable)[owner];
    if (entry == nullptr)
        return false;
    const uint8_t shift = entry[0x12];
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
    const int32_t size = *reinterpret_cast<const int32_t *>(kMapSizeGlobal);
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
            if ((*reinterpret_cast<const uint8_t *>(kPassableBits + 2 * cell) & bit) == 0)
                continue;
            const uint32_t value = *reinterpret_cast<const uint16_t *>(kCellEntries + 4 * cell);
            if (OwnsEntryChain(value)) {
                start = static_cast<uint16_t>((y << 8) + x);
                return;
            }
        }
    }
}

/* 0x4F6FC0 (thiscall, one stack argument, ret 4): walks the record chain from entry (each record's next index is its word at +0xE,
   0 ends the chain). Returns false at a record whose flags dword has bit 0x08000000, and true at the first record whose high
   word (dword +4 >> 16) equals the owner. */
bool CEcoBlockQueue::OwnsEntryChain(uint32_t entry) const
{
    const uint8_t *record = EntryRecord(entry);
    if (*reinterpret_cast<const uint32_t *>(record) & kEntryFlagLinked)
        return false;
    for (;;) {
        if ((*reinterpret_cast<const uint32_t *>(record + 4) >> 16) == owner)
            return true;
        const uint16_t next = *reinterpret_cast<const uint16_t *>(record + 0x0E);
        if (next == 0)
            return false;
        record = EntryRecord(next);
        if (*reinterpret_cast<const uint32_t *>(record) & kEntryFlagLinked)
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
    const bool passable = (*reinterpret_cast<const uint8_t *>(kPassableBits + 2 * cell) & passBit) != 0;
    uint8_t *row = reinterpret_cast<uint8_t *>(visited) + y * 8 + (x >> 3);
    const uint8_t visitBit = static_cast<uint8_t>(1u << (x & 7));
    if (passable && (*row & visitBit) == 0) {
        queue[tail] = static_cast<uint16_t>((y << 8) + x);
        tail = (tail + 1) & 0x3FF;
    }
    *row = static_cast<uint8_t>(*row | visitBit);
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
