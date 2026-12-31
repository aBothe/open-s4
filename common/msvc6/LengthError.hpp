/* msvc6/LengthError.hpp - thrown when a string would grow past its greatest length (std::length_error of MSVCP60's
 * std::_Xlen). No handler names the type: only a catch (...) takes it. */
#pragma once

namespace msvc6 {

class LengthError {};

/* Throws it. Not marked [[noreturn]] and defined in the .cpp: the callers keep their code behind the call, as they had
   behind the call of the import (tools\checkrets.py follows that code to the callers' returns). */
void ThrowLengthError();

}
