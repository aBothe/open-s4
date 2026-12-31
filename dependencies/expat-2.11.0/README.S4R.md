# expat 2.11.0 (MIT, see COPYING)

The library sources of https://github.com/libexpat/libexpat (tag R_2_11_0, release archive expat-2.11.0.tar.gz, SHA-256
b3e3fcbb629e4d357a9cc0af5b146b85959bcf1cefe87e529d2c0a9234be737f, downloaded 2026-12-31): `lib\` without the entropy
sources of other systems, unchanged. `config\expat_config.h` is our own.

It is for the map editor, whose original has expat 1.x built in (the parser behind `ParseXML.cpp`); the game parses
with advxmlparser. `editor\tools\compile.ps1` builds it into `build\editor\expat.lib`; the linker takes it only once the
editor's XML reading is rebuilt. Compile with `-DXML_STATIC -I config -I lib`.
