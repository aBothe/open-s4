/* InfoXmlReader_Handlers.cpp - the expat handlers of InfoXmlReader. */
#include "xml/InfoXmlReader.hpp"

#include <stdlib.h>
#include <string.h>

#include "game/RaceKind.hpp"
#include "xml/InfoNameEntry.hpp"

namespace editor {
namespace xml {

using game::RaceKind;

namespace {

/* the original reads attributes[1] without looking whether the element has an attribute; "" stands for none */
const char *FirstAttributeValue(const XML_Char **attributes)
{
    return attributes[0] != nullptr ? attributes[1] : "";
}

/* any other name is the Romans */
RaceKind RaceNamed(const char *name)
{
    if (strcmp(name, "RACE_DARK") == 0)
        return RaceKind::DarkTribe;
    if (strcmp(name, "RACE_VIKING") == 0)
        return RaceKind::Vikings;
    if (strcmp(name, "RACE_MAYA") == 0)
        return RaceKind::Mayans;
    if (strcmp(name, "RACE_TROJAN") == 0)
        return RaceKind::Trojans;
    return RaceKind::Romans;
}

/* strncpy and the terminator of the original, without its overrun of the buffer */
template <size_t Capacity> void CopyText(char (&destination)[Capacity], const XML_Char *source, int length)
{
    const size_t count = static_cast<size_t>(length) < Capacity - 1 ? static_cast<size_t>(length) : Capacity - 1;
    memcpy(destination, source, count);
    destination[count] = 0;
}

} // namespace

void XMLCALL InfoXmlReader::OnBuildingListStart(void *self, const XML_Char *name, const XML_Char **attributes)
{
    InfoXmlReader &reader = *static_cast<InfoXmlReader *>(self);
    ++reader.depth;

    if (reader.depth == 2) {
        if (strcmp(name, "race") == 0) {
            reader.raceBuildings = 0;
            reader.race = static_cast<int32_t>(RaceNamed(FirstAttributeValue(attributes)));
        } else if (strcmp(name, "BuildingXMLVersion") == 0) {
            reader.expectsVersion = true;
            reader.wantsText = true;
        }
    }

    if (reader.depth == 3 && strcmp(name, "building") == 0) {
        const int32_t id = InfoNameEntry::BuildingValue(FirstAttributeValue(attributes));
        /* a race may take one building more than it has positions, as in the original */
        if (id > -1 && id < BuildingIdList::kPositionsPerRace && reader.raceBuildings >= 0
            && reader.raceBuildings <= BuildingIdList::kPositionsPerRace) {
            reader.buildingList->ids[reader.race * BuildingIdList::kPositionsPerRace + reader.raceBuildings] =
                static_cast<uint8_t>(id);
            ++reader.raceBuildings;
        }
    }
}

void XMLCALL InfoXmlReader::OnObjectListStart(void *self, const XML_Char *name, const XML_Char **attributes)
{
    InfoXmlReader &reader = *static_cast<InfoXmlReader *>(self);
    ++reader.depth;
    if (reader.depth == 1)
        reader.objectCount = 0;
    if (reader.depth != 2)
        return;

    if (strcmp(name, "object") == 0) {
        const int32_t id = InfoNameEntry::ObjectValue(FirstAttributeValue(attributes));
        if (id > -1 && id < ObjectInfoTable::kObjectCount && reader.objectCount >= 0
            && reader.objectCount <= ObjectInfoTable::kObjectCount) {
            /* bug of the original kept: one entry too many lands in the field behind the list, the texts to skip */
            if (reader.objectCount < ObjectInfoTable::kObjectCount)
                reader.objectIds[reader.objectCount] = id;
            else
                reader.textsToSkip = id;
            ++reader.objectCount;
        }
    } else if (strcmp(name, "ObjectXMLVersion") == 0) {
        reader.expectsVersion = true;
        reader.wantsText = true;
    }
}

void XMLCALL InfoXmlReader::OnPathStart(void *self, const XML_Char *name, const XML_Char **attributes)
{
    InfoXmlReader &reader = *static_cast<InfoXmlReader *>(self);
    ++reader.depth;
    if (reader.depth != reader.targetDepth || strcmp(name, reader.elementName) != 0)
        return;
    if (reader.attributeValue[0] != 0 && strcmp(FirstAttributeValue(attributes), reader.attributeValue) != 0)
        return;

    if (!reader.isLastSegment)
        reader.isLastSegment = reader.TakeSegment();
    else if (!reader.hasText)
        reader.wantsText = true;
}

void XMLCALL InfoXmlReader::OnElementEnd(void *self, const XML_Char *name)
{
    --static_cast<InfoXmlReader *>(self)->depth;
}

/* only the first piece of text that expat reports after the start tag is taken */
void XMLCALL InfoXmlReader::OnCharacterData(void *self, const XML_Char *characters, int length)
{
    InfoXmlReader &reader = *static_cast<InfoXmlReader *>(self);
    if (!reader.wantsText)
        return;
    reader.wantsText = false;

    if (reader.expectsVersion) {
        char number[0x64];
        CopyText(number, characters, length);
        reader.expectsVersion = false;
        reader.version = atoi(number);
    } else if (reader.textsToSkip != 0) {
        --reader.textsToSkip;
    } else {
        CopyText(reader.text, characters, length);
        reader.hasText = true;
    }
}

} // namespace xml
} // namespace editor
