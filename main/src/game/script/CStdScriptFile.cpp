/**
 * @file CStdScriptFile.cpp
 * @brief CStdScriptFile (0x487B70-0x487BD0, vtable 0x5D6624) and IScriptFile (0x5D6634)
 * @details
 *   a script held in memory: data and size, the destructor frees the data. Slot 3 of the vtable (0x607AE0) is data, not code, so it is not rebuilt. Namespace game::script.
 */

/*
 * CStdScriptFile.cpp - CStdScriptFile, a script held in memory (the text of a Lua script)
 */
#include "s4.h"
#include "game/script/CStdScriptFile.hpp"

#define VTBL_CStdScriptFile  ((const void *)0x005D6624)
#define VTBL_IScriptFile     ((const void *)0x005D6634)

namespace game::script {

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