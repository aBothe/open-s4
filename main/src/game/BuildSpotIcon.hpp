/* game/BuildSpotIcon.hpp - the icon layer values of the building spot markers. GfxEngine draws each value with the picture
 * of the same index; a value without a picture draws nothing. */
#ifndef S4R_GAME_BUILDSPOTICON_HPP
#define S4R_GAME_BUILDSPOTICON_HPP

#include <stdint.h>
#include "game/buildings/LevellingRating.hpp"

namespace game {

enum class BuildSpotIcon : uint8_t {
    None = 0,
    FirstRating = 0x0A,        /* FindSite427610 rating 1, the least digging; each following value needs more */
    LastRating = 0x11,         /* rating 8, the most digging */
    FirstHighlighted = 0x12,   /* the rating under the cursor, result 1 */
    Single = 0x4A,             /* the one marker of the buildings that need stony ground or rock (mines): no rating */
    SingleHighlighted = 0x4B,  /* the same under the cursor */
};

/* the value of a buildable rating (Least and up) counted from the first icon of the building (FirstRating or Single) */
inline uint8_t BuildSpotValue(BuildSpotIcon first, buildings::LevellingRating rating)
{
    return static_cast<uint8_t>(static_cast<uint32_t>(rating) + static_cast<uint8_t>(first) - 1u);
}

} // namespace game

#endif
