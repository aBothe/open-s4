/* game/GuiRefreshRaceRows.hpp - GUI refresh of dialog 0x10: the race header (image, type text, count texts, select control) and twenty
   row controls (ten left, ten right) whose kind bytes pick the images, tooltips, sliders and visibility. A free function. */
#ifndef S4R_GUIREFRESHRACEROWS_HPP
#define S4R_GUIREFRESHRACEROWS_HPP

#include "msvc6.h"

namespace game::racerows {
/* the busy flag of the refresh (0xA094DC) */
inline uint8_t &RowsBusyFlag() { static uint8_t value{}; return value; }
/* the race shown: the record of the race in the race records, and the first argument of the two helpers (0xA094E0) */
inline int32_t &RaceIndex() { static int32_t value{}; return value; }
}

/* 0x528AC0 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the busy flag 0xA094DC is set,
   the header of dialog 0x10 is refreshed for the race at 0xA094E0 and the type byte 0x794258 (image 0x3D0 with the image helper 0x5706B0,
   text 0x3CD with 0x571A90, count text 0x3CE as "%u" of the byte 0x794260, the text "+%u" of the byte 0x79425F on control 0x3CF when that
   byte is above 0, else control 0x3CF is hidden), control 0x3CC is selected when the byte 0x79425C is 0 and shown with the byte 0x79425B.
   Then the twenty rows are applied in order, left (row k) and right (row k + 10) for k = 0..9; the busy flag is cleared. */
void CC_CDECL S4R_RefreshRaceRows(void);

#endif
