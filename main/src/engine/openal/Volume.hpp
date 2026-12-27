/* Volume.hpp - the game's volume (0..127) and pan (0..127) as OpenAL values. Volume is taken as linear amplitude; the curve
 * of Miles has not been measured. */
#ifndef S4R_OPENAL_VOLUME_HPP
#define S4R_OPENAL_VOLUME_HPP

namespace engine {
namespace openal {

class Volume {
public:
    static int Clamp(int value) { return value < 0 ? 0 : value > 127 ? 127 : value; }
    static float Gain(int volume) { return static_cast<float>(Clamp(volume)) / 127.0f; }
    /* -1 (left) .. 1 (right); 64 is the centre */
    static float Position(int pan)
    {
        const float x = static_cast<float>(Clamp(pan) - 64) / 63.0f;
        return x < -1.0f ? -1.0f : x;
    }
};

} // namespace openal
} // namespace engine

#endif
