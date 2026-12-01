# The Book 1 converters (retired)

These scripts converted The Broken Seal (`games/tbs`) into Book 1 (`games/book1`): its scenes, maps,
tilesets, World Map, text, sprites, music and id headers, in the form The Lost Age's engine reads.
They ran on every build until 1 December 2026. `games/book1` is now source in its own right, and the
build no longer runs them.

They are kept as the record of how each file came to be, and for porting a later change of the
Alchemy project's to The Broken Seal by hand. Do not run them over `games/book1`: they write one
language at a time and would undo both the six-language merge (`merge_languages.py`) and any edit
made since.

Still in use:

- `set_playtest.py NUMBER` writes a playtest's number into the build's credits page.
- `scenes.txt` lists Book 1's scenes, for reference.
