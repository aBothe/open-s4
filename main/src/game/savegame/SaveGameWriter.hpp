/* game/savegame/SaveGameWriter.hpp - the bridge between the game and a save's chunk file (io::CMapFile): the
 * game's save parts write their data into it through this class. The chunk level (the chunk records, the section
 * headers, the object chunks) stays in io::CMapFile; the progress bar, the trace messages and the choice of
 * the parts' ids and their order are here. See SaveGameWriter.cpp. */
#pragma once

#include "game/unnamed/StaticStringsAt7B43D8.hpp"
#include "msvc6.h"
#include "io/CMapFile.hpp"
#include "game/simulation/CObjectView.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CDecoObjects.hpp"

namespace game::buildings {
struct CBuildingLists;
}

namespace game {
namespace savegame {

class SaveGameWriter {
public:
    /* 0x007B4400: the extra text of dialog 0x23 (a text pointer), copied into the save header */
    static const char *&Dialog23ExtraText() { return const_cast<const char *&>(::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt24.ptr); } /* the pointer of that string */
    explicit SaveGameWriter(io::CMapFile *file) : file_(file) {}

    io::CMapFile *File() const { return file_; }

    void WriteSection(const char *name, const char *alt);         /* 0x4E5C50: a section, with the progress step */
    void WriteObject(unsigned id, unsigned a, void *obj, const char *name, const char *alt); /* 0x4E5CD0 */
    /* 0x55E400 (cdecl, one argument: the percent; ret 0): the save's progress bar (dialog 0x21, control 0x39F), then the GUI and the
       frame are rendered and shown. Used by WriteSection and by CSavegame's part steps. */
    static void SetProgress(int32_t percent);
    /* the progress counters of a save: the number of steps (0x6548CC, at least 1; CSavegame sets 0x14) and the steps done
       (0x7B8B60, reset to 0 by CSavegame; WriteSection counts it up and sets the percent from both) */
    static int &ProgressTotal() { static int value = 20; return value; }
    static int &ProgressDone() { static int value{}; return value; } /* 0x7B8B60 */
    bool SaveCurrent();                                           /* 0x4E7270: CURRENT (chunk 0x84) */
    bool SaveWorld();                                             /* 0x4025C0: WORLD (chunks 0xD2 ... 0xD1, 0xCC) */
    void SaveGeneral();                                           /* 0x4E6E90: GENERAL (chunk 0x82) */
    void SaveAnimals(void *manager);                              /* 0x414EA0: chunk 0xA5 */
    void SavePiles(void *manager);                                /* 0x41AD60: chunk 0xA3 */
    void SaveVehicles(void *manager);                             /* 0x46B7A0: chunk 0xA6 */
    void SaveDecoObjects(game::simulation::CDecoObjects *manager);                          /* 0x40E120: chunk 0xA4 */
    void SaveSettlers(game::simulation::CSettlers *manager);                             /* 0x454B30: chunk 0xA1 */
    void SaveFlyingEntities(void *manager);                       /* 0x46EE00: chunk 0xA8 */
    void SaveBuildings(const game::buildings::CBuildingLists &lists);                           /* 0x423F30: chunks 0xA2 and 0xB6 */
    void SaveMapObjects(void *manager);                           /* 0x475610: chunk 0xAA */
    void SaveEcoSectors(void *manager);                           /* 0x4A0140: chunk 0xB4 */
    /* 0x4A1E40 (thiscall on the manager, no stack arguments; ret 0; eax not read): the eco sectors' pre-pass. The manager is
       the argument, not this, so it is static; the hook thunk below calls it. */
    static void PrepareEcoSectors(void *manager);

private:
    void WriteObjectText(void *manager, unsigned chunk, game::simulation::ObjectKind kind); /* the text chunks of the shared list */
    io::CMapFile *file_;
};

}
}

void CC_CDECL S4R_SaveGameWriter_SetProgress(int32_t percent); /* 0x55E400 (ret 0) */
void CC_THISCALL S4R_SaveGameWriter_PrepareEcoSectors(void *manager); /* 0x4A1E40 (thiscall: manager in ecx; ret 0) */

namespace io { class CMapFile; }

/* SaveGameWriter.cpp and SaveGameWriter_Objects.cpp */
void  CC_CDECL    S4R_WriteSection(io::CMapFile *f, const char *name, const char *alt); /* 0x4e5c50 */
void  CC_CDECL    S4R_WriteObject(io::CMapFile *f, unsigned id, unsigned a, void *obj, const char *name, const char *alt); /* 0x4e5cd0 */
bool  CC_CDECL    S4R_SaveCurrent(io::CMapFile *f); /* 0x4e7270 */
bool  CC_CDECL    S4R_SaveWorld(io::CMapFile *f);   /* 0x4025c0 */
void  CC_THISCALL S4R_Animals_Save(void *self, io::CMapFile *f); /* 0x414ea0 */
void  CC_THISCALL S4R_Piles_Save(void *self, io::CMapFile *f);   /* 0x41ad60 */
void  CC_THISCALL S4R_Vehicles_Save(void *self, io::CMapFile *f); /* 0x46b7a0 */
void  CC_THISCALL S4R_DecoObjects_Save(void *self, io::CMapFile *f); /* 0x40e120 */
void  CC_THISCALL S4R_FlyingEntities_Save(void *self, io::CMapFile *f); /* 0x46ee00 */
void  CC_THISCALL S4R_Settlers_Save(void *self, io::CMapFile *f); /* 0x454b30 */
void  CC_THISCALL S4R_Buildings_Save(void *self, io::CMapFile *f); /* 0x423f30 */
void  CC_THISCALL S4R_MapObjects_Save(void *self, io::CMapFile *f); /* 0x475610 */
void  CC_THISCALL S4R_EcoSectors_Save(void *self, io::CMapFile *f); /* 0x4a0140 */
