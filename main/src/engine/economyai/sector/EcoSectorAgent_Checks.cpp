/*
 * EcoSectorAgent_Checks.cpp - two virtual slots of EcoSectorAgent (vtable 0x1981609C, EconomyAI.dll): 0x19808E90 and 0x19808EC0.
 * Both call slot 4 of the evaluator object (storage->parent->evaluatorObject) with the object and key2C, and set phase14 to 3.
 * The evaluator's slot 4 is called as a stdcall with two arguments (the caller pops nothing): the listing pushes the object and
 * then key2C with no stack cleanup after the call, and loads key2C into ecx, which a stdcall callee ignores.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* slot 4 of the evaluator's vtable (VFUNC index 4 = the original offset +0x10): stdcall, the evaluator and the key2C */
using EvaluatorStdcallVoidKeyFn = void(CC_STDCALL *)(void *evaluator, int32_t key);

/* the evaluator object of the agent's storage (storage->parent->evaluatorObject) */
void *EvaluatorOf(EcoSectorStorage *storage)
{
    return storage->parent->evaluatorObject;
}

/* calls slot 4 of the evaluator with the agent's key2C and sets the phase to 3 (the step both slots end with) */
void StepEvaluatorSlotFour(EcoSectorStorage *storage, uint32_t key2C, int32_t &phase)
{
    void *evaluator = EvaluatorOf(storage);
    reinterpret_cast<EvaluatorStdcallVoidKeyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 4)))(evaluator, static_cast<int32_t>(key2C));
    phase = 3;
}

} /* namespace */

/* 0x19808E90 (thiscall, no arguments; ret 0; returns al): when the mode at +0x30 is not 1, returns true. Otherwise slot 4 of the
 * evaluator (key2C) runs, phase14 becomes 3, and false is returned. */
bool EcoSectorAgent::StepEvaluatorWhenModeIsOne()
{
    if (modeAt30 != 1)
        return true;
    StepEvaluatorSlotFour(storage, key2C, phase14);
    return false;
}

/* 0x19808EC0 (thiscall, no arguments; ret 0; returns al = 0 on both paths): when the storage's id lists do not contain key2C
 * (EcoNodeRegistry::ContainsIdInIdLists, 0x1980F7A0, run on the storage), slot 4 of the evaluator runs and phase14 becomes 3. */
bool EcoSectorAgent::StepEvaluatorWhenKeyUnlisted()
{
    if (!reinterpret_cast<EcoNodeRegistry *>(storage)->ContainsIdInIdLists(static_cast<int32_t>(key2C)))
        StepEvaluatorSlotFour(storage, key2C, phase14);
    return false;
}

/* hook thunks: thiscall, no arguments, ret 0 */
bool CC_THISCALL S4R_EcoSectorAgent_StepEvaluatorWhenModeIsOne(EcoSectorAgent *self)
{
    const bool result = self->StepEvaluatorWhenModeIsOne();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorAgent_StepEvaluatorWhenKeyUnlisted(EcoSectorAgent *self)
{
    const bool result = self->StepEvaluatorWhenKeyUnlisted();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
