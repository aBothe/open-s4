/* game/ecosector/EcoVector.hpp - EcoVector: the vector header of an eco sector's record lists (begin, end and storage end; the
   tag byte at +0 is the kind of the list, the record size is set by its user). The layout is the one the sector's constructor
   and destructor use (CEcoSector_Ctor.cpp, CEcoSector_Dtor.cpp). */
#ifndef S4R_GAME_ECOSECTOR_ECOVECTOR_HPP
#define S4R_GAME_ECOSECTOR_ECOVECTOR_HPP

#include "msvc6.h"
#include "msvc6_deque.h"

namespace game::ecosector {

struct EcoVector {
    uint8_t  tag;      /* +0: the kind byte (set by the constructor) */
    uint8_t  pad1[3];
    uint32_t begin;    /* +4 */
    uint32_t end;      /* +8 */
    uint32_t capacity; /* +0xC: the storage end */

    /* 0x476FA0 (thiscall, no arguments; ret 0): the element count of a vector of 0x30-byte records. 0 when begin is null;
       otherwise (end - begin) as a signed dword divided by 48 (the original's magic multiply, rounded toward zero). */
    int32_t Count48() const
    {
        if (begin == 0)
            return 0;
        return static_cast<int32_t>(end - begin) / 48;
    }

    /* 0x4FC190 (thiscall, no arguments; ret 0): the element count of a vector of 8-byte items. 0 when begin is null (the original
       returns 0 then); otherwise (end - begin) as a signed dword shifted right by 3. */
    int32_t Count8() const
    {
        if (begin == 0)
            return 0;
        return static_cast<int32_t>(end - begin) >> 3;
    }

    /* 0x49E700 (thiscall, no arguments; ret 0): the element count of a vector of 16-byte records. 0 when begin is null;
       otherwise (end - begin) as a signed dword shifted right by 4. */
    int32_t Count16() const
    {
        if (begin == 0)
            return 0;
        return static_cast<int32_t>(end - begin) >> 4;
    }

    /* 0x423B60 (thiscall, three stack arguments: pos, count, the address of the byte to insert; ret 0xC): vector<byte>::insert(pos, count,
       value). Elements are one byte. The storage is grown as size + max(size, count), the new block comes from game_new and the old one
       goes to game_delete. The eax left at the ret is not reproduced: no caller reads it. */
    void InsertBytes(uint32_t pos, uint32_t count, const void *value);

    /* 0x423950 (thiscall, two stack arguments: pos and the address of the dword to insert; ret 8; returns in eax the iterator of the new
       dword, begin + 4 * index with the index taken before the insert): vector<dword>::insert(pos, value). The storage is grown as
       size + max(size, 1) dwords. The helper 0x417E00 (destroy of a range of dwords) is a plain ret 8 and is left out. */
    uint32_t InsertDword(uint32_t pos, const void *value);

    /* 0x476D10 (thiscall, no arguments; ret 0): the destructor of a vector of EcoSectorQueue records (0x30 bytes, each a
       msvc6::DequeRecord<uint16_t> at +0). Every record is drained from its front (see msvc6_deque.h), then the storage is freed
       (operator delete) and begin, end and capacity are zeroed. Called for the eco sector's list at +0x188 by ~CEcoSector. */
    void DestroyQueueRecords();

    /* 0x476FD0 (thiscall, three stack arguments pos, count, value; ret 0xC): vector<deque>::insert(pos, count, value). pos is the
       address of a record of this vector (or end). Records are copied with the deque copy constructor (0x478290) and assigned
       with the deque assignment (DequeRecord::Assign, 0x4783A0 in the exe). */
    void InsertQueues(uint32_t pos, uint32_t count, const msvc6::DequeRecord<uint16_t> *value);

    /* 0x49DE90 (thiscall, two stack arguments: newCount in records, the address of the value record; ret 8; no result read by its
       caller): vector<deque>::resize(count, value) for 0x30-byte records. Shrinking drains the records behind the new end; growing
       fills the new records (with a new block when there is no room). Implemented in EcoVector_ResizeQueues.cpp. */
    void ResizeQueues(uint32_t newCount, const msvc6::DequeRecord<uint16_t> *value);

    /* 0x49E2F0 (thiscall, two stack arguments: pos (an address of the vector), the address of the byte; ret 8; returns the address of
       the new byte): vector<byte>::insert(pos, value) for one byte. Implemented in EcoVector_InsertByte.cpp. */
    uint32_t InsertByte(uint32_t pos, const uint8_t *value);

    /* 0x4775A0 (thiscall, two stack arguments first, last; ret 8; returns first): vector<deque>::erase(first, last). The records
       behind last are assigned down, the records left over at the end are emptied, and end moves down. */
    uint32_t EraseQueues(uint32_t first, uint32_t last);

    /* 0x423910 (thiscall, no arguments; ret 0): operator delete of the storage (begin), then begin, end and capacity are zeroed.
       The original leaves the saved ecx slot holding the old begin; no caller reads ecx after the call. */
    void ReleaseStorage();

    /* 0x423AF0 (stdcall, three stack arguments first, last, out; ret 0xC; no this): copies the dwords [first, last) to out (the
       copy is skipped when out is null, the cursor still advances). Returns out advanced by the count of dwords. */
    static uint32_t CopyDwords(uint32_t first, uint32_t last, uint32_t out);

    /* 0x423B20 (stdcall, three stack arguments dst, count, value; ret 0xC; no this): stores the dword at *value into count
       dwords from dst (a null dst is skipped, as in CopyDwords). Returns 0 when count is 0, else dst + 4 * count. */
    static uint32_t FillDwords(uint32_t dst, uint32_t count, const void *value);

    /* 0x423D30 (cdecl, three stack arguments first, last, out; ret 0): copies the bytes [first, last) to out (no null check).
       Returns out advanced by the number of bytes. */
    static uint32_t CopyBytes(uint32_t first, uint32_t last, uint32_t out);

    /* 0x423D50 (cdecl, two stack arguments out, value; ret 0; static): stores the dword at *value to out unless out is null. Returns
       out (0 when out is null, as the original leaves eax). */
    static uint32_t CopyDword(uint32_t out, const void *value);

    /* 0x4238F0 (thiscall, no arguments; ret 0): returns the end word (+8) of the vector. The name is a guess. */
    uint32_t EndAddress() const;

    /* 0x49E100 (thiscall, one stack argument: the address of the kind byte; ret 4; returns this): the constructor of an EcoVector
       from a kind byte. The tag is copied from *tag; begin, end and capacity are zeroed. */
    EcoVector *InitFromTag(const uint8_t *tag);

    /* 0x49E720 (stdcall, two stack arguments first, last; ret 8): ReleaseStorage() of every EcoVector of [first, last). The eax left
       at the ret is not reproduced (the callers are void). */
    static void ReleaseRange(uint32_t first, uint32_t last);

    /* 0x49FB90 (cdecl, two arguments dst, src; plain ret; no result in eax): the copy-assign of one EcoVector. A null dst does nothing.
       The tag is copied, then a new block of (source item count) two-byte items (operator new 0x5B0242) takes the items, which are
       copied from the source; end and capacity both become the end of the copy. The count is signed: a negative one is 0. The
       source fields are read after begin is stored, as the original does. */
    static void CopyAssign(EcoVector *dst, const EcoVector *src);

    /* 0x49E860 (stdcall, three stack arguments first, last, dst; ret 0xC): copies every EcoVector of [first, last) to dst through the
       copy-assign (CopyAssign, 0x49FB90), advancing dst by 16 per element. Returns dst advanced (dst itself when first equals last). */
    static uint32_t CopyRange(uint32_t first, uint32_t last, uint32_t dst);

    /* 0x49E790 (stdcall, three stack arguments first, last, dst; ret 0xC): copies every 0x30-byte record of [first, last) (an
       EcoSectorQueue) to dst with the deque copy constructor (0x478290), advancing dst by 48 per record. Returns dst advanced
       (dst itself when first equals last). */
    static uint32_t CopyQueueRange(uint32_t first, uint32_t last, uint32_t dst);

    /* 0x49E490 (stdcall, two stack arguments first, last; ret 8; no this): Drain() of every 0x30-byte record (an EcoSectorQueue) of
       [first, last). The inlined loop of the original is the same as DequeRecord::Drain (its pop-front and the empty case). */
    static void DrainQueueRange(uint32_t first, uint32_t last);

    /* 0x49E7D0 (stdcall, three stack arguments dst, count, value; ret 0xC; no this): copy-constructs count 0x30-byte records (EcoSectorQueue)
       from the record at value to dst, dst + 48, ... (the deque copy constructor, 0x478290, for each). Nothing when count is 0. */
    static void FillQueueRange(uint32_t dst, uint32_t count, uint32_t value);

    /* 0x49E8A0 (stdcall, three stack arguments dst, count, value; ret 0xC; no this): copy-assigns the EcoVector at value to count
       EcoVector records from dst, dst + 16, ... (CopyAssign, 0x49FB90, for each). Nothing when count is 0. */
    static void FillRange(uint32_t dst, uint32_t count, uint32_t value);

    /* vector<vector<word>>::insert(pos, value) (0x49E570 in the exe), for a list of EcoVector records: a copy of value goes in
       front of the record at pos. The original copies the records it moves and frees the old ones; here they are moved as they
       are, which leaves the same contents. */
    void InsertVector(uint32_t pos, const EcoVector &value);

};
static_assert(sizeof(EcoVector) == 0x10, "EcoVector is 0x10 bytes");

} /* namespace game::ecosector */

int32_t CC_THISCALL S4R_EcoVector_Count48(const game::ecosector::EcoVector *self); /* 0x476FA0 */
int32_t CC_THISCALL S4R_EcoVector_Count8(const game::ecosector::EcoVector *self); /* 0x4FC190 */
int32_t CC_THISCALL S4R_EcoVector_Count16(const game::ecosector::EcoVector *self); /* 0x49E700 (ret 0) */
void CC_THISCALL S4R_EcoVector_InsertBytes(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count, const void *value); /* 0x423B60 (ret 0xC) */
uint32_t CC_THISCALL S4R_EcoVector_InsertDword(game::ecosector::EcoVector *self, uint32_t pos, const void *value); /* 0x423950 (ret 8) */
void CC_THISCALL S4R_EcoVector_DestroyQueueRecords(game::ecosector::EcoVector *self); /* 0x476D10 (ret 0) */
void CC_THISCALL S4R_EcoVector_InsertQueues(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count,
                                            const msvc6::DequeRecord<uint16_t> *value); /* 0x476FD0 (ret 0xC) */
uint32_t CC_THISCALL S4R_EcoVector_EraseQueues(game::ecosector::EcoVector *self, uint32_t first, uint32_t last); /* 0x4775A0 (ret 8) */
void CC_THISCALL S4R_EcoVector_ReleaseStorage(game::ecosector::EcoVector *self); /* 0x423910 (ret 0) */
uint32_t CC_STDCALL S4R_EcoVector_CopyDwords(uint32_t first, uint32_t last, uint32_t out); /* 0x423AF0 (ret 0xC) */
uint32_t CC_STDCALL S4R_EcoVector_FillDwords(uint32_t dst, uint32_t count, const void *value); /* 0x423B20 (ret 0xC) */
uint32_t CC_CDECL S4R_EcoVector_CopyBytes(uint32_t first, uint32_t last, uint32_t out); /* 0x423D30 (ret 0) */
void CC_CDECL S4R_EcoVector_CopyAssign(game::ecosector::EcoVector *dst, const game::ecosector::EcoVector *src); /* 0x49FB90 (ret 0) */
uint32_t CC_CDECL S4R_EcoVector_CopyDword(uint32_t out, const void *value); /* 0x423D50 (ret 0) */
uint32_t CC_THISCALL S4R_EcoVector_EndAddress(const game::ecosector::EcoVector *self); /* 0x4238F0 (ret 0) */
game::ecosector::EcoVector *CC_THISCALL S4R_EcoVector_InitFromTag(game::ecosector::EcoVector *self, const uint8_t *tag); /* 0x49E100 (ret 4) */
void CC_STDCALL S4R_EcoVector_ReleaseRange(uint32_t first, uint32_t last); /* 0x49E720 (ret 8) */
uint32_t CC_STDCALL S4R_EcoVector_CopyRange(uint32_t first, uint32_t last, uint32_t dst); /* 0x49E860 (ret 0xC) */
uint32_t CC_STDCALL S4R_EcoVector_CopyQueueRange(uint32_t first, uint32_t last, uint32_t dst); /* 0x49E790 (ret 0xC) */
void CC_CDECL S4R_DequeRecord_CopyConstruct(msvc6::DequeRecord<uint16_t> *dst, const msvc6::DequeRecord<uint16_t> *src); /* 0x478290 (ret 0) */
void CC_STDCALL S4R_EcoVector_DrainQueueRange(uint32_t first, uint32_t last); /* 0x49E490 (ret 8) */
void CC_STDCALL S4R_EcoVector_FillQueueRange(uint32_t dst, uint32_t count, uint32_t value); /* 0x49E7D0 (ret 0xC) */
void CC_STDCALL S4R_EcoVector_FillRange(uint32_t dst, uint32_t count, uint32_t value); /* 0x49E8A0 (ret 0xC) */
void CC_THISCALL S4R_EcoVector_ResizeQueues(game::ecosector::EcoVector *self, uint32_t newCount,
                                            const msvc6::DequeRecord<uint16_t> *value); /* 0x49DE90 (ret 8) */
uint32_t CC_THISCALL S4R_EcoVector_InsertByte(game::ecosector::EcoVector *self, uint32_t pos, const uint8_t *value); /* 0x49E2F0 (ret 8) */

#endif
