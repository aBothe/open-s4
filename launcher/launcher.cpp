/*
 * S4Rebuild.exe - start S4_Main.exe with the rebuilt code.
 *
 * Put S4Rebuild.exe and S4Rebuild.dll next to S4_Main.exe. The launcher starts
 * the game suspended, loads S4Rebuild.dll into it (the DLL installs the rebuilt
 * functions), then lets the game run. Command-line arguments are passed on.
 * S4_Main.exe itself is not modified; starting it directly runs the original.
 */
#include <windows.h>

static void Fail(const char *what)
{
    char msg[512];
    wsprintfA(msg, "%s (error %lu)", what, GetLastError());
    MessageBoxA(NULL, msg, "S4Rebuild", MB_ICONERROR);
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
