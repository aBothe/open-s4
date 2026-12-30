/* msvc6/OutOfRangeError.hpp - thrown for a position behind the end of a string (std::out_of_range of MSVCP60's
 * std::_Xran). No handler names the type: only a catch (...) takes it. */
#ifndef S4R_MSVC6_OUTOFRANGEERROR_HPP
#define S4R_MSVC6_OUTOFRANGEERROR_HPP

namespace msvc6 {

class OutOfRangeError {};

/* Throws it. Not marked [[noreturn]] and defined in the .cpp: the callers keep their code behind the call, as they had
   behind the call of the import (tools\checkrets.py follows that code to the callers' returns). */
void ThrowOutOfRange();

}

#endif
