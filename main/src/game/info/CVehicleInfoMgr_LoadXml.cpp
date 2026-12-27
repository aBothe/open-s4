/* game/info/CVehicleInfoMgr_LoadXml.cpp - CVehicleInfoMgr::LoadXml, the original 0x0046C810 (thiscall, no arguments; ret 0; the
   result in eax is not read: the init that calls it ignores it).

   Listing summary:
   1. The file GameData\VehicleInfo.xml is read by 0x58A8C0 (cdecl: the name, the out size; returns the buffer). A null buffer returns
      at once, before anything else is touched.
   2. The name map holder (0x48FE80) gives the name table; the reader (a TextLineReader) is constructed (0x58A870).
   3. Try (catch ParsingException of the XML parser): the reader's Init (0x58AFD0) parses the buffer and returns the document. The
      root is the document's +0x50 (0xA32AC8, the empty list, when that is null).
   4. Each child of the root (an element; the predicate is the slot-3 IsKind of the child) gives its type index: the value of
      its "id" attribute in the name table (0x496220).
   5. Each child of such an element gives a record: the value of its "id" attribute, looked up in the config manager by its
      virtual slot 8 (k). The record is VehicleTypeData::At(6 * type + k) (92-byte records; the index wraps in 32 bits as the
      original's arithmetic does).
   6. The eight fields of the record are read from the child's children by name (0x4238B0: the child, or the empty token 0xA32AC8).
      A field's text is converted with atoi and stored only when the text is not empty; Hitpoints is stored halved (signed).
   7. Normal end: the document is deleted (its scalar deleting destructor, flags 1), then the buffer (operator delete).
   8. A ParsingException is caught and replaced by CBBFileException(3, the file name), which is thrown. The buffer and the document
      are not freed on that path (as in the original).

   The two name temporaries (states 2 and 3 of the original's unwind map) are released by msvc6::UnwindGuard, on normal exit and when a
   throw leaves them. The field texts have no unwind state: each is released by Free() right after its use.
   Not reproduced: the reader's destructor 0x58A8B0 (it only stores the vtable into the dead local). */
#include <stdint.h>

#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/TextLineReader.hpp"
#include "io/xml/XmlDocument.hpp"
#include "io/xml/XmlElement.hpp"
#include "config/CConfigManager.hpp"
#include "game/PointerCursorScan.hpp"
#include "game/TypeTokenCheck.hpp"
#include "game/names/CNameValueMap.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/objects/VehicleTypeData.hpp"
#include "game/info/CVehicleInfoMgr.hpp"

using msvc6::CatchTypeFrame; /* CATCH_TYPE_TRY names it unqualified */

namespace game::info {

namespace {

/* 0x0058A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). Not rebuilt: called by address. */
using ReadFileTextFn = uint8_t *(CC_CDECL *)(const char *name, uint32_t *size);

/* the file name of the 0x62C454 literal, also the name of the CBBFileException */
constexpr const char kVehicleInfoFileName[] = "GameData\\VehicleInfo.xml";
/* the decorated name of the XML parser's exception, caught by the try (the catch of 0x46C810: its type descriptor 0x626BB0) */
constexpr const char kParsingExceptionType[] = ".?AVParsingException@AdvXMLParser@@";
/* the attribute that names an element (the literal 0x626C30 is "id") */
constexpr const char kIdAttributeName[] = "id";
/* the empty list of the original (0xA32AC8): taken as the root when the document has none */
constexpr uintptr_t kEmptyListAddress = 0x00A32AC8u;
/* the ids of the 8 record fields, as the XML names them (literals 0x62C4B0 ... 0x62C474) */
constexpr const char kBoardsName[] = "Boards";
constexpr const char kIronbarsName[] = "Ironbars";
constexpr const char kHitpointsName[] = "Hitpoints";
constexpr const char kArmorName[] = "Armor";
constexpr const char kDamageName[] = "Damage";
constexpr const char kReadyToFireDelayName[] = "ReadyToFireDelay";
constexpr const char kMaxAmmoName[] = "MaxAmmo";
constexpr const char kWalkStepsName[] = "WalkSteps";

/* the owned list layout (game::COwnedObjectList): the control block is at +0x18 (its dword at +8 is the end of the slots),
   the first slot at +0x1C, one past the last at +0x20 */
constexpr uintptr_t kListControlOffset = 0x18u;
constexpr uintptr_t kListBeginOffset = 0x1Cu;
constexpr uintptr_t kListEndOffset = 0x20u;

/* the slot cursor of PointerCursorScan (two dwords: the control block, the current slot) */
struct ChildCursor {
    uint32_t control;
    uint32_t current;
};
static_assert(sizeof(ChildCursor) == 8, "ChildCursor is the two dwords the scan helper uses");

/* the vtable slot 2 of an element or attribute: the text of the object, into result (thiscall, one argument, ret 4) */
void GatherText(uint32_t object, msvc6::MsvcString *text)
{
    using GatherFn = msvc6::MsvcString *(CC_THISCALL *)(void *, msvc6::MsvcString *);
    void *self = reinterpret_cast<void *>(static_cast<uintptr_t>(object));
    ((GatherFn)VFUNC(self, 2))(self, text);
}

/* 0x4238B0 (thiscall, two stack arguments: the name, 0; ret 8): the child of the element with that name, or the empty token 0xA32AC8 */
uint32_t ResolveChild(uint32_t element, const char *name)
{
    return S4R_ResolveTypeToken_4238B0(reinterpret_cast<void *>(static_cast<uintptr_t>(element)),
                                       static_cast<uint32_t>(reinterpret_cast<uintptr_t>(name)), 0u);
}

/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t Atoi(const char *text)
{
    using AtoiFn = int32_t(CC_CDECL *)(const char *);
    return ((AtoiFn)IAT_PTR(0x005C176Cu))(text);
}

/* one integer field of a record: the child's text is read; when it is not empty, atoi of it is stored at target (halved, signed,
   when asked). The text is released in every case. */
void LoadIntegerChild(uint32_t element, const char *childName, int32_t *target, bool halve)
{
    const uint32_t child = ResolveChild(element, childName);
    msvc6::MsvcString text;
    GatherText(child, &text);
    if (text.len > 0) {
        const int32_t value = Atoi(text.CStr());
        *target = halve ? value / 2 : value;
    }
    text.Free();
}

/* the element's attribute "id", as text (the attribute's own gather) */
void ReadIdAttribute(uint32_t element, msvc6::MsvcString *text)
{
    void *attribute = reinterpret_cast<io::xml::XmlElement *>(static_cast<uintptr_t>(element))->FindAttribute(kIdAttributeName);
    GatherText(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(attribute)), text);
}

/* the cursor's scan to the next slot that holds an element (0x410A70; the predicate is the child's IsKind, slot 3) */
void ScanToElement(ChildCursor &cursor)
{
    S4R_ScanUntilPredicate_410A70(reinterpret_cast<uint32_t *>(&cursor));
}

/* the cursor on the first slot of an owned list */
ChildCursor FirstChildSlot(uintptr_t list)
{
    ChildCursor cursor;
    cursor.control = static_cast<uint32_t>(list + kListControlOffset);
    cursor.current = GAME_VAR(uint32_t, list + kListBeginOffset);
    return cursor;
}

/* one child record: the element's record from its type index and its config value k (virtual slot 8 of the config manager) */
void LoadRecord(uint32_t element, uint32_t typeIndex)
{
    msvc6::MsvcString childName;
    ReadIdAttribute(element, &childName);
    /* the original's unwind state 3: the name is released at the end and when a throw leaves the record */
    msvc6::UnwindGuard releaseChildName([&childName] { childName.Free(); });

    config::CConfigManager *config = S4R_GetConfig();
    const int32_t configValue = ((int32_t(CC_THISCALL *)(void *, const char *))VFUNC(config, 8))(config, childName.CStr());

    /* 6 * type + k, 32-bit as the original computes it (a k of -1 reaches the record before the table, as the original does) */
    const uint32_t recordIndex = 6u * typeIndex + static_cast<uint32_t>(configValue);
    game::simulation::VehicleTypeData &record = game::simulation::VehicleTypeData::At(recordIndex);

    LoadIntegerChild(element, kBoardsName, reinterpret_cast<int32_t *>(&record.byte00), false);
    LoadIntegerChild(element, kIronbarsName, reinterpret_cast<int32_t *>(&record.byte04), false);
    LoadIntegerChild(element, kHitpointsName, reinterpret_cast<int32_t *>(&record.maxHealth30), true);
    LoadIntegerChild(element, kArmorName, &record.damageCap34, false);
    LoadIntegerChild(element, kDamageName, &record.scale38, false);
    LoadIntegerChild(element, kReadyToFireDelayName, reinterpret_cast<int32_t *>(&record.delay4C), false);
    LoadIntegerChild(element, kMaxAmmoName, reinterpret_cast<int32_t *>(&record.ammoCapacity54), false);
    LoadIntegerChild(element, kWalkStepsName, reinterpret_cast<int32_t *>(&record.byte2C), false);
}

/* the children of one element of the root: each one is a record with the type index of this element */
void LoadTypeElement(game::names::CNameValueMap *typeNames, uint32_t element)
{
    msvc6::MsvcString typeName;
    ReadIdAttribute(element, &typeName);
    /* the original's unwind state 2: the type name is released after the children and when a throw leaves the element */
    msvc6::UnwindGuard releaseTypeName([&typeName] { typeName.Free(); });
    const uint32_t typeIndex = static_cast<uint32_t>(typeNames->ValueByName(&typeName));

    const uintptr_t childrenList = static_cast<uintptr_t>(element);
    ChildCursor cursor = FirstChildSlot(childrenList);
    const uint32_t childrenEnd = GAME_VAR(uint32_t, childrenList + kListEndOffset);
    ScanToElement(cursor);
    while (cursor.current < childrenEnd) {
        LoadRecord(GAME_VAR(uint32_t, cursor.current), typeIndex);
        cursor.current += 4u;
        ScanToElement(cursor);
    }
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

    TextLineReader reader;
    /* the reader's constructor 0x58A870 (CUnnamedVptrA::Construct, the same leading layout): vtable, start, line, column */
    ((void *(CC_THISCALL *)(void *))0x0058A870u)(&reader);

    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, kParsingExceptionType)) {
        io::xml::XmlDocument *document = reinterpret_cast<io::xml::XmlDocument *>(
            static_cast<uintptr_t>(reader.Init(buffer, bufferSize)));

        const uintptr_t rootList = document->reserved50 != 0 ? static_cast<uintptr_t>(document->reserved50) : kEmptyListAddress;
        ChildCursor cursor = FirstChildSlot(rootList);
        const uint32_t rootEnd = GAME_VAR(uint32_t, rootList + kListEndOffset);
        ScanToElement(cursor);
        while (cursor.current < rootEnd) {
            LoadTypeElement(typeNames, GAME_VAR(uint32_t, cursor.current));
            cursor.current += 4u;
            ScanToElement(cursor);
        }

        /* the reader's destructor (0x58A8B0) is not called: it only stores the vtable into the local */
        ((void *(CC_THISCALL *)(void *, uint32_t))VFUNC(document, 0))(document, 1u);
        ::operator delete(buffer);
        CatchType_End(frame);
    } else {
        ThrowFileException(3, kVehicleInfoFileName);
    }
}

} /* namespace game::info */

/* Hook entry point: the XML loader 0x0046C810 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CVehicleInfoMgr_LoadXml(game::info::CVehicleInfoMgr *self)
{
    self->LoadXml();
    S4R_NO_TAIL_JUMP();
}
