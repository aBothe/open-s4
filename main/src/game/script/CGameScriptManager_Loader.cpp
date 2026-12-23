/*
 * CGameScriptManager_Loader.cpp - CGameScriptManager::LoadScript (0x47EC40): the script of a map or of a file, read
 * under Script\, and the name helpers of the loader (0x47EF90 ScriptBaseName).
 */
#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptLoader.hpp"

#define lua_doBuffer ((int (CC_CDECL *)(const void *, unsigned, const char *))0x005A75A0)

namespace game::script {

/* 0x47ef90: the file name after the last path separator. NULL when the path is empty or ends with a separator. The
 * separator at index 0 is not removed (as the original: the whole path is returned then). */
const char *CGameScriptManager::ScriptBaseName(const char *path)
{
    if (!path)
        return NULL;
    int len = 0;
    int sep = 0;
    for (const char *p = path; *p; p++, len++) {
        if (*p == '\\' || *p == '/')
            sep = len;
    }
    if (sep < len - 1) {
        if (sep == 0)
            return path;
        return path + sep + 1;
    }
    return NULL;
}

/* ASCII case-insensitive comparison, as the C runtime's _stricmp for these names */
static bool EqualsNoCase(const char *a, const char *b)
{
    for (;; a++, b++) {
        int ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z')
            ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z')
            cb += 'a' - 'A';
        if (ca != cb)
            return false;
        if (ca == 0)
            return true;
    }
}

/* 0x47ec40 (ret 0x10): the script text `text` (len bytes), or the script file `file` read from Script\ (its name is
 * the base name with the extension .edm or .map changed to .txt). With flag 0 a text is loaded directly. The text
 * "$dir\$" (trimmed) selects the directory dir under Script\ and drops the text, as the original does. The text is
 * loaded when the file route did not load the file (also when the file cannot be read: a CBBFileException). */
void CGameScriptManager::LoadScript(const char *text, unsigned len, const char *file, bool flag)
{
    char dir[0x100];
    for (int i = 0; i < 0x100; i++)
        dir[i] = 0;
    const char *root = "Script\\";
    int dirLen = 0;
    while (root[dirLen]) {
        dir[dirLen] = root[dirLen];
        dirLen++;
    }

    if (text && text[0] && len >= 2) {
        const char *s = text;
        unsigned n = len;
        while (n != 0 && (unsigned char)text[n - 1] <= 0x20)
            n--;
        while (n != 0 && (unsigned char)*s <= 0x20) {
            s++;
            n--;
        }
        if (n > 2 && s[0] == '$' && s[n - 2] == '$') {
            /* the directory part: n - 2 characters from the first '$' when a '\' precedes the closing '$' (the
               disassembly tests the character at n - 2 for the closing '$' and copies from s[0]; kept as it is) */
            if (n - 2 < 0x40 && s[n - 3] == '\\') {
                for (unsigned i = 0; i < n - 2; i++)
                    dir[dirLen + i] = s[i];
            }
            text = NULL;
            len = 0;
        }
    }

    if (!flag && text) {
        this->Load(text, len);
        return;
    }

    bool loadedFromFile = false;
    if (file && file[0]) {
        unsigned fileLen = 0;
        while (file[fileLen])
            fileLen++;
        if (fileLen < 0x200) {
            char name[0x200];
            for (unsigned i = 0; i <= fileLen; i++)
                name[i] = file[i];
            const char *base = ScriptBaseName(name);
            int baseLen = 0;
            if (base) {
                while (base[baseLen])
                    baseLen++;
            }
            if (base && baseLen > 4) {
                const char *ext = base + baseLen - 4;
                if (EqualsNoCase(ext, ".edm") || EqualsNoCase(ext, ".map")) {
                    char *b = (char *)base;
                    b[baseLen - 3] = 't';
                    b[baseLen - 2] = 'x';
                    b[baseLen - 1] = 't';
                    char full[0x300];
                    int k = 0;
                    for (; k < dirLen; k++)
                        full[k] = dir[k];
                    for (int i = 0; base[i]; i++, k++)
                        full[k] = base[i];
                    full[k] = 0;

                    char *buf = NULL;
                    unsigned size = 0;
                    if (S4R_ReadScriptText(full, &buf, &size)) {
                        loadedFromFile = true;
                        this->Load(buf, size);
                        if (buf)
                            game_delete(buf);
                    }
                }
            }
        }
    }

    if (!loadedFromFile) {
        if (text)
            this->Load(text, len);
        else
            this->Load(NULL, 0);
    }
}

}

/* hook entry point: thiscall, the four arguments on the stack (ret 0x10) */
void CC_THISCALL S4R_CGameScriptManager_LoadScript(game::script::CGameScriptManager *self, const char *text, unsigned len,
                                                  const char *file, int flag)
{
    self->LoadScript(text, len, file, (flag & 0xFF) != 0);
}

/* 0x47EF90 (cdecl, one argument; ret 0): the thunk of ScriptBaseName */
const char *CC_CDECL S4R_CGameScriptManager_ScriptBaseName(const char *path)
{
    return game::script::CGameScriptManager::ScriptBaseName(path);
}
