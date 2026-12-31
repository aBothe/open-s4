/* InfoXmlReader.hpp - reads the editor's info XML files with expat. It takes the place of the parser object of
 * ParseXML.cpp (the source name is in S4Editor.exe at 0x4630EC) and of the expat 1.x linked into S4Editor.exe.
 * The class name is ours.
 *
 * The file is given to expat line by line. The values are not looked up in a tree: the paths are searched one after
 * the other in one walk through the file, so they must be asked in the order of the file, and a path that is not there
 * takes the rest of the walk with it. This is the behaviour of the original and is kept. */
#ifndef S4E_XML_INFO_XML_READER_HPP
#define S4E_XML_INFO_XML_READER_HPP

#include <stdint.h>

#include "expat.h"
#include "io/CFileEx.hpp"
#include "xml/BuildingIdList.hpp"
#include "xml/ObjectInfoTable.hpp"

namespace editor {
namespace xml {

struct InfoQuery;

class InfoXmlReader {
public:
    /* 0x4333C0: opens the file, from disk or the game's archive; a file that cannot be opened is not an error here */
    explicit InfoXmlReader(const char *fileName);
    /* 0x433640 */
    ~InfoXmlReader();

    bool IsOpen() const { return isOpen; }

    /* 0x4336B0: the buildings of every race. Returns BuildingXMLVersion, or 0 on a parse error. */
    int32_t ReadBuildingList(BuildingIdList &list);
    /* 0x4338E0: the object ids in the order of the file, -1 after the last. Returns ObjectXMLVersion, or 0. */
    int32_t ReadObjectList(int32_t (&ids)[ObjectInfoTable::kObjectCount]);
    /* 0x433B10: the text of every query's path, in one walk through the file. False on a parse error. */
    bool ReadValues(InfoQuery *queries, int32_t count);

private:
    static constexpr int32_t kLineCapacity = 0x200;

    XML_Parser CreateParser(XML_StartElementHandler startElement);
    /* returns the version, or 0 on a parse error */
    int32_t ReadList(XML_StartElementHandler startElement);
    /* puts the read position at the start; returns the size of the file */
    int32_t Rewind();
    /* reads up to the next line end, which becomes the line's last character in place of the one before it (the files
     * end their lines with CR LF). False when nothing is left. */
    bool ReadLine(char (&line)[kLineCapacity + 1], int32_t &length, int32_t &remaining);

    /* 0x433EE0: takes the next segment of the path as the element to look for, one level deeper; true for the last */
    bool TakeSegment();
    void StartPath(const char *previous, const char *next);

    static void XMLCALL OnBuildingListStart(void *self, const XML_Char *name, const XML_Char **attributes); /* 0x432E10 */
    static void XMLCALL OnObjectListStart(void *self, const XML_Char *name, const XML_Char **attributes);   /* 0x433130 */
    static void XMLCALL OnPathStart(void *self, const XML_Char *name, const XML_Char **attributes);         /* 0x432D30 */
    static void XMLCALL OnElementEnd(void *self, const XML_Char *name);                                     /* 0x433300 */
    static void XMLCALL OnCharacterData(void *self, const XML_Char *characters, int length);                      /* 0x433310 */

    io::CFileEx file;
    bool isOpen = false;

    int32_t depth = 0; /* open elements */

    /* the list passes */
    BuildingIdList *buildingList = nullptr;
    int32_t *objectIds = nullptr;
    int32_t race = 0;          /* 0x4A9B8C in the original */
    int32_t raceBuildings = 0; /* 0x4A9B90 */
    int32_t objectCount = 0;   /* 0x4A9B84 */
    int32_t version = 0;
    bool expectsVersion = false;

    /* the search for a path */
    const char *path = nullptr; /* the segments not yet taken */
    int32_t targetDepth = 0;
    bool isLastSegment = false;
    char elementName[0x200] = {};
    char attributeValue[0x200] = {}; /* empty: any */

    /* the text of an element */
    bool wantsText = false;
    bool hasText = false;
    int32_t textsToSkip = 0;
    char text[0x200] = {};
};

} // namespace xml
} // namespace editor

#endif
