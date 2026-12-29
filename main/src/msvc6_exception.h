/* msvc6_exception.h - the decorated type names of the C++ exceptions that the game and BaseLib throw and catch
 *
 * A catch clause of the original (catch (T &)) is a real catch clause; the types it names are in thrown/.
 */
#ifndef S4R_MSVC6_EXCEPTION_H
#define S4R_MSVC6_EXCEPTION_H

#include "msvc6.h"

/* the standard library */
#define MSVC_TYPE_BAD_ALLOC                ".?AVbad_alloc@std@@"
#define MSVC_TYPE_IOS_FAILURE              ".?AVfailure@ios_base@std@@"  /* a stream whose exception mask hit */

/* BaseLib (the file and memory classes of the game's core library) */
#define MSVC_TYPE_CBBFILEEXCEPTION         ".?AVCBBFileException@@"   /* what BaseLib's file functions throw */
#define MSVC_TYPE_CBBMEMORYEXCEPTION       ".?AVCBBMemoryException@@"
#define MSVC_TYPE_CBBEXCEPTION             ".?AVCBBException@@"

/* the game */
#define MSVC_TYPE_CS4INVALIDMAPEXCEPTION   ".?AVCS4InvalidMapException@@"
#define MSVC_TYPE_CS4ERROREXCEPTION        ".?AVCS4ErrorException@@"

/* a char* thrown (".PAD": char * const); ".PBD" is const char * */
#define MSVC_TYPE_CHAR_POINTER             ".PAD"

#endif
