/* game/states/CStateCredits.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATECREDITS_HPP
#define S4R_CSTATECREDITS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The credits (state factory 0x4C3270, vtable 0x5D8D00; 4 bytes): four scrolling dialogs (0xE-0x11) whose
   dialog procedure 0x534DE0 is DialogProc1, the scroll step is Scroll (0x534CB0); 0x534A90 is DialogProc4 here. Any key
   or mouse click ends it with command 0x6D, which returns to the main menu. */
namespace game::states::menus {
class CStateCredits final : public CGameState {
public:

    static msvc6::MsvcString &UnusedString() { static msvc6::MsvcString string; return string; } /* 0xA0AD58: built and released, never read */
    static int32_t &Dialog4Reset() { static int32_t value; return value; } /* set to -1 by dialog 0x11 (its name is not known) */
    static uint8_t &FrameDrawn() { static uint8_t value{}; return value; } /* 0x7B4570: a frame is rendered and waits to be shown */
    static DWORD &LastShow() { static DWORD value{}; return value; } /* 0x7B456C: the time its show may be repeated */
    /* the scroll step's state (Scroll, 0x534CB0): the wait counter (ticks left before the next step), the phase counter, the
       speed (float, the pixels per step as a float), the direction (+1 or -1), the vertical position (1 to 0x1B8) and the phase
       limit of a wrap. The names are guesses from their use. */
    static int32_t &ScrollWait() { static int32_t value; return value; }
    static int32_t &ScrollPhase() { static int32_t value; return value; }
    static float &ScrollSpeed() { static float value = 20.0f; return value; } /* 0x661488 */
    static int32_t &ScrollDir() { static int32_t value; return value; }
    static int32_t &ScrollY() { static int32_t value; return value; }
    static int32_t &ScrollPhaseLimit() { static int32_t value; return value; }
    static constexpr float kScrollStep = 1.3f;  /* the speed falls by this (0x5FDA08) from phase 15 on */
    static constexpr float kScrollFloor = 1.0f; /* the speed is held at this (0x5C71E0) */

    explicit CStateCredits(int param);              /* 0x4c32d0 */
    ~CStateCredits() override;                      /* 0x4c3370 (deleting: 0x4c3350) */
    bool Run() override;                            /* 0x4c3620 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c3410 */
    void Open();                                    /* 0x4c3690 */
    static CGameState *CC_CDECL Create(int param);  /* 0x4c3270 */

    /* two of the four dialog procedures: cdecl with the GuiDialogProc arguments, mov al,1; ret (no cleanup): they return true
       and change nothing. Both have the same listing (0x534A70 and 0x534A80). */
    /* 0x534de0 (cdecl, GuiDialogProc arguments, ret 0): false without the event engine. Event 0 starts the scroll (the state of
       Scroll, 0x534AE0, and the places of dialogs 0x10 and 0x11); 1 runs 0x5723D0 with bit 16 of param; 8 empties the
       tooltip; 9 sets the ext tooltip to the text param (-1: empty). Other events: true. */
    static bool CC_CDECL DialogProc1(int event, int ctrl, int param);
    static bool CC_CDECL DialogProc2(int event, int ctrl, int param); /* 0x534a70 */
    static bool CC_CDECL DialogProc3(int event, int ctrl, int param); /* 0x534a80 */
    /* dialog procedure of dialog 0x11 (cdecl, GuiDialogProc arguments, ret 0): only the event is read. Event 0 sets the
       texts of controls 0x81C and 0x81E to a blank, stores -1 at 0xA0AD3C and runs 0x534AF0 (original); it returns true. */
    static bool CC_CDECL DialogProc4(int event, int ctrl, int param); /* 0x534a90 */

    /* a row of the texts of dialog 0x11 (kRows, 0x660AA8 of the original, 16 bytes a row): the text ids of controls 0x81D, 0x81E and
       0x81C, and the fourth dword: the scroll step reads it (Scroll, 0x534CB0) as the row's wait, half of it at a wrap */
    struct TextRow {
        int32_t id81D;
        int32_t id81E;
        int32_t id81C;
        int32_t waitTicks;
    };
    static const TextRow kRows[158];
    static const TextRow &Row(int32_t index) { return kRows[index]; }
    /* 0x534af0 (cdecl, no arguments; ret 0): moves the index at 0xA0AD3C (set by DialogProc4) to the next row, clamps it to the
       rows of the three scroll phases, and sets the texts of controls 0x81D, 0x81E and 0x81C of dialog 0x11 from that row */
    static void CC_CDECL UpdateTexts();
    /* 0x534ae0 (cdecl, no arguments; the original is one ret byte, no effect): called when the scroll starts (DialogProc1, event 0) */
    static void CC_CDECL ScrollStart() {}
    /* 0x534cb0 (cdecl, no arguments; ret 0): one step of the scroll; see CStateCredits.cpp. */
    static void CC_CDECL Scroll();
};
static_assert(sizeof(CStateCredits::TextRow) == 0x10, "CStateCredits::TextRow is 0x10 bytes");
}
::game::states::menus::CStateCredits *CC_THISCALL S4R_CStateCredits_ctor(::game::states::menus::CStateCredits *self, int param);
::game::states::menus::CStateCredits *CC_THISCALL S4R_CStateCredits_DeletingDtor(::game::states::menus::CStateCredits *self, int flags);
void CC_THISCALL S4R_CStateCredits_dtor(::game::states::menus::CStateCredits *self);
bool CC_THISCALL S4R_CStateCredits_Run(::game::states::menus::CStateCredits *self);
bool CC_THISCALL S4R_CStateCredits_HandleEvent(::game::states::menus::CStateCredits *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateCredits_Open(::game::states::menus::CStateCredits *self);
bool CC_CDECL S4R_CStateCredits_DialogProc1(int event, int ctrl, int param); /* 0x534DE0 */
bool CC_CDECL S4R_CStateCredits_DialogProc2(int event, int ctrl, int param); /* 0x534A70 */
bool CC_CDECL S4R_CStateCredits_DialogProc3(int event, int ctrl, int param); /* 0x534A80 */
bool CC_CDECL S4R_CStateCredits_DialogProc4(int event, int ctrl, int param); /* 0x534A90 */
void CC_CDECL S4R_CStateCredits_UpdateTexts(); /* 0x534AF0 */
void CC_CDECL S4R_CStateCredits_Scroll(); /* 0x534CB0 */

#endif
