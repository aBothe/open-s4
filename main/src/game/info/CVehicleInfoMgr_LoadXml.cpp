/* game/info/CVehicleInfoMgr_LoadXml.cpp - CVehicleInfoMgr::LoadXml, the original 0x0046C810 (thiscall, no arguments; ret 0; the
   result in eax is not read: the init that calls it ignores it).

   1. GameData\VehicleInfo.xml is read by 0x58A8C0 (cdecl: the name, the out size; returns the buffer). A null buffer returns at
      once.
   2. The buffer is parsed by AdvXMLParser 1.1.4 through io/xml/AdvXmlBridge.h (the original used its linked copy of the parser).
      A parse error throws CBBFileException(3, the file name); the buffer is not freed on that path (as in the original).
   3. Each child element of the root gives its type index: the value of its "id" attribute in the name table (0x496220).
   4. Each child of such an element gives a record: the value of its "id" attribute, looked up in the config manager by its
      virtual slot 8 (k). The record is VehicleTypeData::At(6 * type + k) (92-byte records; the index wraps in 32 bits as the
      original's arithmetic does).
   5. The eight fields of the record are read from the child's children by name. A field's text is converted with atoi and stored
      only when the text is not empty; Hitpoints is stored halved (signed).
   6. The document is freed, then the buffer (operator delete). */
#include <stdint.h>

#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/xml/AdvXmlBridge.h"
#include "config/CConfigManager.hpp"
#include "game/names/CNameValueMap.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/objects/VehicleTypeData.hpp"
#include "game/info/CVehicleInfoMgr.hpp"

namespace game::info {

namespace {

/* 0x0058A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). Not rebuilt: called by address. */
using ReadFileTextFn = uint8_t *(CC_CDECL *)(const char *name, uint32_t *size);

/* the file name of the 0x62C454 literal, also the name of the CBBFileException */
constexpr const char kVehicleInfoFileName[] = "GameData\\VehicleInfo.xml";
/* the attribute that names an element (the literal 0x626C30 is "id") */
constexpr const char kIdAttributeName[] = "id";
/* the ids of the 8 record fields, as the XML names them (literals 0x62C4B0 ... 0x62C474) */
constexpr const char kBoardsName[] = "Boards";
constexpr const char kIronbarsName[] = "Ironbars";
constexpr const char kHitpointsName[] = "Hitpoints";
constexpr const char kArmorName[] = "Armor";
constexpr const char kDamageName[] = "Damage";
constexpr const char kReadyToFireDelayName[] = "ReadyToFireDelay";
constexpr const char kMaxAmmoName[] = "MaxAmmo";
constexpr const char kWalkStepsName[] = "WalkSteps";

/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t Atoi(const char *text)
{
    using AtoiFn = int32_t(CC_CDECL *)(const char *);
    return ((AtoiFn)IAT_PTR(0x005C176Cu))(text);
}

/* one integer field of a record: when the child's text is not empty, atoi of it is stored at target (halved, signed, when
   asked). A missing child has an empty text. */
void LoadIntegerChild(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int32_t *target,
                      bool halve)
{
    const char *text = AdvXml_Text(document, AdvXml_Child(element, childName, 0));
    if (text[0] != '\0') {
        const int32_t value = Atoi(text);
        *target = halve ? value / 2 : value;
    }
}

/* one child record: the element's record from its type index and its config value k (virtual slot 8 of the config manager) */
void LoadRecord(AdvXmlDocument *document, const AdvXmlElement *element, uint32_t typeIndex)
{
    const char *childName = AdvXml_Attribute(document, element, kIdAttributeName);
    config::CConfigManager *config = S4R_GetConfig();
    const int32_t configValue = ((int32_t(CC_THISCALL *)(void *, const char *))VFUNC(config, 8))(config, childName);

    /* 6 * type + k, 32-bit as the original computes it (a k of -1 reaches the record before the table, as the original does) */
    const uint32_t recordIndex = 6u * typeIndex + static_cast<uint32_t>(configValue);
    game::simulation::VehicleTypeData &record = game::simulation::VehicleTypeData::At(recordIndex);

    LoadIntegerChild(document, element, kBoardsName, reinterpret_cast<int32_t *>(&record.boards), false);
    LoadIntegerChild(document, element, kIronbarsName, reinterpret_cast<int32_t *>(&record.ironbars), false);
    LoadIntegerChild(document, element, kHitpointsName, reinterpret_cast<int32_t *>(&record.hitpoints), true);
    LoadIntegerChild(document, element, kArmorName, &record.damageCap34, false);
    LoadIntegerChild(document, element, kDamageName, &record.scale38, false);
    LoadIntegerChild(document, element, kReadyToFireDelayName, reinterpret_cast<int32_t *>(&record.delay4C), false);
    LoadIntegerChild(document, element, kMaxAmmoName, reinterpret_cast<int32_t *>(&record.ammoCapacity54), false);
    LoadIntegerChild(document, element, kWalkStepsName, reinterpret_cast<int32_t *>(&record.walkSteps), false);
}

/* the children of one element of the root: each one is a record with the type index of this element */
void LoadTypeElement(AdvXmlDocument *document, game::names::CNameValueMap *typeNames, const AdvXmlElement *element)
{
    msvc6::MsvcString typeName;
    typeName.Init(AdvXml_Attribute(document, element, kIdAttributeName));
    msvc6::UnwindGuard releaseTypeName([&typeName] { typeName.Free(); });
    const uint32_t typeIndex = static_cast<uint32_t>(typeNames->ValueByName(&typeName));

    for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(element, index); ++index)
        LoadRecord(document, child, typeIndex);
}

} /* namespace */

/* 0x0046C810 (thiscall, no arguments; ret 0): see the header of this file. */
void CVehicleInfoMgr::LoadXml()
{
    uint32_t bufferSize = 0;
    uint8_t *buffer = reinterpret_cast<ReadFileTextFn>(static_cast<uintptr_t>(0x0058A8C0u))(kVehicleInfoFileName, &bufferSize);
    if (buffer == nullptr) {
        return;
    }

    game::names::CNameValueMap *typeNames = game::names::NameValueMapHolder::Instance()->map;

    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(bufferSize), nullptr);
    if (document == nullptr) {
        ThrowFileException(io::FileExceptionCause::ReadError, kVehicleInfoFileName);
        return;
    }
    {
        msvc6::UnwindGuard releaseDocument([document] { AdvXml_Free(document); });
        const AdvXmlElement *root = AdvXml_Root(document);
        for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(root, index); ++index)
            LoadTypeElement(document, typeNames, child);
    }
    ::operator delete(buffer);
}

} /* namespace game::info */

/* Hook entry point: the XML loader 0x0046C810 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CVehicleInfoMgr_LoadXml(game::info::CVehicleInfoMgr *self)
{
    self->LoadXml();
    S4R_NO_TAIL_JUMP();
}
