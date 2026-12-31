/* BuildingInfoTable.hpp - the layout of the object that buildingInfo.xml is read into (0x51B98 bytes, the pointer at
 * 0x48DB04). It is the object of info::BuildingInfoCatalog, whose class knows only the reset 0x425820. */
#ifndef S4E_XML_BUILDING_INFO_TABLE_HPP
#define S4E_XML_BUILDING_INFO_TABLE_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "xml/BuildingIdList.hpp"
#include "xml/BuildingInfoRecord.hpp"

namespace editor {
namespace xml {

struct InfoQuery;
class InfoXmlReader;

class BuildingInfoTable {
public:
    static constexpr int32_t kBuildingCount = 84;

    /* 0x425890 (thiscall, no arguments; ret; returns al): reads GameData\buildingInfo.xml. What the file does not list
     * is left as it is; a failure after the first query leaves the table partly filled. */
    bool Load();

    BuildingInfoRecord records[BuildingIdList::kRaceCount][kBuildingCount]; /* by race, then building id */
    uint8_t isListed[BuildingIdList::kRaceCount][kBuildingCount];           /* +0x519F0 */
    int32_t version;                                                        /* +0x51B94, BuildingXMLVersion */

private:
    /* the hot spot, the number of lines and the pile offsets */
    bool LoadSizes(InfoXmlReader &reader, const BuildingIdList &list, InfoQuery *queries);
    /* the line lists, whose lengths LoadSizes has read */
    bool LoadLines(InfoXmlReader &reader, const BuildingIdList &list, InfoQuery *queries);
};

static_assert(offsetof(BuildingInfoTable, isListed) == 0x519F0, "BuildingInfoTable::isListed");
static_assert(offsetof(BuildingInfoTable, version) == 0x51B94, "BuildingInfoTable::version");
static_assert(sizeof(BuildingInfoTable) == 0x51B98, "BuildingInfoTable is 0x51B98 bytes");

/* hook entry of BuildingInfoTable::Load */
bool CC_THISCALL S4R_BuildingInfoTable_Load(BuildingInfoTable *self);

} // namespace xml
} // namespace editor

#endif
