#include "game/unowned/UnownedObject4039F0.hpp"

using io::CFile;

/* 0x4039F0 (thiscall, no arguments; ret 0): the destructor body of the io::CFile at +4 of the owner (ecx). The owner's class is not
 * known. The steps are those of the destructor (0x403B40): Close (FILE_H, line 0), the two names released. The original runs them
 * under an SEH frame (handler 0x5B0A00, state 2 around the Close call); the unwind action of that frame is in the handler's scope
 * table, which the listing does not give, so the port has no unwind action. */
void CC_THISCALL S4R_CFile_DestroyMemberAt4(void *owner)
{
    CFile *file = static_cast<::game::unowned::UnownedObject4039F0 *>(owner)->File();
    file->CFile::~CFile();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
