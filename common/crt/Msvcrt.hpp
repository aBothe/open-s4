/* crt/Msvcrt.hpp - the functions of MSVCRT.DLL whose behaviour the game relies on and the Universal CRT does not
 * reproduce, written again. Everything else of the C runtime is called in the UCRT directly (msvc6_crt.h).
 * Standalone: no header of the program is included, so these files can be built into a comparison program that
 * loads msvcrt.dll. */
#ifndef S4R_CRT_MSVCRT_HPP
#define S4R_CRT_MSVCRT_HPP

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

namespace crt {

typedef int(__cdecl *CompareFunction)(const void *, const void *);

/* qsort and bsearch as msvcrt.dll runs them: elements that compare equal end up (and are found) as there */
void __cdecl QuickSort(void *base, size_t count, size_t width, CompareFunction compare);
void *__cdecl BinarySearch(const void *key, const void *base, size_t count, size_t width, CompareFunction compare);

/* the printf family of msvcrt.dll: three exponent digits, %s is wide in a wide format, "-1 and no terminator" for a
 * truncated _snprintf */
int __cdecl Sprintf(char *out, const char *format, ...);
int __cdecl Vsprintf(char *out, const char *format, va_list arguments);
int __cdecl Snprintf(char *out, size_t count, const char *format, ...) __asm__("_S4R_Snprintf"); /* named for inline assembly */
int __cdecl Vsnprintf(char *out, size_t count, const char *format, va_list arguments);
int __cdecl Swprintf(wchar_t *out, const wchar_t *format, ...);

/* atoi of msvcrt.dll wraps on overflow, atof reads 'd' exponents and no hexadecimal, "inf" or "nan", and strtoul
 * returns 1 for a negative number that does not fit */
int __cdecl Atoi(const char *text);
double __cdecl Atof(const char *text);
unsigned long __cdecl StringToUnsignedLong(const char *text, char **end, int base);

/* msvcrt's comparisons of byte strings return -1, 0 or 1; the UCRT's return a difference */
int __cdecl CompareNoCase(const char *first, const char *second);
int __cdecl CompareNoCaseCount(const char *first, const char *second, size_t count);

/* msvcrt's operator new: malloc, and while that fails the new handler; null when there is none or it gives up */
void *__cdecl OperatorNew(size_t bytes) __asm__("_S4R_OperatorNew"); /* named for inline assembly */

/* msvcrt's _onexit list and exit: what AtExit registered runs last-first before the UCRT's own exit processing */
int __cdecl AtExit(void(__cdecl *function)(void));
void __cdecl Exit(int code); /* does not return; not marked so: tools/checkrets.py reads the code after its calls */

/* fopen as msvcrt read the mode text */
FILE *__cdecl OpenFile(const char *name, const char *mode);

} /* namespace crt */

/* msvcrt's _ftol for inline assembly: truncates st(0) to a 64-bit integer in edx:eax and pops it */
extern "C" void S4R_Ftol(void);
/* x87 convention of _CIpow: st(1)^st(0); the exponent is an integer of at least 2 */
extern "C" void S4R_CIpowInteger(void);

#endif
