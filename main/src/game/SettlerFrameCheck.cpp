/*
 * game/SettlerFrameCheck.cpp - the Gfx self test of the settler frame counts, 0x4E0470 (SettlerFrameCheck.hpp). A free function:
 * no class owns it. Callees: GfxSettlerFrames (0x585FA0, rebuilt), RaceName::Of (0x4F3100, rebuilt) and the job name 0x4F31A0
 * (not rebuilt, called through its original address).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "BBSupportImports.h"
#include "game/SettlerFrameCheck.hpp"
#include "game/RaceName.hpp"
#include "resources/CGfxManager.hpp"

namespace {

constexpr int32_t kJobCount       = 0x16F;  /* job indices 0..0x16E; also the size of the flag buffer (367 bytes) */
constexpr int32_t kRaceCount      = 5;      /* races 0..4 */
constexpr int32_t kDirectionCount = 6;      /* directions 0..5 */
constexpr uint32_t kMaxFrames     = 31;     /* more frames than this is reported for any job */
constexpr uint32_t kWalkFrames    = 13;     /* a walking settler has 13 frames */

/* one entry of the job table at 0x5DAA18 (stride 8; the table ends at 0x5DB7A8): the job index and its name */
struct JobNameEntry {
    int32_t     job;
    const char *name;
};
static_assert(sizeof(JobNameEntry) == 8, "JobNameEntry");

} // namespace

/* 0x4F31A0 (cdecl; one stack argument; plain ret): the name of a job index from the table at 0x5EA05C, "<INVALID>" (0x5F4350) for an
 * index of 0x16F or more (unsigned compare) */
const char *CC_CDECL S4R_SettlerJobName(uint32_t job)
{
    if (job >= static_cast<uint32_t>(kJobCount))
        return reinterpret_cast<const char *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005F4350u)));
    /* the table is read from its first name pointer, 0x5EA05C, so the entries of JobNameEntry start 4 bytes before it */
    return reinterpret_cast<const JobNameEntry *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005EA058u)))[job].name;
}

/* 0x4E0470 (see the header) */
bool CC_CDECL S4R_CheckGfxSettlerFrames()
{
    /* flags of the walk jobs: the table entries whose name contains WALK and whose index is in range */
    bool walk[kJobCount] = {};
    const JobNameEntry *const end = reinterpret_cast<const JobNameEntry *>(EXE_ADDRESS(0x005DB7A8));
    for (const JobNameEntry *e = reinterpret_cast<const JobNameEntry *>(EXE_ADDRESS(0x005DAA18)); e < end; ++e) {
        if (e->job >= 0 && e->job < kJobCount && crt_strstr(e->name, "WALK") != nullptr)
            walk[e->job] = true;
    }

    if (resources::CGfxManager::Current() == nullptr) {
        BBSupportTracePrintF(2, "S4CheckGfx(): Gfx manager not initialized!");
        return false;
    }

    bool ok = true;
    for (int32_t race = 0; race < kRaceCount; ++race) {
        for (int32_t job = 1; job < kJobCount; ++job) {
            for (int32_t dir = 0; dir < kDirectionCount; ++dir) {
                /* the original reloads the manager global for each call (ecx) */
                const uint32_t frames = S4R_GfxSettlerFrames(resources::CGfxManager::Current(), race,
                                                             static_cast<uint32_t>(job), dir);
                if (frames > kMaxFrames) {
                    BBSupportTracePrintF(2, "Direction %i of settler job %i of race %i has more the 31 frames!", dir, job, race);
                    ok = false;
                    continue;
                }
                if (!walk[job] || frames <= 1 || frames == kWalkFrames)
                    continue;
                /* the race name first, then the job name, as the original calls them */
                const char *const raceName = game::RaceName::Of(static_cast<uint32_t>(race));
                const char *const jobName  = S4R_SettlerJobName(static_cast<uint32_t>(job));
                BBSupportTracePrintF(2, "Direction %i of settler walk job %i (%s) of race %i (%s) has %u frames instead of 13 frames!",
                                     dir, job, jobName, race, raceName, frames);
                ok = false;
            }
        }
    }
    return ok;
}
