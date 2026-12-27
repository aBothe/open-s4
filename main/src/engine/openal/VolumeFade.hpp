/* VolumeFade.hpp - a running volume fade of a play id, stepped once per Perform (FadeRecord of SoundEngine.dll) */
#ifndef S4R_OPENAL_VOLUMEFADE_HPP
#define S4R_OPENAL_VOLUMEFADE_HPP

namespace engine {
namespace openal {

struct VolumeFade {
    int id; /* 0 = unused */
    double value;
    double target;
    double step;
};

} // namespace openal
} // namespace engine

#endif
