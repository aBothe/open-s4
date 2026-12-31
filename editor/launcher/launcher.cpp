/*
 * S4EditorRebuild.exe - starts S4Editor.exe with the rebuilt functions.
 *
 * The editor is started suspended, S4EditorRebuild.dll (next to this launcher) is loaded into it and replaces the rebuilt
 * functions, then the editor runs. S4Editor.exe is not modified. The launcher is either put next to S4Editor.exe or the
 * environment variable S4REBUILD_EDITOR names the full path of S4Editor.exe. Command-line arguments are passed on.
 */
#include <windows.h>

static void Fail(const char *what)
{
    char message[1024];
    wsprintfA(message, "%s (error %lu)", what, GetLastError());
    MessageBoxA(NULL, message, "S4EditorRebuild", MB_ICONERROR);
}

extern "C" int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR arguments, int)
{
    static char directory[MAX_PATH], editor[MAX_PATH], editorDirectory[MAX_PATH], dll[MAX_PATH], commandLine[2048];

    DWORD length = GetModuleFileNameA(NULL, directory, MAX_PATH);
    while (length > 0 && directory[length - 1] != '\\')
        length--;
    directory[length] = '\0';
    wsprintfA(dll, "%sS4EditorRebuild.dll", directory);

    length = GetEnvironmentVariableA("S4REBUILD_EDITOR", editor, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        wsprintfA(editor, "%sS4Editor.exe", directory);
    lstrcpyA(editorDirectory, editor);
    length = lstrlenA(editorDirectory);
    while (length > 0 && editorDirectory[length - 1] != '\\')
        length--;
    editorDirectory[length] = '\0';

    if (GetFileAttributesA(editor) == INVALID_FILE_ATTRIBUTES || GetFileAttributesA(dll) == INVALID_FILE_ATTRIBUTES) {
        Fail("S4Editor.exe or S4EditorRebuild.dll not found");
        return 1;
    }
    wsprintfA(commandLine, "\"%s\"%s%s", editor, arguments && *arguments ? " " : "", arguments ? arguments : "");

    STARTUPINFOA startup;
    ZeroMemory(&startup, sizeof startup);
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process;
    if (!CreateProcessA(editor, commandLine, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, editorDirectory, &startup, &process)) {
        Fail("Could not start S4Editor.exe");
        return 1;
    }

    /* LoadLibraryA(dll) on a thread of the new process; kernel32 is at the same address in every 32-bit process */
    SIZE_T size   = lstrlenA(dll) + 1;
    void  *remote = VirtualAllocEx(process.hProcess, NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    DWORD  loaded = 0;
    if (remote && WriteProcessMemory(process.hProcess, remote, dll, size, NULL)) {
        LPTHREAD_START_ROUTINE loadLibrary =
            (LPTHREAD_START_ROUTINE)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
        HANDLE thread = CreateRemoteThread(process.hProcess, NULL, 0, loadLibrary, remote, 0, NULL);
        if (thread) {
            WaitForSingleObject(thread, 30000);
            GetExitCodeThread(thread, &loaded);
            CloseHandle(thread);
        }
    }
    if (remote)
        VirtualFreeEx(process.hProcess, remote, 0, MEM_RELEASE);

    if (!loaded) {
        Fail("Could not load S4EditorRebuild.dll into the editor");
        TerminateProcess(process.hProcess, 1);
    } else {
        ResumeThread(process.hThread);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return loaded ? 0 : 1;
}
