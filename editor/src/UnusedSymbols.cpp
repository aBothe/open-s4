/* Symbols that the runtime the DLL links does not define. */

/* referenced by every object with floating point; the MinGW runtime the DLL links does not define it */
extern "C" int _fltused = 0;

/* The string errors of msvc6_string.cpp (a length past what a string can hold): the game throws them, the DLL has no
   exception support for them and stops. */
namespace msvc6 {
void ThrowLengthError() { __builtin_trap(); }
void ThrowOutOfRange() { __builtin_trap(); }
}
