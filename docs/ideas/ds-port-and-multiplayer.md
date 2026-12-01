# Future projects: DS port and multiplayer

Notes from a planning conversation on 28 November 2026. Nothing here is part
of the current project, which stays a true GBA ROM hack. These are ideas for
what comes after it, with the reasoning behind each conclusion, so they do
not have to be worked out again.

Several points below are expectations, not things anyone tested. They are
marked.

## The current project's boundary

The combined ROM (The Broken Seal and The Lost Age on The Lost Age's engine)
stays within real GBA limits, so it runs on stock emulators, including Delta
on iPhone, and on hardware. Higher-resolution graphics wait for a later
recompilation. See `GAPS.md` for what is left here.

## Why not push the GBA further

- **An emulator still presents a GBA.** 240×160 pixels, the same RAM and
  video memory, and a 32 MB ROM limit (the limit is the address space, not
  the cartridge). An emulator-only hack gains leniency and conveniences, not
  capability.
- **A modified BIOS changes nothing.** The BIOS is a small program; the
  hardware is defined by the emulator's code.
- **A modified emulator core could add capability** (faster CPU, bigger ROM,
  more RAM are easy; higher resolution is as hard as writing new video
  hardware). But it would not run in the App Store's Delta, so it needs
  sideloading, and at that point a native port is installable the same way.
- **Stacking sprites does not raise resolution.** It buys colours (two
  16-colour layers) and size, at the cost of the per-line sprite budget.
- **ROM space is not the constraint.** The combined English ROM uses about
  20.4 MB of 32 MB, and code is about 12% of that. A modern compiler would
  buy speed and smaller scene overlays, not meaningful space. All six
  languages would add roughly 2.6 MB; the real work there is making language
  a runtime setting where it is now chosen when the ROM is built.

## A Nintendo DS port

A port, not a re-hack: the decompiled C recompiled for the DS, with the
hardware-facing parts rewritten.

**Why it fits**

- Delta plays DS games, so no sideloading. (Expected: Delta asks the player
  to supply the DS system files.)
- Same processor family, so the hand-written assembly mostly carries over.
- The DS's 2D graphics are a superset of the GBA's.
- It lifts the limits that matter: 4 MB RAM (GBA 288 KB), 656 KB video
  memory (96 KB), a 67 MHz CPU (16.8 MHz), cartridges up to 512 MB (32 MB),
  far more palettes, and a second screen.

**What it does not give**

- High resolution. Each DS screen is 256×192, only modestly more than
  240×160. For comparison the 3DS's top screen is 400×240, but Delta does
  not play 3DS games.
- Sharper sprites. The honest levers are drawing characters bigger (with a
  tighter camera), 256-colour sprites, and more detail in battles. 3D was
  ruled out by the user.

**Where the work is**

- Sound: the GBA's software mixer has to be replaced or re-hosted.
- Video setup and memory layout: the game hard-codes GBA addresses and modes.
- Screen size: the simple route is 240×160 in a border; using the full
  screen means revisiting every layout.
- Saving, timing and interrupts.
- The second screen is new design work and optional at first.

**Suggested order:** finish and freeze the GBA hack; port to DS at 240×160
in a border until playable end to end; then spend the DS's room on the
second screen, colours and layouts.

Everything built in the current project carries over, and separating the
game from GBA hardware for the DS is most of the separation a later native
port needs.

## Multiplayer

### Is networking available

- Delta supports online play for DS games; it is how people play the DS
  Pokémon games online, through fan-run replacements for Nintendo's old
  Wi-Fi service. So a DS game in Delta has a working internet connection.
- **To verify first (not tested):** whether that connection passes arbitrary
  traffic or only steers games to the known servers. The test is a tiny DS
  program that connects to a server the user controls and sends a message,
  run in Delta on a phone. Everything below depends on it.
- A homebrew game does not need Nintendo's protocol; it can open an ordinary
  connection to its own server.
- Real DS hardware is awkward: the original DS only joins open or
  WEP-secured Wi-Fi.

### Crossplay between a DS build and a PC build

Plausible because both would be built from the same code, the game uses
fixed-point maths (so results match exactly across platforms), and Golden
Sun's multiplayer is turn-based. Battles sync by exchanging each side's
choices per turn plus a shared random seed, close to what the existing link
battle sends over a cable.

### Co-op puzzle dungeons without combat

The idea the user is most interested in. It needs no step-for-step agreement
between games, only messages about what happened.

- **Positions:** each player sends position, facing and animation several
  times a second; others draw them as an extra character and smooth between
  updates.
- **Flags:** the game's puzzle and story state is a table of on/off flags;
  changes are sent and applied by everyone.
- **Different rooms:** only flags are shared.

The hard parts in this engine:

- **Puzzle objects** have positions and change the tiles under them, so
  those changes must be sent too, and each object needs one owner (the host,
  or whoever touches it first).
- **Scripts freeze the world.** Psynergy and cutscenes pause everything. In
  co-op the acting player should run the script locally and send the result;
  others apply the outcome.
- **One leader.** The field code assumes one controlled character; each game
  must react only to its own player and to results it receives.
- Existing dungeons assume one party, so co-op puzzles are new content.

### Who hosts

The agreed shape, in the user's words: the server "is effectively Weyard";
players connecting are themselves; single player is the server hosted on the
device the game is on; a DS connects outward, "like to a Minecraft server";
anything on a computer can host.

| Build | Hosts a world | Joins one | Single player |
|---|---|---|---|
| PC / Mac | Yes | Yes | Hosts its own world, alone |
| Android | On Wi-Fi; mobile data usually blocks incoming connections | Yes | As PC |
| DS | No: nothing outside can connect in | Yes | Plays offline, see below |
| Standalone server, no graphics | Yes, always on | n/a | n/a |

Refinements to that shape:

- **One program with three roles** (offline, hosting, joining), not a
  separate server program. A DS cannot run a server beside the game and
  should not need a connection to play alone. Offline is hosting with nobody
  else allowed in.
- **Every build runs the full game** and defers to the host on shared state.
  A thin client that only draws would be far more work, because this
  engine's logic and presentation are interwoven.
- **Hosting over the internet** needs a forwarded port, automatic port
  opening (works on many routers, not all), or a virtual LAN app, which a DS
  build in Delta cannot join.
- **A small relay server** that only passes messages covers the cases
  player hosting cannot (DS players only, or nobody willing to open a port).
  Write the networking so one can be added without changing the game side.

Decisions this forces early: what belongs to the world and what to the
player (and so the save format), where the save lives, and how mismatched
versions are refused.

### Build order, when the time comes

1. The Delta networking test.
2. Two players seeing each other walk around one room, a PC as host.
3. Shared flags.
4. One pushable object with ownership.
5. Psynergy results.

Each step is useful alone and shows early how hard the engine resists.
