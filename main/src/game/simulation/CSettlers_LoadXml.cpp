/* game/simulation/CSettlers_LoadXml.cpp - CSettlers::LoadXml, the original 0x00456610 (thiscall, no arguments; ret 0; the result in
   eax is not read). Loads GameData\settlerValues.xml into the settler type table (0x72E148, 44-byte entries, index = type + 70 * race)
   and then the default race entries and the global tables.

   1. Returns at once when the byte at +0x1A (settlerValuesLoadGuard) is 1. Reads the file through 0x58A8C0; a null buffer returns at once.
   2. Parses through io/xml/AdvXmlBridge.h. A parse error throws CBBFileException(3, the file name) after the trace line.
   3. Each child of the root is a type element: its "id" gives the type index (the name-value map of NameValueMapHolder, 0x48FE80).
   4. Each child of a type element is a record: k = the config value (virtual slot 8) of the record's "id"; its entry is
      SettlerTypeEntry::At(k + 70 * type), 32-bit as the original computes it.
   5. The fields of the record, by child name (see LoadRecordFields).
   6. After the parse: the document is freed, then the buffer; the race entries are filled (FillRaceEntries) and the globals set
      (SetTableGlobals). Both are skipped on the early returns, as in the original. */
#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/ReadWholeFile.hpp"
#include "io/xml/AdvXmlBridge.h"
#include "config/CConfigManager.hpp"
#include "game/names/CNameValueMap.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/simulation/CSettlers.hpp"

namespace game::simulation {

namespace {

/* the file name of the 0x62A0C0 literal, also the name of the CBBFileException */
constexpr const char kSettlerValuesFileName[] = "GameData\\settlerValues.xml";
/* the attribute that names an element (the literal 0x626C30 is "id") */
constexpr const char kIdAttributeName[] = "id";

/* the names of the record fields (the literals 0x62BE74 ... 0x62BE34, 0x628384 and the list names), as the XML writes them */
constexpr const char kRoleName[] = "role";
constexpr const char kSpeedName[] = "speed";
constexpr const char kHealthName[] = "health";
constexpr const char kArmorName[] = "armor";
constexpr const char kDamageName[] = "damage";
constexpr const char kDamage2Name[] = "damage2";
constexpr const char kDamage3Name[] = "damage3";
constexpr const char kOtherName[] = "other";
constexpr const char kToolName[] = "tool";
constexpr const char kMiscName[] = "misc";
constexpr const char kSearchName[] = "search";
constexpr const char kAnimListsName[] = "animLists";

/* byte offsets in the entry that have no name in SettlerTypeEntry yet (the named ones use offsetof there). The XML's damage is
   stored at +0x03, the byte the header names towerGoal: the header's name is from the tower's read, not from the XML. */
constexpr uint32_t kSpeedOffset = 0x01;
constexpr uint32_t kArmorOffset = 0x04;
constexpr uint32_t kDamageOffset = 0x03;
constexpr uint32_t kOtherOffset = 0x06;
constexpr uint32_t kDamage2Offset = 0x28;
constexpr uint32_t kDamage3Offset = 0x29;
/* dwords of the entry that the list appends read (the original's [record + 0x10] and [record + 0x20]) */
constexpr uint32_t kSearchListOffset = 0x10;
constexpr uint32_t kAnimListOffset = 0x20;

static_assert(offsetof(game::roles::SettlerTypeEntry, maxHealth) == 0x02, "health at +0x02");
static_assert(offsetof(game::roles::SettlerTypeEntry, sectorGoal) == 0x05, "tool at +0x05");
static_assert(offsetof(game::roles::SettlerTypeEntry, damageFactor) == 0x07, "misc at +0x07");

/* 0x0048FE80 is NameValueMapHolder::Instance(); the map is read from its +4 by the original */
/* 0x004F69B0 (cdecl, printf style: the format and one dword) */
using TraceFunction = void(CC_CDECL *)(const char *format, uint32_t value);
/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t AtoiOf(const char *text)
{
    using AtoiFunction = int32_t(CC_CDECL *)(const char *);
    return ((AtoiFunction)IAT_PTR(EXE_ADDRESS(0x005C176Cu)))(text);
}

/* the text of a child named by the name (0x4238B0 / 0x590170: the first child; the empty token when missing) */
const char *ChildText(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName)
{
    return AdvXml_Text(document, AdvXml_Child(element, childName, 0));
}

/* the name-value map lookup of a text (0x496220, ValueByName of the map of 0x48FE80) */
int32_t ValueByNameOf(game::names::CNameValueMap *map, const char *text)
{
    msvc6::MsvcString name;
    name.Init(text);
    const int32_t value = map->ValueByName(&name);
    name.Free();
    return value;
}

/* the config value of a text: virtual slot 8 of the config manager (0x5994E0), the same as the vehicle loader's */
int32_t ConfigValueOf(const char *text)
{
    config::CConfigManager *config = S4R_GetConfig();
    return ((int32_t(CC_THISCALL *)(void *, const char *))VFUNC(config, 8))(config, text);
}

/* the entry's byte at a byte offset (the original's mov byte ptr [entry + offset], al) */
void SetEntryByte(game::roles::SettlerTypeEntry &entry, uint32_t offset, uint8_t value)
{
    reinterpret_cast<uint8_t *>(&entry)[offset] = value;
}

/* the entry's dword at a byte offset, read as the original does (pushed as an argument) */
uint32_t EntryDword(const game::roles::SettlerTypeEntry &entry, uint32_t offset)
{
    uint32_t value = 0;
    for (uint32_t byteIndex = 0; byteIndex < 4; ++byteIndex)
        value |= static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(&entry)[offset + byteIndex]) << (8 * byteIndex);
    return value;
}

/* the fields of one record: its children by name (the record is the element, the entry its table entry). Each text goes to its
   byte: role through the name map, the numbers through atoi, tool through the config value. The order of the stores is the
   original's. The 0x4283-like list fields follow in the next step. */
void LoadRecordFields(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *record,
                      game::roles::SettlerTypeEntry &entry)
{
    SetEntryByte(entry, 0x00, static_cast<uint8_t>(ValueByNameOf(map, ChildText(document, record, kRoleName))));
    SetEntryByte(entry, kSpeedOffset, static_cast<uint8_t>(AtoiOf(ChildText(document, record, kSpeedName))));
    SetEntryByte(entry, offsetof(game::roles::SettlerTypeEntry, maxHealth),
                 static_cast<uint8_t>(AtoiOf(ChildText(document, record, kHealthName))));
    SetEntryByte(entry, kArmorOffset, static_cast<uint8_t>(AtoiOf(ChildText(document, record, kArmorName))));
    SetEntryByte(entry, kDamageOffset, static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamageName))));
    SetEntryByte(entry, kDamage2Offset, static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamage2Name))));
    SetEntryByte(entry, kDamage3Offset, static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamage3Name))));
    SetEntryByte(entry, kOtherOffset, static_cast<uint8_t>(ValueByNameOf(map, ChildText(document, record, kOtherName))));
    SetEntryByte(entry, offsetof(game::roles::SettlerTypeEntry, sectorGoal),
                 static_cast<uint8_t>(ConfigValueOf(ChildText(document, record, kToolName))));
    SetEntryByte(entry, offsetof(game::roles::SettlerTypeEntry, damageFactor),
                 static_cast<uint8_t>(AtoiOf(ChildText(document, record, kMiscName))));
}

/* 0x00438860 (cdecl, one argument: the value; ret 0; returns a 0x10-byte table entry). Not rebuilt: called by address. */
struct SettlerKindEntry {
    int32_t first;          /* +0x00 */
    int32_t second;         /* +0x04 */
    uint8_t flagA;          /* +0x08 */
    uint8_t padding09[3];   /* +0x09 */
    uint8_t flagB;          /* +0x0C */
};
static_assert(sizeof(SettlerKindEntry) == 0x10, "the kind entry is 16 bytes");
static_assert(offsetof(SettlerKindEntry, flagB) == 0x0C, "the second flag byte at +0x0C");
using KindEntryLookupFunction = SettlerKindEntry *(CC_CDECL *)(uint32_t value);

/* the item that 0x004583F0 takes (the original's 8-byte local at [ebp-0x4C]): the first dword of the kind entry, the value, the two
   flags of the kind entry and a zero byte */
struct SettlerListItem {
    int32_t first;          /* from SettlerKindEntry::first */
    uint8_t value;          /* the name-value of the item's text */
    uint8_t flagA;          /* from SettlerKindEntry::flagA */
    uint8_t flagB;          /* from SettlerKindEntry::flagB */
    uint8_t zero;
};
static_assert(sizeof(SettlerListItem) == 8, "the list item is 8 bytes");
/* 0x004583F0 and 0x0041E3F0 (thiscall, ret 0xC): vector::insert(position, count, value) on the vectors of an entry at +8
   (8-byte items) and +0x18 (dword values); the original passes the vector's end (its dword +8) as the position. Not rebuilt. */
using VectorInsertFunction = void(CC_THISCALL *)(void *vector, uint32_t position, uint32_t count, const void *value);
constexpr uint32_t kSearchVectorOffset = 0x08;
constexpr uint32_t kAnimVectorOffset = 0x18;

/* the "search" children of a record: each element's text names a kind; its kind entry and the name value go into the list at the
   entry's dword +0x10 (the original's [record + 0x10]) */
void LoadSearchList(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *record,
                    game::roles::SettlerTypeEntry &entry)
{
    const AdvXmlElement *search = AdvXml_Child(record, kSearchName, 0);
    for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(search, index); ++index) {
        const uint32_t value = static_cast<uint32_t>(ValueByNameOf(map, AdvXml_Text(document, child)));
        const SettlerKindEntry *kind = reinterpret_cast<KindEntryLookupFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x00438860u)))(value);
        SettlerListItem item{kind->first, static_cast<uint8_t>(value), kind->flagA, kind->flagB, 0};
        reinterpret_cast<VectorInsertFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x004583F0u)))(
            reinterpret_cast<uint8_t *>(&entry) + kSearchVectorOffset, EntryDword(entry, kSearchListOffset), 1u, &item);
    }
}

/* the "animLists" children of a record: each element's text gives a config value that goes into the list at the entry's dword
   +0x20 (the original's [record + 0x20]) */
void LoadAnimList(AdvXmlDocument *document, const AdvXmlElement *record, game::roles::SettlerTypeEntry &entry)
{
    const AdvXmlElement *animLists = AdvXml_Child(record, kAnimListsName, 0);
    for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(animLists, index); ++index) {
        int32_t value = ConfigValueOf(AdvXml_Text(document, child));
        reinterpret_cast<VectorInsertFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x0041E3F0u)))(
            reinterpret_cast<uint8_t *>(&entry) + kAnimVectorOffset, EntryDword(entry, kAnimListOffset), 1u, &value);
    }
}

/* one record (a child of a type element): its entry is the table entry k + 70 * type, k the config value of its "id" */
void LoadRecord(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *record, uint32_t type)
{
    const int32_t configValue = ConfigValueOf(AdvXml_Attribute(document, record, kIdAttributeName));
    /* 32-bit, as the original computes it (lea chains of 70 * type + k, then 44-byte entries) */
    const uint32_t entryIndex = static_cast<uint32_t>(configValue) + 70u * type;
    game::roles::SettlerTypeEntry &entry = game::roles::SettlerTypeEntry::At(entryIndex);

    LoadRecordFields(document, map, record, entry);
    LoadSearchList(document, map, record, entry);
    LoadAnimList(document, record, entry);
}

/* one type element (a child of the root): its id is the type index; each child is a record of that type */
void LoadTypeElement(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *typeElement)
{
    const uint32_t type = static_cast<uint32_t>(ValueByNameOf(map, AdvXml_Attribute(document, typeElement, kIdAttributeName)));
    for (int index = 0; const AdvXmlElement *record = AdvXml_ChildAt(typeElement, index); ++index)
        LoadRecord(document, map, record, type);
}

/* 0x0004580D0 (thiscall, one argument; ret 4) and 0x00458270 (thiscall, one argument; ret 4): the two list copies of an entry's
   parts (the original's [entry + 8] and [entry + 0x18] objects). Not rebuilt: called by address. */
using EntryPartCopyFunction = void(CC_THISCALL *)(void *self, const void *source);

/* the byte of a global at a fixed address (the original's mov al, [address]) */
uint8_t &ByteGlobal(uintptr_t address)
{
    return *reinterpret_cast<uint8_t *>(address);
}

/* the dword of a global at a fixed address */
int32_t &DwordGlobal(uintptr_t address)
{
    return *reinterpret_cast<int32_t *>(address);
}

/* step 4: the default race entries. For each type 1..66 and race 0..4 (the original's loop: outer ebx, inner ecx) the entry
   type + 70 * race takes the type's first entry when its role byte is still 0: bytes 0..7 are copied, the parts at +8 and +0x18 are
   copied by 0x4580D0 and 0x458270, and the bytes +0x28 and +0x29 are copied last. */
void FillRaceEntries()
{
    for (uint32_t typeIndex = 1; typeIndex < 0x43; ++typeIndex) {
        for (uint32_t race = 0; race < 5; ++race) {
            game::roles::SettlerTypeEntry &source = game::roles::SettlerTypeEntry::At(typeIndex);
            game::roles::SettlerTypeEntry &target = game::roles::SettlerTypeEntry::At(typeIndex + 70u * race);
            if (target.roleType != 0)
                continue;

            for (uint32_t byteIndex = 0; byteIndex < 8; ++byteIndex)
                reinterpret_cast<uint8_t *>(&target)[byteIndex] = reinterpret_cast<const uint8_t *>(&source)[byteIndex];
            reinterpret_cast<EntryPartCopyFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x004580D0u)))(&reinterpret_cast<uint8_t *>(&target)[8],
                                                                                    &reinterpret_cast<uint8_t *>(&source)[8]);
            reinterpret_cast<EntryPartCopyFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x00458270u)))(&reinterpret_cast<uint8_t *>(&target)[0x18],
                                                                                    &reinterpret_cast<uint8_t *>(&source)[0x18]);
            reinterpret_cast<uint8_t *>(&target)[kDamage2Offset] = reinterpret_cast<uint8_t *>(&source)[kDamage2Offset];
            reinterpret_cast<uint8_t *>(&target)[kDamage3Offset] = reinterpret_cast<uint8_t *>(&source)[kDamage3Offset];
        }
    }
}

/* step 5: the globals after the table. Each scaled value is (value << 16) / 100 (the original's 0x51EB851F multiply and shift),
   from a byte that is zero when the table did not set it. The first of the 0x731D7C dwords is (value << 8) / 100 of the byte at
   0x72E8DF (10 when it is 0); the other four are the first when their byte is positive, else 0. The three bytes that default to
   3, 5 and 7 (0x72E753, 0x72E77F, 0x72E7AB) are set only when zero; 0x7303DB, 0x730407 and 0x730433 default to 0x37, 0x41 and 0x4B
   and are copied to the dwords 0x62A0B4, 0x62A0B8 and 0x62A0BC. */
void SetTableGlobals()
{
    const uintptr_t kPercentBase = EXE_ADDRESS(0x0072E8DFu);
    constexpr uintptr_t kPercentStride = 3080u; /* 8 * 385, per index j */
    const uintptr_t kPercentTable = EXE_ADDRESS(0x00731D7Cu);

    const uint8_t firstPercentByte = ByteGlobal(kPercentBase);
    const int32_t firstBase = firstPercentByte > 0 ? firstPercentByte : 10;
    DwordGlobal(kPercentTable) = (firstBase << 8) / 100;
    for (uintptr_t index = 1; index < 5; ++index) {
        const uint8_t indexByte = ByteGlobal(kPercentBase + kPercentStride * index);
        DwordGlobal(kPercentTable + 4 * index) = indexByte > 0 ? DwordGlobal(kPercentTable) : (static_cast<int32_t>(indexByte) << 8) / 100;
    }

    if (ByteGlobal(EXE_ADDRESS(0x0072E753u)) == 0)
        ByteGlobal(EXE_ADDRESS(0x0072E753u)) = 3;
    if (ByteGlobal(EXE_ADDRESS(0x0072E77Fu)) == 0)
        ByteGlobal(EXE_ADDRESS(0x0072E77Fu)) = 5;
    if (ByteGlobal(EXE_ADDRESS(0x0072E7ABu)) == 0)
        ByteGlobal(EXE_ADDRESS(0x0072E7ABu)) = 7;

    /* (value << 16) / 100 of unsigned bytes that are not zero; a zero byte leaves its dword alone */
    const auto storeScaled = [](uintptr_t byteAddress, uintptr_t dwordAddress) {
        const uint8_t value = ByteGlobal(byteAddress);
        if (value != 0)
            DwordGlobal(dwordAddress) = static_cast<int32_t>((static_cast<uint32_t>(value) << 16) / 100u);
    };
    storeScaled(EXE_ADDRESS(0x0073006Bu), EXE_ADDRESS(0x00731D70u));
    storeScaled(EXE_ADDRESS(0x00730097u), EXE_ADDRESS(0x00731D74u));
    storeScaled(EXE_ADDRESS(0x007300C3u), EXE_ADDRESS(0x00731D78u));

    if (ByteGlobal(EXE_ADDRESS(0x007303DBu)) == 0)
        ByteGlobal(EXE_ADDRESS(0x007303DBu)) = 0x37;
    DwordGlobal(EXE_ADDRESS(0x0062A0B4u)) = ByteGlobal(EXE_ADDRESS(0x007303DBu));
    if (ByteGlobal(EXE_ADDRESS(0x00730407u)) == 0)
        ByteGlobal(EXE_ADDRESS(0x00730407u)) = 0x41;
    DwordGlobal(EXE_ADDRESS(0x0062A0B8u)) = ByteGlobal(EXE_ADDRESS(0x00730407u));
    if (ByteGlobal(EXE_ADDRESS(0x00730433u)) == 0)
        ByteGlobal(EXE_ADDRESS(0x00730433u)) = 0x4B;
    DwordGlobal(EXE_ADDRESS(0x0062A0BCu)) = ByteGlobal(EXE_ADDRESS(0x00730433u));

    storeScaled(EXE_ADDRESS(0x0072E937u), EXE_ADDRESS(0x0072E144u));
}

} /* namespace */

/* 0x00456610 (thiscall, no arguments; ret 0): see the header of this file. */
void CSettlers::LoadXml()
{
    if (settlerValuesLoadGuard == 1) {
        return;
    }

    uint32_t bufferSize = 0;
    uint8_t *buffer = S4R_ReadWholeFile(kSettlerValuesFileName, &bufferSize);
    if (buffer == nullptr) {
        return;
    }

    int32_t errorLine = 0;
    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(bufferSize), &errorLine);
    if (document == nullptr) {
        /* the original traces "XML - Parsing error at line %u" with the line of the parser's exception; the bridge reports only the
           library's error code, which is passed in its place (NOT FAITHFUL: see the report) */
        reinterpret_cast<TraceFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x004F69B0u)))("XML - Parsing error at line %u", static_cast<uint32_t>(errorLine));
        ThrowFileException(io::FileExceptionCause::ReadError, kSettlerValuesFileName);
        return;
    }
    {
        msvc6::UnwindGuard releaseDocument([document] { AdvXml_Free(document); });
        game::names::CNameValueMap *map = game::names::NameValueMapHolder::Instance()->map;
        const AdvXmlElement *root = AdvXml_Root(document);
        for (int index = 0; root != nullptr; ++index) {
            const AdvXmlElement *typeElement = AdvXml_ChildAt(root, index);
            if (typeElement == nullptr)
                break;
            LoadTypeElement(document, map, typeElement);
        }
    }
    ::operator delete(buffer);
    FillRaceEntries();
    SetTableGlobals();
}

} /* namespace game::simulation */

/* Hook entry point: the settler XML loader 0x456610 (thiscall, no arguments, ret 0). */
void CC_THISCALL S4R_CSettlers_LoadXml(game::simulation::CSettlers *self)
{
    self->LoadXml();
    S4R_NO_TAIL_JUMP();
}
