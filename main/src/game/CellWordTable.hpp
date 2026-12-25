/* game/CellWordTable.hpp - the lookup of two word tables of S4_Main.exe at 0x731EF8 and 0x731F14/0x731F18 (0x508E00).
 * Names are guesses from the code (the original has no symbols): the index is 3 * (col + 6 * row), the two rows of
 * the table are read by the flag. The address of the function is in the comment.
 */
#ifndef S4R_GAME_CELLWORDTABLE_HPP
#define S4R_GAME_CELLWORDTABLE_HPP

#include "msvc6.h"

/* 0x508E00 (cdecl, three stack arguments, ret 0): LookupCellWord. With flag 0 the result is the word of table 0x731EF8 at
   3 * (col + 6 * row) + 15 plus the word of table 0x731F18 at 3 * (col + 6 * row); otherwise the word of table 0x731F14 at
   3 * (col + 6 * row) + flag. Each word is zero-extended. */
uint32_t CC_CDECL S4R_LookupCellWord(uint32_t row, uint32_t col, uint32_t flag);

#endif
