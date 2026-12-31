/* StartupGfxLandscapeObjects.cpp - the landscape object step of the editor's GfxManager (S4Editor.exe, 0x404730), see
 * StartupGfxLandscapeObjects.hpp.
 *
 * Follows the listing (build\editor\listing\00404730.asm) call by call: for each of the 16 water waves the frame count is read,
 * SetIndexWave is called, then the count is read again and added to the running image index. Then the boundary stones, then the
 * 16 object groups (each frame: SlotRecordPair for the image and palette, PutLandscapeObject with the next id), then the stones
 * (a trace when their count is not 8). Bug of the original kept: wave 14 gets the count of job 0x208 (not 0x209).
 *
 * Calls: the object's frame count is the 17-byte wrapper at 0x4033A0 (one argument, not ported), the image and palette are
 * S4R_GfxManager_SlotRecordPair (0x4037A0, ported), the engine is the global at 0x46CE60, its exports are read from the IAT. */
#include "startup/StartupGfxLandscapeObjects.hpp"

#include "Original.hpp"
#include "startup/StartupGfxFileTables.hpp"

namespace editor {
namespace startup {
namespace {

/* the IGfxEngine object: the global at 0x46CE60, the first stack argument of the GfxEngine.dll exports below */
void *EngineObject()
{
    return OriginalGlobal<void *>(0x46CE60);
}

/* 0x4033A0 (thiscall, one stack argument: the job; ret 4; returns eax = the frame count of the job in file 5) */
using ObjectFrameCountFunction = uint32_t(CC_THISCALL *)(void *self, uint32_t job);

/* GfxEngine.dll exports (stdcall; the engine object is the first argument, as in the listing), through their IAT slots */
using SetIndexWaveFunction = void(CC_STDCALL *)(void *engine, int32_t firstIndex, int32_t count);
using SetIndexBorderstoneFunction = void(CC_STDCALL *)(void *engine, int32_t firstIndex, int32_t count);
using PutLandscapeObjectFunction = bool(CC_STDCALL *)(void *engine, int32_t id, void *image, void *palette);

/* BBSupportTracePrintF (BB_Support.dll, cdecl; level, format, arguments) through its IAT slot */
using TracePrintFFunction = void(CC_CDECL *)(unsigned level, const char *format, ...);

/* IAT slots: SetIndexWave1 (0x445104) to SetIndexWave16 (0x445140) in steps of 4, then the boundary stones and the objects */
const uintptr_t kSetIndexWaveSlots[16] = {0x445104, 0x445108, 0x44510C, 0x445110, 0x445114, 0x445118, 0x44511C, 0x445120,
                                          0x445124, 0x445128, 0x44512C, 0x445130, 0x445134, 0x445138, 0x44513C, 0x445140};
constexpr uintptr_t kSetIndexBorderstoneSlot = 0x445144;
constexpr uintptr_t kPutLandscapeObjectSlot = 0x445148;
constexpr uintptr_t kTracePrintFSlot = 0x445028;

/* the job of each of the 16 water waves, wave 1 first (the frame count of 0x208 is read for wave 14 too: bug of the original
 * kept, the same in CGfxManager::PutLandscapeObjects) */
const uint32_t kWaveJobs[16] = {0x20D, 0x20C, 0x211, 0x210, 0x20F, 0x20E, 0x212, 0x213,
                                0x214, 0x205, 0x206, 0x207, 0x208, 0x208, 0x20A, 0x20B};

/* the job of each of the 16 object groups, in the order of their ids (0x1000 onwards) */
const uint32_t kObjectJobs[16] = {0x20D, 0x20C, 0x211, 0x210, 0x20F, 0x20E, 0x212, 0x213,
                                  0x214, 0x205, 0x206, 0x207, 0x208, 0x209, 0x20A, 0x20B};

/* the job of the boundary stones and the number they should have */
constexpr uint32_t kBoundaryStonesJob = 0x215;
constexpr uint32_t kBoundaryStoneCount = 8;
constexpr uint32_t kFirstObjectIndex = 0x1000;

/* the trace text of the boundary stones (the exe's bytes at 0x456CC8) */
const char *const kBoundaryStonesText = "GfxManager.cpp: Number of boundary stones != 8 !!!!";

/* the frame count of a job of file 5 (the wrapper at 0x4033A0, not ported) */
uint32_t ObjectFrameCount(void *self, uint32_t job)
{
    return Original<ObjectFrameCountFunction>(0x4033A0)(self, job);
}

/* IGfxEngine::SetIndexWave<wave + 1>(index, count) */
void SetIndexWave(int32_t wave, uint32_t index, uint32_t count)
{
    const SetIndexWaveFunction setIndexWave = reinterpret_cast<SetIndexWaveFunction>(OriginalGlobal<uintptr_t>(kSetIndexWaveSlots[wave]));
    setIndexWave(EngineObject(), static_cast<int32_t>(index), static_cast<int32_t>(count));
}

/* IGfxEngine::SetIndexBorderstone(index, count) */
void SetIndexBorderstone(uint32_t index, uint32_t count)
{
    const SetIndexBorderstoneFunction setIndexBorderstone = reinterpret_cast<SetIndexBorderstoneFunction>(
        OriginalGlobal<uintptr_t>(kSetIndexBorderstoneSlot));
    setIndexBorderstone(EngineObject(), static_cast<int32_t>(index), static_cast<int32_t>(count));
}

/* IGfxEngine::PutLandscapeObject(id, image, palette) */
void PutLandscapeObject(int32_t id, uintptr_t image, uintptr_t palette)
{
    const PutLandscapeObjectFunction putLandscapeObject = reinterpret_cast<PutLandscapeObjectFunction>(
        OriginalGlobal<uintptr_t>(kPutLandscapeObjectSlot));
    putLandscapeObject(EngineObject(), id, reinterpret_cast<void *>(image), reinterpret_cast<void *>(palette));
}

/* the image and the palette of frame `frame` of `job` (the ported 0x4037A0 with the entry index 1), as pair[0] and pair[1] */
void ObjectImagePair(void *self, uintptr_t *pair, uint32_t job, uint32_t frame)
{
    S4R_GfxManager_SlotRecordPair(self, pair, job, frame, 1);
}

} // namespace

/* 0x404730 */
bool CC_THISCALL S4R_GfxManager_PutLandscapeObjects(void *self)
{
    /* the water waves: the image index of each wave follows from the frame counts of the waves before it */
    uint32_t index = kFirstObjectIndex;
    for (int32_t wave = 0; wave < 16; wave++) {
        SetIndexWave(wave, index, ObjectFrameCount(self, kWaveJobs[wave]));
        index += ObjectFrameCount(self, kWaveJobs[wave]);
    }

    /* the boundary stones follow the waves; the count of their job is read once more and not used (as in the listing) */
    SetIndexBorderstone(index, ObjectFrameCount(self, kBoundaryStonesJob));
    ObjectFrameCount(self, kBoundaryStonesJob);

    /* the landscape objects: the ids start at 0x1000 again, group by group, frame by frame */
    uint32_t id = kFirstObjectIndex;
    for (int32_t group = 0; group < 16; group++) {
        const uint32_t frameCount = ObjectFrameCount(self, kObjectJobs[group]);
        for (uint32_t frame = 0; frame < frameCount; frame++) {
            uintptr_t pair[2];
            ObjectImagePair(self, pair, kObjectJobs[group], frame);
            PutLandscapeObject(static_cast<int32_t>(id), pair[0], pair[1]);
            id++;
        }
    }

    /* the boundary stones, after the objects; a trace when their count is not 8 */
    const uint32_t stoneCount = ObjectFrameCount(self, kBoundaryStonesJob);
    if (stoneCount != kBoundaryStoneCount) {
        const TracePrintFFunction trace = reinterpret_cast<TracePrintFFunction>(OriginalGlobal<uintptr_t>(kTracePrintFSlot));
        trace(2, kBoundaryStonesText);
    }
    const uint32_t stonesEnd = stoneCount + id;
    for (uint32_t stone = id; stone < stonesEnd; stone++) {
        uintptr_t pair[2];
        ObjectImagePair(self, pair, kBoundaryStonesJob, stone - id);
        PutLandscapeObject(static_cast<int32_t>(stone), pair[0], pair[1]);
    }
    return true;
}

} // namespace startup
} // namespace editor
