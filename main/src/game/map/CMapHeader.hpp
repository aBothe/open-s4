/* game/map/CMapHeader.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMAPHEADER_HPP
#define S4R_CMAPHEADER_HPP

#include "msvc6.h"

/* CMapHeader.cpp */

/* the header of a map / save game (chunk 0x82) as far as it is used here; the class name is a guess */
namespace game::map {
struct CMapHeader {
    void   **vtable; /* vfunc 0 deserializes the header from an archive */
    uint32_t flags;  /* low word: header version (8); bits 16-23: required add-ons */

    /* 0x4e65f0: read the header from the archive and check that the add-ons it needs are installed */
    static bool ReadAndCheckAddOns(void *archive, CMapHeader *header);
    /* 0x4E6750 (the owner is a guess): opens "Save\" + name as a map file and checks the add-ons of its header (SaveFileAddOnsCheck.cpp) */
    static bool CheckSaveFileAddOns(const char *name, void *header);
};
}
bool CC_CDECL S4R_MapAddOnsAvailable(void *archive, void *header);

#endif
