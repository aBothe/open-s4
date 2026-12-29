/*
 * CGameScriptManager_SaveLoad.cpp - the script part of a save game: the chunk of CGameScriptManager (its vtable
 * slot 0 = LoadChunk, 0x47EB70, and slot 1 = SaveChunk, 0x47EBE0), the state body (0x47EA20 read, 0x47EAF0 write),
 * the handler lists (SScriptHandlers::Load 0x47D6C0, Save 0x47D700) and the nine values of the global table Vars
 * (keys Save1 .. Save9, numbers). The stream is an io::stream::CMemStream: its virtual slots are 0 Read, 1
 * ReadIndex (min, max; out of range is an overflow), 2 ReadDword, 3 ReadDwordExpect, 4 WriteBytes, 5 and 6
 * WriteDword (all stdcall, the object first).
 */
#include "s4.h"
#include "io/stream/CMemStream.hpp"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptLoader.hpp"
#include "game/script/SScriptHandlers.hpp"

#define lua_getglobal    lua::GetGlobal
#define lua_pushvalue    lua::PushObject
#define lua_pushstring   lua::PushString
#define lua_rawgettable     lua::RawGetTable     /* the key on the stack, the value replaces it */
#define lua_rawsettable     lua::RawSetTable    /* table, key and value on the stack */
#define lua_pushnumber   lua::PushNumber
#define lua_tonumber     lua::GetNumber

namespace game::script {

namespace {

/* the stream's virtual slots (stdcall, the object first) */
void WriteDwordSlot(void *s, int slot, unsigned v)
{
    ((void (CC_STDCALL *)(void *, unsigned))VFUNC(s, slot))(s, v);
}
void ReadDwordExpect(void *s, unsigned v)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->ReadDwordExpect(v);
}
unsigned ReadDword(void *s)
{
    return reinterpret_cast<io::stream::CMemStream *>(s)->ReadDword();
}
unsigned ReadIndex(void *s, unsigned minValue, unsigned maxValue)
{
    return reinterpret_cast<io::stream::CMemStream *>(s)->ReadIndex(minValue, maxValue);
}
void ReadBytes(void *s, void *dst, unsigned n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->Read(dst, n);
}
void WriteBytes(void *s, const void *src, unsigned n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->WriteBytes(src, n);
}

/* the chunk markers */
const unsigned kChunkStart = 0x4131D90A;   /* the script chunk */
const unsigned kBodyStart  = 0xF67E068A;   /* the state body */
const unsigned kLists      = 0x7F56F12D;   /* before the handler lists */
const unsigned kBodyEnd    = 0x8D8F71B4;
const unsigned kPartA      = 0xF0CF0627;   /* after the chunk's text */
const unsigned kPartB      = 0xC46F76B0;   /* the end of the chunk */
const unsigned kListMarker = 0x04587050;   /* a handler list (the original's constant 0x4587050) */

}

/* the nine values: the global table Vars, the keys "Save" followed by the digit 1 .. 9 */
static void MakeVarKey(char *key, int i)
{
    const char *prefix = "Save";
    int k = 0;
    while (prefix[k]) {
        key[k] = prefix[k];
        k++;
    }
    key[k] = (char)('1' + i);
    key[k + 1] = 0;
}

/* 0x47e8f0 (ret 8): the values of the keys into out (as numbers) */
void CGameScriptManager::GetVars(double *out, int n)
{
    lua->Select();
    int table = lua_getglobal("Vars");
    for (int i = 0; i < n; i++) {
        char key[8];
        MakeVarKey(key, i);
        lua_pushvalue(table);
        lua_pushstring(key);
        int value = lua_rawgettable();
        out[i] = lua_tonumber(value);
    }
}

/* 0x47e980 (ret 8): the keys set to the numbers in */
void CGameScriptManager::SetVars(const double *in, int n)
{
    lua->Select();
    int table = lua_getglobal("Vars");
    for (int i = 0; i < n; i++) {
        char key[8];
        MakeVarKey(key, i);
        lua_pushvalue(table);
        lua_pushstring(key);
        lua_pushnumber(in[i]);
        lua_rawsettable();
    }
}

/* 0x47d6c0 (ret 4): one handler list from the stream */
void SScriptHandlers::Load(void *s)
{
    ReadDwordExpect(s, kListMarker);
    ReadIndex(s, 0x40, 0x40);
    count = (int)ReadIndex(s, 0, 0x40);
    ReadBytes(s, ids, 0x40);
}

/* 0x47d700 (ret 4): one handler list to the stream */
void SScriptHandlers::Save(void *s)
{
    WriteDwordSlot(s, 6, kListMarker);
    WriteDwordSlot(s, 5, 0x40);
    WriteDwordSlot(s, 5, (unsigned)count);
    WriteBytes(s, ids, 0x40);
}

/* 0x47ea20 (ret 4): the state: the nine values, the handler lists (the lists not in the file are emptied) */
void CGameScriptManager::LoadBody(void *s)
{
    ReadDwordExpect(s, kBodyStart);
    ReadIndex(s, 9, 9);
    double vars[9];
    ReadBytes(s, vars, 0x48);
    SetVars(vars, 9);
    ReadDwordExpect(s, kLists);
    unsigned n = ReadIndex(s, 0, 0x17);
    unsigned i = 0;
    for (; i < n; i++)
        handlers[i].Load(s);
    for (; i < 0x17; i++) {
        handlers[i].count = 0;
        for (int k = 0; k < 0x40; k++)
            handlers[i].ids[k] = 0xFF;
    }
    ReadDwordExpect(s, kBodyEnd);
}

/* 0x47eaf0 (ret 4): the state, the same layout as LoadBody */
void CGameScriptManager::SaveBody(void *s)
{
    WriteDwordSlot(s, 6, kBodyStart);
    double vars[9];
    GetVars(vars, 9);
    WriteDwordSlot(s, 5, 9);
    WriteBytes(s, vars, 0x48);
    WriteDwordSlot(s, 6, kLists);
    WriteDwordSlot(s, 5, 0x17);
    for (int i = 0; i < 0x17; i++)
        handlers[i].Save(s);
    WriteDwordSlot(s, 6, kBodyEnd);
}

/* 0x47eb70 (ret 8, vtable slot 0): the script chunk from the stream: the text (kept as the buffer, not run here),
   then the state. The loaded game starts the text again (state 2, see Start). */
void CC_STDCALL CGameScriptManager::LoadChunk(void *s)
{
    ReadDwordExpect(s, kChunkStart);
    buffer = NULL;
    unsigned size = ReadDword(s);
    bufferSize = size;
    if (size) {
        buffer = operator new(size);
        ReadBytes(s, buffer, size);
    }
    ReadDwordExpect(s, kPartA);
    LoadBody(s);
    ReadDwordExpect(s, kPartB);
    loadState = 2;
}

/* 0x47ebe0 (ret 8, vtable slot 1): the script chunk to the stream */
void CC_STDCALL CGameScriptManager::SaveChunk(void *s)
{
    WriteDwordSlot(s, 6, kChunkStart);
    WriteDwordSlot(s, 5, bufferSize);
    if (bufferSize)
        WriteBytes(s, buffer, bufferSize);
    WriteDwordSlot(s, 6, kPartA);
    SaveBody(s);
    WriteDwordSlot(s, 6, kPartB);
}

}

/* hook entry points: stdcall, the object and the stream as the arguments (ret 8, the vtable calls them so) */
void CC_STDCALL S4R_CGameScriptManager_LoadChunk(game::script::CGameScriptManager *self, void *s)
{
    self->game::script::CGameScriptManager::LoadChunk(s);
    S4R_NO_TAIL_JUMP();
}
void CC_STDCALL S4R_CGameScriptManager_SaveChunk(game::script::CGameScriptManager *self, void *s)
{
    self->game::script::CGameScriptManager::SaveChunk(s);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x0047E8F0 (thiscall, two stack arguments out and n; ret 8) */
void CC_THISCALL S4R_CGameScriptManager_GetVars(game::script::CGameScriptManager *self, double *out, int n)
{
    self->GetVars(out, n);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x0047E980 (thiscall, two stack arguments in and n; ret 8) */
void CC_THISCALL S4R_CGameScriptManager_SetVars(game::script::CGameScriptManager *self, const double *in, int n)
{
    self->SetVars(in, n);
    S4R_NO_TAIL_JUMP();
}

/* the thunks of SScriptHandlers::Load (0x47D6C0) and Save (0x47D700): thiscall, the stream as the argument, ret 4 */
void CC_THISCALL S4R_SScriptHandlers_Load(game::script::SScriptHandlers *self, void *s)
{
    self->Load(s);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_SScriptHandlers_Save(game::script::SScriptHandlers *self, void *s)
{
    self->Save(s);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
