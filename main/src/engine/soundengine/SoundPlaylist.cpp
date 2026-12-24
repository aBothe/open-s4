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
 *
 * The setters return the argument (the listing loads it into eax before the store).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "SoundPlaylist.hpp"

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

} // namespace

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

CC_THISCALL void S4R_SoundPlaylist_Init(SoundPlaylist *self, int32_t field20) { self->Init(field20); }

CC_THISCALL void S4R_SoundPlaylist_Clear(SoundPlaylist *self) { self->Clear(); }

CC_THISCALL void S4R_SoundPlaylist_NextTitle(SoundPlaylist *self) { self->NextTitle(); }

CC_THISCALL void S4R_SoundPlaylist_SeekFromStreamInfo(SoundPlaylist *self) { self->SeekFromStreamInfo(); }

} // namespace engine::soundengine
