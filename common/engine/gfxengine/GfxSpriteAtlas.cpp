/* GfxSpriteAtlas.cpp - see GfxSpriteAtlas.hpp */
#include "engine/gfxengine/GfxSpriteAtlas.hpp"
#include <string.h>
#include <windows.h>
#include "util/Log.hpp"

void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine {

namespace {

constexpr uint64_t kHashStart = 0xCBF29CE484222325ull, kHashFactor = 0x100000001B3ull; /* FNV-1a */

uint32_t PointerSlot(const uint8_t *pointer)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pointer)) * 2654435761u >> 16;
}

bool Same(const GfxSpriteAtlas::Key &a, const GfxSpriteAtlas::Key &b)
{
    return a.stream == b.stream && a.colours == b.colours && a.scaleBits == b.scaleBits && a.width == b.width &&
           a.height == b.height && a.columns == b.columns && a.rows == b.rows;
}

} /* namespace */

GfxSpriteAtlas GfxSpriteAtlas::s_instance;
bool GfxSpriteAtlas::s_tooSlow = false;

bool GfxSpriteAtlas::Enabled() { return !s_tooSlow; }

const char *GfxSpriteAtlas::StateText() { return s_tooSlow ? "off (the driver is too slow at changing it)" : "on"; }

void GfxSpriteAtlas::Clear()
{
    memset(slots, 0, sizeof slots);
    memset(streams, 0, sizeof streams);
    count = 0;
    streamCount = 0;
    shelfX = shelfY = shelfBottom = 0;
}

/* the stream codes: above 1 one pixel of that colour; 0 and a count: transparent pixels; 1 and a count: shade pixels,
 * a count of 0 ends the stream */
uint32_t GfxSpriteAtlas::ColourCount(const uint8_t *stream)
{
    uint32_t slot = PointerSlot(stream) & (kSlots - 1);
    while (streams[slot].stream != nullptr) {
        if (streams[slot].stream == stream)
            return streams[slot].colourCount;
        slot = (slot + 1) & (kSlots - 1);
    }
    uint32_t highest = 1;
    for (const uint8_t *at = stream;;) {
        const uint8_t code = *at++;
        if (code > 1) {
            if (code > highest)
                highest = code;
        } else if (*at++ == 0 && code == 1) {
            break;
        }
    }
    if (streamCount < kStreams) {
        streams[slot] = {stream, highest + 1};
        ++streamCount;
    }
    return highest + 1;
}

uint64_t GfxSpriteAtlas::HashColours(const uint16_t *colours, const uint8_t *stream)
{
    const uint32_t used = ColourCount(stream);
    uint64_t hash = kHashStart;
    for (uint32_t i = 2; i < used; ++i)
        hash = (hash ^ colours[i]) * kHashFactor;
    return hash;
}

uint32_t GfxSpriteAtlas::Slot(const Key &key) const
{
    uint32_t slot = (PointerSlot(key.stream) ^ static_cast<uint32_t>(key.colours >> 32) ^ key.scaleBits ^ key.width) &
                    (kSlots - 1);
    while (slots[slot] != 0 && !Same(keys[slots[slot] - 1], key))
        slot = (slot + 1) & (kSlots - 1);
    return slot;
}

int32_t GfxSpriteAtlas::Find(const Key &key)
{
    if (count != 0 && image.Lost())
        Clear(); /* the texture went with its context */
    return static_cast<int32_t>(slots[Slot(key)]) - 1;
}

int32_t GfxSpriteAtlas::Add(const Key &key, const uint16_t *source, uint32_t rowPixels,
                            const opengl::SurfacePixels &format)
{
    const int32_t width = key.width, height = key.height;
    if (count >= kEntries)
        return -1;
    int32_t x = shelfX, y = shelfY;
    if (x + width > kSize) { /* a new shelf below the used area */
        x = 0;
        y = shelfBottom;
    }
    if (y + height > kSize)
        return -1;
    if (count == 0) {
        for (int32_t i = 0; i < kSize; ++i)
            coordinates[i] = static_cast<float>(i) * (1.0f / kSize) + (0.5f / kSize);
    }
    pixels.greenMask = format.greenMask;
    pixels.alphaMask = format.alphaMask;
    const RECT area = {x, y, x + width, y + height};
    LARGE_INTEGER before, after;
    QueryPerformanceCounter(&before);
    image.Write(pixels, area, source, rowPixels);
    QueryPerformanceCounter(&after);
    CountSlowUpload(after.QuadPart - before.QuadPart); /* this entry stays usable either way */

    shelfX = x + width;
    shelfY = y;
    if (y + height > shelfBottom)
        shelfBottom = y + height;
    rects[count] = {static_cast<uint16_t>(x), static_cast<uint16_t>(y), static_cast<uint16_t>(x + width),
                    static_cast<uint16_t>(y + height)};
    keys[count] = key;
    slots[Slot(key)] = static_cast<uint16_t>(count + 1);
    return count++;
}

void GfxSpriteAtlas::CountSlowUpload(int64_t ticks)
{
    static int32_t slowUploads = 0;
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    /* in double: a 64 bit division needs a runtime helper that the DLL does not link */
    const int32_t milliseconds = static_cast<int32_t>(static_cast<double>(ticks) * 1000.0 / static_cast<double>(frequency.QuadPart));
    if (s_tooSlow || milliseconds <= kSlowUploadMilliseconds || ++slowUploads < kSlowUploadLimit)
        return;
    s_tooSlow = true;
    S4R_Log("sprite atlas off: this driver is too slow at changing it (%d ms for one picture)", milliseconds);
}

} // namespace engine::gfxengine
