/* game/GuiStrings.hpp - the constant strings of S4_Main.exe that the GUI and the statistics pass to wsprintf and SetText.
   The names are guesses from the uses (the strings are read from the exe's data, see the addresses). Namespace game. */
#ifndef S4R_GAME_GUISTRINGS_HPP
#define S4R_GAME_GUISTRINGS_HPP

#include "msvc6.h"

namespace game {

struct GuiStrings {
    /* 0x654EDC: the format "%s" (wsprintfA with a string argument) */
    static const char *PercentS() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00654EDC)); }
    /* 0x65D96C: the format "%d" (wsprintfA with a number argument) */
    static const char *PercentD() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0065D96C)); }
    /* 0x661570: the text "0" (a 4-byte string; the zero label of the GUI and the zero format of the statistics) */
    static const char *Zero() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00661570)); }
    /* 0x62CC10: the text " " (a one-byte string; the blank of the statistics labels and the word wrap of the menu items and the scroller) */
    static const char *Space() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0062CC10)); }
    /* 0x62CC14: the format "%u" */
    static const char *PercentU() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0062CC14)); }
    /* 0x66151C: the format "%u-%u" (the pair labels of the slot numbers) */
    static const char *NumberPair() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0066151C)); }
    /* 0x661574: the text "E", shown by the count labels for 100 and more */
    static const char *CountOverflow() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00661574)); }
};

} /* namespace game */

#endif
