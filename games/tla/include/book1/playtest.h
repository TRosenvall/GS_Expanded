// The playtest aids of the expanded build: 1 puts them in, 0 leaves them out. They are out unless
// the build is run as `make gs-en GS_PLAYTEST=1`.
//
// - The chest in Sol Sanctum that holds a Herb (the room before the Elemental Stars) holds the
//   playtest gloves instead: the unused second Spirit Gloves' row, which here adds 999 Attack and
//   127 Defense, multiplies HP, PP and Defense by 12.7 and adds 127 Venus power.
// - Isaac knows Grand Gaia from the end of the prologue.
#ifndef BOOK1_PLAYTEST_H
#define BOOK1_PLAYTEST_H
#ifndef GS_PLAYTEST
#define GS_PLAYTEST 0
#endif
#endif
