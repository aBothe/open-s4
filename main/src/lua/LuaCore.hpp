/* LuaCore.hpp - the Lua core that S4_Main.exe links in statically, by name.
 *
 * Every function calls the core's own entry at the address in its comment. The entries are not rebuilt; they stay
 * original, and the callers in the rebuild use these names instead of casts to the addresses. The calling conventions
 * are cdecl (caller cleans up) and the arguments are the ones of the Lua C API as the game uses it: the stack index
 * counts from 1, and the "int" results are stack indices or flags as noted per function.
 * The layer: a base-level external API like msvc6 (no game types), so the AI and the scripting code can both use it.
 *
 * Porting note, for later: the linked library is Lua 3.2.1 (TeCGraf, PUC-Rio; the version string is in the exe). It is
 * not to be ported by hand. While the DLL runs inside the game, the exe's copy is called. A standalone build can take
 * the upstream 3.2.1 source into the repo (third_party/lua-3.2.1); its licence is believed to be permissive (keep the
 * notice, mark altered files), to be checked in the downloaded files. It is plain C and should build with zig cc (not
 * tried). Check first:
 *   1. whether Blue Byte changed the library, including whether lua_Number is float or double;
 *   2. that it allocates through the game's malloc and free;
 *   3. that every function that touches the Lua state is replaced together: two copies on one state only work when
 *      their structures match exactly. */
#ifndef S4R_LUA_CORE_HPP
#define S4R_LUA_CORE_HPP

#include "msvc6.h"

namespace lua {

/* stack value at the index to a TObject (0x5A3470) */
inline int ToObject(int index) { return ((int (CC_CDECL *)(int))0x005A3470)(index); }
/* the number of a Lua argument as a stack index (0x5A35A0, one argument) */
inline int GetParam(int argument) { return ((int (CC_CDECL *)(int))0x005A35A0)(argument); }
/* calls the function at the stack index (0x5A35C0) */
inline int CallFunction(int index) { return ((int (CC_CDECL *)(int))0x005A35C0)(index); }
/* key on the stack, the value replaces it (0x5A3780) */
inline int GetTable() { return ((int (CC_CDECL *)(void))0x005A3780)(); }
/* table, key and value on the stack (0x5A3820) */
inline void SetTable() { ((void (CC_CDECL *)(void))0x005A3820)(); }
/* table, key and value on the stack; the variant at 0x5A37F0 that the library entries use (not SetTable) */
inline void SetTableVariant() { ((void (CC_CDECL *)(void))0x005A37F0)(); }
/* an empty table on the stack, its stack index (0x5A3840) */
inline int NewTable() { return ((int (CC_CDECL *)(void))0x005A3840)(); }
/* the value of a global, as a stack index (0x5A3870) */
inline int GetGlobal(const char *name) { return ((int (CC_CDECL *)(const char *))0x005A3870)(name); }
/* pops the top value into the global name (0x5A38B0) */
inline void SetGlobal(const char *name) { ((void (CC_CDECL *)(const char *))0x005A38B0)(name); }
/* another call that takes a global's name (0x5A38E0); the name is a guess from its use in CAIScripting */
inline void SetGlobalPop(const char *name) { ((void (CC_CDECL *)(const char *))0x005A38E0)(name); }
/* 1 for nil (0x5A3920) */
inline int IsNil(int index) { return ((int (CC_CDECL *)(int))0x005A3920)(index); }
/* 1 for a number (0x5A39D0) */
inline int IsNumber(int index) { return ((int (CC_CDECL *)(int))0x005A39D0)(index); }
/* 1 for a string (0x5A3A10) */
inline int IsString(int index) { return ((int (CC_CDECL *)(int))0x005A3A10)(index); }
/* 1 for a function (0x5A3A30) */
inline int IsFunction(int index) { return ((int (CC_CDECL *)(int))0x005A3A30)(index); }
/* the number at the stack index (0x5A3A50) */
inline double ToNumber(int index) { return ((double (CC_CDECL *)(int))0x005A3A50)(index); }
/* the string at the stack index (0x5A3AA0) */
inline const char *ToString(int index) { return ((const char *(CC_CDECL *)(int))0x005A3AA0)(index); }
/* pushes a number (0x5A3C00) */
inline void PushNumber(double value) { ((void (CC_CDECL *)(double))0x005A3C00)(value); }
/* the same entry for a Lua C function that returns the entry's eax (the native's result count) */
inline int PushNumberResult(double value) { return ((int (CC_CDECL *)(double))0x005A3C00)(value); }
/* pushes a string (0x5A3CA0) */
inline void PushString(const char *text) { ((void (CC_CDECL *)(const char *))0x005A3CA0)(text); }
/* pushes a C function with its upvalue count (0x5A3CD0) */
inline void PushCClosure(void *function, int upvalues) { ((void (CC_CDECL *)(void *, int))0x005A3CD0)(function, upvalues); }
/* pushes a copy of the value at the stack index (0x5A3E10) */
inline void PushValue(int index) { ((void (CC_CDECL *)(int))0x005A3E10)(index); }
/* a debug setup step of the core, called by the holder's setup (0x5A4170) */
inline void SetupDebug(int level) { ((void (CC_CDECL *)(int))0x005A4170)(level); }
/* argument check that returns the index (0x5A4190; the arguments are (1, index)) */
inline int ArgCheckValue(int argument, int index) { return ((int (CC_CDECL *)(int, int))0x005A4190)(argument, index); }
/* argument check of a result (0x5A4210; the arguments are (result, 1, index)) */
inline void ArgCheckResult(int result, int argument, int index)
{
    ((void (CC_CDECL *)(int, int, int))0x005A4210)(result, argument, index);
}
/* opens a block of stack use (0x5A4460) */
inline void BeginBlock() { ((void (CC_CDECL *)(void))0x005A4460)(); }
/* closes the block opened by BeginBlock (0x5A44C0) */
inline void EndBlock() { ((void (CC_CDECL *)(void))0x005A44C0)(); }
/* reference of the value at the index (0x5A4510; the name is from the Lua API, not checked against the entry) */
inline int Ref(int index) { return ((int (CC_CDECL *)(int))0x005A4510)(index); }
/* the value of a reference (0x5A4540) */
inline int GetRef(int reference) { return ((int (CC_CDECL *)(int))0x005A4540)(reference); }
/* the core's setup, called by LuaHolderCreate (0x5A4560) */
inline void SetupOpen() { ((void (CC_CDECL *)(void))0x005A4560)(); }
/* closes the Lua state (0x5A4680) */
inline void Close() { ((void (CC_CDECL *)(void))0x005A4680)(); }
/* a setup step of the core (0x5A5AE0; named after the Lua 3.2 tag methods) */
inline void SetupTags() { ((void (CC_CDECL *)(void))0x005A5AE0)(); }
/* a setup step of the core that registers the libraries (0x5A6990) */
inline void SetupLibs() { ((void (CC_CDECL *)(void))0x005A6990)(); }
/* runs a buffer as a chunk (0x5A75A0): 0 on success */
inline int DoBuffer(const void *data, unsigned size, const char *name)
{
    return ((int (CC_CDECL *)(const void *, unsigned, const char *))0x005A75A0)(data, size, name);
}
/* runs a string as a chunk (0x5A7580, cdecl; the length is strlen of the string and the string is also the chunk name): 0 on success */
inline int DoString(const char *s)
{
    return ((int (CC_CDECL *)(const char *))0x005A7580)(s);
}
/* equality of two stack values, 1 when equal (0x5A7640) */
inline int EqualObjects(int left, int right) { return ((int (CC_CDECL *)(int, int))0x005A7640)(left, right); }

} /* namespace lua */

#endif
