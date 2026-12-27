/* Playlist.hpp - one of the game's music lists (SoundPlaylist of SoundEngine.dll) */
#ifndef S4R_OPENAL_PLAYLIST_HPP
#define S4R_OPENAL_PLAYLIST_HPP

#include "PlaylistTitle.hpp"

namespace engine {
namespace openal {

class Playlist {
public:
    void Clear();
    void Add(const char *path, int fadeTime);
    /* null without titles */
    const char *Title() const { return m_count ? m_titles[m_index].path : nullptr; }
    int FadeTime() const { return m_count ? m_titles[m_index].fadeTime : 0; }
    int Index() const { return m_index; }
    void SetIndex(int value) { m_index = value >= 0 && value < m_count ? value : 0; }
    void Next(); /* another title, picked at random */

    unsigned position; /* the frame to resume at */
    int playId;        /* of the stream started from this list */

private:
    PlaylistTitle *m_titles;
    int m_count;
    int m_capacity;
    int m_index;
};

} // namespace openal
} // namespace engine

#endif
