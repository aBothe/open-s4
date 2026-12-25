/* LuaCore.hpp - the Lua core that S4_Main.exe links in statically, by name.
 *
 * Every function calls the core's own entry at the address in its comment. The entries are not rebuilt; they stay
 * original, and the callers in the rebuild use these names instead of casts to the addresses. The calling conventions
 * are cdecl (caller cleans up) and the arguments are the ones of the Lua C API as the game uses it: the stack index
 * counts from 1, and the "int" results are stack indices or flags as noted per function.
 * The layer: a base-level external API like msvc6 (no game types), so the AI and the scripting code can both use it.
 *
 * Names: the upstream name without its "lua_" prefix, in CamelCase (lua_rawgettable -> RawGetTable). The luaA_ entries of
 * lapi.c are the internal API; only luaA_Address has a wrapper (it is used). The static helpers of lapi.c have no
 * wrapper: 0x5A3490 luaA_packresults, 0x5A34D0 luaA_passresults, 0x5A3500 checkCparams, 0x5A3530 put_luaObjectonTop,
 * 0x5A3620 set_normalized, 0x5A3650 normalized_type, 0x5A36A0 put_luaObject, 0x5A3BB0 luaA_protovalue,
 * 0x5A3DC0 luaA_pushobject, 0x5A3F70 luaA_nextvar, 0x5A4040 top2LC, 0x5A4070 luaA_next, 0x5A4430 checkfunc.
 * The "uncertain:" marks name an entry from its body alone (no error string or upstream shape matched exactly).
 *
 * Porting note, for later: the linked library is Lua 3.2.1 (TeCGraf, PUC-Rio; the version string is in the exe). It is
 * not to be ported by hand. While the DLL runs inside the game, the exe's copy is called. A standalone build can take
 * the upstream 3.2.1 source into the repo (third_party/lua-3.2.1); its licence is believed to be permissive (keep the
 * notice, mark altered files), to be checked in the downloaded files. It is plain C and should build with zig cc (not
 * tried). lua_Number is double: 0x5A3C00 stores 8 bytes after the tag. Check first:
 *   1. whether Blue Byte changed the library (the tag numbers, the lua_State offsets and the bodies of the entries that
 *      were compared all match the upstream 3.2 sources, the
 *      tag v3.2 of github.com/lua/lua; 3.2.1 itself was not compared, and neither were the other bodies);
 *   2. that it allocates through the game's malloc and free;
 *   3. that every function that touches the Lua state is replaced together: two copies on one state only work when
 *      their structures match exactly (struct lua_State offsets: stack.top 0x00, Cstack.base 0x0C, lua2C 0x10, num 0x14,
 *      debug 0x34, callhook 0x38, linehook 0x3C). */
#ifndef S4R_LUA_CORE_HPP
#define S4R_LUA_CORE_HPP

#include "msvc6.h"

#include <stdint.h>

namespace lua {

/* lua_Object: an index of the stack, counted from 1; 0 is LUA_NOOBJECT */
typedef unsigned int Object;

/* the global lua_state (0xA340E4): the current state of the linked core, a lua_State pointer */
inline void *&State() { return GAME_VAR(void *, 0x00A340E4); }

/* the TObject at the object (luaA_Address, 0x5A3470): NULL for 0 (the stack base at +4, index * 16 - 16) */
inline void *Address(Object o) { return ((void *(CC_CDECL *)(Object))0x005A3470)(o); }
/* the argument number (1 for the first) of the C function's parameters as an object (lua_lua2C, 0x5A35A0); 0 when out of range */
inline Object Lua2C(int number) { return ((Object(CC_CDECL *)(int))0x005A35A0)(number); }
/* pops the top value and returns it as an object (lua_pop, 0x5A34F0: checkCparams(1), then put_luaObjectonTop) */
inline Object Pop() { return ((Object(CC_CDECL *)(void))0x005A34F0)(); }
/* calls the function object with the values above the C base; 1 for a NOOBJECT function, else the status (lua_callfunction, 0x5A35C0) */
inline int CallFunction(Object function) { return ((int (CC_CDECL *)(Object))0x005A35C0)(function); }
/* the tag method of the tag and event, as an object (lua_gettagmethod, 0x5A3680: luaT_gettagmethod, then put_luaObject) */
inline Object GetTagMethod(int tag, const char *event) { return ((Object(CC_CDECL *)(int, const char *))0x005A3680)(tag, event); }
/* sets the tag method from the top value (popped into the object), returns the object (lua_settagmethod, 0x5A3700) */
inline Object SetTagMethod(int tag, const char *event) { return ((Object(CC_CDECL *)(int, const char *))0x005A3700)(tag, event); }
/* the _ERRORMESSAGE global: the old value is returned, the top value replaces it (lua_seterrormethod, 0x5A3730: names the global) */
inline Object SetErrorMethod() { return ((Object(CC_CDECL *)(void))0x005A3730)(); }
/* key and table on the stack, the value (with tag methods) replaces the key (lua_gettable, 0x5A3760: checkCparams(2), luaV_gettable) */
inline Object GetTable() { return ((Object(CC_CDECL *)(void))0x005A3760)(); }
/* the raw form of GetTable (lua_rawgettable, 0x5A3780: checkCparams(2); the error "indexed expression not a table in rawgettable") */
inline Object RawGetTable() { return ((Object(CC_CDECL *)(void))0x005A3780)(); }
/* table, key and value on the stack, with tag methods (lua_settable, 0x5A37F0: checkCparams(3), luaV_settable, pops 2) */
inline void SetTable() { ((void (CC_CDECL *)(void))0x005A37F0)(); }
/* the raw form of SetTable (lua_rawsettable, 0x5A3820: checkCparams(3), luaV_rawsettable) */
inline void RawSetTable() { ((void (CC_CDECL *)(void))0x005A3820)(); }
/* an empty table as an object (lua_createtable, 0x5A3840: luaC_checkGC, luaH_new(0), tag -3, put_luaObject) */
inline Object CreateTable() { return ((Object(CC_CDECL *)(void))0x005A3840)(); }
/* the value of the global as an object (lua_getglobal, 0x5A3870: luaD_checkstack(2), luaV_getglobal, put_luaObjectonTop) */
inline Object GetGlobal(const char *name) { return ((Object(CC_CDECL *)(const char *))0x005A3870)(name); }
/* the value of the global as an object, without tag methods (lua_rawgetglobal, 0x5A3890: the globalval at +0x10 of the string) */
inline Object RawGetGlobal(const char *name) { return ((Object(CC_CDECL *)(const char *))0x005A3890)(name); }
/* pops the top value into the global (lua_setglobal, 0x5A38B0: checkCparams(1), luaV_setglobal) */
inline void SetGlobal(const char *name) { ((void (CC_CDECL *)(const char *))0x005A38B0)(name); }
/* pops the top value into the global without tag methods (lua_rawsetglobal, 0x5A38E0: luaS_rawsetglobal of top - 1) */
inline void RawSetGlobal(const char *name) { ((void (CC_CDECL *)(const char *))0x005A38E0)(name); }
/* 1 for nil (lua_isnil, 0x5A3920: tag -6) */
inline int IsNil(Object o) { return ((int (CC_CDECL *)(Object))0x005A3920)(o); }
/* 1 for a table (lua_istable, 0x5A3950: tag -3; the table tag of lua_createtable) */
inline int IsTable(Object o) { return ((int (CC_CDECL *)(Object))0x005A3950)(o); }
/* 1 for userdata (lua_isuserdata, 0x5A3980: tag 0) */
inline int IsUserdata(Object o) { return ((int (CC_CDECL *)(Object))0x005A3980)(o); }
/* 1 for a C function (lua_iscfunction, 0x5A39B0: lua_tag == -5) */
inline int IsCFunction(Object o) { return ((int (CC_CDECL *)(Object))0x005A39B0)(o); }
/* 1 for a number, or a string that converts to one (lua_isnumber, 0x5A39D0: tag -1, else luaV_tonumber == 0) */
inline int IsNumber(Object o) { return ((int (CC_CDECL *)(Object))0x005A39D0)(o); }
/* 1 for a string or a number (lua_isstring, 0x5A3A10: lua_tag -2 or -1) */
inline int IsString(Object o) { return ((int (CC_CDECL *)(Object))0x005A3A10)(o); }
/* 1 for a Lua or C function (lua_isfunction, 0x5A3A30: lua_tag -4 or -5) */
inline int IsFunction(Object o) { return ((int (CC_CDECL *)(Object))0x005A3A30)(o); }
/* the number of the object, 0.0 when not a number (lua_getnumber, 0x5A3A50: a double on the x87 stack) */
inline double GetNumber(Object o) { return ((double (CC_CDECL *)(Object))0x005A3A50)(o); }
/* the string of the object, NULL when none (lua_getstring, 0x5A3AA0: luaV_tostring, then svalue at +0x28) */
inline const char *GetString(Object o) { return ((const char *(CC_CDECL *)(Object))0x005A3AA0)(o); }
/* the length of the string, 0 when none (lua_strlen, 0x5A3AF0: tsvalue->len at +0x20) */
inline long StrLen(Object o) { return ((long (CC_CDECL *)(Object))0x005A3AF0)(o); }
/* the data of the userdata, NULL when not userdata (lua_getuserdata, 0x5A3B40: tag 0, then the data at +0x14) */
inline void *GetUserdata(Object o) { return ((void *(CC_CDECL *)(Object))0x005A3B40)(o); }
/* the C function of the object, NULL when not a C function (lua_getcfunction, 0x5A3B70: iscfunction, then fvalue) */
inline void *GetCFunction(Object o) { return ((void *(CC_CDECL *)(Object))0x005A3B70)(o); }
/* pushes nil (lua_pushnil, 0x5A3BD0: tag -6) */
inline void PushNil() { ((void (CC_CDECL *)(void))0x005A3BD0)(); }
/* pushes a number (lua_pushnumber, 0x5A3C00: tag -1, the double at +8) */
inline void PushNumber(double value) { ((void (CC_CDECL *)(double))0x005A3C00)(value); }
/* the same entry for a Lua C function that returns the entry's eax (the native's result count) */
inline int PushNumberResult(double value) { return ((int (CC_CDECL *)(double))0x005A3C00)(value); }
/* pushes a string of len bytes (lua_pushlstring, 0x5A3C50: luaS_newlstr, tag -2, luaC_checkGC) */
inline void PushLString(const char *text, long len) { ((void (CC_CDECL *)(const char *, long))0x005A3C50)(text, len); }
/* pushes a string, nil for NULL (lua_pushstring, 0x5A3CA0: strlen, then PushLString; NULL goes to PushNil) */
inline void PushString(const char *text) { ((void (CC_CDECL *)(const char *))0x005A3CA0)(text); }
/* pushes a C function with its upvalue count (lua_pushcclosure, 0x5A3CD0: tag -5; the error for NULL) */
inline void PushCClosure(void *function, int upvalues) { ((void (CC_CDECL *)(void *, int))0x005A3CD0)(function, upvalues); }
/* pushes a userdata with its tag (lua_pushusertag, 0x5A3D50: tag checks, luaS_createudata, tag 0) */
inline void PushUserTag(void *data, int tag) { ((void (CC_CDECL *)(void *, int))0x005A3D50)(data, tag); }
/* pushes a copy of the object (lua_pushobject, 0x5A3E10: the error "attempt to push a NOOBJECT"; set_normalized) */
inline void PushObject(Object o) { ((void (CC_CDECL *)(Object))0x005A3E10)(o); }
/* the tag of the object, the nil tag -6 for 0 (lua_tag, 0x5A3E70: the user tag for userdata and tables) */
inline int Tag(Object o) { return ((int (CC_CDECL *)(Object))0x005A3E70)(o); }
/* sets the tag of the top value, a table or userdata (lua_settag, 0x5A3F00; the error "cannot change the tag of a %.20s") */
inline void SetTag(int tag) { ((void (CC_CDECL *)(int))0x005A3F00)(tag); }
/* the next global name after the name (NULL for the first; lua_nextvar, 0x5A4000: pushes the value, top2LC) */
inline char *NextVar(const char *name) { return ((char *(CC_CDECL *)(const char *))0x005A4000)(name); }
/* the next key and value of the table object from index i; 0 at the end (lua_next, 0x5A40C0; error for a non-table) */
inline int Next(Object table, int i) { return ((int (CC_CDECL *)(Object, int))0x005A40C0)(table, i); }
/* sets the current Lua state and returns the old one (lua_setstate, 0x5A4120: writes State()) */
inline void *SetState(void *state) { return ((void *(CC_CDECL *)(void *))0x005A4120)(state); }
/* sets the line hook and returns the old one (lua_setlinehook, 0x5A4130: field +0x3C) */
inline void *SetLineHook(void *hook) { return ((void *(CC_CDECL *)(void *))0x005A4130)(hook); }
/* sets the call hook and returns the old one (lua_setcallhook, 0x5A4150: field +0x38) */
inline void *SetCallHook(void *hook) { return ((void *(CC_CDECL *)(void *))0x005A4150)(hook); }
/* sets the debug flag and returns the old one (lua_setdebug, 0x5A4170: field +0x34; was called SetupDebug, the call sets the level 1) */
inline int SetDebug(int debug) { return ((int (CC_CDECL *)(int))0x005A4170)(debug); }
/* the function object of the level-th function marker on the stack, 0 when none (lua_stackedfunction, 0x5A4190; the old
 * name ArgCheckValue was wrong; the second cdecl argument a caller pushes is ignored by the callee) */
inline Object StackedFunction(int level) { return ((Object(CC_CDECL *)(int))0x005A4190)(level); }
/* the number of upvalues of the Lua closure, 0 for others (lua_nups, 0x5A41E0) */
inline int Nups(Object function) { return ((int (CC_CDECL *)(Object))0x005A41E0)(function); }
/* the line of the function's line marker, -1 when none (lua_currentline, 0x5A4210: LUA_T_LINE -11; the old name ArgCheckResult was wrong) */
inline int CurrentLine(Object function) { return ((int (CC_CDECL *)(Object))0x005A4210)(function); }
/* the local variable as an object, its name in *name (lua_getlocal, 0x5A4240) */
inline Object GetLocal(Object function, int local, char **name) { return ((Object(CC_CDECL *)(Object, int, char **))0x005A4240)(function, local, name); }
/* sets the local from the top value; 1 on success (lua_setlocal, 0x5A42B0) */
inline int SetLocal(Object function, int local) { return ((int (CC_CDECL *)(Object, int))0x005A42B0)(function, local); }
/* the source and the defining line of a function; "(C)" and -1 for C functions (lua_funcinfo, 0x5A4350) */
inline void FuncInfo(Object function, char **source, int *linedefined) { ((void (CC_CDECL *)(Object, char **, int *))0x005A4350)(function, source, linedefined); }
/* a name of the function from the globals or the tag methods, its kind returned ("global", "tag-method" or "") (lua_getobjname, 0x5A43D0) */
inline const char *GetObjName(Object function, char **name) { return ((const char *(CC_CDECL *)(Object, char **))0x005A43D0)(function, name); }
/* opens a block of stack use; the blocks nest up to 1000 (lua_beginblock, 0x5A4460: the error "too many nested blocks") */
inline void BeginBlock() { ((void (CC_CDECL *)(void))0x005A4460)(); }
/* closes the block opened by BeginBlock (lua_endblock, 0x5A44C0: luaD_adjusttop) */
inline void EndBlock() { ((void (CC_CDECL *)(void))0x005A44C0)(); }
/* pops the top value into a reference; the lock flag (1) keeps it alive (lua_ref, 0x5A4510: luaC_ref) */
inline int Ref(int lock) { return ((int (CC_CDECL *)(int))0x005A4510)(lock); }
/* the object of a reference, 0 when it is gone (lua_getref, 0x5A4540: luaC_getref, put_luaObject) */
inline Object GetRef(int reference) { return ((Object(CC_CDECL *)(int))0x005A4540)(reference); }
/* opens the core: the state and the modules (lua_open, 0x5A4560: luaD_init, luaS_init, luaX_init, luaT_init, luaB_predefine) */
inline void Open() { ((void (CC_CDECL *)(void))0x005A4560)(); }
/* closes the core and frees the state (lua_close, 0x5A4680: tag methods, tables, closures, strings, then luaM_free) */
inline void Close() { ((void (CC_CDECL *)(void))0x005A4680)(); }
/* uncertain: registers the string library (11 functions: strlen .. gsub) through luaL_openlib (0x5AA330). Was SetupTags. */
inline void StrLibOpen() { ((void (CC_CDECL *)(void))0x005A5AE0)(); }
/* uncertain: registers the os library (11 functions, _ERRORMESSAGE .. tmpname) and the io library (appendto .. writeto,
 * with _INPUT and _OUTPUT). Was SetupLibs. */
inline void OsIoLibsOpen() { ((void (CC_CDECL *)(void))0x005A6990)(); }
/* runs a buffer as a chunk (lua_dobuffer, 0x5A75A0): 0 on success; the name is the chunk name */
inline int DoBuffer(const void *data, unsigned size, const char *name)
{
    return ((int (CC_CDECL *)(const void *, unsigned, const char *))0x005A75A0)(data, size, name);
}
/* runs a string as a chunk (lua_dostring, 0x5A7580: strlen, then DoBuffer with the string as its name): 0 on success */
inline int DoString(const char *s)
{
    return ((int (CC_CDECL *)(const char *))0x005A7580)(s);
}
/* equality of two TObjects, 1 when equal (luaO_equalObj, 0x5A7640: switch on the tag; was called EqualObjects) */
inline int EqualObj(const void *left, const void *right) { return ((int (CC_CDECL *)(const void *, const void *))0x005A7640)(left, right); }

} /* namespace lua */

#endif
