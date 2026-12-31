/* PlaylistTitle.hpp - a title of a playlist */
#pragma once

namespace engine {
namespace audio {

struct PlaylistTitle {
    char path[260];
    int fadeTime; /* ms of the cross-fade when the game switches to this list at this title */
};

} // namespace audio
} // namespace engine
