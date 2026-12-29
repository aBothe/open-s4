/* game/script/CStdScriptFile.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTDSCRIPTFILE_HPP
#define S4R_CSTDSCRIPTFILE_HPP

#include "msvc6.h"
#include "game/script/IScriptFile.hpp"

namespace game::script {

/* a script file held in memory (RTTI CStdScriptFile, vtable 0x5D6624; 12 bytes): the text of a Lua script. The data is owned:
 * the destructor frees it. Slot 3 of the original vtable (0x607AE0) is data, not code. */
class CStdScriptFile final : public IScriptFile {
public:
    /* 0x4878D0 (the original's constructor from a file name; thiscall, one stack argument; ret 4): reads the whole file, with
     * a 0 byte after the text. A null name leaves the object empty. A file that cannot be read throws (CBBFileException,
     * from CFileEx). The hook thunk builds the object in place. */
    explicit CStdScriptFile(const char *name);
    ~CStdScriptFile() override;                 /* 0x487b90 (deleting: 0x487b70) */
    const void *Data() override;               /* 0x487bc0 */
    unsigned    Size() override;               /* 0x487bd0 */

    char    *m_data; /* +4 */
    unsigned m_size; /* +8 */
};

static_assert(sizeof(CStdScriptFile) == 12, "CStdScriptFile is the vptr, the data and the size");
static_assert(offsetof(CStdScriptFile, m_data) == 4, "CStdScriptFile::m_data");
static_assert(offsetof(CStdScriptFile, m_size) == 8, "CStdScriptFile::m_size");

}

/* hook entry points on the original members (thiscall) */
game::script::CStdScriptFile *CC_THISCALL S4R_CStdScriptFile_Construct(game::script::CStdScriptFile *self, const char *name); /* 0x4878D0 */
void CC_THISCALL S4R_CStdScriptFile_dtor(game::script::CStdScriptFile *self);
game::script::CStdScriptFile *CC_THISCALL S4R_CStdScriptFile_DeletingDtor(game::script::CStdScriptFile *self, int flags);
const void *CC_THISCALL S4R_CStdScriptFile_Data(game::script::CStdScriptFile *self);
unsigned CC_THISCALL S4R_CStdScriptFile_Size(game::script::CStdScriptFile *self);

#endif
