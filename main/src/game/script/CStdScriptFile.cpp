/**
 * @file CStdScriptFile.cpp
 * @brief CStdScriptFile (0x487B70-0x487BD0, vtable 0x5D6624) and IScriptFile (0x5D6634)
 * @details
 *   a script held in memory: data and size, the destructor frees the data. Slot 3 of the vtable (0x607AE0) is data, not code, so it is not rebuilt. Namespace game::script.
 */

/*
 * CStdScriptFile.cpp - CStdScriptFile, a script held in memory (the text of a Lua script)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/script/CStdScriptFile.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"
#include "StoreVtable.hpp"
#include "UnwindGuard.hpp"

#define VTBL_CStdScriptFile  ((const void *)EXE_ADDRESS(0x005D6624))
#define VTBL_IScriptFile     ((const void *)EXE_ADDRESS(0x005D6634))

namespace game::script {

/* 0x4878D0: the CFileEx is a local (its constructor and destructor are inlined in the original, with a second Close before the
   destructor's own). An exception destroys it and leaves the object as a bare IScriptFile; the buffer is not freed there. */
CStdScriptFile *CStdScriptFile::Construct(const char *name)
{
    static const char *const kSourceFile = "D:\\Src\\SOURCESAFE\\SETTLERS4PROJECT\\S4_MAIN\\Script\\ScriptFile.cpp";

    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D6624)));
    m_data = NULL;
    m_size = 0;
    if (!name)
        return this;

    msvc6::UnwindGuard baseOnThrow([this] { StoreVtable(this, VTBL_IScriptFile); });
    io::CFileEx file;
    FileEx_Construct(&file);
    msvc6::UnwindGuard fileOnThrow([&file] { FileEx_Destruct(&file); });

    S4R_CFileEx_OpenC(FileEx_Base(&file), name, 6, false, kSourceFile, 0x25);
    m_size = static_cast<unsigned>(S4R_CFileEx_GetSize(&file));
    m_data = util::NewBytes<char>(m_size + 1);
    m_data[m_size] = 0;
    S4R_CFileEx_Read(FileEx_Base(&file), m_data, 1, static_cast<int>(m_size), kSourceFile, 0x31);
    S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);

    fileOnThrow.Dismiss();
    FileEx_Destruct(&file);
    baseOnThrow.Dismiss();
    return this;
}

/* 0x487b90: the data is freed; the object becomes an IScriptFile again */
CStdScriptFile::~CStdScriptFile()
{
    if (m_data) {
        operator delete(m_data);
        m_data = NULL;
    }
}

/* 0x487bc0 */
const void *CStdScriptFile::Data() { return m_data; }

/* 0x487bd0 */
unsigned CStdScriptFile::Size() { return m_size; }

}

game::script::CStdScriptFile *CC_THISCALL S4R_CStdScriptFile_Construct(game::script::CStdScriptFile *self, const char *name)
{
    game::script::CStdScriptFile *const result = self->Construct(name);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x487b70: the deleting destructor */
game::script::CStdScriptFile *CC_THISCALL S4R_CStdScriptFile_DeletingDtor(game::script::CStdScriptFile *self, int flags)
{
    self->game::script::CStdScriptFile::~CStdScriptFile();
    if (flags & 1)
        operator delete(self);
    return self;
}

void CC_THISCALL S4R_CStdScriptFile_dtor(game::script::CStdScriptFile *self) { self->game::script::CStdScriptFile::~CStdScriptFile(); }
const void *CC_THISCALL S4R_CStdScriptFile_Data(game::script::CStdScriptFile *self) { return self->game::script::CStdScriptFile::Data(); }
unsigned CC_THISCALL S4R_CStdScriptFile_Size(game::script::CStdScriptFile *self) { return self->game::script::CStdScriptFile::Size(); }