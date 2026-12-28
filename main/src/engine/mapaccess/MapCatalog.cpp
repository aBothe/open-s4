/*
 * MapCatalog.cpp - the getters and the record and setup helpers of MapAccess.dll's catalog object (engine::mapaccess::MapCatalog).
 */
#include "engine/WinApi.hpp"
#include <windows.h>
#include <oleauto.h>
#include "engine/WinApi.hpp"
#include <string.h>
#include "engine/mapaccess/MapCatalog.hpp"
#include "engine/mapaccess/RebuiltMapAccess.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C029E0: mov eax, [ecx+0x354]; ret (thiscall, ret 0) */
unsigned MapCatalog::GetRecordCount() const { return recordCount; }

/* 0x19C029F0: mov eax, [ecx+0x358]; ret (thiscall, ret 0) */
unsigned MapCatalog::GetSetupCount() const { return setupCount; }

/* 0x19C02A00 (thiscall, ret 0x10). Listing (the stores, in order):
     eax = [ecx+0x354]; if (eax >= 8) return 0 (signed jge)
     [ecx + 45*eax + 0x14A + 45*0] = a   -> record (count+1).a
     ...+4 = b, ...+8 = c               -> record (count+1).b, .c   (0x14E, 0x152 with eax = count)
     [ecx+0x354] = count + 1
     copy strlen(name) + 1 bytes from name to record (count+1) + 0x0C (repne scasb, not ecx, sub edi, ecx; rep movsd + movsb)
     return 1 */
int MapCatalog::AddRecord(uint32_t a, uint32_t b, uint32_t c, const char *name)
{
    if (static_cast<int>(recordCount) >= 8)
        return 0;
    Record &slot = records[recordCount + 1];
    slot.a = a;
    slot.b = b;
    slot.c = c;
    recordCount = recordCount + 1;
    /* the name is copied with its NUL, strlen + 1 bytes, as the listing does */
    memcpy(slot.name, name, strlen(name) + 1);
    return 1;
}

/* 0x19C02AA0 (thiscall, ret 0). Listing:
     if ([ecx+0x358] >= 10) return 0 (signed jge)
     for edx = 0..7 (p = edx + 1): [ecx + 2*(edx + 8*s) + 0x2B3] = 1 (Flag1), [ecx + 2*(edx + 8*s) + 0x2B2] = 0 (Flag2)
     [ecx+0x358] = s + 1; return 1 (eax = 1 from the start of the path) */
int MapCatalog::InitSetup()
{
    if (static_cast<int>(setupCount) >= 10)
        return 0;
    const unsigned s = setupCount;
    for (unsigned p = 1; p <= 8; p++) {
        Flag1(p, s) = 1;
        Flag2(p, s) = 0;
    }
    setupCount = setupCount + 1;
    return 1;
}

/* 0x19C02AF0 (thiscall, ret 4). Listing:
     if ([ecx+0x354] < 2) return 0 (signed jge)
     [ecx+0x354] -= 1 (the new count c)
     copy 45 bytes (11 dwords + 1 byte) from record (c + 1) to record k (k = the argument): record k = record (c + 1)
     return 1 */
int MapCatalog::RemoveRecord(unsigned k)
{
    if (static_cast<int>(recordCount) < 2)
        return 0;
    recordCount = recordCount - 1;
    records[k] = records[recordCount + 1];
    return 1;
}

/* 0x19C02D90 (thiscall, ret 4). Listing: eax = GetRecordCount(); memcpy(dst, this + 0x14A, 45 * eax) with rep movsd + movsb;
   then eax = GetRecordCount() * 45 is returned (the same count, read again). */
unsigned MapCatalog::CopyRecords(uint8_t *dst)
{
    const unsigned bytes = 45 * GetRecordCount();
    memcpy(dst, &records[1], bytes);
    return 45 * GetRecordCount();
}

/* 0x19C02E40 (thiscall, ret 8). Listing: copies 33 bytes from this + 33 * s (8 dwords and one byte) to dst; then, with n = GetRecordCount(),
   copies 2 * n bytes from this + 0x2B2 + 16 * s to dst + 33; returns 33 + 2 * GetRecordCount(). */
unsigned MapCatalog::CopySetup(uint8_t *dst, unsigned s)
{
    memcpy(dst, SetupName(s), 33);
    const unsigned cellBytes = 2 * GetRecordCount();
    memcpy(dst + 33, reinterpret_cast<uint8_t *>(this) + 0x2B2 + 16 * s, cellBytes);
    return 33 + 2 * GetRecordCount();
}

/* 0x19C02DD0 (thiscall, eight stack arguments, ret 0x20). Listing: [this+0x354] = a8; eax = ReadFile(a2, a1, a4, &a1, 0) (ebp = result);
   UnpackInPlace(a1, a4, a5) is called and its result is not tested; then 45 * recordCount bytes from a1 to records[1]
   (rep movsd + movsb); returns the ReadFile result. */
int MapCatalog::ReadRecords(void *buffer, void *file, uint32_t unusedFirstArgument, unsigned count, int inSize,
                            uint32_t unusedSecondArgument, uint32_t unusedThirdArgument, unsigned recordCountFromFile)
{
    (void)unusedFirstArgument;
    (void)unusedSecondArgument;
    (void)unusedThirdArgument;
    recordCount = recordCountFromFile;
    DWORD readCount = 0;
    const int ok = engine::winapi::kernel32::ReadFile(file, buffer, count, &readCount, nullptr);
    (void)RebuiltMapAccess::UnpackInPlace(static_cast<uint8_t *>(buffer), static_cast<int>(count), inSize);
    memcpy(&records[1], buffer, 45 * GetRecordCount());
    return ok;
}

} /* namespace mapaccess */
} /* namespace engine */
