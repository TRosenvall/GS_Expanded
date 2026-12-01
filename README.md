> **This fork is Golden Sun: Expanded.** It adds one build to the Alchemy project, `make gs-en`,
> which puts both games in a single ROM: The Broken Seal plays on The Lost Age's engine and a
> finished file carries on into The Lost Age. The twelve original editions still build byte for
> byte. Start at [`docs/book1/README.md`](docs/book1/README.md). Everything below is the Alchemy
> project's own README.

# <img src="https://alchemy.pascalpixel.com/icon.svg" width="32" height="32" alt="The Alchemy project"> The Alchemy project

The Alchemy project is a reconstruction of the source code of
[Golden Sun](<https://en.wikipedia.org/wiki/Golden_Sun_(video_game)>) (2001) and
[Golden Sun: The Lost Age](https://en.wikipedia.org/wiki/Golden_Sun:_The_Lost_Age)
(2002), developed by
[Camelot Software Planning](https://en.wikipedia.org/wiki/Camelot_Software_Planning).
The reconstruction was undertaken for the purpose of study, and is a 100%
[matching decompilation](docs/tbs/glossary.md#matching-decompilation): each of
the twelve retail editions compiles to a binary identical to its cartridge. The
match is one of bytes; a small part of the source remains in assembly.

> Note: Both games remain commercially available, and the reconstruction is not
> a substitute for them.

Documentation is provided [within this repository](games/README.md) and at
[alchemy.pascalpixel.com](https://alchemy.pascalpixel.com). The method,
findings, limitations, and build instructions are given in
[CONTRIBUTING.md](CONTRIBUTING.md).

[![Alchemy’s documentation on the field menus: Isaac opens the menu in Vale, above a diagram of what opens each menu, beside the guide’s sidebar](https://alchemy.pascalpixel.com/docs.png)](https://alchemy.pascalpixel.com)

## Acknowledgements

_Golden Sun_, its characters, music, art, and original code are the work of
Camelot Software Planning and were published by Nintendo. The Alchemy project is
unofficial; neither company is involved in it or endorses it.

The project acknowledges its debt to [pret](https://github.com/pret), to
[GBATEK](https://problemkaputt.de/gbatek.htm), to simonlindholm’s
[decomp-permuter](https://github.com/simonlindholm/decomp-permuter), to Telago’s
walkthroughs of
[Golden Sun](https://gamefaqs.gamespot.com/gba/468548-golden-sun/faqs/39216) and
[The Lost Age](https://gamefaqs.gamespot.com/gba/561356-golden-sun-the-lost-age/faqs/44287),
and to Tarpman, Karathan, and Coaltergeist for earlier public work identifying
the compiler.
