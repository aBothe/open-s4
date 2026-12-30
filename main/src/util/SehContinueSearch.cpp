/* util/SehContinueSearch.cpp - the exception handler of the transliterated functions that set up their own exception frame.
 * The original handlers destroy what the function had built and lie in the code of S4_Main.exe; this one only passes the
 * exception on, so a throw through such a function leaks. Named by the inline assembly only: _S4R_SehContinueSearch. */
#include <windows.h>

extern "C" __attribute__((used)) EXCEPTION_DISPOSITION __cdecl S4R_SehContinueSearch(EXCEPTION_RECORD *, void *, CONTEXT *,
                                                                                  void *)
{
    return ExceptionContinueSearch;
}
__asm__(".safeseh _S4R_SehContinueSearch");
