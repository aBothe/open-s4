/* game/simulation/CDecoObjects_LoadObjectInfo.cpp - CDecoObjects::LoadObjectInfo, the original 0x004100E0 (thiscall on the deco
   object manager at 0x682A38, no arguments; ret 0). Called by EnsureObjectInfoLoaded (0x40EAC0) by address.

   1. GameData\ObjectInfo.xml is read by 0x58A8C0 (cdecl: the name, the out size; returns the buffer). A null buffer returns at once.
   2. The buffer is parsed by AdvXMLParser 1.1.4 through io/xml/AdvXmlBridge.h (the original used its linked copy of the parser).
      A parse error throws CBBFileException(3, the file name); the buffer is not freed on that path (as in the original).
   3. Each child element of the root is one entry:
      a. "ObjectXMLVersion": its text, as atoi, is stored at +0x18 (ObjectXmlVersion) and the entry ends.
      b. any other element: its "id" attribute is looked up in the config manager by its virtual slot 8 (GetConfig, 0x5994E0). The
         value (the object kind) must be 1..0x122, otherwise the entry is skipped.
   4. For a kind, the children "blocking", "building" and "pingPong" give three integers (atoi of their text, "" when missing). The
      child "repellent" is looked up and its text converted, but the original discards that value: nothing is stored from it.
   5. The 8-byte record of the kind at +0x962C (CDecoObjects::KindRecord) is written:
        blocking <= 0 and the kind is one of 0xD1, 0xD2, 0xA2, 0xFF, 0xD3:
          flag = 1, unknown1 = {0, 1}, endA = 1, endB = (kind 0xD8 ? 1 : building) + 1
        otherwise:
          flag = 0, unknown1 = {blocking, 0}, endA = blocking, endB = blocking + (kind 0xD8 ? 1 : building)
      Both: unknown5 = {0, 0}, objectFlag = (pingPong != 0). The byte arithmetic is 8-bit, as the original's.
   6. The document is freed (through UnwindGuard), then the buffer (operator delete). */
#include <stdint.h>

#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/xml/AdvXmlBridge.h"
#include "config/CConfigManager.hpp"
#include "game/simulation/CDecoObjects.hpp"

namespace game::simulation {

namespace {

/* 0x0058A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). Not rebuilt: called by address. */
using ReadFileTextFn = uint8_t *(CC_CDECL *)(const char *name, uint32_t *size);

/* the file name of the 0x626B6C literal, also the name of the CBBFileException */
constexpr const char kObjectInfoFileName[] = "GameData\\ObjectInfo.xml";
/* the attribute that names an entry (the literal 0x626C30 is "id") */
constexpr const char kIdAttributeName[] = "id";
/* the element that holds the XML version (the literal 0x626C34) */
constexpr const char kObjectXmlVersionName[] = "ObjectXMLVersion";
/* the child names of an entry (literals 0x626C18, 0x626C24, 0x626C0C and 0x626C00) */
constexpr const char kBlockingName[] = "blocking";
constexpr const char kBuildingName[] = "building";
constexpr const char kRepellentName[] = "repellent";
constexpr const char kPingPongName[] = "pingPong";
/* the kinds the original accepts: 0 < kind < 0x123 (signed compares) */
constexpr int32_t kKindLimit = 0x123;

/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t Atoi(const char *text)
{
    using AtoiFn = int32_t(CC_CDECL *)(const char *);
    return ((AtoiFn)IAT_PTR(0x005C176Cu))(text);
}

/* true when the element's name is exactly the text (the original's operator== of its std::string name) */
bool NameIs(AdvXmlDocument *document, const AdvXmlElement *element, const char *expected)
{
    const char *name = AdvXml_Name(document, element);
    for (int index = 0;; ++index) {
        if (name[index] != expected[index])
            return false;
        if (expected[index] == '\0')
            return true;
    }
}

/* the text of the first child with the name; "" when there is none (the original's empty token, whose text is "") */
const char *ChildText(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName)
{
    return AdvXml_Text(document, AdvXml_Child(element, childName, 0));
}

/* one entry of the root with a kind: the record of the kind at +0x962C is written from the entry's three values */
void LoadKindRecord(AdvXmlDocument *document, CDecoObjects *self, const AdvXmlElement *element, int32_t kind)
{
    const int32_t blocking = Atoi(ChildText(document, element, kBlockingName));
    const int32_t building = Atoi(ChildText(document, element, kBuildingName));
    /* the "repellent" child: the original looks it up, converts its text and discards the number; nothing is stored */
    (void)ChildText(document, element, kRepellentName);
    const int32_t pingPong = Atoi(ChildText(document, element, kPingPongName));

    const bool kindInSet = kind == 0xD1 || kind == 0xD2 || kind == 0xA2 || kind == 0xFF || kind == 0xD3;
    /* the original's al: 1 for kind 0xD8, else the building value (low byte) */
    const uint8_t buildingStep = kind == 0xD8 ? 1 : static_cast<uint8_t>(building);

    CDecoObjects::KindRecord &record = self->Record(kind);
    if (blocking <= 0 && kindInSet) {
        record.flag = 1;
        record.unknown1[0] = 0;
        record.unknown1[1] = 1;
        record.endA = 1;
        record.endB = static_cast<uint8_t>(buildingStep + 1);
    } else {
        const uint8_t blockingByte = static_cast<uint8_t>(blocking);
        record.flag = 0;
        record.unknown1[0] = blockingByte;
        record.unknown1[1] = 0;
        record.endA = blockingByte;
        record.endB = static_cast<uint8_t>(blockingByte + buildingStep);
    }
    record.unknown5[0] = 0;
    record.unknown5[1] = 0;
    record.objectFlag = pingPong != 0 ? 1 : 0;
}

/* one root entry: the XML version, or the record of its kind */
void LoadEntry(AdvXmlDocument *document, CDecoObjects *self, const AdvXmlElement *element)
{
    if (NameIs(document, element, kObjectXmlVersionName)) {
        self->objectXmlVersion = Atoi(AdvXml_Text(document, element));
        return;
    }

    const char *kindName = AdvXml_Attribute(document, element, kIdAttributeName);
    config::CConfigManager *config = S4R_GetConfig();
    const int32_t kind = ((int32_t(CC_THISCALL *)(void *, const char *))VFUNC(config, 8))(config, kindName);
    if (kind <= 0 || kind >= kKindLimit)
        return;

    LoadKindRecord(document, self, element, kind);
}

} /* namespace */

/* 0x004100E0 (thiscall on the deco object manager, no arguments; ret 0): see the header of this file. */
void CDecoObjects::LoadObjectInfo()
{
    uint32_t bufferSize = 0;
    uint8_t *buffer = reinterpret_cast<ReadFileTextFn>(static_cast<uintptr_t>(0x0058A8C0u))(kObjectInfoFileName, &bufferSize);
    if (buffer == nullptr) {
        return;
    }

    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(bufferSize), nullptr);
    if (document == nullptr) {
        ThrowFileException(io::FileExceptionCause::ReadError, kObjectInfoFileName);
        return;
    }
    {
        msvc6::UnwindGuard releaseDocument([document] { AdvXml_Free(document); });
        const AdvXmlElement *root = AdvXml_Root(document);
        for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(root, index); ++index)
            LoadEntry(document, this, child);
    }
    ::operator delete(buffer);
}

} /* namespace game::simulation */

/* Hook entry point: the XML loader 0x004100E0 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CDecoObjects_LoadObjectInfo(game::simulation::CDecoObjects *self)
{
    self->LoadObjectInfo();
    S4R_NO_TAIL_JUMP();
}
