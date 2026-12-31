/* ViewScaledValues.hpp - three functions that store a float product, truncated to an int, in a global of S4Editor.exe
 * (0x424F80, 0x425250, 0x426740; cdecl, no arguments). Each one multiplies a float constant of the exe by the factor at
 * 0x4455A0 and stores the truncated result. The names are guesses: the globals are only read by the original code. */
#ifndef S4E_VIEWS_VIEWSCALEDVALUES_HPP
#define S4E_VIEWS_VIEWSCALEDVALUES_HPP

#include <stdint.h>

namespace editor {
namespace views {

/* 0x424F80 (cdecl; ret): 0x48DB38 = (int)(float at 0x445C30 * float at 0x4455A0) */
void StoreScaledValueAt48DB38();

/* 0x425250 (cdecl; ret): 0x48DB40 = (int)(float at 0x445C38 * float at 0x4455A0) */
void StoreScaledValueAt48DB40();

/* 0x426740 (cdecl; ret): 0x48F58C = (int)(float at 0x4482A4 * float at 0x4455A0) */
void StoreScaledValueAt48F58C();

/* hook entries of the three functions above */
void S4R_StoreScaledValueAt48DB38();
void S4R_StoreScaledValueAt48DB40();
void S4R_StoreScaledValueAt48F58C();

} // namespace views
} // namespace editor

#endif
