# AdvXMLParser 1.1.4

The XML parser the game links in (RTTI `AdvXMLParser::ParsingException`, `Exception`, `InvalidRefException`), by
Sebastien Andrivet. Licence: `LICENSE` (royalty-free; keep the notices, mark modified code).

Source: the copy in https://github.com/jrvarma/convertible-bonds, folder `AdvXMLParser`. Its own changes are `std::`
qualifications in `Elements.inl` and `Iterators.inl` (noted at the end of `LICENSE`). Nothing is modified here.

Part of the build since the XML loaders were switched over. It needs a C++ standard library, which `main\src` is built
without (`-nostdinc++`), so `build.cmd` (`:compileXmlParser`) compiles it for `x86-windows-gnu` with libc++ and the game
code reaches it through the plain C functions of `bridge/AdvXmlBridge.cpp` (header `main/src/io/xml/AdvXmlBridge.h`).
No C++ types or exceptions cross that boundary. `ParsingException::GetErrorCode` is declared by the library but never
defined, so the bridge reports the line of a parse error instead.
