/* game/info/CInfoPanel.hpp - the panel refresh functions of S4_Main.exe that write the values of a table into GUI controls.
   Guess: the class is named after its job; the dialogs (9, 0xA..0xD, 0x1A, 0x4D) and the tables are not named by the game. */
#ifndef S4R_CINFOPANEL_HPP
#define S4R_CINFOPANEL_HPP

#include "game/info/SBuildingMenu.hpp"
#include "game/info/CGoodDistributionInfo.hpp"
#include "game/info/CEconomyGameInfo.hpp"
#include "msvc6.h"

namespace game::info {

class CInfoPanel {
public:
    /* 0x007943A0: the count of the entries (signed), read on every pass of the info panel */
    static int32_t &EntryCount() { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0x8u)); }
    /* 0x007943A8 + 8i: the kind of entry i (the first dword of its pair; the low word goes into the event 0x13A4) */
    static int32_t &EntryKind(uint32_t index) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0x10u) + 8u * index); }
    /* 0x007943AC + 8i: the value of entry i (the second dword of its pair; the slider of the entry shows it) */
    static int32_t &EntryValue(uint32_t index) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0x14u) + 8u * index); }
    /* +0x793FC0 (guess): a table of 16-byte records; bytes +0, +1 and +2 of a record are read as signed values. */
    static inline const uint32_t kRecordTable = (reinterpret_cast<uintptr_t>(&::game::info::SBuildingMenu::s_instance) + 0x18u);

    /* 0x554A50, 0x555E70, 0x557D70, 0x559270, 0x55A5C0 all call this (cdecl, index and blank as the arguments of their thunks):
       three signed bytes of record 'index' (all zero when blank is set) are written as "%u" into the controls
       firstCtrl, firstCtrl + 1 and firstCtrl + 2 of the dialog. */
    static void SetRowText(int32_t index, uint8_t blank, int32_t dialog, int32_t firstCtrl);

    /* 0x55D700 (cdecl, no arguments; ret): for each entry of the count at 0x7943A0 (re-read every pass): the slider of control
       table66173C[i] in dialog 0x1A is read, clamped to 0 when negative, kept in 0xA1823C[i] and shown as "%u%%" in control
       table661728[i]. */
    static void RefreshSliders();

    /* 0x55D990 (cdecl, no arguments; ret): when the pointer at 0xA32A3C is set, the five images of dialog 0x1A (controls
       table66173C[i], images 0x11F and 0x151) are set, 0xA1823C[i] is cleared, then control 0x308 is selected. */
    static void RefreshImages();

    /* 0x55CB60 (cdecl, no arguments; ret): when the pointer at 0xA32A3C is set, control 0x286 of dialog 0x4D gets the text 0x7FA
       of the text table, and controls 0x29E and 0x29F get the fixed buffers 0x661720 and 0x66171C. */
    static void RefreshTexts();

    /* 0x55CBC0 (cdecl, no arguments; ret): seven rows of dialog 0x4D. Row k: the record at 0x7949B8 + 12k holds (stat index, firstValue,
       secondValue); the record at 0x6019F4 + 12k holds (ctrlA, ctrlB, image control). ctrlA gets font 1 when A > B, else 2; ctrlB gets font 1
       when A < B, else 2. Both get their value as "%u"; the image control gets the image of 0x572190(index)
       with image2 0, and the tooltip ids of the index (the first two dwords of its 20-byte record at 0x6016A4) on it. */
    static void RefreshCountRows();

    /* the record of row k of RefreshCountRows at 0x6019F4 + 12k (guess from the use: the two text controls of the values and the
       image control); the names are guesses */
    struct CountRowControls {
        int32_t ctrlA;     /* +0: gets the value A */
        int32_t ctrlB;     /* +4: gets the value B */
        int32_t imageCtrl; /* +8: gets the image */

        /* seven records of three dwords (ctrlA, ctrlB, imageCtrl), generated from the exe: the loop of RefreshCountRows runs k = 0..6 */
        /* 0x6019F4: the count row controls, generated */
        static constexpr int32_t kRecords[21] = {
            0x0289, 0x0290, 0x0297, 0x028A, 0x0291, 0x0298,
            0x028B, 0x0292, 0x0299, 0x028C, 0x0293, 0x029A,
            0x028D, 0x0294, 0x029B, 0x028E, 0x0295, 0x029C,
            0x028F, 0x0296, 0x029D,
        };
        static const CountRowControls &At(int32_t k) { return reinterpret_cast<const CountRowControls *>(kRecords)[k]; }
    };
    /* the value row k of the seven count rows at 0x7949B8 + 12k: the stat index, value A and value B (the names are guesses from the reads) */
    struct CountRow {
        int32_t index;  /* +0: the stat index (the first word) */
        int32_t firstValue; /* +4 */
        int32_t secondValue; /* +8 */
        static CountRow &At(int32_t k) { return reinterpret_cast<CountRow *>((reinterpret_cast<uintptr_t>(&::game::info::CEconomyGameInfo::s_instance) + 0x8u))[k]; }
    };
    static_assert(sizeof(CountRow) == 12, "CountRow is a 12-byte row");
    static_assert(offsetof(CountRow, secondValue) == 8, "CountRow::secondValue");
    static_assert(sizeof(CountRowControls) == 12, "CountRowControls is a 12-byte row");
    static_assert(offsetof(CountRowControls, imageCtrl) == 8, "CountRowControls::imageCtrl");

    /* 0x55CD00 (GuiDialogProc of dialog 0x4D, cdecl, three arguments: event, control, param; ret; returns al): false when the event engine
       (0xA32A10) does not exist. Events above 9 return true. 0 (open): RefreshTexts and RefreshCountRows. 1 (hover): GuiSound 1 when bit
       16 of the control is set, else 0. 8: the plain tooltip of the text id param (-1: empty). 9: the ext tooltip. Others: true. */
    static bool DialogProc(int32_t event, int32_t ctrl, int32_t param);
};

} /* namespace game::info */

/* the hook entry points; the original addresses are in the comments (cdecl: the caller pops the arguments) */
void CC_CDECL S4R_CInfoPanel_RowDialog9(int32_t index, uint8_t blank);   /* 0x554A50 */
void CC_CDECL S4R_CInfoPanel_RowDialog11(int32_t index, uint8_t blank);  /* 0x555E70 */
void CC_CDECL S4R_CInfoPanel_RowDialog10(int32_t index, uint8_t blank);  /* 0x557D70 */
void CC_CDECL S4R_CInfoPanel_RowDialog13(int32_t index, uint8_t blank);  /* 0x559270 */
void CC_CDECL S4R_CInfoPanel_RowDialog12(int32_t index, uint8_t blank);  /* 0x55A5C0 */
void CC_CDECL S4R_CInfoPanel_RefreshSliders();                           /* 0x55D700 */
void CC_CDECL S4R_CInfoPanel_RefreshImages();                            /* 0x55D990 */
void CC_CDECL S4R_CInfoPanel_RefreshTexts();                             /* 0x55CB60 */
void CC_CDECL S4R_CInfoPanel_RefreshCountRows();                         /* 0x55CBC0 */
bool CC_CDECL S4R_CInfoPanel_DialogProc(int32_t event, int32_t ctrl, int32_t param); /* 0x55CD00 */
/* 0x55D9F0 (cdecl; msg, wParam, lParam; returns false only without the event engine): the message procedure of dialog 0x1A, the info
   panel (CGuiEventHandler_InfoPanel.cpp). Opened by the panel table of CGuiEventHandler_Panels.cpp (type 34). */
bool CC_CDECL S4R_Dialog1A_MessageProc(int msg, int wParam, int lParam);

#endif
