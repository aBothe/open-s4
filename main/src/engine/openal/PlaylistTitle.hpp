/* PlaylistTitle.hpp - a title of a playlist */
#ifndef S4R_OPENAL_PLAYLISTTITLE_HPP
#define S4R_OPENAL_PLAYLISTTITLE_HPP

namespace engine {
namespace openal {

struct PlaylistTitle {
    char path[260];
    int fadeTime; /* ms of the cross-fade when the game switches to this list at this title */
};

} // namespace openal
} // namespace engine

#endif
