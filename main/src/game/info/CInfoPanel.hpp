/* game/info/CInfoPanel.hpp - the panel refresh functions of S4_Main.exe that write the values of a table into GUI controls.
   Guess: the class is named after its job; the dialogs (9, 0xA..0xD, 0x1A, 0x4D) and the tables are not named by the game. */
#ifndef S4R_CINFOPANEL_HPP
#define S4R_CINFOPANEL_HPP

#include "msvc6.h"

namespace game::info {

class CInfoPanel {
public:
    /* +0x793FC0 (guess): a table of 16-byte records; bytes +0, +1 and +2 of a record are read as signed values. */
    static constexpr uint32_t kRecordTable = 0x00793FC0;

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

#endif
