/* config/CConfigManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCONFIGMANAGER_HPP
#define S4R_CCONFIGMANAGER_HPP

#include "msvc6.h"

/* BaseLib configuration manager (singleton behind GetConfig 0x5994E0, vtable 0x604EF0) */
namespace config {
class CConfigManager {
public:
    void SetCommandLine(const char *sec, unsigned argc, char **argv)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, unsigned, char **))VFUNC(this, 2))(this, sec, argc, argv);
    }
    int GetInt(const char *sec, const char *key, int def)
    {
        return ((int (CC_THISCALL *)(CConfigManager *, const char *, const char *, int))VFUNC(this, 3))(this, sec, key, def);
    }
    /* returns std::string: hidden out pointer first */
    MsvcString *GetString(MsvcString *ret, const char *sec, const char *key, const MsvcString *def)
    {
        return ((MsvcString * (CC_THISCALL *)(CConfigManager *, MsvcString *, const char *, const char *, const MsvcString *))
                    VFUNC(this, 5))(this, ret, sec, key, def);
    }
    /* number of keys of a section (the playlist loader, CSoundManager.cpp, takes it as the number of entries) */
    int GetKeyCount(const char *sec) { return ((int (CC_THISCALL *)(CConfigManager *, const char *))VFUNC(this, 10))(this, sec); }
    void *GetEntry(const char *sec, const char *key)
    {
        return ((void *(CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 6))(this, sec, key);
    }
    void RegisterTable(const void *table, int count)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const void *, int))VFUNC(this, 7))(this, table, count);
    }
    void Save(const char *sec, const char *path)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 9))(this, sec, path);
    }
    void Register(const char *sec, const char *key, void *var)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, const char *, void *))VFUNC(this, 12))(this, sec, key, var);
    }
    bool LoadFile(const char *path, const char *sec)
    {
        return ((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 16))(this, path, sec);
    }
};
}
/* config entry: vfunc 5 = set from a std::string */
#define ConfigEntry_SetString(e, s) ((void (CC_THISCALL *)(void *, const MsvcString *))VFUNC(e, 5))(e, s)

/* its vtables (CConfigManager.cpp) */
#define VTBL_ConfigManagerBase  ((const void *)0x00604EAC)
#define VTBL_ConfigManager      ((const void *)0x00604EF0)

#endif
