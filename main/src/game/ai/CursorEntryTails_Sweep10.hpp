/* game/ai/CursorEntryTails_Sweep10.hpp - thunks of the sweep 10 entries (the cursor entries of the game::ai cursors that the
   original does not reach through its own named entry). No owning class is known for these: they are free functions in the
   global namespace, declared here for the hook table in GameStart.cpp. Each entry keeps its original address, convention and ret
   size in its definition's comment. */
#ifndef S4R_CURSOR_ENTRY_TAILS_SWEEP10_HPP
#define S4R_CURSOR_ENTRY_TAILS_SWEEP10_HPP

#include "msvc6.h"

int32_t CC_THISCALL S4R_ClearDwordBlock_50AC30(void *self);
int32_t CC_THISCALL S4R_InitRangeCursor_50BC50(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);
int32_t CC_THISCALL S4R_InitRangeCursor_50BF20(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);
int32_t CC_THISCALL S4R_InitRangeCursor_50C1F0(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BD30(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BE50(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BF00(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C000(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C120(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C2D0(void *self);
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C3F0(void *self);
int32_t CC_THISCALL S4R_TailByFieldNonZero_50BE70(void *self);
int32_t CC_THISCALL S4R_TailByFieldNonZero_50C140(void *self);
int32_t CC_THISCALL S4R_TailByFieldNonZero_50C410(void *self);
int32_t CC_THISCALL S4R_StoreSecondAndZeroFirst_50BE90(void *self, int32_t firstArgument, int32_t secondArgument);
int32_t CC_THISCALL S4R_StoreSecondAndZeroFirst_50C160(void *self, int32_t firstArgument, int32_t secondArgument);
int32_t CC_THISCALL S4R_FirstObjectThenSeekFound_50C180(void *self);
int32_t CC_THISCALL S4R_CallCdeclWithField0xC_50C700(void *self, int32_t firstArgument, int32_t secondArgument);

#endif
