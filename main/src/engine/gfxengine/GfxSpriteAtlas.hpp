/*
 * GfxSpriteAtlas.hpp - GfxSpriteAtlas: one large texture that keeps decoded object pictures across frames. No original
 * counterpart: the original decodes into a 512 x 512 cache texture that every flush of the record table empties.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSPRITEATLAS_HPP
#define S4R_ENGINE_GFXENGINE_GFXSPRITEATLAS_HPP

#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/opengl/hardware/GpuImage.hpp"
#include "engine/gfxengine/opengl/hardware/SurfacePixels.hpp"
#include <stdint.h>

namespace engine::gfxengine {

class GfxSpriteAtlas {
public:
    static constexpr int32_t kSize = 4096;
    static constexpr int32_t kMaxPictureSize = 512; /* width and height of a picture stay below this */

    /* what a decoded picture depends on */
    struct Key {
        const uint8_t *stream;
        uint64_t colours;   /* a hash of the colours the stream uses */
        uint32_t scaleBits; /* the zoom of a scaled picture */
        uint16_t width, height, columns, rows;
    };

    static GfxSpriteAtlas &Instance() { return s_instance; }
    /* false after uploads into the atlas turned out to be too slow on this driver: pictures go through the original's
     * cache */
    static bool Enabled();
    /* "on", or "off" and why, for the log; the same pointer as long as the state is the same */
    static const char *StateText();
    /* the hash of the colours of `colours` (16 bit, indexed by the stream's codes) that `stream` uses */
    uint64_t HashColours(const uint16_t *colours, const uint8_t *stream);

    int32_t Find(const Key &key); /* the entry, or -1 */
    /* uploads the picture (16 bit, the format of `format`, `rowPixels` to a row) as a new entry; -1 when full */
    int32_t Add(const Key &key, const uint16_t *pixels, uint32_t rowPixels, const opengl::SurfacePixels &format);
    /* forgets all pictures; records that refer to entries must have been drawn */
    void Clear();

    const GfxCacheManager::Rect16 &Rect(int32_t index) const { return rects[index]; }
    /* i / kSize + 1 / (2 * kSize), the texture coordinate of texel i */
    const float *Coordinates() const { return coordinates; }
    opengl::GpuImage &Image() { return image; }
    const opengl::SurfacePixels &Pixels() const { return pixels; }

private:
    static constexpr int32_t kEntries = 0x4000;
    static constexpr uint32_t kSlots = 0x8000;   /* of the two hash tables, a power of two */
    static constexpr uint32_t kStreams = 0x4000; /* streams remembered */
    /* some drivers (Intel HD Graphics with OpenGL 3.0) take almost 2 s to change a small part of a large texture that
     * has been drawn from. No capability tells this, so the uploads are timed: kSlowUploadLimit of them over
     * kSlowUploadMilliseconds (one may be a hiccup) turn the atlas off. */
    static constexpr int32_t kSlowUploadMilliseconds = 100, kSlowUploadLimit = 2;

    struct Stream {
        const uint8_t *stream;
        uint32_t colourCount; /* the highest code + 1 */
    };

    static GfxSpriteAtlas s_instance; /* all zero is empty */
    static bool s_tooSlow;
    void CountSlowUpload(int64_t ticks);
    uint32_t ColourCount(const uint8_t *stream);
    uint32_t Slot(const Key &key) const; /* the slot of the key, or the free one it goes to */

    Key keys[kEntries];
    GfxCacheManager::Rect16 rects[kEntries];
    uint16_t slots[kSlots]; /* entry + 1; 0: free */
    Stream streams[kSlots];
    float coordinates[kSize];
    int32_t count = 0;
    uint32_t streamCount = 0;
    int32_t shelfX = 0, shelfY = 0, shelfBottom = 0;
    opengl::GpuImage image;
    opengl::SurfacePixels pixels{nullptr, kSize, kSize, kSize * 2, 0, 0};
};

} // namespace engine::gfxengine

#endif
