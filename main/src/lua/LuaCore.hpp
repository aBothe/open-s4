/* LuaCore.hpp - the Lua API as the rebuild uses it, by name.
 *
 * The library is upstream Lua 3.2.1 (dependencies/lua-3.2.1), built into S4Rebuild.dll; the exe's own, identical copy
 * is no longer run: its entries (the address in each comment) are hooked to these functions, so original code reaches
 * the same library. The functions are defined in LuaCore.cpp, so this header does not include lua.h, whose macros
 * would clash with names in the callers. Stack indices count from 1, and the "int" results are stack indices or flags
 * as noted per function. The layer is a base-level API like msvc6 (no game types).
 *
 * Names: the upstream name without its "lua_" prefix, in CamelCase (lua_rawgettable -> RawGetTable). Of the internal
 * API only luaA_Address and luaO_equalObj have a wrapper (they are used).
 *
 * S4REBUILD_SKIP on one of the Lua entry hooks would put the exe's library back for original callers only, on the
 * same state and with another heap: do not skip them. */
#ifndef S4R_LUA_CORE_HPP
#define S4R_LUA_CORE_HPP

#include "msvc6.h"

#include <stdint.h>

extern "C" {
typedef struct lua_State lua_State;
extern lua_State *lua_state; /* the library's current state (lstate.c) */
}

namespace lua {

/* lua_Object: an index of the stack, counted from 1; 0 is LUA_NOOBJECT */
typedef unsigned int Object;

/* the current state of the linked core, a lua_State pointer */
inline void *&State() { return reinterpret_cast<void *&>(::lua_state); }

/* the TObject at the object (luaA_Address, 0x5A3470): NULL for 0 (the stack base at +4, index * 16 - 16) */
void *Address(Object o);
/* the argument number (1 for the first) of the C function's parameters as an object (lua_lua2C, 0x5A35A0); 0 when out of range */
Object Lua2C(int number);
/* pops the top value and returns it as an object (lua_pop, 0x5A34F0: checkCparams(1), then put_luaObjectonTop) */
Object Pop();
/* calls the function object with the values above the C base; 1 for a NOOBJECT function, else the status (lua_callfunction, 0x5A35C0) */
int CallFunction(Object function);
/* the tag method of the tag and event, as an object (lua_gettagmethod, 0x5A3680: luaT_gettagmethod, then put_luaObject) */
Object GetTagMethod(int tag, const char *event);
/* sets the tag method from the top value (popped into the object), returns the object (lua_settagmethod, 0x5A3700) */
Object SetTagMethod(int tag, const char *event);
/* the _ERRORMESSAGE global: the old value is returned, the top value replaces it (lua_seterrormethod, 0x5A3730: names the global) */
Object SetErrorMethod();
/* key and table on the stack, the value (with tag methods) replaces the key (lua_gettable, 0x5A3760: checkCparams(2), luaV_gettable) */
Object GetTable();
/* the raw form of GetTable (lua_rawgettable, 0x5A3780: checkCparams(2); the error "indexed expression not a table in rawgettable") */
Object RawGetTable();
/* table, key and value on the stack, with tag methods (lua_settable, 0x5A37F0: checkCparams(3), luaV_settable, pops 2) */
void SetTable();
/* the raw form of SetTable (lua_rawsettable, 0x5A3820: checkCparams(3), luaV_rawsettable) */
void RawSetTable();
/* an empty table as an object (lua_createtable, 0x5A3840: luaC_checkGC, luaH_new(0), tag -3, put_luaObject) */
Object CreateTable();
/* the value of the global as an object (lua_getglobal, 0x5A3870: luaD_checkstack(2), luaV_getglobal, put_luaObjectonTop) */
Object GetGlobal(const char *name);
/* the value of the global as an object, without tag methods (lua_rawgetglobal, 0x5A3890: the globalval at +0x10 of the string) */
Object RawGetGlobal(const char *name);
/* pops the top value into the global (lua_setglobal, 0x5A38B0: checkCparams(1), luaV_setglobal) */
void SetGlobal(const char *name);
/* pops the top value into the global without tag methods (lua_rawsetglobal, 0x5A38E0: luaS_rawsetglobal of top - 1) */
void RawSetGlobal(const char *name);
/* 1 for nil (lua_isnil, 0x5A3920: tag -6) */
int IsNil(Object o);
/* 1 for a table (lua_istable, 0x5A3950: tag -3; the table tag of lua_createtable) */
int IsTable(Object o);
/* 1 for userdata (lua_isuserdata, 0x5A3980: tag 0) */
int IsUserdata(Object o);
/* 1 for a C function (lua_iscfunction, 0x5A39B0: lua_tag == -5) */
int IsCFunction(Object o);
/* 1 for a number, or a string that converts to one (lua_isnumber, 0x5A39D0: tag -1, else luaV_tonumber == 0) */
int IsNumber(Object o);
/* 1 for a string or a number (lua_isstring, 0x5A3A10: lua_tag -2 or -1) */
int IsString(Object o);
/* 1 for a Lua or C function (lua_isfunction, 0x5A3A30: lua_tag -4 or -5) */
int IsFunction(Object o);
/* the number of the object, 0.0 when not a number (lua_getnumber, 0x5A3A50: a double on the x87 stack) */
double GetNumber(Object o);
/* the string of the object, NULL when none (lua_getstring, 0x5A3AA0: luaV_tostring, then svalue at +0x28) */
const char *GetString(Object o);
/* the length of the string, 0 when none (lua_strlen, 0x5A3AF0: tsvalue->len at +0x20) */
long StrLen(Object o);
/* the data of the userdata, NULL when not userdata (lua_getuserdata, 0x5A3B40: tag 0, then the data at +0x14) */
void *GetUserdata(Object o);
/* the C function of the object, NULL when not a C function (lua_getcfunction, 0x5A3B70: iscfunction, then fvalue) */
void *GetCFunction(Object o);
/* pushes nil (lua_pushnil, 0x5A3BD0: tag -6) */
void PushNil();
/* pushes a number (lua_pushnumber, 0x5A3C00: tag -1, the double at +8) */
void PushNumber(double value);
/* the same entry for a Lua C function that returns the entry's eax (the native's result count) */
int PushNumberResult(double value);
/* pushes a string of len bytes (lua_pushlstring, 0x5A3C50: luaS_newlstr, tag -2, luaC_checkGC) */
void PushLString(const char *value, long len);
/* pushes a string, nil for NULL (lua_pushstring, 0x5A3CA0: strlen, then PushLString; NULL goes to PushNil) */
void PushString(const char *value);
/* pushes a C function with its upvalue count (lua_pushcclosure, 0x5A3CD0: tag -5; the error for NULL) */
void PushCClosure(void *function, int upvalues);
/* pushes a userdata with its tag (lua_pushusertag, 0x5A3D50: tag checks, luaS_createudata, tag 0) */
void PushUserTag(void *data, int tag);
/* pushes a copy of the object (lua_pushobject, 0x5A3E10: the error "attempt to push a NOOBJECT"; set_normalized) */
void PushObject(Object o);
/* the tag of the object, the nil tag -6 for 0 (lua_tag, 0x5A3E70: the user tag for userdata and tables) */
int Tag(Object o);
/* sets the tag of the top value, a table or userdata (lua_settag, 0x5A3F00; the error "cannot change the tag of a %.20s") */
void SetTag(int tag);
/* the next global name after the name (NULL for the first; lua_nextvar, 0x5A4000: pushes the value, top2LC) */
char *NextVar(const char *name);
/* the next key and value of the table object from index i; 0 at the end (lua_next, 0x5A40C0; error for a non-table) */
int Next(Object table, int i);
/* sets the current Lua state and returns the old one (lua_setstate, 0x5A4120: writes State()) */
void *SetState(void *state);
/* sets the line hook and returns the old one (lua_setlinehook, 0x5A4130: field +0x3C) */
void *SetLineHook(void *hook);
/* sets the call hook and returns the old one (lua_setcallhook, 0x5A4150: field +0x38) */
void *SetCallHook(void *hook);
/* sets the debug flag and returns the old one (lua_setdebug, 0x5A4170: field +0x34; was called SetupDebug, the call sets the level 1) */
int SetDebug(int debug);
/* the function object of the level-th function marker on the stack, 0 when none (lua_stackedfunction, 0x5A4190; the old
 * name ArgCheckValue was wrong; the second cdecl argument a caller pushes is ignored by the callee) */
Object StackedFunction(int level);
/* the number of upvalues of the Lua closure, 0 for others (lua_nups, 0x5A41E0) */
int Nups(Object function);
/* the line of the function's line marker, -1 when none (lua_currentline, 0x5A4210: LUA_T_LINE -11; the old name ArgCheckResult was wrong) */
int CurrentLine(Object function);
/* the local variable as an object, its name in *name (lua_getlocal, 0x5A4240) */
Object GetLocal(Object function, int local, char **name);
/* sets the local from the top value; 1 on success (lua_setlocal, 0x5A42B0) */
int SetLocal(Object function, int local);
/* the source and the defining line of a function; "(C)" and -1 for C functions (lua_funcinfo, 0x5A4350) */
void FuncInfo(Object function, char **source, int *linedefined);
/* a name of the function from the globals or the tag methods, its kind returned ("global", "tag-method" or "") (lua_getobjname, 0x5A43D0) */
const char *GetObjName(Object function, char **name);
/* opens a block of stack use; the blocks nest up to 1000 (lua_beginblock, 0x5A4460: the error "too many nested blocks") */
void BeginBlock();
/* closes the block opened by BeginBlock (lua_endblock, 0x5A44C0: luaD_adjusttop) */
void EndBlock();
/* pops the top value into a reference; the lock flag (1) keeps it alive (lua_ref, 0x5A4510: luaC_ref) */
int Ref(int lock);
/* the object of a reference, 0 when it is gone (lua_getref, 0x5A4540: luaC_getref, put_luaObject) */
Object GetRef(int reference);
/* opens the core: the state and the modules (lua_open, 0x5A4560: luaD_init, luaS_init, luaX_init, luaT_init, luaB_predefine) */
void Open();
/* closes the core and frees the state (lua_close, 0x5A4680: tag methods, tables, closures, strings, then luaM_free) */
void Close();
/* registers the string library (lua_strlibopen, 0x5A5AE0: strlen .. gsub) */
void StrLibOpen();
/* registers the I/O and system functions (lua_iolibopen, 0x5A6990: _ERRORMESSAGE .. tmpname, appendto .. writeto) */
void OsIoLibsOpen();
/* runs a buffer as a chunk (lua_dobuffer, 0x5A75A0): 0 on success; the name is the chunk name */
int DoBuffer(const void *data, unsigned size, const char *name);
/* runs a string as a chunk (lua_dostring, 0x5A7580: strlen, then DoBuffer with the string as its name): 0 on success */
int DoString(const char *s);
/* equality of two TObjects, 1 when equal (luaO_equalObj, 0x5A7640: switch on the tag; was called EqualObjects) */
int EqualObj(const void *left, const void *right);

} /* namespace lua */

#endif
