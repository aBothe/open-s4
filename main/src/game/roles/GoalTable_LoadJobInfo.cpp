/* game/roles/GoalTable_LoadJobInfo.cpp - GameData\JobInfo.xml, the first XML load of the goal table constructor (0x00473030, the part
   from 0x00473369 to 0x00473C42 of the original).

   The file is read (0x58A8C0; a null buffer ends the load and the constructor), parsed by AdvXMLParser (AdvXmlBridge.h), and walked:
     - each child of the root is a race: its "id" is the race value of the name table (kind; a miss prints the race error);
     - each child of a race is a job list: its "id" is the value of the anim list names (jobList; a miss prints the list error);
     - each child of a job list is a job, with the children jobPart, x, y, task, dir, duration, entity, trigger, visible, forward.
       The job's list entries[kind][jobList] gets the job record (a new list when the cell is empty).
   A miss of jobPart prints the job error and keeps -1 (the original does not stop). A parse error throws CBBFileException(3, name)
   (ThrowFileException), as the other XML loads do. The document and the buffer are freed at the end.

   Values per job (the record, a CEntityTask):
     task     = name value (map) of the 'task' text (low byte)
     entity   = anim value of the 'entity' text, -1 as 0 (low byte)
     direction= atoi('dir') (low byte)
     duration = atoi('duration'), or the GfxManager lookup byte when that is 0 (low byte)
     lookupByte = the GfxManager lookup byte (0x585FA0 with kind, jobPart, the clamped dir: 0 when dir is -1)
     trigger  = name value (map) of the 'trigger' text (low byte)
     x, y, jobPart = atoi('x'), atoi('y'), the anim value of 'jobPart' (-1 kept)
     visible, forward = atoi('visible') != 0, atoi('forward') != 0.
   The first 'task' lookup (before 'dir') is made and its value is dropped, as the original does. */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "io/FileCommon.hpp"
#include "io/ReadWholeFile.hpp"
#include "game/names/NameValueMapHolder.hpp"
#include "game/roles/GoalTableConstruct.hpp"
#include "resources/CGfxManager.hpp"

namespace game::roles {

namespace {

/* the file of this load (the literal GameData\JobInfo.xml) */
constexpr char kJobInfoFileName[] = "GameData\\JobInfo.xml";
/* the three load errors (the literals of the original; the name is the text of the element that failed) */
constexpr char kRaceError[] = "This race define: %s used in JobInfo.xml but isn't part of S4_Defines.h";
constexpr char kJobListError[] = "This job list define: %s used in JobInfo.xml but isn't part of S4_AnimListDefines.h";
constexpr char kJobDefineError[] = "This job define: %s used in JobInfo.xml but isn't part of SettlerDefines.h";

/* the text of the job's child of the name (the first one; "" when it is missing) */
const char *JobText(AdvXmlDocument *document, const AdvXmlElement *job, const char *name)
{
    return GoalTableChildText(document, job, name);
}

/* the record of one job, inserted into its list entries[kind][jobList] */
void LoadJob(AdvXmlDocument *document, void *map, void *gfx, GoalTable *self, uint32_t kind, int32_t jobList,
             const AdvXmlElement *job)
{
    /* jobPart: the anim value; -1 is printed and kept */
    const char *jobPartText = JobText(document, job, "jobPart");
    const int32_t jobPart = GoalTableAnimValue(jobPartText);
    if (jobPart == -1) {
        reinterpret_cast<goal_table_raw::PrintFn>(&S4R_Trace)(kJobDefineError, jobPartText);
    }

    const int32_t x = GoalTableAtoi(JobText(document, job, "x"));
    const int32_t y = GoalTableAtoi(JobText(document, job, "y"));

    /* the first 'task' lookup: made, its value dropped (as the original does) */
    (void)GoalTableNameValue(map, JobText(document, job, "task"));

    const int32_t dir = GoalTableAtoi(JobText(document, job, "dir"));
    /* the clamped dir: 0 when it is -1 (the original's inc / neg / sbb / and) */
    const uint32_t clampedDir = dir == -1 ? 0u : static_cast<uint32_t>(dir);
    const uint8_t lookupByte = reinterpret_cast<goal_table_raw::GfxByteFn>(reinterpret_cast<void *>(&S4R_GfxSettlerFrames))(gfx, kind, static_cast<uint32_t>(jobPart), clampedDir);

    const int32_t duration = GoalTableAtoi(JobText(document, job, "duration"));
    const uint8_t durationByte = duration != 0 ? static_cast<uint8_t>(duration) : lookupByte;

    const int32_t entity = GoalTableAnimValue(JobText(document, job, "entity"));
    const uint8_t entityByte = entity == -1 ? 0 : static_cast<uint8_t>(entity);

    const int32_t task = GoalTableNameValue(map, JobText(document, job, "task"));

    const int32_t trigger = GoalTableNameValue(map, JobText(document, job, "trigger"));

    /* the cell of the job's list: a new list when it is empty */
    uint32_t *cell = GoalTableCell(self, kind, static_cast<uint32_t>(jobList));
    if (*cell == 0) {
        game::tasks::EntityTaskList *list = GoalTableNewList();
        *cell = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list));
        if (list != nullptr) {
            GoalTableEraseAll(list);
        }
    }

    const bool visible = GoalTableAtoi(JobText(document, job, "visible")) != 0;
    const bool forward = GoalTableAtoi(JobText(document, job, "forward")) != 0;

    game::tasks::CEntityTask record = {};
    record.type = static_cast<uint8_t>(task);
    record.entity = entityByte;
    record.dir = static_cast<uint8_t>(dir);
    record.duration = durationByte;
    record.frames = lookupByte;
    record.trigger = static_cast<uint8_t>(trigger);
    record.x = static_cast<uint16_t>(x);
    record.y = static_cast<uint16_t>(y);
    record.gfxJob = static_cast<uint16_t>(jobPart);
    record.word10 = 0;
    record.word12 = 0;
    record.visible = visible ? 1 : 0;
    record.forward = forward ? 1 : 0;
    GoalTableInsertRecord(reinterpret_cast<game::tasks::EntityTaskList *>(static_cast<uintptr_t>(*cell)), &record);
}

} /* namespace */

bool ConstructLoadJobInfo(GoalTable *self)
{
    uint32_t size = 0;
    uint8_t *buffer = S4R_ReadWholeFile(kJobInfoFileName, &size);
    if (buffer == nullptr) {
        return false;
    }

    AdvXmlDocument *document = AdvXml_Parse(reinterpret_cast<const char *>(buffer), static_cast<int>(size), nullptr);
    if (document == nullptr) {
        ThrowFileException(io::FileExceptionCause::ReadError, kJobInfoFileName);
        return false;
    }

    void *gfx = GoalTableGfxManager();
    void *map = game::names::NameValueMapHolder::Instance()->map;
    const AdvXmlElement *root = AdvXml_Root(document);

    for (int raceIndex = 0; root != nullptr; ++raceIndex) {
        const AdvXmlElement *race = AdvXml_ChildAt(root, raceIndex);
        if (race == nullptr) {
            break;
        }
        const char *raceText = AdvXml_Attribute(document, race, "id");
        const int32_t kind = GoalTableNameValue(map, raceText);
        if (kind == -1) {
            reinterpret_cast<goal_table_raw::PrintFn>(&S4R_Trace)(kRaceError, raceText);
        }

        for (int jobListIndex = 0;; ++jobListIndex) {
            const AdvXmlElement *jobList = AdvXml_ChildAt(race, jobListIndex);
            if (jobList == nullptr) {
                break;
            }
            const char *jobListText = AdvXml_Attribute(document, jobList, "id");
            const int32_t jobListValue = GoalTableAnimValue(jobListText);
            if (jobListValue == -1) {
                reinterpret_cast<goal_table_raw::PrintFn>(&S4R_Trace)(kJobListError, jobListText);
            }

            for (int jobIndex = 0;; ++jobIndex) {
                const AdvXmlElement *job = AdvXml_ChildAt(jobList, jobIndex);
                if (job == nullptr) {
                    break;
                }
                LoadJob(document, map, gfx, self, static_cast<uint32_t>(kind), jobListValue, job);
            }
        }
    }

    AdvXml_Free(document);
    ::operator delete(buffer);
    return true;
}

} /* namespace game::roles */
