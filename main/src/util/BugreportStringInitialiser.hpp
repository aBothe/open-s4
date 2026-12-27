/* util/BugreportStringInitialiser.hpp - the initialiser of the Bugreport message file name at 0x7B8E80 (the string whose
 * destructor is S4R_StaticString_4E9EB0 in StaticStrings.hpp).
 */
#ifndef S4R_UTIL_BUGREPORTSTRINGINITIALISER_HPP
#define S4R_UTIL_BUGREPORTSTRINGINITIALISER_HPP

#include "msvc6.h"

/* 0x4E9DC0 (thiscall, no stack arguments; ret 0): the string at 0x7B8E80 = "Bugreport\\Message.txt" */
void CC_THISCALL S4R_StaticStringInit_4E9DC0(void);

#endif
