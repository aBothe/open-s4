/**
 * @file GuiSound.cpp
 * @brief -
 * @details
 *   the GUI sound of the menus (0x57D390), which asks the sound object at 0xA31BF8 for a sound; its player (0x59BAB0) stays original
 */

/*
 * GuiSound.cpp - 0x57D390, called by the menus (e.g. on a button click) with 0x41B and a flag. The object at 0xA31BF8 is
 * the CGameHost (its only writer is the CGameHost constructor), so the call hands a message to the host's send target
 * and does nothing without a network game. The name PlayGuiSound is from the earlier reading as a sound call.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "CInputProcessor.hpp"
#include "game/net/CGameHost.hpp"

/* 0x57d390 (callers: the save list, the briefing and the main menu). The target of 0x59BAB0 (S4R_ListDispatch) is
 * the host's sendTarget (+0x0C). */
void CC_CDECL S4R_PlayGuiSound(int sound, int flag)
{
    game::net::CGameHost *const host = game::net::CGameHost::Current();
    if (host == NULL)
        return;
    S4R_ListDispatch(host->sendTarget, static_cast<uint32_t>(sound), static_cast<uint32_t>(flag));
}
