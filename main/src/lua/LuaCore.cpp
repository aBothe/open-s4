/* LuaCore.cpp - the wrappers of LuaCore.hpp: each calls the function of the same name in the Lua 3.2.1 library
 * (dependencies/lua-3.2.1). The library takes "char *" where it only reads; text() drops the const. */
#include "lua/LuaCore.hpp"

extern "C" {
#include "lapi.h"
#include "lauxlib.h"
#include "lua.h"
#include "luadebug.h"
#include "lualib.h"
}

namespace lua {

namespace {
char *text(const char *s) { return const_cast<char *>(s); }
} /* namespace */

void *Address(Object o)
{
    return luaA_Address(o);
}

Object Lua2C(int number)
{
    return lua_lua2C(number);
}

Object Pop()
{
    return lua_pop();
}

int CallFunction(Object function)
{
    return lua_callfunction(function);
}

Object GetTagMethod(int tag, const char *event)
{
    return lua_gettagmethod(tag, text(event));
}

Object SetTagMethod(int tag, const char *event)
{
    return lua_settagmethod(tag, text(event));
}

Object SetErrorMethod()
{
    return lua_seterrormethod();
}

Object GetTable()
{
    return lua_gettable();
}

Object RawGetTable()
{
    return lua_rawgettable();
}

void SetTable()
{
    lua_settable();
}

void RawSetTable()
{
    lua_rawsettable();
}

Object CreateTable()
{
    return lua_createtable();
}

Object GetGlobal(const char *name)
{
    return lua_getglobal(text(name));
}

Object RawGetGlobal(const char *name)
{
    return lua_rawgetglobal(text(name));
}

void SetGlobal(const char *name)
{
    lua_setglobal(text(name));
}

void RawSetGlobal(const char *name)
{
    lua_rawsetglobal(text(name));
}

int IsNil(Object o)
{
    return lua_isnil(o);
}

int IsTable(Object o)
{
    return lua_istable(o);
}

int IsUserdata(Object o)
{
    return lua_isuserdata(o);
}

int IsCFunction(Object o)
{
    return lua_iscfunction(o);
}

int IsNumber(Object o)
{
    return lua_isnumber(o);
}

int IsString(Object o)
{
    return lua_isstring(o);
}

int IsFunction(Object o)
{
    return lua_isfunction(o);
}

double GetNumber(Object o)
{
    return lua_getnumber(o);
}

const char *GetString(Object o)
{
    return lua_getstring(o);
}

long StrLen(Object o)
{
    return lua_strlen(o);
}

void *GetUserdata(Object o)
{
    return lua_getuserdata(o);
}

void *GetCFunction(Object o)
{
    return reinterpret_cast<void *>(lua_getcfunction(o));
}

void PushNil()
{
    lua_pushnil();
}

void PushNumber(double value)
{
    lua_pushnumber(value);
}

int PushNumberResult(double value)
{
    lua_pushnumber(value);
    return static_cast<int>(reinterpret_cast<intptr_t>(State()));
}

void PushLString(const char *value, long len)
{
    lua_pushlstring(text(value), len);
}

void PushString(const char *value)
{
    lua_pushstring(text(value));
}

void PushCClosure(void *function, int upvalues)
{
    lua_pushcclosure(reinterpret_cast<lua_CFunction>(function), upvalues);
}

void PushUserTag(void *data, int tag)
{
    lua_pushusertag(data, tag);
}

void PushObject(Object o)
{
    lua_pushobject(o);
}

int Tag(Object o)
{
    return lua_tag(o);
}

void SetTag(int tag)
{
    lua_settag(tag);
}

char *NextVar(const char *name)
{
    return lua_nextvar(text(name));
}

int Next(Object table, int i)
{
    return lua_next(table, i);
}

void *SetState(void *state)
{
    return lua_setstate(static_cast<lua_State *>(state));
}

void *SetLineHook(void *hook)
{
    return reinterpret_cast<void *>(lua_setlinehook(reinterpret_cast<lua_LHFunction>(hook)));
}

void *SetCallHook(void *hook)
{
    return reinterpret_cast<void *>(lua_setcallhook(reinterpret_cast<lua_CHFunction>(hook)));
}

int SetDebug(int debug)
{
    return lua_setdebug(debug);
}

Object StackedFunction(int level)
{
    return lua_stackedfunction(level);
}

int Nups(Object function)
{
    return lua_nups(function);
}

int CurrentLine(Object function)
{
    return lua_currentline(function);
}

Object GetLocal(Object function, int local, char **name)
{
    return lua_getlocal(function, local, name);
}

int SetLocal(Object function, int local)
{
    return lua_setlocal(function, local);
}

void FuncInfo(Object function, char **source, int *linedefined)
{
    lua_funcinfo(function, source, linedefined);
}

const char *GetObjName(Object function, char **name)
{
    return lua_getobjname(function, name);
}

void BeginBlock()
{
    lua_beginblock();
}

void EndBlock()
{
    lua_endblock();
}

int Ref(int lock)
{
    return lua_ref(lock);
}

Object GetRef(int reference)
{
    return lua_getref(reference);
}

void Open()
{
    lua_open();
}

void Close()
{
    lua_close();
}

void StrLibOpen()
{
    lua_strlibopen();
}

void OsIoLibsOpen()
{
    lua_iolibopen();
}

int DoBuffer(const void *data, unsigned size, const char *name)
{
    return lua_dobuffer(static_cast<char *>(const_cast<void *>(data)), static_cast<int>(size), text(name));
}

int DoString(const char *s)
{
    return lua_dostring(text(s));
}

int EqualObj(const void *left, const void *right)
{
    return luaO_equalObj(static_cast<TObject *>(const_cast<void *>(left)), static_cast<TObject *>(const_cast<void *>(right)));
}

} /* namespace lua */
