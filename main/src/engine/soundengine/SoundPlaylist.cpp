/*
 * SoundPlaylist.cpp - rebuilt methods of the playlist entry of SoundEngine.dll (image base 0x19000000). Each method is a
 * member; the S4R_SoundPlaylist_* thunks at the bottom are the hook targets at the original addresses (thiscall, the
 * arguments as the listing pops them). Imports are called through their IAT slots (SE_IAT), as stdcall.
 *
 * Ported and verified against the listing (each read to its last ret):
 *   0x19002BBB GetCurrentTitle (thiscall, ret)
 *   0x19002BE4 UpdateStreamPosition (thiscall, ret): _AIL_stream_position@4
 *   0x19002C05 SeekStream (thiscall, ret): _AIL_set_stream_position@8
 *   0x19002C16 SetIndex (thiscall, 1 arg, ret 4)
 *   0x19002C2B SetField28 (thiscall, 1 arg, ret 4)
 *   0x19002C39 SetStream (thiscall, 1 arg, ret 4)
 *   0x19002C43 GetItemValue (thiscall, 1 arg, ret 4)
 *   0x19002B60 NextTitle (thiscall, ret): rand() through msvcrt's IAT slot 0x19005098
 *   0x19002C5C SeekFromStreamInfo (thiscall, ret): AIL_stream_info@20 and AIL_set_stream_position@8
 *   0x19002A84 Init (thiscall, 1 arg, ret 4): calls the member Clear, then count = index = 0 and m_field20 = the argument
 *   0x19002B1A Clear (thiscall, ret): per entry, the title tidy 0x19002B57 and operator delete; the vector erase 0x19002D1C
 *     is called at its original address. 0x19002B57 and 0x19002D1C are not hooked (their code is the original's).
 *   0x19002C12 GetIndex and 0x19002C35 GetField28 are members only (4 bytes each, no hook).
 *   0x19002A1F Construct, 0x19002A4B Destruct (SEH frames, UnwindGuard), 0x19002A9F AddTitle (SEH frame, UnwindGuard: operator
 *     delete of the new entry while the entry is not yet owned).
 *
 * The setters return the argument (the listing loads it into eax before the store).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "SoundPlaylist.hpp"
#include "UnwindGuard.hpp"

namespace engine::soundengine {
namespace {

/* the import slots of SoundEngine.dll (the loader writes the target address into them) */
#define SE_IAT(addr) (*reinterpret_cast<void *const *>(addr))

/* _AIL_stream_position@4 (mss32.dll): stdcall, one stream handle */
int32_t AilStreamPosition(uint32_t stream)
{
    return reinterpret_cast<int32_t(CC_STDCALL *)(uint32_t)>(SE_IAT(0x19005118))(stream);
}

/* _AIL_set_stream_position@8 (mss32.dll): stdcall, (stream, position) */
int32_t AilSetStreamPosition(uint32_t stream, int32_t position)
{
    return reinterpret_cast<int32_t(CC_STDCALL *)(uint32_t, int32_t)>(SE_IAT(0x19005158))(stream, position);
}

/* _AIL_stream_info@20 (mss32.dll): stdcall, (stream, four out pointers) */
void AilStreamInfo(uint32_t stream, int32_t *a, int32_t *b, int32_t *c, int32_t *d)
{
    reinterpret_cast<void(CC_STDCALL *)(uint32_t, int32_t *, int32_t *, int32_t *, int32_t *)>(SE_IAT(0x190050F4))(stream, a, b, c, d);
}

/* rand (msvcrt): cdecl, no argument */
int32_t CrtRand()
{
    return reinterpret_cast<int32_t(CC_CDECL *)()>(SE_IAT(0x19005098))();
}

/* operator delete (0x1900468C, cdecl, one argument) */
void CrtDelete(void *block)
{
    reinterpret_cast<void(CC_CDECL *)(void *)>(0x1900468C)(block);
}

/* 0x19002B57 (thiscall, no argument, ret; not hooked): the title string of the entry is tidied (_Tidy(true)) */
void TidyEntry(void *entry)
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(0x19002B57)(entry);
}

/* 0x19002D1C (thiscall, ecx = the item vector at the entry +4, 1 argument, ret 4; not hooked): erases the item at it and
 * returns it, which now holds the next item. */
void **EraseItem(void *vector, void **it)
{
    return reinterpret_cast<void **(CC_THISCALL *)(void *, void **)>(0x19002D1C)(vector, it);
}

/* 0x190046EE: operator new (cdecl, one argument) */
void *CrtNew(size_t size)
{
    return reinterpret_cast<void *(CC_CDECL *)(size_t)>(0x190046EE)(size);
}

/* 0x19002D0B (thiscall, ecx = the item vector at this+4, one argument by reference, ret 4): push_back */
void VectorPushBack(void *vector, void *const *value)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, void *const *)>(0x19002D0B)(vector, value);
}

/* the MSVCP60 string calls through the SoundEngine.dll IAT: _Tidy(bool) at 0x19005030, assign(string, pos, n) at 0x19005048,
 * and the npos value (the slot 0x1900504C holds the address of npos) */
void StringTidy(void *str, bool keepBuffer)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, bool)>(SE_IAT(0x19005030))(str, keepBuffer);
}

void StringAssign(void *str, const void *source, uint32_t pos, uint32_t n)
{
    reinterpret_cast<void *(CC_THISCALL *)(void *, const void *, uint32_t, uint32_t)>(SE_IAT(0x19005048))(str, source, pos, n);
}

uint32_t StringNpos()
{
    return *static_cast<const uint32_t *>(SE_IAT(0x1900504C));
}

/* 0x19002CEB (thiscall, ecx = the item vector at this+4, no argument, ret 0): frees the item array and clears the pointers */
void VectorFree(void *vector)
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(0x19002CEB)(vector);
}

} // namespace

/* 0x19002A1F (thiscall, ret 0). Listing: push ecx; mov eax, ecx; mov cl, [esp+3]; mov [eax+4], cl (one byte: the top byte of this,
 * as the listing reads the pushed ecx); zero +8, +0xC, +0x10, the vtable at +0 = 0x190051CC; zero +0x14, +0x18, +0x1C, +0x20, +0x24.
 * +0x28 and +0x2C are not written. */
void SoundPlaylist::Construct()
{
    reinterpret_cast<uint8_t *>(this)[4] = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    m_items = nullptr;
    m_itemsEnd = nullptr;
    m_unknown10 = 0;
    m_unknown00 = 0x190051CC;
    m_count = 0;
    m_index = 0;
    m_field1C = 0;
    m_field20 = 0;
    m_position24 = 0;
}

/* 0x19002A4B (thiscall, ret 0). Listing: FuncInfo 0x190054D8, handler 0x19004AFF, one unwind action (state 0 -> -1, 0x19004AF4):
 * ecx = this + 4; jmp 0x19002CEB (the vector is freed). Body: [this] = 0x190051CC; state 0: Clear() (0x19002B1A); state -1:
 * VectorFree(this + 4). The action runs the vector free when Clear throws, as the listing does. */
void SoundPlaylist::Destruct()
{
    m_unknown00 = 0x190051CC;
    msvc6::UnwindGuard onExit([&] { VectorFree(reinterpret_cast<uint8_t *>(this) + 4); });
    Clear();
}

/* 0x19002BE4 (thiscall, ret): m_position24 = AIL_stream_position(m_stream); eax = the new position. */
int32_t SoundPlaylist::UpdateStreamPosition()
{
    m_position24 = AilStreamPosition(m_stream);
    return m_position24;
}

/* 0x19002C05 (thiscall, ret): push position, push stream, call _AIL_set_stream_position@8; eax = its result. */
int32_t SoundPlaylist::SeekStream()
{
    return AilSetStreamPosition(m_stream, m_position24);
}

/* 0x19002C5C (thiscall, no argument, ret): AIL_stream_info(m_stream, &[ebp-0x10], &[ebp-0xC], &[ebp-4], &[ebp-8]), then
 * AIL_set_stream_position(m_stream, [ebp-4] - 200) (0xffffff38 = -200 in the listing). The meaning of the fourth
 * argument of AIL_stream_info ([ebp-4]) is not known. */
void SoundPlaylist::SeekFromStreamInfo()
{
    int32_t out10 = 0;
    int32_t outC = 0;
    int32_t out4 = 0;
    int32_t out8 = 0;
    AilStreamInfo(m_stream, &out10, &outC, &out4, &out8);
    AilSetStreamPosition(m_stream, out4 - 200);
}

/* 0x19002A84 (thiscall, 1 argument, ret 4): clears the titles, count and index = 0, then m_field20 = the argument. */
void SoundPlaylist::Init(int32_t field20)
{
    Clear();
    m_count = 0;
    m_index = 0;
    m_field20 = static_cast<uint32_t>(field20);
}

/* 0x19002B1A (thiscall, no argument, ret): deletes every title entry (the title string is tidied, then operator delete),
 * erases each from the vector, then count = 0. The index is not reset. */
void SoundPlaylist::Clear()
{
    void **it = reinterpret_cast<void **>(m_items);
    if (it != reinterpret_cast<void **>(m_itemsEnd)) {
        void *const vector = reinterpret_cast<uint8_t *>(this) + 4; /* the vector object at +4 (ecx of 0x19002D1C) */
        do {
            void *entry = *it;
            if (entry) {
                TidyEntry(entry);
                CrtDelete(entry);
            }
            it = EraseItem(vector, it);
        } while (it != reinterpret_cast<void **>(m_itemsEnd));
    }
    m_count = 0;
}

/* 0x19002A9F (thiscall, 2 arguments, ret 8). Listing: FuncInfo 0x19005500, handler 0x19004B16, one unwind action (state 0 -> -1,
 * 0x19004B0C): push [ebp-0x14]; operator delete. The frame is:
 *   entry = operator new(0x14)                         [ebp-0x14]; state 0 starts here
 *   entry +0x00 = the byte at [ebp+0xB] (byte 3 of the file argument; MSVCP60 does not read the allocator byte)
 *   _Tidy(false) on the string at entry +0 (the MSVC6 string is 16 bytes: allocator, ptr, len, res)
 *   state -1 (after this no unwinding deletes the entry)
 *   assign(*file, 0, npos) on the string at entry +0; entry +0x10 = fadeTime
 *   push_back(entry) into the vector at this+4; count++ (+0x14)
 * The state -1 is set before the assign, so a throw from the assign leaves the entry as the original does. A null entry (not
 * reachable: operator new throws on failure) is dereferenced as the listing does. */
void SoundPlaylist::AddTitle(const msvc6::MsvcString *file, int32_t fadeTime)
{
    void *entry = CrtNew(0x14);
    msvc6::UnwindGuard onThrow([&] { CrtDelete(entry); });
    *static_cast<uint8_t *>(entry) = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(file) >> 24);
    StringTidy(entry, false);
    onThrow.Dismiss();
    StringAssign(entry, file, 0, StringNpos());
    static_cast<PlaylistEntry *>(entry)->m_value10 = static_cast<uint32_t>(fadeTime);
    void *slot = entry;
    VectorPushBack(reinterpret_cast<uint8_t *>(this) + 4, &slot);
    m_count++;
}

/* 0x19002B60 (thiscall, no argument, ret): index += rand() % (count - 1) + 1 when count > 1, else index++. When the index
 * reaches count it wraps to index - count, and m_field1C is incremented when m_field20 is not 0. */
void SoundPlaylist::NextTitle()
{
    const int32_t count = m_count;
    if (count > 1) {
        const int32_t step = CrtRand() % (count - 1);
        m_index += step + 1;
    } else {
        m_index++;
    }
    if (m_index >= count) {
        m_index -= count;
        if (m_field20 != 0)
            m_field1C++;
    }
}

/* --- hook targets: the original addresses, thiscall ------------------------------------------------------------------- */

CC_THISCALL const char *S4R_SoundPlaylist_GetCurrentTitle(SoundPlaylist *self) { return self->GetCurrentTitle(); }

CC_THISCALL int32_t S4R_SoundPlaylist_UpdateStreamPosition(SoundPlaylist *self) { return self->UpdateStreamPosition(); }

CC_THISCALL int32_t S4R_SoundPlaylist_SeekStream(SoundPlaylist *self) { return self->SeekStream(); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetIndex(SoundPlaylist *self, int32_t value) { return self->SetIndex(value); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetField28(SoundPlaylist *self, int32_t value) { return self->SetField28(value); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetStream(SoundPlaylist *self, int32_t stream) { return self->SetStream(stream); }

CC_THISCALL uint32_t S4R_SoundPlaylist_GetItemValue(SoundPlaylist *self, int32_t i) { return self->GetItemValue(i); }

CC_THISCALL void S4R_SoundPlaylist_AddTitle(SoundPlaylist *self, const msvc6::MsvcString *file, int32_t fadeTime)
{
    self->AddTitle(file, fadeTime);
}

CC_THISCALL void S4R_SoundPlaylist_Construct(SoundPlaylist *self) { self->Construct(); }

CC_THISCALL void S4R_SoundPlaylist_Destruct(SoundPlaylist *self) { self->Destruct(); }

CC_THISCALL void S4R_SoundPlaylist_Init(SoundPlaylist *self, int32_t field20) { self->Init(field20); }

CC_THISCALL void S4R_SoundPlaylist_Clear(SoundPlaylist *self) { self->Clear(); }

CC_THISCALL void S4R_SoundPlaylist_NextTitle(SoundPlaylist *self) { self->NextTitle(); }

CC_THISCALL void S4R_SoundPlaylist_SeekFromStreamInfo(SoundPlaylist *self) { self->SeekFromStreamInfo(); }

} // namespace engine::soundengine
