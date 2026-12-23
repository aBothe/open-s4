/**
 * @file GuiSound.cpp
 * @brief -
 * @details
 *   the GUI sound of the menus (0x57D390), which asks the sound object at 0xA31BF8 for a sound; its player (0x59BAB0) stays original
 */

/*
 * GuiSound.cpp - the sound of the menus: the GUI sound object at 0xA31BF8 (guessed from its use: the menus
 * ask it for the sound 0x41B with a flag, e.g. the click on a button; its player is the original 0x59BAB0).
 */
#include "s4.h"
#include "CInputProcessor.hpp"

/* the GUI sound object of the original (0xA31BF8); its player is at +0x0C */
#define g_guiSoundObject        GAME_VAR(char *, 0x00A31BF8)

/* 0x57d390 - play a GUI sound of the object at g_guiSoundObject (callers: the save list, the briefing and the
 * main menu, with sound 0x41B and flag 0 or 1). The player (0x59BAB0, S4R_ListDispatch, a method of the sub object at +0x0C)
 * is the rebuilt dispatch; it is the sound engine's player, outside this group. */
void CC_CDECL S4R_PlayGuiSound(int sound, int flag)
{
    if (g_guiSoundObject == NULL)
        return;
    void *player = *(void **)(g_guiSoundObject + 0x0C);
    S4R_ListDispatch(player, static_cast<uint32_t>(sound), static_cast<uint32_t>(flag));
}
