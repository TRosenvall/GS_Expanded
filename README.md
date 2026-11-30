# <img src="https://alchemy.pascalpixel.com/icon.svg" width="32" height="32" alt="The Alchemy project"> The Alchemy project

The Alchemy project reconstructs the source code of
[Golden Sun](<https://en.wikipedia.org/wiki/Golden_Sun_(video_game)>) (2001) and
[Golden Sun: The Lost Age](https://en.wikipedia.org/wiki/Golden_Sun:_The_Lost_Age)
(2002), two role-playing games developed by
[Camelot Software Planning](https://en.wikipedia.org/wiki/Camelot_Software_Planning)
for the [Game Boy Advance](https://en.wikipedia.org/wiki/Game_Boy_Advance). The
reconstruction is a 100%
[matching decompilation](docs/tbs/glossary.md#matching-decompilation): each of
the twelve retail editions, six languages of each game, compiles to the same
bytes as its cartridge. The match is one of bytes; a small part of the source
remains in assembly. The work was undertaken for study, and it yields a readable
source tree and a documented account of how the games work.

> Note: Both games remain commercially available; this reconstruction is not a
> substitute for them.

[![Alchemy’s documentation on the field menus: Isaac opens the menu in Vale, above a diagram of what opens each menu, beside the guide’s sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

## Subject

The games’ source code has never been published. They are two connected
role-playing games, of 201 and 325 scenes on cartridges of 8 MB and 16 MB, a
scale comparable to home-console titles of the period. Both run on a single
custom engine that achieves pseudo-3D effects on a 16.8 MHz handheld with no 3D
graphics hardware. They are for these reasons a valuable case study in how
software of their period was made.

## Method

The work is a clean-room reconstruction: it derives only from the project’s own
cartridge dumps and from publicly available documentation,[^gbatek][^sgl] and
from no leaked source code or development material. Each routine was rewritten
in C until compilers of the period reproduced the original machine code exactly.
The whole is verified by building every edition and comparing it with its
cartridge by checksum. The procedure is set out in
[CONTRIBUTING.md](CONTRIBUTING.md).

## Findings

1. **Lineage.** Thirty-seven routines of the games’ system library correspond to
   routines of SGL,[^sgl] Sega’s library for the
   [Saturn](https://en.wikipedia.org/wiki/Sega_Saturn), a platform for which
   Camelot had previously developed
   [Shining Force III](https://en.wikipedia.org/wiki/Shining_Force_III). They
   share its fixed-point format, its 65,536-unit angle, and its 12-word matrix,
   with the bookkeeping reduced to fit 32 KB of fast memory
   ([comparison](games/tbs/src/system/README.md#sgl-lineage-and-call-reference)).
2. **Compiler.** The games appear to have been compiled with a development
   snapshot of [GCC](https://en.wikipedia.org/wiki/GNU_Compiler_Collection) 2.96
   from July 2000, a line the GCC project never released.[^gcc] The
   identification rests on earlier public work by Tarpman, Karathan, and
   Coaltergeist.
3. **Architecture.** Cutscenes, menus, and battles are written as straight-line
   C: a single blocking call advances the game by one tick, and an engine loop
   starts each mode of play from a clean state
   ([the engine guide](docs/tbs/engine.md)).
4. **The sequel.** The Lost Age is a direct evolution of the first game’s code,
   and two pieces of that code show that it was forked from the Japanese edition
   ([comparison of the two games](docs/tla/sequel.md)).
5. **Development tools.** Camelot’s debug mode and its test rooms, ten in the
   first game and twelve in the second, remain on the retail cartridges behind a
   single flag ([first game](docs/tbs/debug.md),
   [second game](docs/tla/debug.md)).

The full account is published at
**[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com)**, and within this
repository beginning at [`games/README.md`](games/README.md): guides to each
part of the engine, every town and dungeon as a rendered map, and a cross-linked
reference to the C source.

## Limitations

- A match shows that the compiled bytes agree. It does not show that the source
  reads as Camelot wrote it: identifiers, comments, and the arrangement of files
  are the project’s own, since none survive in a cartridge.
- A small part of the code remains in assembly, and some of the C is still
  shaped to satisfy the compiler. Both are marked in the source.
- The lineage and the compiler are inferred from the code. Neither is documented
  by the games’ makers.

## Acknowledgements

_Golden Sun_, its characters, music, art, and original code are the work of
Camelot Software Planning and were published by Nintendo. Alchemy is an
unofficial project; neither company is involved in it or endorses it.

The project is indebted to the following public work:

- [pret](https://github.com/pret), whose reconstructions of the Pokémon games
  established the standards followed here, and whose
  [agbcc](https://github.com/pret/agbcc) compiles the games’ sound and save
  code.
- Tarpman, Karathan, and Coaltergeist, for earlier public work identifying the
  GCC 2.96 compiler snapshot and one of the options it was run with,
  `-fcall-used-r4`.
- [simonlindholm](https://github.com/simonlindholm), for
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), used to
  find matching code.
- Telago, whose GameFAQs walkthroughs of
  [Golden Sun](https://gamefaqs.gamespot.com/gba/468548-golden-sun/faqs/39216)
  and
  [The Lost Age](https://gamefaqs.gamespot.com/gba/561356-golden-sun-the-lost-age/faqs/44287)
  supplied the names of many places.

[^gbatek]:
    nocash, [_GBATEK_](https://problemkaputt.de/gbatek.htm), the hardware
    reference from which GBA hardware names and ARM7TDMI timings are taken.

[^sgl]:
    Sega,
    [_SGL reference manual_](https://www.infochunk.com/saturn/segahtml_en/sgl/sglr/),
    whose names and layout the reconstructed system library follows.

[^gcc]:
    GCC Steering Committee, [_GCC 2.96_](https://gcc.gnu.org/gcc-2.96.html), 6
    October 2000.
