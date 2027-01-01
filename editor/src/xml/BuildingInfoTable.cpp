/* BuildingInfoTable.cpp - see BuildingInfoTable.hpp. */
#include "xml/BuildingInfoTable.hpp"

#include <stdio.h>
#include <stdlib.h>

#include "game/RaceKind.hpp"
#include "xml/InfoNameEntry.hpp"
#include "xml/InfoQuery.hpp"
#include "xml/InfoXmlReader.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace xml {

using game::RaceKind;

namespace {

constexpr int32_t kQueryCapacity = 0x7C80;

constexpr int32_t kStorageArea = 0x22;
constexpr int32_t kFirstPort = 0x34; /* 0x34 to 0x3F: ports A to F, shipyards A to F */
constexpr int32_t kLastShipyard = 0x3F;
constexpr int32_t kFirstLatePort = 0x4C; /* 0x4C to 0x4F: shipyards G and H, ports G and H */
constexpr int32_t kLastLatePort = 0x4F;

/* the order in which the original goes through the races */
constexpr RaceKind kRaceOrder[] = {RaceKind::Romans, RaceKind::Mayans, RaceKind::Vikings, RaceKind::DarkTribe,
                                   RaceKind::Trojans};

const char *RaceName(RaceKind race)
{
    switch (race) {
    case RaceKind::Romans: return "RACE_ROMAN";
    case RaceKind::Mayans: return "RACE_MAYA";
    case RaceKind::Vikings: return "RACE_VIKING";
    case RaceKind::DarkTribe: return "RACE_DARK";
    default: return "RACE_TROJAN";
    }
}

bool StandsAtWater(int32_t id)
{
    return (id >= kFirstPort && id <= kLastShipyard) || (id >= kFirstLatePort && id <= kLastLatePort);
}

/* appends one path per line: every <value> element of the list is found in turn, as the queries are read in order */
void AskLines(InfoQuery *queries, int32_t &count, RaceKind race, int32_t id, const char *list, int32_t lineCount)
{
    for (int32_t line = 0; line < lineCount; ++line)
        util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/%s/value", RaceName(race),
                InfoNameEntry::BuildingName(id), list);
}

/* bug of the original kept: more than 32 lines run over into the next list */
void TakeLines(const InfoQuery *queries, int32_t &count, int32_t *destination, int32_t lineCount)
{
    for (int32_t line = 0; line < lineCount; ++line)
        destination[line] = atoi(queries[count++].value);
}

} // namespace

bool BuildingInfoTable::LoadSizes(InfoXmlReader &reader, const BuildingIdList &list, InfoQuery *queries)
{
    int32_t count = 0;
    for (RaceKind race : kRaceOrder) {
        for (int32_t position = 0; position < BuildingIdList::kPositionsPerRace; ++position) {
            const int32_t id = list.At(race, position);
            if (id != BuildingIdList::kNoBuilding) {
                const char *const name = InfoNameEntry::BuildingName(id);
                util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/iHotSpotX", RaceName(race), name);
                util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/iHotSpotY", RaceName(race), name);
                util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/lines", RaceName(race), name);
            }
            if (id == kStorageArea) {
                const char *const name = InfoNameEntry::BuildingName(kStorageArea);
                for (int32_t pile = 0; pile < BuildingInfoRecord::kPileCount; ++pile) {
                    util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/pile/xOffset", RaceName(race), name);
                    util::FormatText(queries[count++].path, "buildinglist/race=%s/building=%s/pile/yOffset", RaceName(race), name);
                }
            }
        }
    }

    if (!reader.ReadValues(queries, count))
        return false;

    count = 0;
    for (RaceKind race : kRaceOrder) {
        for (int32_t position = 0; position < BuildingIdList::kPositionsPerRace; ++position) {
            const int32_t id = list.At(race, position);
            if (id != BuildingIdList::kNoBuilding) {
                BuildingInfoRecord &record = records[static_cast<int32_t>(race)][id];
                record.hotSpotX = atoi(queries[count++].value);
                record.hotSpotY = atoi(queries[count++].value);
                record.lineCount = atoi(queries[count++].value);
            }
            if (id == kStorageArea) {
                BuildingInfoRecord &record = records[static_cast<int32_t>(race)][kStorageArea];
                for (int32_t pile = 0; pile < BuildingInfoRecord::kPileCount; ++pile) {
                    record.pileXOffsets[pile] = static_cast<int8_t>(atoi(queries[count++].value));
                    record.pileYOffsets[pile] = static_cast<int8_t>(atoi(queries[count++].value));
                }
            }
        }
    }
    return true;
}

bool BuildingInfoTable::LoadLines(InfoXmlReader &reader, const BuildingIdList &list, InfoQuery *queries)
{
    int32_t count = 0;
    for (RaceKind race : kRaceOrder) {
        for (int32_t position = 0; position < BuildingIdList::kPositionsPerRace; ++position) {
            const int32_t id = list.At(race, position);
            if (id == BuildingIdList::kNoBuilding)
                continue;
            const int32_t lineCount = records[static_cast<int32_t>(race)][id].lineCount;
            AskLines(queries, count, race, id, "buildingPosLines", lineCount);
            AskLines(queries, count, race, id, "repealingPosLines", lineCount);
            AskLines(queries, count, race, id, "blockPosLines", lineCount);
            if (StandsAtWater(id)) {
                AskLines(queries, count, race, id, "waterPosLines", lineCount);
                AskLines(queries, count, race, id, "waterFreePosLines", lineCount);
                AskLines(queries, count, race, id, "waterBlockPosLines", lineCount);
            }
        }
    }

    if (!reader.ReadValues(queries, count))
        return false;

    count = 0;
    for (RaceKind race : kRaceOrder) {
        for (int32_t position = 0; position < BuildingIdList::kPositionsPerRace; ++position) {
            const int32_t id = list.At(race, position);
            if (id == BuildingIdList::kNoBuilding)
                continue;
            BuildingInfoRecord &record = records[static_cast<int32_t>(race)][id];
            const int32_t lineCount = record.lineCount;
            TakeLines(queries, count, record.buildingPositionLines, lineCount);
            TakeLines(queries, count, record.repealingPositionLines, lineCount);
            for (int32_t line = 0; line < lineCount; ++line) {
                record.blockPositionLines[line] = atoi(queries[count++].value);
                record.repealingPositionLines[line] ^= record.blockPositionLines[line];
            }
            if (StandsAtWater(id)) {
                TakeLines(queries, count, record.waterPositionLines, lineCount);
                TakeLines(queries, count, record.waterFreePositionLines, lineCount);
                TakeLines(queries, count, record.waterBlockPositionLines, lineCount);
            }
            isListed[static_cast<int32_t>(race)][id] = 1;
        }
    }
    return true;
}

/* 0x425890 */
bool BuildingInfoTable::Load()
{
    InfoXmlReader reader("GameData\\buildingInfo.xml");
    if (!reader.IsOpen())
        return false;

    BuildingIdList list;
    version = reader.ReadBuildingList(list);
    if (version == 0)
        return false;

    InfoQuery *const queries = static_cast<InfoQuery *>(::operator new(kQueryCapacity * sizeof(InfoQuery)));
    if (queries == nullptr)
        return false;

    const bool loaded = LoadSizes(reader, list, queries) && LoadLines(reader, list, queries);
    ::operator delete(queries);
    return loaded;
}

bool CC_THISCALL S4R_BuildingInfoTable_Load(BuildingInfoTable *self) { return self->Load(); }

} // namespace xml
} // namespace editor
