/* engine/EvnEventType.hpp - the ids of CEvn_Event::type (engine/IEventEngine.hpp), named from the senders, the handlers and the
 * trace strings in main\src. The field stays unsigned; the enumerators have the values of the original, so comparisons and
 * switches on the field compile unchanged. A name marked "guess" says what the code around the sender or handler suggests; the
 * id's meaning is not settled by the code that shows it. Ids that are not listed here are still plain numbers in the code. */
#ifndef S4R_EVNEVENTTYPE_HPP
#define S4R_EVNEVENTTYPE_HPP

namespace engine {
struct EvnEventType {
    enum : unsigned {
        /* 0..0x16, 0x6E, 0x75: the window messages, translated by RebuiltEventEngine::WindowProcedure (0x1840100A; the
         * message is named in each comment). They reach GuiEngine2_EventProc. */
        kMenuCommand = 0x00,       /* WM_COMMAND */
        kWindowMoved = 0x02,       /* WM_MOVE */
        kWindowSized = 0x03,       /* WM_SIZE */
        kWindowDestroyed = 0x04,   /* WM_DESTROY */
        kMouseMove = 0x05,         /* WM_MOUSEMOVE */
        kNcMouseMove = 0x06,       /* WM_NCMOUSEMOVE */
        kLeftButtonDown = 0x07,    /* WM_LBUTTONDOWN */
        kLeftButtonUp = 0x08,      /* WM_LBUTTONUP */
        kRightButtonDown = 0x09,   /* WM_RBUTTONDOWN */
        kRightButtonUp = 0x0A,     /* WM_RBUTTONUP */
        kKeyDown = 0x0B,           /* WM_KEYDOWN */
        kSysKeyDown = 0x0C,        /* WM_SYSKEYDOWN */
        kChar = 0x0D,              /* WM_CHAR */
        kMouseWheel = 0x0E,        /* WM_MOUSEWHEEL */
        kKeyUp = 0x14,             /* WM_KEYUP */
        kActivateApp = 0x16,       /* WM_ACTIVATEAPP */
        kKillFocus = 0x6E,         /* WM_KILLFOCUS */
        kWindowClose = 0x75,       /* WM_CLOSE */

        /* 0x15: the tick of the event engine. CTextMsgHandler::HandleEvent ages the message line every 20th tick. */
        kTick = 0x15,
        /* 0x1771: activates message number wParam (CTextMsgHandler::HandleEvent, Activate). */
        kMessageActivate = 0x1771,
        /* 0x1773: refreshes the message line (CTextMsgHandler::HandleEvent calls Refresh(0, 0); CGuiEventHandler sends it after the menu
         * is reopened, CGuiEventHandler.cpp:371-379). */
        kMessageRefresh = 0x1773,
        /* 0x1774: purges the unclassified messages (CTextMsgHandler::HandleEvent, PurgeUnclassified). */
        kMessagePurgeUnclassified = 0x1774,
        /* 0x27: the panel is closed. CGuiEventHandler::OnPanelClosed (guess from the name); CStateGame_Run sends it on the game start. */
        kPanelClosed = 0x27,

        /* 0x1389..0x13BC: game commands (CEvn_Logic) that CNetInputProcessor::Process dispatches on their type. */
        /* 0x1389: the working area goes to the tile of the first selected id. Trace string ChangeWorkingAreaTo (CInputProcessor.hpp);
         * CEcoManager sends it with (y << 16) + x as lParam. */
        kChangeWorkingArea = 0x1389,
        /* 0x138A: a building is removed. Trace of CNetInputProcessor slot 1 (Demolish); CEcoManager::kDestroyBuildingEventId posts it
         * for DestroyBuilding; CBuilding::Demolish names the command. */
        kDestroyBuilding = 0x138A,
        /* 0x138B: the building's status is switched. Trace string SwitchBuildingStatus (CInputProcessor.hpp); CEcoManager::kSwitchBuildingEventId. */
        kSwitchBuildingStatus = 0x138B,
        /* 0x13A1: a building is placed. SendPlaceBuilding (CInputProcessor.hpp, guess from the name); CEcoManager::kConstructBuildingEventId
         * (ConstructBuilding). */
        kConstructBuilding = 0x13A1,
        /* 0x13A9: a produce order. Trace string SendProduceOrder (CInputProcessor.hpp). */
        kProduceOrder = 0x13A9,
        /* 0x13B7: a specialist is recruited. Trace string RecruteSpecialist (CInputProcessor.hpp; the spelling is the trace's);
         * CInputProcessor::SendRecruitSpecialist sends it; CDarkTempleRole.cpp:434 says "command 0x13B7". */
        kRecruitSpecialist = 0x13B7,
        /* 0x138D: trade destination (guess from CInputProcessor::SendTradeDestination, which sends it with the building pairs). */
        kTradeDestination = 0x138D,
        /* 0x138E: trade amount (guess from CInputProcessor::SendTradeAmount). */
        kTradeAmount = 0x138E,
        /* 0x1396: move order (guess from CInputProcessor::SendMoveOrder, which sends the selection copy with it). */
        kMoveOrder = 0x1396,
        /* 0x139D: dismiss specialists (guess from CInputProcessor::SendDismissSpecialists, which sends a copy of the selection). */
        kDismissSpecialists = 0x139D,
        /* 0x13A4: supply priorities (CEcoSector_Priority.cpp:6 "the commands 0x13A4 (supply) and 0x13A5 (transport)"). */
        kSupplyPriorities = 0x13A4,
        /* 0x13A5: transport priority (CEcoSector_Priority.cpp; CInputProcessor::SendTransportPriority). */
        kTransportPriority = 0x13A5,
        /* 0x13A6: cancel a workshop vehicle (guess from CInputProcessor::SendCancelWorkshopVehicle). */
        kCancelWorkshopVehicle = 0x13A6,
        /* 0x13B0: workshop order (guess from CInputProcessor::SendWorkshopOrder). */
        kWorkshopOrder = 0x13B0,
        /* 0x13B1: store group (guess from CInputProcessor::SendStoreGroup, which sends the list of ids with it). */
        kStoreGroup = 0x13B1,
        /* 0x13B4: storage acceptance (CStorageBuildingRole.cpp:568 "command 0x13B4"; guess from the name SendStorageAcceptance). */
        kStorageAcceptance = 0x13B4,
        /* 0x13B8: cast a spell (guess from CInputProcessor::SendCastSpell). */
        kCastSpell = 0x13B8,
        /* 0x13B9: destroy vehicles (guess from CInputProcessor::SendDestroyVehicles, one command per selected id). */
        kDestroyVehicles = 0x13B9,

        /* 0x1391: a vehicle unloads. CInputProcessor sends one per selected id for kPanelUnload; CNetInputProcessor calls the
         * vehicle's slot 38. */
        kUnloadVehicle = 0x1391,

        /* 0x191..0x1E8: the commands of the in-game GUI to CInputProcessor (CEvn_Logic). The three of the ship panel (dialog 0x2A): */
        /* 0x1A1: unload the selection (SendOrder1391ForEach). */
        kPanelUnload = 0x1A1,
        /* 0x1A6: back to the overview of the selected vehicles (SendEvent260AndRegister). */
        kPanelVehicleOverview = 0x1A6,
        /* 0x1AB: select the next vehicle of the same type (SelectNextVehicle). */
        kPanelNextVehicle = 0x1AB,

        /* 0x259..0x27A: the GUI and selection messages (CGuiEventHandler::HandleEvent and its senders). */
        /* 0x259: the selection is reset; the handler resets the panel buttons (ResetPanelButtons). Sent by NotifySelectionReset
         * and BeginBoxSelection after 0x260 (guess: the name of the reset is from the handler). */
        kSelectionReset = 0x259,
        /* 0x25A: open the panel of an info record. Sent with the record as lParam when the flag is clear (CMineRole, CStorageBuildingRole,
         * CFarmBuildingRole and about 25 other senders); the handler clears the panel flag and opens the
         * panel (OpenTypePanel). */
        kInfoPanelOpen = 0x25A,
        /* 0x25B: the selection is cleared (guess). EmptySelection and the quit dialog's "No" (CMD_QUIT_NO_1) send it; the handler clears
         * the panel flag and refreshes the panel (RefreshPanel). */
        kSelectionCleared = 0x25B,
        /* 0x25C: refresh the open panel from an info record. The counterpart of 0x25A: sent when the flag is set; the handler calls Call5618F0
         * when the panel is open. */
        kInfoPanelRefresh = 0x25C,
        /* 0x25D: the zoom changed. CStateGame_View (event 0x25D, lParam the zoom as a fraction); CStateGame ZoomUp and ZoomDown send it;
         * the handler moves the slider (SetSliderPosition). */
        kZoom = 0x25D,
        /* 0x25E: refresh the sub panel from an info record (guess). CWorkshopBuildingRole, CGroupMgr (SendSideBarEvent) and
         * CStorageBuildingRole send it when the flag is set; the handler calls Call5618F0 when a sub dialog is open. */
        kInfoSubPanelRefresh = 0x25E,
        /* 0x25F: open the sub panel of an info record (guess). The counterpart of 0x25E; the handler calls ReplaceSubPanel. */
        kInfoSubPanelOpen = 0x25F,
        /* 0x260: the sub dialog is closed. The handler closes subDialog; CInputProcessor sends it in NotifySelectionReset and
         * DispatchSelectedKind before the reset. */
        kCloseSubDialog = 0x260,
        /* 0x261: a notice is shown. The handler's ShowNotice (wParam is the text id); CStateGame_Input sends it with 1 and 0. */
        kShowNotice = 0x261,
        /* 0x263: the menu text is set. The handler's SetMenuText (wParam the text id, lParam picks the control). */
        kSetMenuText = 0x263,
        /* 0x264: adds the menu item (lParam, wParam) and shows the menu's last row (CGuiEventHandler::MenuMessage, CMenuItemList::Add).
         * The handler plays sound 5 first and, with no menu open, opens the bar/menu instead (guess from HandleEvent's OnBarClick). */
        kMenuAddItem = 0x264,
        /* 0x265: adds the menu item like 0x264 (MenuMessage), without the sound; the handler calls OnBarClick directly (guess). */
        kMenuAddItemQuiet = 0x265,
        /* 0x266: the menu item at wParam is removed (CMenuItemList::RemoveAt); the handler then leaves the menu. */
        kMenuRemoveItem = 0x266,
        /* 0x267: the message line is refreshed with its texts (CTextMsgHandler::Refresh; the texts and classes are in an array).
         * The menu handler reads it as a list reset (MenuMessage). */
        kMessageLineRefresh = 0x267,
        /* 0x268: the message line is refreshed in the popup mode, when every message pops up (CTextMsgHandler, PopupAllMsgs or force). */
        kMessageLinePopup = 0x268,
        /* 0x269: the menu is opened (RequestMenu, ShowMenu). CMD_QUIT_NO_2 sends it after the quit dialog's "No". */
        kOpenMenu = 0x269,
        /* 0x26A: the menu is closed and the bar is shown (guess from the handler: the menu dialog is closed, the bar dialog opened). */
        kMenuToBar = 0x26A,
        /* 0x26B: the panel is opened with its data (guess from CStateGame_Input: "panel commands 0x26b (open)"). The handler only acts when
         * the panel flag is set. */
        kPanelOpen = 0x26B,
        /* 0x26C: the panel is refreshed with its data (guess from CStateGame_Input: "0x26c (refresh)"); the handler sets the panel flag. */
        kPanelRefresh = 0x26C,
        /* 0x26D: the panel is released (CGuiEventHandler::ReleasePanel). */
        kReleasePanel = 0x26D,
        /* 0x26E: the tooltip is shown at the position in wParam, or closed (CGuiEventHandler::OnTooltip, network game). */
        kTooltip = 0x26E,
        /* 0x26F: the menu buttons are selected from the flags in wParam (SelectMenuButtons; CStateGame_Run sends it with 7). */
        kSelectMenuButtons = 0x26F,
        /* 0x272: the screen rectangle changed; wParam points to it (CGameStateHandler_Render, CGuiEventHandler copies it to screen[]). */
        kScreenRect = 0x272,
        /* 0x273: the wait dialog is opened (CGuiEventHandler: WAIT_DIALOG). */
        kWaitOpen = 0x273,
        /* 0x274: the wait dialog is closed. */
        kWaitClose = 0x274,
        /* 0x277: the statistics are updated (guess): CStatisticArchive::Tick sends it after the counters advance; the handler draws the
         * statistic panels (DrawPanel1C, DrawPanel4B, DrawPanel4C). */
        kStatisticsUpdate = 0x277,
        /* 0x278 and 0x279/0x27A are not named: 0x278 selects a control of dialog 4 (no meaning shown); 0x279 and 0x27A are message
         * line refreshes like 0x267 and 0x268 for certain texts (their meaning is not shown). */
    };
};
}

#endif
