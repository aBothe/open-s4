/* PlaylistTitle.hpp - a title of a playlist */
#ifndef S4R_AUDIO_PLAYLISTTITLE_HPP
#define S4R_AUDIO_PLAYLISTTITLE_HPP

namespace engine {
namespace audio {

struct PlaylistTitle {
    char path[260];
    int fadeTime; /* ms of the cross-fade when the game switches to this list at this title */
};

} // namespace audio
} // namespace engine

#endif
