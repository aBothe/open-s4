# Differences of the rebuild (not bugs of the original)

Bugs of the original are in [BUGS.md](../BUGS.md). This file lists where the rebuilt code behaves differently on purpose, or in a way that does not change the game's results.

- **Settings reader 0x4E69F0** keeps its success flag in a local instead of in the argument slot (bug 62).
- **CFile** builds its fopen mode text ("rb" ...) in a stack buffer instead of a `std::string`, so it makes one heap allocation less.
- **BaseLib file functions** free their temporary strings before they throw instead of while unwinding.
- **Surface creation** (`GfxSurfaceCreate.cpp`) creates the 2D offscreen surfaces of the sizes 400x400, 210x168, 210x256, 210x40, 281x210, 1071x98 and 240x160 in system memory although the engine asks for video memory (not in the original). The frame of a Romans 1 mission drops from about 350 ms to about 80 ms of blit time, and the picture looks the same in the checked screenshot (the picture differs from the original only by unit animation). The rule matches by size, not by surface. Details: [slow-frames.md](slow-frames.md).
- **Object registry:** the registry's vector gets the allocator byte 0 (the original copies an unset stack byte into it, which the vector never reads).
- **Exceptions and cleanup:** where the original relied on C++ unwinding to destroy locals (menu state constructor, 0x4D59C0), an exception passes through the rebuilt frame and its temporary strings leak.
- **`catch(...)`** blocks are emulated with SEH, which catches the same exceptions.
- **`catch (CBBFileException&)`** (CSoundManager.cpp, CGfxManager.cpp, CStateLoadGame.cpp) is emulated the same way with a test of the thrown type (`CATCH_TYPE_TRY`). It destroys the exception object before the catch body instead of after it. A catch body that reads the object (the loader, 0x4D5FC3: cause and file name of a `CBBFileException`) reads `frame.thrown`, a copy of the object's first 0x120 bytes that the handler makes before destroying it.
- **Hook table:** the `assumedUnused` flag only marks entries; the trampolines only log (see the README, "Assumed-unused hooks").
