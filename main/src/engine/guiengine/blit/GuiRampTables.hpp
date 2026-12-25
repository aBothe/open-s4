/* GuiRampTables.hpp - the three colour ramp tables of GuiEngine2, filled by BuildRampTables (0x18801000) and read by the
 * blitters' asm (C names for that). */
#ifndef S4R_GUI_GUIRAMPTABLES_HPP
#define S4R_GUI_GUIRAMPTABLES_HPP

#include <stdint.h>

extern "C" {
extern uint8_t S4RGui_RampTable32[32]; /* 0x1880B780: min(i + 2i/5, 31) */
extern uint8_t S4RGui_RampTable64[64]; /* 0x1880B740: min(i + 2i/5, 63) */
extern uint8_t S4RGui_RampTable96[96]; /* 0x1880B648: i / 3 */
}

#endif
