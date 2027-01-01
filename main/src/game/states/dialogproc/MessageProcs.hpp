/* MessageProcs.hpp - the message procedures of the in-game dialogs */
#pragma once

#include "msvc6.h"

/* the message procedures of five GUI dialogs (game/states/dialogproc/InGameMessageDialogs.cpp): 0x528320, 0x52F840, 0x5541F0, 0x568400, 0x55E150 */
bool  CC_CDECL    S4R_Building_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_CrushConfirm_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_GoodsMenu_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_JobOverview_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_BarDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedures of dialogs 0x2A (0x528760), 0x12 (0x52B210) and 0x14 (0x52CCC0), game/states/dialogproc/InGameMessageDialogs.cpp */
bool  CC_CDECL    S4R_VehicleCargo_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_WorkingArea_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Temple_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the in-game options dialog 0x26 (game/states/dialogproc/GameSettingsMessageProc.cpp): 0x5648B0 */
bool  CC_CDECL    S4R_GameSettings_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x1E (game/states/dialogproc/SpecialistMessageProc.cpp): 0x567D90 */
bool  CC_CDECL    S4R_Specialist_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0E, the building site panel (game/states/dialogproc/BuildingSiteMessageProc.cpp): 0x527C20 */
bool  CC_CDECL    S4R_BuildingSite_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Storage_MessageProc(int msg, int wParam, int lParam);  /* 0x529560: race panel (object type 4) */
bool  CC_CDECL    S4R_Trade_MessageProc(int msg, int wParam, int lParam);  /* 0x52A760: trade statistic panel (object type 5) */
bool  CC_CDECL    S4R_SoldierSelection_MessageProc(int msg, int wParam, int lParam);  /* 0x52D400: percent panel (object type 18) */
bool  CC_CDECL    S4R_TransportPriority_MessageProc(int msg, int wParam, int lParam);  /* 0x56CCD0: value panel (object type 33) */
/* the message procedures of dialog 0x2C (game/states/dialogproc/SpecialistSelectionMessageProc.cpp): 0x52DC30, and of dialog 0x29 (TransportMessageProc.cpp): 0x52ECC0 */
bool  CC_CDECL    S4R_SpecialistSelection_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Transport_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x16, the barracks statistic (game/states/dialogproc/BarracksMessageProc.cpp): 0x5271F0 */
bool  CC_CDECL    S4R_Barracks_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0D, the sub-panel of statistic type 28 sub type 4 (game/states/dialogproc/BuildMilitaryMessageProc.cpp): 0x559330 */
bool  CC_CDECL    S4R_BuildMilitary_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0A, the sub-panel of statistic type 28 sub type 2 (game/states/dialogproc/BuildMetalMessageProc.cpp): 0x557E30 */
bool  CC_CDECL    S4R_BuildMetal_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x2E, the sub-panel 0x0B of CGuiEventHandler::ReplaceSubPanel (game/states/dialogproc/WeaponProductionMessageProc.cpp): 0x5532D0 */
bool  CC_CDECL    S4R_WeaponProduction_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0C, the sub-panel 0x0C of kSubPanels in CGuiEventHandler_Panels.cpp (game/states/dialogproc/BuildTransportMessageProc.cpp): 0x55A680 */
bool  CC_CDECL    S4R_BuildTransport_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x09, the sub-panel of statistic type 28 sub type 0 (game/states/dialogproc/BuildBasicMessageProc.cpp): 0x554B10 */
bool  CC_CDECL    S4R_BuildBasic_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0B, the sub-panel of statistic type 28 sub type 1 (game/states/dialogproc/BuildFoodMessageProc.cpp): 0x555F30 */
bool  CC_CDECL    S4R_BuildFood_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the menu dialogs of a network game (game/states/dialogproc/NetworkMenuDialogMessageProc.cpp): 0x56D630 */
bool  CC_CDECL    S4R_NetworkMenuDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the menu dialogs of a local game (game/states/dialogproc/MenuDialogMessageProc.cpp): 0x562D60 */
bool  CC_CDECL    S4R_MenuDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the initial dialog 0 of the in-game GUI (game/states/dialogproc/MainMessageProc.cpp): 0x563590 */
bool  CC_CDECL    S4R_Main_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_StorageGoods_MessageProc(int msg, int wParam, int lParam); /* 0x54B4E0 (game/states/dialogproc/StorageGoodsMessageProc.cpp) */
void  CC_CDECL    S4R_Dialog32_Refresh(void); /* 0x54B260 (game/states/dialogproc/StorageGoodsMessageProc.cpp) */
