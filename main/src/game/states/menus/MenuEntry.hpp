/* MenuEntry.hpp - an entry of the main menu table */
#pragma once

#include "msvc6.h"

/* Main screen menu table built by S4R_BuildMainScreen: [button row][add-on combination] */
namespace game::states {
struct MenuEntry { int command; int textId; uint8_t visible; uint8_t pad[3]; };
}
