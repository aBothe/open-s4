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

#include "game/map/Landscape.hpp"
#include "msvc6_vector.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "util/Traces.hpp"
#include "io/FileCommon.hpp"
#include "io/ReadWholeFile.hpp"
#include "io/xml/AdvXmlBridge.h"
#include "config/CConfigManager.hpp"
#include "game/names/CNameValueMap.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/SettlerTables.hpp"
#include "crt/Msvcrt.hpp"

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

/* 0x0048FE80 is NameValueMapHolder::Instance(); the map is read from its +4 by the original */
/* 0x004F69B0 (cdecl, printf style: the format and one dword) */
using TraceFunction = void(CC_CDECL *)(const char *format, uint32_t value);
/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t AtoiOf(const char *text)
{
    return crt::Atoi(text);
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
    return config->LookupValue(text);
}

/* the fields of one record: its children by name (the record is the element, the entry its table entry). Each text goes to its
   byte: role through the name map, the numbers through atoi, tool through the config value. The order of the stores is the
   original's. The 0x4283-like list fields follow in the next step. */
void LoadRecordFields(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *record,
                      game::roles::SettlerTypeEntry &entry)
{
    entry.roleType = static_cast<uint8_t>(ValueByNameOf(map, ChildText(document, record, kRoleName)));
    entry.speed = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kSpeedName)));
    entry.maxHealth = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kHealthName)));
    entry.goalReduction = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kArmorName)));
    entry.towerGoal = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamageName)));
    entry.damage2 = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamage2Name)));
    entry.damage3 = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kDamage3Name)));
    entry.pileSlotArg = static_cast<uint8_t>(ValueByNameOf(map, ChildText(document, record, kOtherName)));
    entry.sectorGoal = static_cast<uint8_t>(ConfigValueOf(ChildText(document, record, kToolName)));
    entry.damageFactor = static_cast<uint8_t>(AtoiOf(ChildText(document, record, kMiscName)));
}

/* the item that 0x004583F0 takes (the original's 8-byte local at [ebp-0x4C]): the function of the search kind, the value, the two
   cell offsets of the search kind and a zero byte */
struct SettlerListItem {
    const void *find;       /* from CellSearchKind::find */
    uint8_t value;          /* the name-value of the item's text */
    uint8_t cellOffsetX;
    uint8_t cellOffsetY;
    uint8_t zero;
};
static_assert(sizeof(SettlerListItem) == 8, "the list item is 8 bytes");
/* the vectors of an entry: the search items at +8 (its begin is SettlerTypeEntry::recordAddress) and the animation list ids at
   +0x18; the original's insert position is the vector's end of the elements */
using ItemVector = msvc6::Vector<SettlerListItem>;
using IdVector = msvc6::Vector<uint16_t>;
static_assert(sizeof(ItemVector) == 0x10 && sizeof(IdVector) == 0x10, "the vectors of an entry");

ItemVector &SearchItems(game::roles::SettlerTypeEntry &entry)
{
    return reinterpret_cast<ItemVector &>(entry.pad08);
}

IdVector &AnimationIds(game::roles::SettlerTypeEntry &entry)
{
    return reinterpret_cast<IdVector &>(entry.pad10[8]);
}

/* the "search" children of a record: each element's text names a kind; its kind entry and the name value go into the list at the
   entry's dword +0x10 (the original's [record + 0x10]) */
void LoadSearchList(AdvXmlDocument *document, game::names::CNameValueMap *map, const AdvXmlElement *record,
                    game::roles::SettlerTypeEntry &entry)
{
    const AdvXmlElement *search = AdvXml_Child(record, kSearchName, 0);
    for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(search, index); ++index) {
        const uint32_t value = static_cast<uint32_t>(ValueByNameOf(map, AdvXml_Text(document, child)));
        const game::map::CellSearchKind &kind = game::map::Landscape::SearchKindOrNone(static_cast<int32_t>(value));
        SettlerListItem item{kind.find, static_cast<uint8_t>(value), static_cast<uint8_t>(kind.cellOffsetX),
                             static_cast<uint8_t>(kind.cellOffsetY), 0};
        ItemVector &items = SearchItems(entry);
        items.InsertN(items.last, 1u, &item);
    }
}

/* the "animLists" children of a record: each element's text gives a config value that goes into the list at the entry's dword
   +0x20 (the original's [record + 0x20]) */
void LoadAnimList(AdvXmlDocument *document, const AdvXmlElement *record, game::roles::SettlerTypeEntry &entry)
{
    const AdvXmlElement *animLists = AdvXml_Child(record, kAnimListsName, 0);
    for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(animLists, index); ++index) {
        const uint16_t value = static_cast<uint16_t>(ConfigValueOf(AdvXml_Text(document, child)));
        IdVector &ids = AnimationIds(entry);
        ids.InsertN(ids.last, 1u, &value);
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

/* 0x62A0B4, 0x62A0B8, 0x62A0BC: written here, no reader in the exe */
int32_t rolePercent[3] = {55, 65, 75};

/* step 4: the default race entries. For each type 1..66 and race 0..4 (the original's loop: outer ebx, inner ecx) the entry
   type + 70 * race takes the type's first entry when its role byte is still 0: bytes 0..7 are copied, the parts at +8 and +0x18 are
   assigned (0x4580D0 and 0x458270), and the bytes +0x28 and +0x29 are copied last. */
void FillRaceEntries()
{
    for (uint32_t typeIndex = 1; typeIndex < 0x43; ++typeIndex) {
        for (uint32_t race = 0; race < 5; ++race) {
            game::roles::SettlerTypeEntry &source = game::roles::SettlerTypeEntry::At(typeIndex);
            game::roles::SettlerTypeEntry &target = game::roles::SettlerTypeEntry::At(typeIndex + 70u * race);
            if (target.roleType != 0)
                continue;

            target.roleType = source.roleType;
            target.speed = source.speed;
            target.maxHealth = source.maxHealth;
            target.towerGoal = source.towerGoal;
            target.goalReduction = source.goalReduction;
            target.sectorGoal = source.sectorGoal;
            target.pileSlotArg = source.pileSlotArg;
            target.damageFactor = source.damageFactor;
            SearchItems(target).Assign(SearchItems(source));
            AnimationIds(target).Assign(AnimationIds(source));
            target.damage2 = source.damage2;
            target.damage3 = source.damage3;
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
    game::roles::SettlerTables &tables = game::roles::SettlerTables::Instance();
    constexpr unsigned kEntriesPerRace = game::roles::SettlerTables::kTypeCount;
    const auto percentByte = [&tables](unsigned index) -> uint8_t & { return tables.entries[index].damageFactor; };

    const int32_t firstBase = percentByte(44) > 0 ? percentByte(44) : 10;
    tables.raceDamageScale[0] = (firstBase << 8) / 100;
    for (unsigned race = 1; race < 5; ++race) {
        const uint8_t raceByte = percentByte(44 + kEntriesPerRace * race);
        tables.raceDamageScale[race] = raceByte > 0 ? tables.raceDamageScale[0] : (static_cast<uint32_t>(raceByte) << 8) / 100;
    }

    if (percentByte(35) == 0)
        percentByte(35) = 3;
    if (percentByte(36) == 0)
        percentByte(36) = 5;
    if (percentByte(37) == 0)
        percentByte(37) = 7;

    /* (value << 16) / 100 of unsigned bytes that are not zero; a zero byte leaves its dword alone */
    const auto storeScaled = [&percentByte](unsigned index, uint32_t &result) {
        const uint8_t value = percentByte(index);
        if (value != 0)
            result = (static_cast<uint32_t>(value) << 16) / 100u;
    };
    storeScaled(181, tables.scaledPercents[0]);
    storeScaled(182, tables.scaledPercents[1]);
    storeScaled(183, tables.scaledPercents[2]);

    if (percentByte(201) == 0)
        percentByte(201) = 0x37;
    rolePercent[0] = percentByte(201);
    if (percentByte(202) == 0)
        percentByte(202) = 0x41;
    rolePercent[1] = percentByte(202);
    if (percentByte(203) == 0)
        percentByte(203) = 0x4B;
    rolePercent[2] = percentByte(203);

    storeScaled(46, tables.sabotageChance);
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
        reinterpret_cast<TraceFunction>(&S4R_Trace)("XML - Parsing error at line %u", static_cast<uint32_t>(errorLine));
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
