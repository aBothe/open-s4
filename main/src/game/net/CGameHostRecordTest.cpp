/*
 * CGameHostRecordTest.cpp - the test of a network list-B record (0x57BD70), called by CGameHost::QueueListB.
 *
 * 0x57BD70: thiscall (ecx = CGameHost, not read), one stack argument: the 0x169-byte record; ret 4; returns al.
 *   - record[0x163] == 0: true (the record needs no test).
 *   - name = C string at record+0x49; title = S4R_FileTitle(name) (cdecl, 0x4EFDF0); name is freed.
 *   - the file manager (0x65D6D0, slot 13) gets the title and fills it in; ".exe" is appended.
 *   - a probe object of 0x858 bytes gets the vtable 0x5D91B0 at +0 (listing: stored at [esp+0x2C] after pop edi, the
 *     object's first dword; the callers of 0x4E6750 store it at +0 too); 0x4E6750 (cdecl, plain ret; not rebuilt,
 *     called by address) is given the title's C string and the probe.
 *   - when that returns true, the result is probe+0x840 == record+0x15F (int); otherwise false.
 *   The title's buffer is released on both paths with the refcount release (ReleaseShared). The listing's title
 *   object is at esp+0x0C; its data pointer [esp+0x10] is the buffer released after the test.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/net/CGameHostRecordTest.hpp"
#include "UnwindGuard.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "game/savegame/SaveFileAddOnsCheck.hpp"

namespace {

const uint32_t kRecordNeedsTestOffset = 0x163; /* byte: 0 = no test */
const uint32_t kRecordNameOffset = 0x49;       /* C string of the map or game name */
const uint32_t kRecordValueOffset = 0x15F;     /* int compared with the probe's result */
const uint32_t kProbeResultOffset = 0x840;     /* int in the probe after 0x4E6750 */
const uint32_t kProbeSize = 0x858;
const uintptr_t kProbeVtable = EXE_ADDRESS(0x005D91B0);
const uintptr_t kProbeVtableOffset = 0;        /* the vptr is the probe's first dword (listing: [esp+0x2C]) */

} // namespace

/* 0x57BD70 (thiscall, one stack argument: the record; ret 4; returns al). The ecx argument is not read. */
extern "C" bool CC_THISCALL S4R_CGameHost_RecordTest(void *self, const uint8_t *record)
{
    (void)self;
    if (record[kRecordNeedsTestOffset] == 0)
        return true;

    msvc6::MsvcString name;
    name.Init(reinterpret_cast<const char *>(record + kRecordNameOffset));

    msvc6::MsvcString title;
    title.InitEmpty();
    msvc6::UnwindGuard freeTitle([&] { title.ReleaseShared(); }); /* listing: refcount release of the title buffer */

    S4R_FileTitle(&title, &name);
    name.Free();

    CRandomMaps *const files = static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0());
    files->CallResolveMapName(&title);
    msvcp_string_append(&title, ".exe", 4);

    uint8_t probe[kProbeSize];
    *reinterpret_cast<uintptr_t *>(probe + kProbeVtableOffset) = kProbeVtable;

    const bool filled = S4R_CheckSaveFileAddOns(title.CStr(), probe);
    if (!filled)
        return false;

    const int32_t result = *reinterpret_cast<const int32_t *>(probe + kProbeResultOffset);
    const int32_t value = *reinterpret_cast<const int32_t *>(record + kRecordValueOffset);
    return result == value;
}
