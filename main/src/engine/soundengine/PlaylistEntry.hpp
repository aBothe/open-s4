/*
 * PlaylistEntry.hpp - one title of a SoundEngine.dll playlist (namespace engine::soundengine). Size 0x14 (operator new(0x14) in
 * 0x19002A9F). Layout partly recovered: the title is read as a C string at +4 (the char pointer of the std::string stored
 * there, the first member of the MSVC6 string); the value at +0x10 is read by SoundPlaylist::GetItemValue. Guesses are marked.
 */
#ifndef S4R_SOUNDENGINE_PLAYLISTENTRY_HPP
#define S4R_SOUNDENGINE_PLAYLISTENTRY_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

struct PlaylistEntry {
    uint8_t m_flag;          /* +0x00: byte from the constructor argument (guess: a "loop" or "is music" flag) */
    uint8_t m_pad01[3];      /* +0x01 */
    const char *m_title;     /* +0x04: the title text (std::string data pointer), read by GetCurrentTitle */
    uint8_t m_pad08[8];      /* +0x08 */
    uint32_t m_value10;      /* +0x10: per-title value (guess: duration in ms), read by GetItemValue */
};

static_assert(offsetof(PlaylistEntry, m_flag) == 0x00, "PlaylistEntry::m_flag");
static_assert(offsetof(PlaylistEntry, m_title) == 0x04, "PlaylistEntry::m_title");
static_assert(offsetof(PlaylistEntry, m_value10) == 0x10, "PlaylistEntry::m_value10");
static_assert(sizeof(PlaylistEntry) == 0x14, "PlaylistEntry size");

} // namespace engine::soundengine

#endif
