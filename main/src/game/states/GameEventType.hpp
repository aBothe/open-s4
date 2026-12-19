/* game/states/GameEventType.hpp - GameEventType, the message numbers CStateGame::HandleEvent switches on (ev->type)
 *
 * The values are the CEvn_Event types of the running game, as the switch in CStateGame_Input.cpp reads them. The names
 * are guesses from the handler each case calls (OnLeftDown, OnChatText, ...); the values 0x191-0x1E8 and 0x1389-0x13BC
 * are not listed here, they go to the GUI controller as ranges. Rename an entry when its meaning is known.
 */
#ifndef S4R_GAME_STATES_GAMEEVENTTYPE_HPP
#define S4R_GAME_STATES_GAMEEVENTTYPE_HPP

#include "msvc6.h"

namespace game::states::game {

enum class GameEventType : unsigned {
    ResetView        = 0x03, /* ResetViewRect; the event is not handled */
    MouseMove        = 0x05,
    LeftButtonDown   = 0x07,
    LeftButtonUp     = 0x08,
    RightButtonDown  = 0x09,
    RightButtonUp    = 0x0A,
    KeyDown          = 0x0B,
    Char             = 0x0D,
    Wheel            = 0x0E,
    Zoom             = 0x12,
    CenterView       = 0x13, /* CenterOn(x = lParam, y = wParam) */
    Tab              = 0x14,
    EndGame          = 0x17, /* CStateGame::Run ends the game with the next tick */
    OptionsFill      = 0x1A,
    PanelButton1B    = 0x1B, /* PanelMessage ids differ per case */
    PanelButton1C    = 0x1C,
    PanelButton1D    = 0x1D,
    PanelButton1E    = 0x1E,
    PanelSetting     = 0x1F,
    ApplyAllOptions  = 0x20,
    ApplyOptions     = 0x21,
    ApplyOptionsMsgs = 0x22,
    ApplyOptionsFill = 0x23,
    ChatRecipients   = 0x24,
    ChatLeave        = 0x25,
    ChatText         = 0x26,
    Save             = 0x28,
    SaveGame         = 0x29,
    NoOp2A           = 0x2A, /* handled, nothing done */
    GameResult       = 0x37, /* EVENT_GAME_RESULT */
    PlayerLeft       = 0x38,
    AITakesOver      = 0x39,
    ClassMask        = 0x6A,
    ShowMessage      = 0x6E,
    SessionDropPlayer = 0xFA2,
    SessionRandomSync = 0xFA3,
    ChatReceived     = 0xFA5,
    SessionUpdateSync = 0xFA6,
    SessionTimeAdjust = 0xFA7,
    SessionSaveGame  = 0xFA8,
    SessionPlayerAddress = 0xFA9,
};
static_assert(sizeof(GameEventType) == sizeof(unsigned), "the event type is one dword, as CEvn_Event::type");

}

#endif
