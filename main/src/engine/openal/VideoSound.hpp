/* VideoSound.hpp - the sound of the videos. VideoEngine.dll tells Bink to use the Miles driver of the sound engine; with
 * this engine there is none, so Bink is told to use DirectSound instead. */
#ifndef S4R_OPENAL_VIDEOSOUND_HPP
#define S4R_OPENAL_VIDEOSOUND_HPP

namespace engine {
namespace openal {

class VideoSound {
public:
    /* redirects the BinkSetSoundSystem import of VideoEngine.dll; does nothing when called again or without that DLL */
    static void Redirect();
};

} // namespace openal
} // namespace engine

#endif
