#ifndef ENGINE_FOR_BUILD_HPP
#define ENGINE_FOR_BUILD_HPP

#include "engine/ExeImage.hpp"

namespace engine {

/**
 * @brief A number that differs between the builds of the exe (a text or dialog ID, a size, the save version).
 * @param gold     the value of 2.50.1516
 * @param goldPlus the value of 2.50.1508
 */
template <typename T>
inline T ForBuild(T gold, T goldPlus)
{
    return RunningExeBuild() == ExeBuild::Reference ? gold : goldPlus;
}

} // namespace engine

#endif
