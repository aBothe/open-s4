/*
 * SoundPlaylist.hpp - one playlist entry of SoundEngine.dll (namespace engine::soundengine). The engine object's queue
 * (SoundEngineCore +0x38) is an array of these, 0x30 bytes each (queueCount at +0x3C). Name is a guess from the methods: a
 * list of titles (+8 begin, +0xC end, count +0x14, current index +0x18), the stream position (+0x24), the play id of the
 * stream started from it (+0x28, SetField28) and its Miles stream handle (+0x2C, SetStream).
 *
 * Verified against the listing: the getters and setters below (0x19002BBB, 0x19002BE4, 0x19002C05, 0x19002C16, 0x19002C2B,
 * 0x19002C39, 0x19002C43). Unknown: +0x0 (vtable 0x190051CC, set by the constructor at 0x19002A1F, not ported), +0x10 and
 * +0x1C (zeroed by the constructor, never read by the ported code), +0x4 (a byte from the constructor, and the start of the
 * MSVC6 string's allocator/flag in the listing).
 */
#ifndef S4R_SOUNDENGINE_SOUNDPLAYLIST_HPP
#define S4R_SOUNDENGINE_SOUNDPLAYLIST_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6_string.h"
#include "PlaylistEntry.hpp"

namespace engine::soundengine {

class SoundPlaylist {
public:
    /* 0x19002C16: index = value when value < count (signed), else 0; returns value (eax of the listing). */
    int32_t SetIndex(int32_t value)
    {
        m_index = value < m_count ? value : 0;
        return value;
    }

    /* 0x19002C2B: play id of the stream started from this entry; returns the argument. */
    int32_t SetField28(int32_t value)
    {
        m_field28 = static_cast<uint32_t>(value);
        return value;
    }

    /* 0x19002C39: the Miles stream handle; returns the argument. */
    int32_t SetStream(int32_t stream)
    {
        m_stream = static_cast<uint32_t>(stream);
        return stream;
    }

    /* 0x19002C43: the value of item i when i < count (signed compare), else 0. */
    uint32_t GetItemValue(int32_t i) const
    {
        return i < m_count ? m_items[i]->m_value10 : 0u;
    }

    /* 0x19002BBB: the title of the current item; no items -> null. A null title pointer gives the address stored at the
     * imported _Nullstr slot 0x19005050, as the listing reads it. */
    const char *GetCurrentTitle() const
    {
        if (m_count == 0)
            return nullptr;
        const char *title = m_items[m_index]->m_title;
        if (title)
            return title;
        return reinterpret_cast<const char *>(*reinterpret_cast<const uint32_t *>(0x19005050));
    }

    /* 0x19002A1F (thiscall, ret 0): the constructor, run for each element of a queue array (see SoundEngineCore::CreateQueue).
     * It stores the top byte of this (the listing's [esp+3] after push ecx) at +4, zeroes the vector and the counters, and sets
     * the vtable. Defined in SoundPlaylist.cpp. */
    void Construct();

    /* 0x19002A4B (thiscall, ret 0): the destructor (non-deleting): vtable = 0x190051CC, Clear(), then the item vector is freed
     * (0x19002CEB). The listing's unwind action (state 0 -> -1, 0x19004AF4) frees the vector when Clear throws. */
    void Destruct();

    /* 0x19002A9F (thiscall, 2 arguments, ret 8): appends a title, a copy of *file, with the value fadeTime. Defined in SoundPlaylist.cpp. */
    void AddTitle(const msvc6::MsvcString *file, int32_t fadeTime);

    /* 0x19002B60 NextTitle, 0x19002C5C SeekFromStreamInfo, 0x19002A84 Init, 0x19002B1A Clear: defined in SoundPlaylist.cpp. */
    void NextTitle();
    void SeekFromStreamInfo();
    void Init(int32_t field20);
    void Clear();

    /* 0x19002C12: the current index (m_index). */
    int32_t GetIndex() const { return m_index; }

    /* 0x19002C35: the play id of the stream started from this entry (m_field28). */
    int32_t GetField28() const { return static_cast<int32_t>(m_field28); }

    /* 0x19002BE4: m_position24 = AIL_stream_position(m_stream); returns the new position (eax). Defined in SoundPlaylist.cpp. */
    int32_t UpdateStreamPosition();

    /* 0x19002C05: returns AIL_set_stream_position(m_stream, m_position24) (its eax). Defined in SoundPlaylist.cpp. */
    int32_t SeekStream();

    uint32_t m_unknown00;    /* +0x00: vtable 0x190051CC (not read by the ported code) */
    uint32_t m_vectorHead;   /* +0x04 */
    PlaylistEntry **m_items; /* +0x08: first title (begin of the vector) */
    PlaylistEntry **m_itemsEnd; /* +0x0C */
    uint32_t m_unknown10;    /* +0x10 */
    int32_t m_count;         /* +0x14: number of titles */
    int32_t m_index;         /* +0x18: current title */
    uint32_t m_field1C;      /* +0x1C */
    uint32_t m_field20;      /* +0x20: the argument of InitPlaylist (0x19002A84) */
    int32_t m_position24;    /* +0x24: stream position last read or to seek to */
    uint32_t m_field28;      /* +0x28: play id of the stream started from this entry */
    uint32_t m_stream;       /* +0x2C: Miles stream handle */
};

static_assert(offsetof(SoundPlaylist, m_items) == 0x08, "SoundPlaylist::m_items");
static_assert(offsetof(SoundPlaylist, m_itemsEnd) == 0x0C, "SoundPlaylist::m_itemsEnd");
static_assert(offsetof(SoundPlaylist, m_count) == 0x14, "SoundPlaylist::m_count");
static_assert(offsetof(SoundPlaylist, m_index) == 0x18, "SoundPlaylist::m_index");
static_assert(offsetof(SoundPlaylist, m_field20) == 0x20, "SoundPlaylist::m_field20");
static_assert(offsetof(SoundPlaylist, m_position24) == 0x24, "SoundPlaylist::m_position24");
static_assert(offsetof(SoundPlaylist, m_field28) == 0x28, "SoundPlaylist::m_field28");
static_assert(offsetof(SoundPlaylist, m_stream) == 0x2C, "SoundPlaylist::m_stream");
static_assert(sizeof(SoundPlaylist) == 0x30, "SoundPlaylist is 0x30 bytes");

} // namespace engine::soundengine

#endif
