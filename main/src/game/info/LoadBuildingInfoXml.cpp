/* game/info/LoadBuildingInfoXml.cpp - 0x420B50 (thiscall, no stack arguments; ret 0; the result in eax is not read: BuildingInfoOnce.cpp
   ignores it). Two documents are loaded in order, and a missing file (the read gives no buffer) returns at once; a missing
   BuildingInfo.xml therefore skips the trigger part as well.

   1. GameData\BuildingInfo.xml (read by 0x58A8C0, parsed through io/xml/AdvXmlBridge.h):
      - the child named BuildingXMLVersion stores its text as an integer at this + 0;
      - each other child with an "id" gives a type index T (the name table, ValueByName); its children C with an "id" give the
        config value K (virtual slot 8 of the config manager); K <= 0 skips C. The record is BuildingFootprint::At(K + 83 * T);
      - the record is filled by the helpers below in the order of the original. The per-patch and per-trigger fields go to the
        record's patch area and trigger job table; the maximum reach (byte +0x38) is computed last from the site mask.
   2. The kind table at 0x6E2E68 (235 KindEntry records) is zeroed, then GameData\BuildingTrigger.xml is read: for each child T with
      an "id" and each child P of it with an "id", the record KindEntry::At(47 * T + K) gets the fields of P's patch and effects.

   A parse error: the original reports the parser's line ("XML - Parsing error in ... at line %u", a trace) and throws
   CBBFileException(3, the file name). The bridge gives the same line. The buffer is not freed on that path (as in the original).
   Text that the original copies (the names and values) is read through the bridge; the empty text of a missing child is "". */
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
#include "game/buildings/BuildingFootprint.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/roles/KindEntry.hpp"
#include "game/info/LoadBuildingInfoXml.hpp"

namespace game::info {

namespace {

/* 0x0058A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). Not rebuilt: called by address. */
using ReadFileTextFn = uint8_t *(CC_CDECL *)(const char *name, uint32_t *size);

/* the two file names (the literals 0x6281F8 and 0x628214) */
constexpr const char kBuildingInfoFileName[] = "GameData\\BuildingInfo.xml";
constexpr const char kBuildingTriggerFileName[] = "GameData\\BuildingTrigger.xml";
/* the attribute that names an element (the literal 0x626C30 is "id") */
constexpr const char kIdAttributeName[] = "id";
/* the root child that holds the version (the literal 0x628580) */
constexpr const char kVersionElementName[] = "BuildingXMLVersion";
/* the building types of one race (the stride of the footprint table, 83 indices per race) */
constexpr uint32_t kBuildingTypesPerRace = 83;
/* the kinds of one race (the stride of the kind table, 47 indices per race) */
constexpr uint32_t kKindsPerRace = 47;
/* the dwords zeroed in the kind table before the trigger part: 235 KindEntry records (0x843 dwords, the original's count) */
constexpr uint32_t kKindTableZeroDwordCount = 0x843;
/* the chance of a sound or effect that the file does not give (zero in the file becomes this) */
constexpr int32_t kDefaultChance = 100;
/* the trigger job table of the footprint holds the first slots only (the original writes it at +0x298 + 4 * slot) */

/* the C string at 0x006829C4: zeros in the file image, filled (or left empty) by the game at run time */
const char *RunTimeName()
{
    return reinterpret_cast<const char *>(0x006829C4u);
}

/* the C library's atoi, through the import slot 0x5C176C (cdecl) */
int32_t Atoi(const char *text)
{
    using AtoiFn = int32_t(CC_CDECL *)(const char *);
    return ((AtoiFn)IAT_PTR(0x005C176Cu))(text);
}

/* the config manager's virtual slot 8 (0x5994E0 gives the object; slot 8 is vtable +0x20) for a name: the config value */
int32_t ConfigValue(const char *name)
{
    config::CConfigManager *config = S4R_GetConfig();
    return ((int32_t(CC_THISCALL *)(void *, const char *))VFUNC(config, 8))(config, name);
}

/* the name table value of a name (0x496220 through the holder 0x48FE80) */
int32_t NameValue(const char *name)
{
    msvc6::MsvcString key;
    key.Init(name);
    msvc6::UnwindGuard releaseKey([&key] { key.Free(); });
    return game::names::NameValueMapHolder::Instance()->map->ValueByName(&key);
}

/* the text of a child element with the name (the empty text when the child is missing) */
const char *ChildText(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int index = 0)
{
    return AdvXml_Text(document, AdvXml_Child(element, childName, index));
}

/* atoi of a child's text */
int32_t ChildInteger(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int index = 0)
{
    return Atoi(ChildText(document, element, childName, index));
}

/* the low byte of atoi of a child's text, as the original stores it */
uint8_t ChildByte(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int index = 0)
{
    return static_cast<uint8_t>(ChildInteger(document, element, childName, index));
}

/* the config value of a child's text (slot 8) */
int32_t ChildConfigValue(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int index = 0)
{
    return ConfigValue(ChildText(document, element, childName, index));
}

/* the name table value of a child's text */
int32_t ChildNameValue(AdvXmlDocument *document, const AdvXmlElement *element, const char *childName, int index = 0)
{
    return NameValue(ChildText(document, element, childName, index));
}

/* whether two C strings have the same characters (the original's string compares: operator== and compare) */
bool TextsEqual(const char *left, const char *right)
{
    int position = 0;
    for (;; ++position) {
        if (left[position] != right[position])
            return false;
        if (left[position] == '\0')
            return true;
    }
}

/* whether a text is "true" (the original's string compare with the literal 0x6283C4) */
bool TextIsTrue(const char *text)
{
    return TextsEqual(text, "true");
}

/* a config value stored as a dword that is -1 when the name is unknown: -1 becomes 0 (the sound ids of the patches and effects) */
uint32_t SoundIdFromConfig(int32_t configValue)
{
    return configValue == -1 ? 0u : static_cast<uint32_t>(configValue);
}

/* the kind of the building K gives the water masks: 52 to 63 and 76 to 79 */
bool IsWaterKind(int32_t configValue)
{
    return (configValue >= 52 && configValue <= 63) || (configValue >= 76 && configValue <= 79);
}

/* appends a dword to a mask list (EcoVector::InsertDword at the end of the list) */
void AppendMaskDword(game::buildings::BuildingMaskList &list, int32_t value)
{
    reinterpret_cast<game::ecosector::EcoVector *>(&list)->InsertDword(list.end, &value);
}

/* appends a byte to a byte list (EcoVector::InsertBytes at the end of the list) */
void AppendByte(game::buildings::BuildingMaskList &list, uint8_t value)
{
    reinterpret_cast<game::ecosector::EcoVector *>(&list)->InsertBytes(list.end, 1, &value);
}

/* the position list of a name: for each of count entries, the list element's "value" child, as a dword appended to the list */
void AppendListValues(AdvXmlDocument *document, const AdvXmlElement *element, const char *listName, uint32_t count,
                      game::buildings::BuildingMaskList &list)
{
    const AdvXmlElement *listElement = AdvXml_Child(element, listName, 0);
    for (uint32_t index = 0; index < count; ++index)
        AppendMaskDword(list, ChildInteger(document, listElement, "value", static_cast<int>(index)));
}

/* the water kinds: the water position, block and free lists; the mask330 entry is water block | water position */
void AppendWaterLists(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.isWaterKind = 1;
    const AdvXmlElement *waterPositions = AdvXml_Child(element, "waterPosLines", 0);
    const AdvXmlElement *waterBlocks = AdvXml_Child(element, "waterBlockPosLines", 0);
    const AdvXmlElement *waterFrees = AdvXml_Child(element, "waterFreePosLines", 0);
    for (uint32_t index = 0; index < record.lineCount; ++index) {
        const int32_t waterPosition = ChildInteger(document, waterPositions, "value", static_cast<int>(index));
        const int32_t waterBlock = ChildInteger(document, waterBlocks, "value", static_cast<int>(index));
        AppendMaskDword(record.mask310, waterPosition);
        AppendMaskDword(record.mask320, waterBlock);
        AppendMaskDword(record.mask330, waterBlock | waterPosition);
        AppendMaskDword(record.mask340, ChildInteger(document, waterFrees, "value", static_cast<int>(index)));
    }
}

/* the cost bytes and the line count: iHotSpotX, iHotSpotY, stone, boards, gold, lines */
void LoadCostsAndLineCount(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.dx = static_cast<int8_t>(ChildByte(document, element, "iHotSpotX"));
    record.dy = static_cast<int8_t>(ChildByte(document, element, "iHotSpotY"));
    record.stoneCost = ChildByte(document, element, "stone");
    record.boardsCost = ChildByte(document, element, "boards");
    record.goldCost = ChildByte(document, element, "gold");
    record.lineCount = ChildByte(document, element, "lines");
}

/* the four position lists of the footprint (each with lineCount entries) */
void LoadPositionLists(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    AppendListValues(document, element, "buildingPosLines", record.lineCount, record.siteMask);
    AppendListValues(document, element, "digPosLines", record.lineCount, record.heightMask);
    AppendListValues(document, element, "blockPosLines", record.lineCount, record.mask2F0);
    AppendListValues(document, element, "repealingPosLines", record.lineCount, record.mask300);
}

/* the builders: builderNumber, then for each builderInfo its xOffset, yOffset and dir */
void LoadApproaches(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.approachCount = static_cast<int8_t>(ChildByte(document, element, "builderNumber"));
    for (int32_t index = 0; index < record.approachCount; ++index) {
        const AdvXmlElement *builderInfo = AdvXml_Child(element, "builderInfo", index);
        game::buildings::BuildingFootprint::Approach &approach = record.ApproachAt(static_cast<uint32_t>(index));
        approach.dx = static_cast<int8_t>(ChildByte(document, builderInfo, "xOffset"));
        approach.dy = static_cast<int8_t>(ChildByte(document, builderInfo, "yOffset"));
        approach.direction = ChildByte(document, builderInfo, "dir");
    }
}

/* the flag point, the door, the working position and the bounding rectangle of the footprint */
void LoadFlagDoorWorkingAndBounds(AdvXmlDocument *document, const AdvXmlElement *element,
                                  game::buildings::BuildingFootprint &record)
{
    const AdvXmlElement *flag = AdvXml_Child(element, "flag", 0);
    record.flagPointX = ChildByte(document, flag, "xOffset");
    record.flagPointY = ChildByte(document, flag, "yOffset");

    const AdvXmlElement *door = AdvXml_Child(element, "door", 0);
    record.doorX = ChildByte(document, door, "xOffset");
    record.doorY = ChildByte(document, door, "yOffset");

    const AdvXmlElement *workingPosition = AdvXml_Child(element, "workingpos", 0);
    record.testDx = static_cast<int8_t>(ChildByte(document, workingPosition, "xOffset"));
    record.testDy = static_cast<int8_t>(ChildByte(document, workingPosition, "yOffset"));

    const AdvXmlElement *bounds = AdvXml_Child(element, "bitBoundingRect", 0);
    record.minDx = static_cast<int8_t>(ChildByte(document, bounds, "minX"));
    record.maxDx = static_cast<int8_t>(ChildByte(document, bounds, "maxX"));
    record.minDy = static_cast<int8_t>(ChildByte(document, bounds, "minY"));
    record.maxDy = static_cast<int8_t>(ChildByte(document, bounds, "maxY"));
}

/* the piles: pileNumber, then for each pile its offsets, good, type, appearance, patch and pixel offsets */
void LoadPiles(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.tradePileCount = static_cast<int8_t>(ChildByte(document, element, "pileNumber"));
    for (int32_t index = 0; index < record.tradePileCount; ++index) {
        const AdvXmlElement *pile = AdvXml_Child(element, "pile", index);
        game::buildings::BuildingPileRecord &target = record.Pile(static_cast<uint32_t>(index));
        target.xOffset = static_cast<int8_t>(ChildByte(document, pile, "xOffset"));
        target.yOffset = static_cast<int8_t>(ChildByte(document, pile, "yOffset"));
        target.good = static_cast<uint8_t>(ChildConfigValue(document, pile, "good"));
        target.type = ChildByte(document, pile, "type");
        target.appearance = ChildByte(document, pile, "appearance");
        target.patch = ChildByte(document, pile, "patch");
        target.xPixelOffset = ChildInteger(document, pile, "xPixelOffset");
        target.yPixelOffset = ChildInteger(document, pile, "yPixelOffset");
    }
}

/* the settlers: settlerNumber, then for each settler its offsets, direction and top; the counters of the top settlers */
void LoadSettlers(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.settlerNumber = ChildByte(document, element, "settlerNumber");
    for (uint32_t index = 0; index < record.settlerNumber; ++index) {
        const AdvXmlElement *settler = AdvXml_Child(element, "settler", static_cast<int>(index));
        game::buildings::BuildingSettlerRecord &target = record.Settler(index);
        target.xOffset = ChildInteger(document, settler, "xOffset");
        target.yOffset = ChildInteger(document, settler, "yOffset");
        target.direction = ChildByte(document, settler, "direction");
        target.top = TextIsTrue(ChildText(document, settler, "top")) ? 1 : 0;
    }

    record.nonTopSettlerCount = 0;
    record.topSettlerCount = 0;
    record.firstTopSettlerIndex = 0xFF;
    for (uint32_t index = 0; index < record.settlerNumber; ++index) {
        if (record.Settler(index).top == 1) {
            ++record.topSettlerCount;
            if (static_cast<int8_t>(record.firstTopSettlerIndex) < 0)
                record.firstTopSettlerIndex = static_cast<uint8_t>(index);
        } else {
            ++record.nonTopSettlerCount;
        }
    }
}

/* the miniflag (flagX, flagY: the dwords of the type record), patch slot and the kind, inhabitant, tool, delay, radii, search type */
void LoadKindAndRadii(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.patchSettlerSlot = ChildByte(document, element, "patchSettlerSlot");

    const AdvXmlElement *miniflag = AdvXml_Child(element, "miniflag", 0);
    record.flagX = ChildInteger(document, miniflag, "xOffset");
    record.flagY = ChildInteger(document, miniflag, "yOffset");

    record.kind = static_cast<uint8_t>(ChildNameValue(document, element, "kind"));

    const char *inhabitantText = ChildText(document, element, "inhabitant");
    record.inhabitant = TextsEqual(inhabitantText, RunTimeName()) ? 0 : static_cast<uint8_t>(ConfigValue(inhabitantText));

    record.tool = static_cast<uint8_t>(ChildConfigValue(document, element, "tool"));

    const int32_t productionDelay = ChildInteger(document, element, "productiondelay");
    record.productionDelay = static_cast<uint8_t>(productionDelay < 0 ? 0 : (productionDelay > 0xFF ? 0xFF : productionDelay));

    record.dummyValue = ChildInteger(document, element, "dummyValue");
    record.influenceRadius = ChildInteger(document, element, "influenceRadius");
    record.explorerRadius = ChildInteger(document, element, "explorerRadius");
    record.workingAreaRadius = ChildInteger(document, element, "workingAreaRadius");
    record.searchType = static_cast<uint8_t>(ChildNameValue(document, element, "searchType"));
}

/* the hit points (the XML value halved; when that is zero, from the costs: 4 * (gold + boards + stone), at most 250) and the armor */
void LoadHitpointsAndArmor(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    record.hitpoints = static_cast<uint8_t>(ChildInteger(document, element, "Hitpoints") / 2);
    record.armor = ChildByte(document, element, "Armor");
    if (record.hitpoints == 0) {
        const int32_t costSum = static_cast<int8_t>(record.goldCost) + static_cast<int8_t>(record.boardsCost) +
                                static_cast<int8_t>(record.stoneCost);
        const int32_t fallback = (costSum * 8) / 2;
        record.hitpoints = static_cast<uint8_t>(fallback < 250 ? fallback : 250);
    }
}

/* the animation list: for each child of animLists, the config value of its text as a byte of byteList2C0 */
void LoadAnimationLists(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    const AdvXmlElement *animLists = AdvXml_Child(element, "animLists", 0);
    for (int index = 0; const AdvXmlElement *animation = AdvXml_ChildAt(animLists, index); ++index)
        AppendByte(record.byteList2C0, static_cast<uint8_t>(ConfigValue(AdvXml_Text(document, animation))));
}

/* the patches: for each child (its index is the patch slot) the job, slot, type, ticks and the sound's def, random and frame */
void LoadPatches(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    const AdvXmlElement *patches = AdvXml_Child(element, "patches", 0);
    for (int index = 0; const AdvXmlElement *patch = AdvXml_ChildAt(patches, index); ++index) {
        game::buildings::BuildingPatchRecord &target = record.Patch(static_cast<uint32_t>(index));
        target.job = static_cast<uint32_t>(ChildConfigValue(document, patch, "job"));
        target.slot = ChildByte(document, patch, "slot");
        target.type = static_cast<uint8_t>(ChildNameValue(document, patch, "type"));
        target.ticks = ChildByte(document, patch, "ticks");

        const AdvXmlElement *sound = AdvXml_Child(patch, "sound", 0);
        const int32_t soundDefinition = ChildConfigValue(document, sound, "def");
        target.soundId = soundDefinition < 0 ? 0u : static_cast<uint32_t>(soundDefinition);
        target.chance = ChildByte(document, sound, "random");
        if (target.chance == 0)
            target.chance = static_cast<uint8_t>(kDefaultChance);
        target.frame = ChildByte(document, sound, "frame");
    }
}

/* the triggers: for each child, the job's name value as a dword of the job table at slot */
void LoadTriggerJobs(AdvXmlDocument *document, const AdvXmlElement *element, game::buildings::BuildingFootprint &record)
{
    const AdvXmlElement *triggers = AdvXml_Child(element, "triggers", 0);
    for (int index = 0; const AdvXmlElement *trigger = AdvXml_ChildAt(triggers, index); ++index) {
        const int32_t slot = ChildInteger(document, trigger, "slot");
        record.TriggerJob(slot) = static_cast<uint32_t>(ChildNameValue(document, trigger, "job"));
    }
}

/* the largest distance of a cell of the site masks from the position (the byte at +0x38): for each entry j of siteMask
   (lineCount entries) and each set bit of it, the cell (-dx + bit index, j - dy): the Chebyshev distance when both have the
   same sign, the Manhattan distance when they differ (the original's abs and sign tests) */
uint8_t ComputeMaxReach(const game::buildings::BuildingFootprint &record)
{
    int32_t largest = 0;
    const int32_t startX = -static_cast<int32_t>(record.dx);
    const int32_t offsetY = -static_cast<int32_t>(record.dy);
    const uint32_t *siteMaskEntries = reinterpret_cast<const uint32_t *>(record.siteMask.begin);
    for (uint32_t entry = 0; entry < record.lineCount; ++entry) {
        const int32_t y = static_cast<int32_t>(entry) + offsetY;
        int32_t x = startX;
        for (uint32_t bits = siteMaskEntries[entry]; bits != 0; bits <<= 1, ++x) {
            if (static_cast<int32_t>(bits) >= 0)
                continue;
            const int32_t absoluteX = x < 0 ? -x : x;
            const int32_t absoluteY = y < 0 ? -y : y;
            const int32_t distance = ((x ^ y) < 0) ? absoluteX + absoluteY : (absoluteX < absoluteY ? absoluteY : absoluteX);
            if (distance > largest)
                largest = distance;
        }
    }
    return static_cast<uint8_t>(largest);
}

/* one building child C of a root element: the record of its K + 83 * T and every field of the BuildingInfo document */
void LoadBuildingRecord(AdvXmlDocument *document, const AdvXmlElement *element, uint32_t typeIndex)
{
    const char *buildingId = AdvXml_Attribute(document, element, kIdAttributeName);
    if (buildingId[0] == '\0')
        return;
    const int32_t configValue = ConfigValue(buildingId);
    if (configValue <= 0)
        return;

    game::buildings::BuildingFootprint &record =
        game::buildings::BuildingFootprint::At(static_cast<uint32_t>(configValue) + kBuildingTypesPerRace * typeIndex);

    LoadCostsAndLineCount(document, element, record);
    LoadPositionLists(document, element, record);
    if (IsWaterKind(configValue))
        AppendWaterLists(document, element, record);
    LoadApproaches(document, element, record);
    LoadFlagDoorWorkingAndBounds(document, element, record);
    LoadPiles(document, element, record);
    LoadSettlers(document, element, record);
    LoadKindAndRadii(document, element, record);
    LoadHitpointsAndArmor(document, element, record);
    LoadAnimationLists(document, element, record);
    LoadPatches(document, element, record);
    LoadTriggerJobs(document, element, record);
    record.maxReach = ComputeMaxReach(record);
}

/* a root child of the BuildingInfo document: its children are the building types of the type index of its id */
void LoadBuildingTypeGroup(AdvXmlDocument *document, const AdvXmlElement *element)
{
    const char *groupId = AdvXml_Attribute(document, element, kIdAttributeName);
    if (groupId[0] == '\0')
        return;
    const uint32_t typeIndex = static_cast<uint32_t>(NameValue(groupId));
    for (int index = 0; const AdvXmlElement *building = AdvXml_ChildAt(element, index); ++index)
        LoadBuildingRecord(document, building, typeIndex);
}

/* the BuildingInfo.xml part: the file (read, parsed, the root children walked), then the buffer is released */
void LoadBuildingInfoDocument(void *self, uint8_t *buffer, uint32_t bufferSize)
{
    int errorLine = 0;
    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(bufferSize), &errorLine);
    if (document == nullptr) {
        S4R_Trace("XML - Parsing error in BuildingInfo.xml at line %u", static_cast<unsigned>(errorLine));
        ThrowFileException(io::FileExceptionCause::ReadError, kBuildingInfoFileName);
        return;
    }
    {
        msvc6::UnwindGuard releaseDocument([document] { AdvXml_Free(document); });
        const AdvXmlElement *root = AdvXml_Root(document);
        for (int index = 0; const AdvXmlElement *child = AdvXml_ChildAt(root, index); ++index) {
            if (TextsEqual(AdvXml_Name(document, child), kVersionElementName)) {
                *static_cast<int32_t *>(self) = Atoi(AdvXml_Text(document, child));
                continue;
            }
            LoadBuildingTypeGroup(document, child);
        }
    }
    ::operator delete(buffer);
}

/* the kind record of one patch-with-effects element P of the trigger document (its index is 47 * T + K) */
void LoadKindEntry(AdvXmlDocument *document, const AdvXmlElement *element, game::roles::KindEntry &entry)
{
    const AdvXmlElement *patch = AdvXml_Child(element, "patch", 0);

    entry.count = ChildConfigValue(document, patch, "def");
    entry.index = ChildByte(document, patch, "slot");
    entry.param = ChildByte(document, patch, "duration");
    entry.kindType = static_cast<uint8_t>(ChildNameValue(document, patch, "type"));

    const AdvXmlElement *sound = AdvXml_Child(patch, "sound", 0);
    entry.soundId = SoundIdFromConfig(ChildConfigValue(document, sound, "def"));
    entry.chance = ChildByte(document, sound, "random");
    if (entry.chance == 0)
        entry.chance = static_cast<uint8_t>(kDefaultChance);
    entry.trigger = ChildByte(document, sound, "frame");

    const AdvXmlElement *effect = AdvXml_Child(element, "effect", 0); /* a sibling of "patch" */
    entry.level = ChildConfigValue(document, effect, "def");
    entry.effectX = static_cast<uint16_t>(ChildInteger(document, effect, "x"));
    entry.effectY = static_cast<uint16_t>(ChildInteger(document, effect, "y"));
    entry.levelLimit = ChildByte(document, effect, "duration");
    entry.levelFlags = ChildByte(document, effect, "smoke");

    const AdvXmlElement *effectSound = AdvXml_Child(effect, "sound", 0);
    entry.extraSoundId = SoundIdFromConfig(ChildConfigValue(document, effectSound, "def"));
    entry.extraChance = ChildByte(document, effectSound, "random");
    /* the effect's frame replaces the patch's frame in the same byte (the original's order of stores) */
    entry.trigger = ChildByte(document, effectSound, "frame");
}

/* the BuildingTrigger.xml part: the kind table is zeroed, then the file is read, parsed and its records filled */
void LoadBuildingTriggerDocument(uint8_t *buffer, uint32_t bufferSize)
{
    int errorLine = 0;
    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(bufferSize), &errorLine);
    if (document == nullptr) {
        S4R_Trace("XML - Parsing error in BuildingTrigger.xml at line %u", static_cast<unsigned>(errorLine));
        ThrowFileException(io::FileExceptionCause::ReadError, kBuildingTriggerFileName);
        return;
    }
    {
        msvc6::UnwindGuard releaseDocument([document] { AdvXml_Free(document); });
        const AdvXmlElement *root = AdvXml_Root(document);
        for (int index = 0; const AdvXmlElement *group = AdvXml_ChildAt(root, index); ++index) {
            const uint32_t groupIndex = static_cast<uint32_t>(NameValue(AdvXml_Attribute(document, group, kIdAttributeName)));
            for (int entryIndex = 0; const AdvXmlElement *entryElement = AdvXml_ChildAt(group, entryIndex); ++entryIndex) {
                const uint32_t kindIndex =
                    kKindsPerRace * groupIndex + static_cast<uint32_t>(NameValue(AdvXml_Attribute(document, entryElement,
                                                                                                 kIdAttributeName)));
                LoadKindEntry(document, entryElement, game::roles::KindEntry::At(kindIndex));
            }
        }
    }
}

} /* namespace */

/* 0x420B50 (thiscall, no stack arguments; ret 0): see the header of this file. */
void CC_THISCALL S4R_LoadBuildingInfoXml_420B50(void *self)
{
    uint32_t infoSize = 0;
    uint8_t *infoBuffer = reinterpret_cast<ReadFileTextFn>(static_cast<uintptr_t>(0x0058A8C0u))(kBuildingInfoFileName, &infoSize);
    if (infoBuffer == nullptr)
        return;
    LoadBuildingInfoDocument(self, infoBuffer, infoSize);

    __builtin_memset(&game::roles::KindEntry::At(0), 0,
                     kKindTableZeroDwordCount * 4u);
    uint32_t triggerSize = 0;
    uint8_t *triggerBuffer = reinterpret_cast<ReadFileTextFn>(static_cast<uintptr_t>(0x0058A8C0u))(kBuildingTriggerFileName, &triggerSize);
    if (triggerBuffer == nullptr)
        return;
    LoadBuildingTriggerDocument(triggerBuffer, triggerSize);
    ::operator delete(triggerBuffer);
}

} /* namespace game::info */

