/* game/CTutorial.hpp - CTutorial (RTTI ".?AVCTutorial@@", vtable 0x005D7FBC in the original). It is the fixed global object at
 * 0x007B3F98 (the first dword of State().object). Namespace game.
 *
 * Virtual method: slot 0 HandleEvent (0x004BC040, stdcall with the object, ret 8). There is no other slot and no
 * destructor. ConstructInstance (0x004BBE20) stores the class's own vptr at the object and nothing else. */

#pragma once

#include "engine/IEngineEventHandler.hpp"
#include "msvc6.h"

namespace game {

class CTutorial : public engine::IEngineEventHandler {
public:
    /* the control ids go from 0 to kControlCount - 1 */
    static constexpr uint32_t kControlCount = 0xB8B;
    static constexpr uint32_t kControlWords = 0x5D; /* one bit per control id */

    /* the global object and its tables (0x7B3F98 to 0x7B42AB in the original), one block */
    struct Globals {
        uint32_t object[4];
        uint32_t requestedEnabledControls[kControlWords + 1]; /* 0x7B3FA8: what the game last asked for; no reader is known */
        uint32_t lockedControls[kControlWords + 1];           /* 0x7B4120 */
        uint32_t unlockedDialogs[3];                          /* 0x7B4298: a bit per dialog; nothing in it is locked */
        uint32_t unlockedControlTypes;                        /* 0x7B42A4: a bit per control type that is never locked */
        uint32_t testRunning;                                 /* the byte is used */
    };
    static Globals &State() { static Globals state{}; return state; }

    /* the global object (0x007B3F98) */
    static CTutorial &Instance() { return reinterpret_cast<CTutorial &>(State().object); }
    /* the byte at 0x7B42A8: set to 1 before a test and kept when the test fails, 0 after the test (the name is a guess) */
    static uint8_t &TestRunning() { return reinterpret_cast<uint8_t &>(State().testRunning); }

    /* +0x00: the vptr, the class's own (set by ConstructInstance) */

    /* +0x04: cleared by Teardown and Init; no other use is known */
    uint32_t unknown04;

    /* +0x08: the handle that the event sender returned for SetHandle (the sender's slot 10); released by ReleaseHandle
       (slot 9); zero when nothing is held. The name is a guess from the two functions. */
    uint32_t handle;

    /* 0x004BBE20 (cdecl, no arguments; ret 0): constructs the object at Instance(): the vptr is stored and nothing else */
    static void ConstructInstance();

    /* 0x004BC040 (virtual slot 0; stdcall, the object and the event; ret 8): switches on the event's type and calls the
       script manager's event handlers (see the .cpp). Always returns 0. */
    uint8_t CC_STDCALL HandleEvent(engine::CEvn_Event &event) override;

    /* 0x004BBFD0 (thiscall, no arguments; ret 0): the teardown. Clears +0x04, calls ClearStateTables and ResetGuiSize, sets dialog
       0x24 to be not ignored, clears the control status callback, and unregisters the global object (0x7B3F98) as an event handle
       with the event engine. The handle argument is the global object, not this, as in the original. */
    void Teardown();

    /* 0x004BC6D0 (cdecl, no arguments; ret 0): clears the locked controls, the unlocked dialogs and the unlocked control
       types, so that every control is enabled. Returns 0: the original's eax is zero at its ret. */
    static int32_t ClearStateTables();

    /* 0x004BC020 (cdecl, no arguments; ret 0): the GUI object (0xA32A0C) is resized with (-1, -1, -1, -1). The eax left by the GUI
       export is not a value of the original's own, so the port returns nothing. */
    static void ResetGuiSize();

    /* 0x004BC700 (cdecl, no arguments; ret 0): the start of the script command DisableExcept: locks every control, with a
       few control types, dialogs and controls left unlocked. Returns the value the original leaves in eax. */
    static uint32_t LockAllControls();

    /* 0x004BC7D0 (cdecl, one argument: the control type; ret 0): types from 0x16 on are ignored */
    static void UnlockControlType(uint32_t type);

    /* 0x004BC800 and 0x004BC840 (the same body: stdcall, one argument: the control id; ret 4): ids from kControlCount on
       are ignored */
    static void UnlockControl(uint32_t control);

    /* 0x004BBE30 (thiscall, no arguments; ret 0; returns eax = 0): the tutorial's start. Fills the control bit table
       (requestedEnabledControls) with ones, sets the GUI's dialog 0x24 to be ignored, sets the two control status callbacks
       (0x4BBEB0, then 0x4BBF10 after the second ignore call), resizes the GUI, registers the global object as an event handle,
       clears the state tables and the +0x04 and +0x08 fields. */
    int32_t Init();

    /* 0x004BC880 (thiscall, two stack arguments; ret 8): releases the held handle when there is one (ReleaseHandle's slot 9
       call), then stores the sender's slot 10 result (0x39, first, second) in handle. */
    void SetHandle(int32_t first, int32_t second);

    /* 0x004BC8C0 (thiscall, no arguments; ret 0): when handle is not zero, the sender's slot 9 gets it and handle is cleared. */
    void ReleaseHandle();

    /* 0x004BBEB0 (stdcall, five arguments: dialog, control, type, enable, phase; ret 0x14): the GUI's control status callback
       that Init sets first. Stores `enable` for the control in requestedEnabledControls and returns it (al is not changed). */
    static uint8_t RecordRequestedState(uint32_t dialog, uint32_t control, uint32_t type, uint8_t enable, uint32_t phase);

    /* 0x004BBF10 (stdcall, the same five arguments; ret 0x14): the callback that Init sets second and that stays. Stores
       `enable` as above unless bit 1 or 2 of `phase` is set. The control is enabled when its dialog or its type is
       unlocked, or else when it is not locked. */
    static bool IsControlEnabled(uint32_t dialog, uint32_t control, uint32_t type, uint8_t enable, uint8_t phase);

private:
};

static_assert(sizeof(CTutorial) == 0x0C, "CTutorial: vptr, unknown04, handle");
static_assert(offsetof(CTutorial, unknown04) == 0x04, "CTutorial::unknown04");
static_assert(offsetof(CTutorial, handle) == 0x08, "CTutorial::handle");

} /* namespace game */

/* hook thunks of CTutorial (CTutorial.cpp) */

/* 0x004BBE20 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CTutorial_SetVtableOnly();

/* 0x004BC040 (virtual slot 0; ret 8): the two stack arguments are the handler and the event, ecx is not used */
int32_t CC_THISCALL S4R_CTutorial_HandleEvent(void *unused, game::CTutorial *handler, engine::CEvn_Event *event);

/* 0x004BBFD0 (thiscall, ret 0) */
void CC_THISCALL S4R_CTutorial_Teardown(game::CTutorial *self);

/* 0x004BC6D0 (cdecl, ret 0; returns eax = 0) */
int32_t CC_CDECL S4R_CTutorial_ClearStateTables();

/* 0x004BC020 (cdecl, ret 0) */
void CC_CDECL S4R_CTutorial_ResetGuiSize();

/* 0x004BC700 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CTutorial_LockAllControls();

/* 0x004BC7D0 (cdecl, ret 0) */
void CC_CDECL S4R_CTutorial_UnlockControlType(uint32_t type);

/* 0x004BC800 and 0x004BC840 (stdcall, ret 4) */
void CC_STDCALL S4R_CTutorial_UnlockControl(uint32_t control);

/* 0x004BBE30 (thiscall, ret 0; returns 0) */
int32_t CC_THISCALL S4R_CTutorial_Init(game::CTutorial *self);

/* 0x004BC880 (thiscall, ret 8) */
void CC_THISCALL S4R_CTutorial_SetHandle(game::CTutorial *self, int32_t first, int32_t second);

/* the two control status callbacks (stdcall, five arguments, ret 0x14): 0x004BBEB0 and 0x004BBF10 */
uint8_t CC_STDCALL S4R_CTutorial_RecordRequestedState(uint32_t dialog, uint32_t control, uint32_t type, uint8_t enable, uint32_t phase);
bool CC_STDCALL S4R_CTutorial_IsControlEnabled(uint32_t dialog, uint32_t control, uint32_t type, uint8_t enable, uint8_t phase);

/* 0x004BC8C0 (thiscall, ret 0) */
void CC_THISCALL S4R_CTutorial_ReleaseHandle(game::CTutorial *self);
