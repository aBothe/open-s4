/**
 * @file CStdScriptFile.cpp
 * @brief CStdScriptFile (0x4878D0 constructor, 0x487B70-0x487BD0 destructor and accessors)
 * @details
 *   a script held in memory: data and size, the destructor frees the data. Namespace game::script.
 */

/*
 * CStdScriptFile.cpp - CStdScriptFile, a script held in memory (the text of a Lua script)
 */
#include "msvc6.h"
#include "game/script/CStdScriptFile.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"

namespace game::script {

/* 0x4878D0: the CFileEx is a local, so an exception from the read or the open destroys it while this constructor unwinds.
   The buffer is not freed on that path (as in the original). */
CStdScriptFile::CStdScriptFile(const char *name) : m_data(nullptr), m_size(0)
{
    static const char *const kSourceFile = "Script\\ScriptFile.cpp";

    if (!name)
        return;
    io::CFileEx file;

    S4R_CFileEx_OpenC(FileEx_Base(&file), name, 6, false, kSourceFile, 0x25);
    m_size = static_cast<unsigned>(S4R_CFileEx_GetSize(&file));
    m_data = util::NewBytes<char>(m_size + 1);
    m_data[m_size] = 0;
    S4R_CFileEx_Read(FileEx_Base(&file), m_data, 1, static_cast<int>(m_size), kSourceFile, 0x31);
    S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
}

/* 0x487b90: the data is freed */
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

/* 0x4878D0 as a hook: the object is built in place in the block the caller allocated */
game::script::CStdScriptFile *CC_THISCALL S4R_CStdScriptFile_Construct(game::script::CStdScriptFile *self, const char *name)
{
    game::script::CStdScriptFile *const result = ::new (self) game::script::CStdScriptFile(name);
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
