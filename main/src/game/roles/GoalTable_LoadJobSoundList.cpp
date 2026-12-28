/* game/roles/GoalTable_LoadJobSoundList.cpp - GameData\jobSoundList.xml, the second XML load of the goal table constructor (0x00473030,
   the part from 0x00473C58 to 0x00474094 of the original).

   The global job sound table at 0x00732F80 is zeroed first (0x2DE dwords). The file is read (0x58A8C0; a null buffer ends the load)
   and parsed by AdvXMLParser (AdvXmlBridge.h). Each child of the root is a job list: its "id" gives the index JL (the anim value,
   no error print). The table record at 0x732F80 + JL * 8 gets:
     +0 (dword): the anim value of the "id" of its child "sound" (-1 as 0)
     +4 (byte):  atoi of the text of child "sound" / "random" (0 becomes 100)
     +5 (byte):  atoi of the text of child "sound" / "frame"
   A parse error throws CBBFileException(ReadError, name) (ThrowFileException), as the other XML loads do. The document and the buffer are
   freed at the end. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/ReadWholeFile.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/roles/GoalTableConstruct.hpp"

namespace game::roles {

namespace {

/* the file of this load (the literal GameData\jobSoundList.xml) */
constexpr char kJobSoundFileName[] = "GameData\\jobSoundList.xml";
/* the job sound table: 0x2DE dwords zeroed at the start, 8-byte records at JL * 8 */
const uint32_t kJobSoundTableAddress = EXE_ADDRESS(0x00732F80u);
constexpr uint32_t kJobSoundTableDwords = 0x2DEu;
/* the default of the random byte when its text is 0 (the literal 0x64) */
constexpr uint8_t kDefaultRandom = 100;

} /* namespace */

void ConstructLoadJobSoundList(GoalTable *self)
{
    (void)self;
    /* the table is zeroed before the file is read (0x473C4C) */
    __builtin_memset(reinterpret_cast<void *>(kJobSoundTableAddress), 0, kJobSoundTableDwords * sizeof(uint32_t));

    uint32_t size = 0;
    uint8_t *buffer = S4R_ReadWholeFile(kJobSoundFileName, &size);
    if (buffer == nullptr) {
        return;
    }

    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(size), nullptr);
    if (document == nullptr) {
        ThrowFileException(io::FileExceptionCause::ReadError, kJobSoundFileName);
        return;
    }

    /* the original calls the name table holder here (0x48FE80); its value is not used in this load */
    (void)game::names::NameValueMapHolder::Instance();
    const AdvXmlElement *root = AdvXml_Root(document);

    for (int index = 0; root != nullptr; ++index) {
        const AdvXmlElement *element = AdvXml_ChildAt(root, index);
        if (element == nullptr) {
            break;
        }

        /* JL: the anim value of the element's id (no print on a miss) */
        const int32_t jobList = GoalTableAnimValue(AdvXml_Attribute(document, element, "id"));

        /* the sound value: the anim value of the id of the element's child "sound" (-1 as 0) */
        const AdvXmlElement *sound = AdvXml_Child(element, "sound", 0);
        const int32_t soundValue = GoalTableAnimValue(AdvXml_Attribute(document, sound, "id"));

        uint8_t *record = reinterpret_cast<uint8_t *>(kJobSoundTableAddress) + static_cast<uint32_t>(jobList) * 8u;
        *reinterpret_cast<uint32_t *>(record) = soundValue == -1 ? 0u : static_cast<uint32_t>(soundValue);

        /* frame: atoi of the text of the "frame" child of "sound" (low byte) */
        const AdvXmlElement *frameSound = AdvXml_Child(element, "sound", 0);
        const AdvXmlElement *frame = AdvXml_Child(frameSound, "frame", 0);
        record[5] = static_cast<uint8_t>(GoalTableAtoi(AdvXml_Text(document, frame)));

        /* random: atoi of the text of the "random" child of "sound" (low byte); 0 becomes 100 */
        const AdvXmlElement *randomSound = AdvXml_Child(element, "sound", 0);
        const AdvXmlElement *random = AdvXml_Child(randomSound, "random", 0);
        record[4] = static_cast<uint8_t>(GoalTableAtoi(AdvXml_Text(document, random)));
        if (record[4] == 0) {
            record[4] = kDefaultRandom;
        }
    }

    AdvXml_Free(document);
    ::operator delete(buffer);
}

} /* namespace game::roles */
