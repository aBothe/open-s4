/* CachedSample.hpp - a decoded effect in OpenAL buffers */
#ifndef S4R_OPENAL_CACHEDSAMPLE_HPP
#define S4R_OPENAL_CACHEDSAMPLE_HPP

namespace engine {
namespace openal {

struct CachedSample {
    const void *data;  /* the file image it was decoded from: the key, with size */
    unsigned size;
    unsigned left;     /* the buffer of a mono sample, or the left channel */
    unsigned right;    /* the right channel; 0 for a mono sample */
};

} // namespace openal
} // namespace engine

#endif
