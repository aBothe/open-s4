/* BuildingInfoRecord.hpp - what buildingInfo.xml says about one building of one race. */
#ifndef S4E_XML_BUILDING_INFO_RECORD_HPP
#define S4E_XML_BUILDING_INFO_RECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace xml {

struct BuildingInfoRecord {
    static constexpr int32_t kLineCapacity = 32;
    static constexpr int32_t kPileCount = 8;

    int32_t hotSpotX;
    int32_t hotSpotY;
    int32_t lineCount; /* values of each of the line lists below */
    int32_t buildingPositionLines[kLineCapacity];
    int32_t repealingPositionLines[kLineCapacity]; /* stored xor blockPositionLines */
    int32_t blockPositionLines[kLineCapacity];
    int32_t waterPositionLines[kLineCapacity];      /* ports and shipyards only, as the two below */
    int32_t waterFreePositionLines[kLineCapacity];
    int32_t waterBlockPositionLines[kLineCapacity];
    int8_t pileXOffsets[kPileCount]; /* storage area only */
    int8_t pileYOffsets[kPileCount];
};

static_assert(offsetof(BuildingInfoRecord, buildingPositionLines) == 0xC, "buildingPositionLines");
static_assert(offsetof(BuildingInfoRecord, waterPositionLines) == 0x18C, "waterPositionLines");
static_assert(offsetof(BuildingInfoRecord, pileXOffsets) == 0x30C, "pileXOffsets");
static_assert(sizeof(BuildingInfoRecord) == 0x31C, "BuildingInfoRecord is 0x31C bytes");

} // namespace xml
} // namespace editor

#endif
