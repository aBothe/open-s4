/* addons/SStartScreens.hpp - the start screens' GUI set, loaded from "Menu\GUISetStartscreens.dat" */
#pragma once


namespace addons {
struct SStartScreens {
    /* 0x7B875C: the GUI set of the start screens (menu, video and add-on start screens); NULL when not loaded */
    static void *&GuiSet() { static void *value{}; return value; }
};
}
