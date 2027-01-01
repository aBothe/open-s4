/* game/ReadCurrentGameMapFile.cpp - 0x4E6560 (cdecl, no arguments; ret 0; returns true). The name is a guess (see the header).
 * The original, in order:
 *   1. A CMapFile of 0x47C bytes on the stack, built by its constructor 0x403810 with the flag 0.
 *   2. The unwind action of the original (its state 0) calls the destructor 0x403CE0 when a throw leaves the function.
 *   3. Close (0x404220), SetClosedFlag (0x4043D0).
 *   4. LoadMapFile (0x4022D0) with the file and the map size of the running CStateGame (g_pGame at 0xA32A04, the int at +0x28).
 *      Its result is not read.
 *   5. Close again, the unwind action is off, the destructor runs, and the function returns true (al = 1).
 * A null CStateGame is read at +0x28 without a check, as the original does. */
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/LoadMapFile.hpp"
#include "game/ReadCurrentGameMapFile.hpp"
#include "game/states/CStateGame.hpp"
#include "io/CMapFile.hpp"

namespace game {

namespace {

/* the size of the CMapFile object on the stack (0x47C bytes, the same as the heap object of CRandomMaps) */
constexpr uint32_t kMapFileBytes = 0x47C;

} // namespace

/* 0x4E6560 (cdecl, no arguments; ret 0; returns true) */
bool CC_CDECL S4R_ReadCurrentGameMapFile_4E6560()
{
    uint32_t mapFileStorage[kMapFileBytes / 4];
    io::CMapFile *const mapFile = reinterpret_cast<io::CMapFile *>(mapFileStorage);
    S4R_CMapFile_ctor(mapFile, 0);

    msvc6::UnwindGuard destructOnThrow([mapFile] { mapFile->io::CMapFile::~CMapFile(); });
    mapFile->Close();
    mapFile->SetClosedFlag();
    S4R_LoadMapFile_4022D0(mapFile, ::game::states::game::CStateGame::Current()->MapSize28());
    mapFile->Close();
    destructOnThrow.Dismiss();
    mapFile->io::CMapFile::~CMapFile();
    return true;
}

} // namespace game
