/*
 * S4Rebuild.exe - start S4_Main.exe with the rebuilt code.
 *
 * Put S4Rebuild.exe and S4Rebuild.dll next to S4_Main.exe. The launcher starts
 * the game suspended, loads S4Rebuild.dll into it (the DLL installs the rebuilt
 * functions), then lets the game run. Command-line arguments are passed on.
 * S4_Main.exe itself is not modified; starting it directly runs the original.
 *
 * With soft_oal.dll next to them, the import of SoundEngine.dll is removed from the import table in the memory of the new
 * process, so that SoundEngine.dll and mss32.dll are never loaded; S4Rebuild.dll then provides the sound engine on OpenAL.
 * S4OPENAL=0 keeps the original sound, and so does S4REBUILD=0 unless S4OPENAL=1. It is also kept when OpenAL cannot open
 * a sound device: the launcher tries that first, because the import cannot be given back once the game runs.
 */
#include <windows.h>

static void Fail(const char *what)
{
    char msg[512];
    wsprintfA(msg, "%s (error %lu)", what, GetLastError());
    MessageBoxA(NULL, msg, "S4Rebuild", MB_ICONERROR);
}

static bool Flag(const char *name, char value)
{
    char text[4] = "";
    return GetEnvironmentVariableA(name, text, sizeof text) == 1 && text[0] == value;
}

/* opens the default device and a context as the engine will (engine/openal/OpenAl.cpp), and closes them again */
static bool OpenAlWorks(const char *library)
{
    HMODULE openAl = LoadLibraryA(library);
    if (!openAl)
        return false;
    void *(*openDevice)(const char *)         = (void *(*)(const char *))(void *)GetProcAddress(openAl, "alcOpenDevice");
    char (*closeDevice)(void *)               = (char (*)(void *))(void *)GetProcAddress(openAl, "alcCloseDevice");
    void *(*createContext)(void *, const int *) =
        (void *(*)(void *, const int *))(void *)GetProcAddress(openAl, "alcCreateContext");
    void (*destroyContext)(void *) = (void (*)(void *))(void *)GetProcAddress(openAl, "alcDestroyContext");
    bool works = false;
    if (openDevice && closeDevice && createContext && destroyContext) {
        void *device = openDevice(NULL);
        if (device) {
            void *context = createContext(device, NULL);
            if (context) {
                destroyContext(context);
                works = true;
            }
            closeDevice(device);
        }
    }
    FreeLibrary(openAl);
    return works;
}

static bool WantsOpenAl(const char *dir)
{
    if (Flag("S4OPENAL", '0') || (Flag("S4REBUILD", '0') && !Flag("S4OPENAL", '1')))
        return false;
    char path[MAX_PATH + 16];
    wsprintfA(path, "%ssoft_oal.dll", dir);
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES && OpenAlWorks(path);
}

/* Removes the import descriptor of SoundEngine.dll in the not yet initialised process: the loader runs with the first
   thread that is created there, and S4Rebuild.dll, loaded by that thread, fills the import slots before the game runs.
   The exe has no relocations, so it is mapped at the base its header names. */
static bool RemoveSoundEngineImport(HANDLE process, const char *exe)
{
    HANDLE file = CreateFileA(exe, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    static BYTE header[4096]; /* static: larger frames need __chkstk */
    DWORD read = 0;
    BOOL  ok   = ReadFile(file, header, sizeof header, &read, NULL);
    CloseHandle(file);
    if (!ok || read != sizeof header)
        return false;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)header;
    if (dos->e_lfanew < 0 || dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > sizeof header)
        return false;
    const IMAGE_NT_HEADERS32 *nt    = (const IMAGE_NT_HEADERS32 *)(header + dos->e_lfanew);
    BYTE                     *image = (BYTE *)(ULONG_PTR)nt->OptionalHeader.ImageBase;
    BYTE *table = image + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;

    /* the whole table with its terminating entry */
    static IMAGE_IMPORT_DESCRIPTOR descriptors[64];
    int count = 0, sound = -1;
    for (;; count++) {
        if (count == 64 || !ReadProcessMemory(process, table + count * sizeof descriptors[0], &descriptors[count],
                                              sizeof descriptors[0], NULL))
            return false;
        if (descriptors[count].Name == 0)
            break;
        char name[sizeof "SoundEngine.dll"];
        if (!ReadProcessMemory(process, image + descriptors[count].Name, name, sizeof name, NULL))
            continue;
        name[sizeof name - 1] = '\0';
        if (lstrcmpiA(name, "SoundEngine.dll") == 0)
            sound = count;
    }
    if (sound < 0)
        return false;
    for (int i = sound; i < count; i++)
        descriptors[i] = descriptors[i + 1];
    SIZE_T size = count * sizeof descriptors[0];
    DWORD  old  = 0;
    if (!VirtualProtectEx(process, table, size, PAGE_READWRITE, &old))
        return false;
    BOOL written = WriteProcessMemory(process, table, descriptors, size, NULL);
    VirtualProtectEx(process, table, size, old, &old);
    return written != 0;
}

extern "C" int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR args, int nShow)
{
    char dir[MAX_PATH], exe[MAX_PATH], dll[MAX_PATH], cmdLine[2048];
    (void)hInstance;
    (void)hPrev;
    (void)nShow;

    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    while (n > 0 && dir[n - 1] != '\\')
        n--;
    dir[n] = '\0';
    wsprintfA(exe, "%sS4_Main.exe", dir);
    wsprintfA(dll, "%sS4Rebuild.dll", dir);
    if (GetFileAttributesA(exe) == INVALID_FILE_ATTRIBUTES || GetFileAttributesA(dll) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxA(NULL, "S4Rebuild.exe must be in the folder of S4_Main.exe, together with S4Rebuild.dll.",
                    "S4Rebuild", MB_ICONERROR);
        return 1;
    }
    wsprintfA(cmdLine, "\"%s\"%s%s", exe, args && *args ? " " : "", args ? args : "");

    STARTUPINFOA        si;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(exe, cmdLine, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, dir, &si, &pi)) {
        Fail("Could not start S4_Main.exe");
        return 1;
    }

    if (WantsOpenAl(dir) && !RemoveSoundEngineImport(pi.hProcess, exe))
        MessageBoxA(NULL, "Could not switch the game to OpenAL; it runs with the original sound engine.", "S4Rebuild",
                    MB_ICONWARNING);

    /* LoadLibraryA(dll) on a thread of the new process; kernel32 is at the same address in every 32-bit process */
    SIZE_T size   = lstrlenA(dll) + 1;
    void  *remote = VirtualAllocEx(pi.hProcess, NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    DWORD  loaded = 0;
    if (remote && WriteProcessMemory(pi.hProcess, remote, dll, size, NULL)) {
        LPTHREAD_START_ROUTINE loadLibrary =
            (LPTHREAD_START_ROUTINE)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
        HANDLE thread = CreateRemoteThread(pi.hProcess, NULL, 0, loadLibrary, remote, 0, NULL);
        if (thread) {
            WaitForSingleObject(thread, 30000);
            GetExitCodeThread(thread, &loaded);
            CloseHandle(thread);
        }
    }
    if (remote)
        VirtualFreeEx(pi.hProcess, remote, 0, MEM_RELEASE);

    if (!loaded) {
        Fail("Could not load S4Rebuild.dll into the game");
        TerminateProcess(pi.hProcess, 1);
    } else {
        ResumeThread(pi.hThread);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return loaded ? 0 : 1;
}
