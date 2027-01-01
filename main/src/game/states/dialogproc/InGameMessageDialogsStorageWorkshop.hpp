/* game/states/dialogproc/InGameMessageDialogsStorageWorkshop.hpp - the message procedures of three GUI dialogs (0x52E300, 0x52C460, 0x52BAA0;
   see InGameMessageDialogsStorageWorkshop.cpp). Free functions, cdecl: (msg, wParam, lParam). */
#pragma once

#include "msvc6.h"

/* 0x52E300 (cdecl; dialog 0x17, the storage statistic): see the .cpp. Returns false without the event engine, else true. */
bool CC_CDECL S4R_StorageStatistic_MessageProc(int msg, int wParam, int lParam);

/* 0x52C460 (cdecl; dialog 0x18, the workshop): see the .cpp. Returns false without the event engine, else true. */
bool CC_CDECL S4R_Workshop_MessageProc(int msg, int wParam, int lParam);

/* 0x52BAA0 (cdecl; dialog 0x13, the vehicle panel): see the .cpp. Returns false without the event engine, else true. */
bool CC_CDECL S4R_WorkUpBuilding_MessageProc(int msg, int wParam, int lParam);
