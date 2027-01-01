/* InfoXmlReader.cpp - the file and the three reads; see InfoXmlReader.hpp. */
#include "xml/InfoXmlReader.hpp"

#include <stdio.h>
#include <string.h>

#include "xml/InfoQuery.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace xml {

namespace {

/* what the original passes to the file functions for its traces */
const char *const kSourceFile = "D:\\_SourceSafe\\Settlers4Project\\expat\\ParseXML.cpp";

constexpr int32_t kReadBinary = 6;

} // namespace

InfoXmlReader::InfoXmlReader(const char *fileName)
{
    try {
        file.OpenByName(fileName, kReadBinary, false, kSourceFile, 0x188);
        isOpen = true;
    } catch (...) {
    }
}

InfoXmlReader::~InfoXmlReader()
{
    if (isOpen)
        file.Close(FILEEX_H, 0x92);
}

XML_Parser InfoXmlReader::CreateParser(XML_StartElementHandler startElement)
{
    XML_Parser parser = XML_ParserCreate(nullptr);
    if (parser == nullptr)
        return nullptr;
    /* the handlers must have run when XML_Parse returns: ReadValues looks at their result after every line */
    XML_SetReparseDeferralEnabled(parser, XML_FALSE);
    XML_SetUserData(parser, this);
    XML_SetElementHandler(parser, startElement, &InfoXmlReader::OnElementEnd);
    XML_SetCharacterDataHandler(parser, &InfoXmlReader::OnCharacterData);
    return parser;
}

int32_t InfoXmlReader::Rewind()
{
    file.Seek(0, SEEK_SET, FILEEX_H, 0x81);
    return static_cast<int32_t>(file.GetSize());
}

bool InfoXmlReader::ReadLine(char (&line)[kLineCapacity + 1], int32_t &length, int32_t &remaining)
{
    if (remaining <= 0)
        return false;
    const int32_t wanted = remaining < kLineCapacity ? remaining : kLineCapacity;
    const int32_t got = file.Read(line, 1, wanted, FILEEX_H, 0x6E);
    if (got <= 0)
        return false;

    int32_t lineEnd = 0;
    while (lineEnd < got && line[lineEnd] != '\n')
        ++lineEnd;

    length = lineEnd;
    if (lineEnd < got) {
        /* a line of a bare LF makes the original write outside its buffer; here it is an empty line */
        if (lineEnd > 0)
            line[lineEnd - 1] = '\n';
        file.Seek(lineEnd - got + 1, SEEK_CUR, FILEEX_H, 0x81);
        remaining -= lineEnd + 1;
    } else {
        /* bug of the original kept: a line longer than the buffer ends the file */
        remaining = 0;
    }
    line[length] = 0;
    return true;
}

int32_t InfoXmlReader::ReadList(XML_StartElementHandler startElement)
{
    version = 0;
    if (!isOpen)
        return 0;
    XML_Parser parser = CreateParser(startElement);
    if (parser == nullptr)
        return 0;
    depth = 0;

    int32_t remaining = Rewind();
    char line[kLineCapacity + 1];
    int32_t length;
    bool failed = false;
    while (!failed && ReadLine(line, length, remaining))
        failed = XML_Parse(parser, line, length, XML_FALSE) == XML_STATUS_ERROR;

    XML_ParserFree(parser);
    return failed ? 0 : version;
}

int32_t InfoXmlReader::ReadBuildingList(BuildingIdList &list)
{
    memset(list.ids, BuildingIdList::kNoBuilding, sizeof(list.ids));
    buildingList = &list;
    return ReadList(&InfoXmlReader::OnBuildingListStart);
}

int32_t InfoXmlReader::ReadObjectList(int32_t (&ids)[ObjectInfoTable::kObjectCount])
{
    memset(ids, 0xFF, sizeof(ids));
    objectIds = ids;
    return ReadList(&InfoXmlReader::OnObjectListStart);
}

bool InfoXmlReader::TakeSegment()
{
    if (!isOpen)
        return true;

    int32_t length = 0;
    int32_t valueOffset = 0;
    for (; path[length] != 0 && path[length] != '/'; ++length) {
        if (path[length] == '=')
            valueOffset = length + 1;
    }

    memcpy(elementName, path, static_cast<size_t>(length));
    elementName[length] = 0;
    if (valueOffset != 0) {
        util::CopyText(attributeValue, elementName + valueOffset);
        elementName[valueOffset - 1] = 0;
    } else {
        attributeValue[0] = 0;
    }
    ++targetDepth;

    if (path[length] != '/')
        return true;
    path += length + 1;
    return false;
}

/* part of 0x433B10: sets the search to the next path, keeping the levels it shares with the previous one */
void InfoXmlReader::StartPath(const char *previous, const char *next)
{
    if (strcmp(previous, next) == 0) {
        /* the same path again: search its last element from the start of the path, one level above it */
        const int32_t levels = targetDepth - 1;
        path = next;
        targetDepth = 0;
        for (int32_t level = 0; level < levels; ++level)
            isLastSegment = TakeSegment();
        return;
    }

    const size_t nextLength = strlen(next);
    const size_t previousLength = strlen(previous);
    const int32_t limit = static_cast<int32_t>(nextLength < previousLength ? nextLength : previousLength);
    int32_t common = 0;
    int32_t separators = 0;
    for (; common < limit; ++common) {
        /* counted before the comparison, as in the original */
        if (next[common] == '/')
            ++separators;
        if (next[common] != previous[common])
            break;
    }
    while (common > 0 && next[common] != '/')
        --common;

    targetDepth = separators;
    path = next + common + 1;
}

bool InfoXmlReader::ReadValues(InfoQuery *queries, int32_t count)
{
    for (int32_t index = 0; index < count; ++index)
        queries[index].value[0] = 0;
    if (!isOpen)
        return false;
    XML_Parser parser = CreateParser(&InfoXmlReader::OnPathStart);
    if (parser == nullptr)
        return false;

    depth = 0;
    targetDepth = 0;
    path = queries[0].path;

    int32_t remaining = Rewind();
    char line[kLineCapacity + 1];
    int32_t length;
    bool failed = false;
    for (int32_t index = 0; index < count && !failed; ++index) {
        expectsVersion = false;
        hasText = false;
        wantsText = false;
        isLastSegment = TakeSegment();

        /* when the file ends first, the value stays empty and the search goes on with the next path */
        while (ReadLine(line, length, remaining)) {
            if (XML_Parse(parser, line, length, XML_FALSE) == XML_STATUS_ERROR) {
                failed = true;
                break;
            }
            if (!hasText)
                continue;
            util::CopyText(queries[index].value, text);
            text[0] = 0;
            if (index < count - 1)
                StartPath(queries[index].path, queries[index + 1].path);
            break;
        }
    }

    XML_ParserFree(parser);
    return !failed;
}

} // namespace xml
} // namespace editor
