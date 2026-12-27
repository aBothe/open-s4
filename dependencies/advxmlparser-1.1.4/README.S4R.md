# AdvXMLParser 1.1.4

The XML parser the game links in (RTTI `AdvXMLParser::ParsingException`, `Exception`, `InvalidRefException`), by
Sebastien Andrivet. Licence: `LICENSE` (royalty-free; keep the notices, mark modified code).

Source: the copy in https://github.com/jrvarma/convertible-bonds, folder `AdvXMLParser`. Its own changes are `std::`
qualifications in `Elements.inl` and `Iterators.inl` (noted at the end of `LICENSE`). Nothing is modified here.

Not yet part of the build. It needs a C++ standard library, which `main\src` is built without (`-nostdinc++`). The plan
is to compile it for `x86-windows-gnu` with libc++ (the four `.cpp` files compile so) and to give the rebuilt game code
a plain C interface, so no standard library types or exceptions cross between the two.
