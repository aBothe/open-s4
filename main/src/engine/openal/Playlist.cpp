#include <windows.h>

#include "Playlist.hpp"

namespace engine {
namespace openal {

void Playlist::Clear()
{
    if (m_titles)
        HeapFree(GetProcessHeap(), 0, m_titles);
    m_titles = nullptr;
    m_count = 0;
    m_capacity = 0;
    m_index = 0;
    position = 0;
    playId = 0;
}

void Playlist::Add(const char *path, int fadeTime)
{
    if (m_count == m_capacity) {
        const int capacity = m_capacity ? m_capacity * 2 : 8;
        const SIZE_T bytes = capacity * sizeof(PlaylistTitle);
        void *grown = m_titles ? HeapReAlloc(GetProcessHeap(), 0, m_titles, bytes) : HeapAlloc(GetProcessHeap(), 0, bytes);
        if (!grown)
            return;
        m_titles = static_cast<PlaylistTitle *>(grown);
        m_capacity = capacity;
    }
    PlaylistTitle &title = m_titles[m_count++];
    lstrcpynA(title.path, path, sizeof title.path);
    title.fadeTime = fadeTime;
}

void Playlist::Next()
{
    static unsigned random;
    if (!random)
        random = GetTickCount() | 1;
    random = random * 214013 + 2531011;
    if (m_count > 1)
        m_index += static_cast<int>((random >> 16) % static_cast<unsigned>(m_count - 1)) + 1;
    else
        m_index++;
    if (m_index >= m_count)
        m_index = m_count ? m_index - m_count : 0;
}

} // namespace openal
} // namespace engine
