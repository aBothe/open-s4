/* GuiDialogRecordTables.hpp - the record tables that the open handlers of the dialogs 0x35 and 0x36 fill: 0x54F720 (table
 * 0xA17B80, dialog 0x35) and 0x5505D0 (table 0xA17E80, dialog 0x36). Both are cdecl, no arguments, ret 0. Their result in eax is
 * not read by the callers (CGuiEventHandler_Dialog35.cpp and CGuiEventHandler_Dialog36.cpp). The records are written by absolute
 * address: no field of them is named yet. The branch is on the race of the local player (CPlayerManager::Info). */
#ifndef S4R_GUIDIALOGRECORDTABLES_HPP
#define S4R_GUIDIALOGRECORDTABLES_HPP

#include "msvc6.h"

/* 0x54F720 (cdecl, no arguments; ret 0): fills the 43 records of the table 0xA17B80 (16 bytes each) */
void CC_CDECL S4R_FillDialog35RecordTable();
/* 0x5505D0 (cdecl, no arguments; ret 0): fills the 43 records of the table 0xA17E80 (16 bytes each) */
void CC_CDECL S4R_FillDialog36RecordTable();

#endif
