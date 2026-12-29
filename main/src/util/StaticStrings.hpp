/* StaticStrings.hpp - the atexit destructors of the game's global std::string objects (one per global, no class).
 *
 * Each destructor releases one MsvcString at a fixed address with the release of the original (msvc6::MsvcString::ReleaseShared,
 * the inlined code at 0x4961E0). Those with a guard byte run once: bit `bit` of the guard byte is set first, and a second call
 * returns at once. The owners of the globals are not known (the objects are guesses by address), so the thunks are named by
 * their destructor address (S4R_StaticString_<address>).
 */
#ifndef S4R_UTIL_STATICSTRINGS_HPP
#define S4R_UTIL_STATICSTRINGS_HPP

#include "msvc6.h"

namespace util {

/* the report file name "Bugreport\Message.txt" (0x7B8E80) */
inline msvc6::MsvcString &BugreportFileNameString()
{
    alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{};
    return reinterpret_cast<msvc6::MsvcString &>(storage);
}

/* "Snd\Campaign\ao_picture%1i.mp3" (0xA0A520): the speech file of an add-on campaign picture */
inline msvc6::MsvcString &AddOnPictureSpeechFormatString()
{
    alignas(4) static uint8_t storage[sizeof(msvc6::MsvcString)]{};
    return reinterpret_cast<msvc6::MsvcString &>(storage);
}

/* The string object at `objectAddress` (its allocator byte at +0, ptr at +4, len at +8, res at +0xC). */
inline msvc6::MsvcString &StaticStringAt(uintptr_t objectAddress)
{
    return *reinterpret_cast<msvc6::MsvcString *>(objectAddress);
}

/* The guard of a destructor that runs once: a set bit means it already ran (the original returns at once). */
/* the guard byte of the destructors of the strings at 0x7B8C38 to 0x7B8E50 (one bit per string; 0x7B8B74) */
inline uint8_t &DestructorGuard() { static uint8_t value{}; return value; } /* 0x7B8B74 */

inline void ReleaseStaticStringOnce(uint8_t &guard, uint8_t bit, uintptr_t objectAddress)
{
    if (guard & bit)
        return;
    guard = static_cast<uint8_t>(guard | bit);
    StaticStringAt(objectAddress).ReleaseShared();
}

}

/* The destructors: cdecl, no arguments, plain ret. The address in the name is the original's destructor. */
void CC_CDECL S4R_StaticString_4DD010(void);  /* unguarded: the string at 0x7B8930 */
void CC_CDECL S4R_StaticString_4E7FA0(void);  /* guard 0x7B8B73 bit 0x20: the wide player name at 0x7B8D00 */
void CC_CDECL S4R_StaticString_4E80B0(void);  /* guard 0x7B8B74 bit 0x01: the string at 0x7B8C38 */
void CC_CDECL S4R_StaticString_4E8150(void);  /* guard 0x7B8B74 bit 0x02: the string at 0x7B8C98 */
void CC_CDECL S4R_StaticString_4E81F0(void);  /* guard 0x7B8B74 bit 0x04: the string at 0x7B8B88 */
void CC_CDECL S4R_StaticString_4E8290(void);  /* guard 0x7B8B74 bit 0x08: the string at 0x7B8CF0 */
void CC_CDECL S4R_StaticString_4E8330(void);  /* guard 0x7B8B74 bit 0x10: the string at 0x7B8E10 */
void CC_CDECL S4R_StaticString_4E83D0(void);  /* guard 0x7B8B74 bit 0x20: the string at 0x7B8E50 */
void CC_CDECL S4R_StaticString_4E9EB0(void);  /* unguarded: the string at 0x7B8E80 (the Bugreport text) */
void CC_CDECL S4R_StaticString_5326F0(void);  /* unguarded: the string at 0xA0A520 (ptr 0xA0A524; owner not known) */
/* 0x532600 (cdecl, no arguments; ret 0): the dynamic initializer of the string at 0xA0A520 from the literal at 0x660A58
 * ("Snd\\Campaign\\ao_picture%1i.mp3"); its destructor 0x5326F0 is the one above (StaticStrings.cpp). */
void CC_CDECL S4R_StaticString_532600(void);

#endif
