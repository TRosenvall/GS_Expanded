#!/usr/bin/env python3
"""Book 1's scenes: The Broken Seal's scene sources, made ready for The Lost
Age's engine.

  port_scenes.py

Reads tools/gs-book1/scenes.txt, the overlays brought over so far, and writes
into games/book1 (which git ignores):

  src/scene/NAME.c       each overlay's source, rewritten
  src/scene/shared/      the code the scenes share, rewritten
  src/overlay.ld         the overlays for the linker script
  src/overlays.s         their packed streams
  src/overlay_rows.inc   their rows of the resource directory

A source is The Broken Seal's with three kinds of change:

  * it starts with book1/prelude.h, which names what The Lost Age calls
    differently;
  * the rewrites below, where a name alone does not do;
  * a file in games/tla/src/book1/scene/ replaces the one of the same name
    outright (scene/shared/NAME.c for a shared file), for code that has to be
    written again for this engine.

The Lost Age asks a scene for one routine more than The Broken Seal,
scPrepareMap, which each source is given.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TBS_SCENES = ROOT / "games/tbs/src/scene"
OURS = ROOT / "games/tla/src/book1/scene"
OUT = ROOT / "games/book1/src"

# Rewrites every source takes: (pattern, replacement).
EVERYWHERE = [
    # Colosso's opponent runs his recorded path where the ROM holds it
    # (tools/gs-book1/convert_world.py), not from a copy unpacked into 29 KB
    # of the heap, which here would run over the map's shape grid.
    (r"Sint16(\s+)path\[COLOSSO_PATH_HALFWORDS\];", r"Sint16\1*path;"),
    (r"STATIC_ASSERT\(sizeof\(COLOSSO_RACE_STATE\) == 29040\);\n", ""),
    (r"s[cy]FieldDecompressTaggedLZ\(syResourceGetTableEntry\((\w+)\), state->path\);",
     r"state->path = (Sint16 *)syResourceGetTableEntry(\1);"),
    # The map grid's state and metatiles, by The Lost Age's names.
    (r"\bMAP_GRID_SCROLL_STATE\b", "MAP_STATE"),
    (r"\bMAP_GRID_METATILE\b", "MAP_METATILE"),
    (r"\(void \*\)\(\(Uint32 \*\)MapGridState\)\[0\]", "RamHeapSlots->mapGrid"),
    (r"\bMapGridState\[0\]", "RamHeapSlots->mapGrid"),
    # The view's bounds run along z in The Lost Age's names.
    (r"\bgrid->(min|max)Y\b", r"grid->\1Z"),
    # Heap blocks The Broken Seal names as variables.
    (r"\bFieldBlendStateWork\[0\]", "RamHeapSlots->fieldBlend"),
    (r"\bFieldEffectStateWork\b", "((FIELD_EFFECT_STATE *)RamHeapSlots->fieldEffectState)"),
    (r"\bACTOR_OR_EFFECT\b", "union FIELD_OBJECT"),
    # The Golden Rings share the field Psynergy's tiles, which The Lost Age
    # keeps elsewhere in its state.
    (r"\b(\w+)->tileSlot\b", r"((LINKED_EFFECT_STATE *)\1)->vramBlock"),
    # The palette fade's spare byte, by The Lost Age's name.
    (r"->unusedAfterStep\b", "->padding"),
    # A scene's own actor named Felix: The Lost Age's ACTOR_ID has an
    # ACTOR_FELIX, the party's fifth character, which The Broken Seal's lacks.
    (r"\bACTOR_FELIX\b", "ACTOR_SCENE_FELIX"),
    (r"\bMAP_GRID_LAYER_SCROLL\b", "MAP_LAYER"),
    # A heap slot's block: The Lost Age numbers its slots by their place.
    (r"\*\(HeapSlots \+ (HEAP_SLOT_\w+)\)", r"HEAP_SLOT_BLOCK(\1)"),
    (r"\bHeapSlots\[(HEAP_SLOT_\w+)\]", r"HEAP_SLOT_BLOCK(\1)"),
    # The leader's footprints: the low bits of The Lost Age's ground marks.
    (r"->footprints\b", "->groundEffects"),
    # The party's holdings sit in the main state itself.
    (r"->holdings\.", "->"),
    (r"\.holdings\.", "."),
    # The map state's display bits, and a field Psynergy's switch, by The Lost Age's names.
    (r"\bgrid->flags\b", "grid->dispcnt"),
    (r"\)->flags (&=|\|=) (~?DISPCNT_)", r")->dispcnt \1 \2"),
    (r"\(\(FIELD_STATE \*\)\*\(Uint32 \*\)&FieldStateWork\)", "FieldStateWork"),
    (r"->leaveTarget\b", "->childMode"),
    (r", holdings\.", ", "),
    # The Lucky Wheels' prizes and the speaker's voice, by The Lost Age's names.
    (r"\bMainRoutineStateWork\.wonPrizes\b", "MainRoutineStateWork.wheelsPrizes"),
    (r"->voiceSound\b", "->speakerVoiceSound"),
    (r"->voiceCountdown\b", "->speakerVoiceCountdown"),
]

# Rewrites one file takes, by its path under scene/.
IN_FILE = {
    "world_map.c": [
        # The map screen, which the scene hands the engine as it starts: the
        # scene's own scInit runs under another name, after that.
        (r"\nSint32 scInit\(void\)\n\{", "\nstatic Sint32 scB1WorldMapInit(void)\n{"),
        (r"\Z", '\n#include "shared/b1_map_screen_markers.c"\n#include "shared/b1_map_screen.c"\n\n'
                'Sint32 scInit(void)\n{\n    BOOK1_MAP_SCREEN_HOOK = (void *)scB1MapScreenShow;\n'
                '    return scB1WorldMapInit();\n}\n'),
        # The scene's own raised cue, whose type name The Lost Age's engine uses.
        (r"\bWORLD_MAP_RAISED_CUE\b", "BOOK1_WORLD_MAP_RAISED_CUE"),
        # A cue's first word, by The Lost Age's name.
        (r"(WorldMapCues\[i\])\.kind\b", r"\1.control"),
    ],
    "kolima_forest_floodgate.c": [
        # A metatile's behavior by The Lost Age's name, and its shape, which
        # The Lost Age keeps in a grid of its own.
        (r"(\(\(MAP_METATILE \*\)MapGridMetatileBuffer\)\[column \+ \(row << MAPGRID_ROW_SHIFT\)\])"
         r"\s*\.behavior = behavior;",
         r"scB1SetMetatileBehavior(&\1, behavior);"),
        (r"metatile->behavior\b", "scB1GetMetatileBehavior(metatile)"),
        (r"metatile->shape \* 4 \+ MapGridShapes",
         "RamMapShapeGrid[x + z * MAPGRID_SIZE] * 4 + MapGridShapes"),
    ],
    "shared/mercury_lighthouse_column.c": [(r"\b(from|to)->behavior\b", r"scB1GetMetatileBehavior(\1)")],
    "shared/mercury_lighthouse_lights.c": [(r"\bmetatile->behavior\b", "scB1GetMetatileBehavior(metatile)")],
    "sol_sanctum_luna_sol_rooms.c": [
        (r"FIND_ITEM\(ITEM_HERB\)", "FIND_ITEM(BOOK1_SOL_SANCTUM_HERB_CHEST)"),
    ],
    "stucco_rooms_b.c": [
        # An unused function's call, which names no exit.
        (r"syImportScriptSetExitRequest\(\);", "syImportScriptSetExitRequest(0);"),
    ],
    # Types The Lost Age's headers already give, the same.
    "battle_arena.c": [
        (r"typedef enum LINK_TALLY\n\{.*?\} LINK_TALLY;\n", ""),
        # The Lost Age clears FLAG_IN_BATTLE_ARENA whenever the area changes and
        # its lobby sets it again as it starts; The Broken Seal sets it once on
        # the File Screen. Without it the pause menu offered Save in the arena.
        (r"(    BattleArenaAskCalls        = 0;\n)",
         r"    gmFlagSet(FLAG_IN_BATTLE_ARENA);\n\1"),
    ],
    "tolbi_games.c": [
        # The spring toss's types are The Lost Age's (scene/scene_puzzles.h), whose
        # counters keep their older names.
        (r"\blaunchTicks\b", "launchFrame"),
        (r"\bpullTicks\b", "attractionFrame"),
        (r"\breactionTicks\b", "reactionFrame"),
        (r"\bhitCooldownTicks\b", "hitCooldownFrame"),
        (r"typedef struct SPRING_TOSS_MOTION\n\{.*?\} SPRING_TOSS_MOTION;\n", ""),
        (r"typedef struct SPRING_OBSTACLE\n\{.*?\} SPRING_OBSTACLE;\n", ""),
    ],
    "ship_rooms.c": [
        (r"syImportActorSetPos\(actorId, toFIXED\(x\), toFIXED\(z\), facing\)",
         "fdActorSetPosFX(actorId, toFIXED(x), toFIXED(z))"),
    ],
    "imil.c": [(r"\]\.movement =", "].behavior =")],
    # The Broken Seal keeps a metatile's ground shape in the metatile's fourth byte, and the
    # stacked pillars' room copies whole metatiles about to make a pillar's top standable. Here
    # that byte is the attribute bits and the shape lives in the shape grid, so the copies carry
    # the shape beside the metatile.
    "crossbone_isle_stepping_stones.c": [
        (r"(        Uint8  shape;\n)(    \} bits;)", r"\1        Uint8  terrain; // the shape grid's byte\n\2"),
        (r"STATIC_ASSERT\(sizeof\(CROSSBONE_ISLE_PILLAR_METATILE\) == sizeof\(MAP_METATILE\)\);\n", ""),
        (r"(syDMAXCopy\(metatile, dest, DMA_COPY_WORDS\(sizeof\(\*metatile\) / sizeof\(Uint32\)\), REG_DMA3\);\n\s+syDMAWait\((?:REG_)?DMA3\);\n)",
         r"\1        dest->bits.terrain = RamMapShapeGrid[metatile - (MAP_METATILE *)RamMapMetatileBuffer];\n"),
        # The cell is stepped to as a MAP_METATILE: the copy's struct is a byte longer now.
        (r"        metatile            \+= x \+ \(y << MAPGRID_ROW_SHIFT\);\n",
         "        metatile = (struct CROSSBONE_ISLE_PILLAR_METATILE_BITS *)((MAP_METATILE *)metatile + x + (y << MAPGRID_ROW_SHIFT));\n"),
        (r"(        metatile->shape      = src->bits\.shape;\n)",
         r"\1        RamMapShapeGrid[(MAP_METATILE *)metatile - (MAP_METATILE *)RamMapMetatileBuffer] = src->bits.terrain;\n"),
    ],
    # The Broken Seal's climbing is mode 1, The Lost Age's LEADER_MOVEMENT_KEYS.
    "shared/colosso_guide.c": [(r"movementMode == 1\)", "movementMode == LEADER_MOVEMENT_KEYS)")],
    "kolima.c": [(r"villager->movement\b", "villager->behavior")],
    "log_rooms_c.c": [(r"placement->movement\b", "placement->behavior")],
    "log_rooms_a.c": [
        # The Broken Seal's import takes a third argument it does not use.
        (r"syImportActorSetAnimation\(actorId, animation, waitTicks\)",
         "fdActorSetAnimationById(actorId, animation)"),
    ],
    "shared/pushed_actor_fill_rectangle.c": [
        (r"metatile->behavior = value;", "scB1SetMetatileBehavior(metatile, value);"),
        (r"\(MAP_METATILE \*\)MapGridMetatileBuffer", "(MAP_METATILE *)RamMapMetatileBuffer"),
    ],
}

# The Broken Seal's overlays written by hand for this engine, not rewritten
# from its source: {overlay: source}.
# The Broken Seal's title intro (its menu/title_intro.c), which Book 1's Title
# scene shows as the childhood ends: The Lost Age's title module has its own
# intro under the same names, so these are renamed and compiled into the scene.
BORROWED = {"menu/title_intro.c": "shared/b1_title_intro.c",
            # The Title scene itself, which b1_title.c compiles after the intro.
            "scene/title.c": "shared/b1_title_scene.c",
            # The map screen and its markers, which the World Map scene compiles
            # as part of itself: The Lost Age's map screen is another design.
            "field/script_commands_map_screen.c": "shared/b1_map_screen.c",
            "field/map_screen_markers.c": "shared/b1_map_screen_markers.c",
            # The staff credits, which the Title scene runs at the ending.
            "menu/credits.c": "shared/b1_credits.c",
            # The rows two of the debug rooms share.
            "debug/test_rows.c": "test_rows.c"}
IN_FILE["shared/b1_map_screen_markers.c"] = []
IN_FILE["shared/b1_map_screen.c"] = [
    (r'#include "script_commands_internal.h"\n', ""),
    (r"\bfdMapScreen(Init|Release|UpdateMarkers|Show)\b", r"scB1MapScreen\1"),
    (r"\bRESOURCE_WORLD_MAP_PICTURE\b", "RESOURCE_B1_WORLD_MAP_PICTURE"),
    # The engine's functions, by the names a scene calls them.
    (r"\b(fdWorldMapLoadAreaGraphics|gmFlagGet|mnFieldMessageShow|mnPointingHandLoadIntoFreeSlot"
     r"|mnTextDrawMessage|mnTextMeasureMessage|mnWindowClose|mnWindowCreate"
     r"|mnWindowSpritePrepareForRedraw)Stub\b", r"\1"),
    # Layout checks against The Broken Seal's actor table, which is not this engine's.
    (r"STATIC_ASSERT\(.*?\);\n", ""),
    (r"->animations\b", "->animation"),
    (r"\bTILESET_ANIM\b", "MAP_ANIMATION"),
    # The Broken Seal's World Map keeps BG1's map laid out for a still picture
    # (a screen of tiles in order from WORLD_MAP_STILL_FIRST_TILE); The Lost
    # Age's does not, so the map screen lays it out itself.
    (r"\n(\s*)IO_WRITE16\(BGCNT_256_COLORS \| BGCNT_SCREEN_BASE\(6\)",
     r"\n\1{\n\1    Uint16 *cell = (Uint16 *)BG_SCREEN_BLOCK(6);\n"
     r"\1    Sint32  tile = WORLD_MAP_STILL_FIRST_TILE;\n\1    Sint32  row, column;\n\n"
     r"\1    for (row = 0; row < DISPLAY_TILE_HEIGHT; row++)\n\1    {\n"
     r"\1        for (column = 0; column < DISPLAY_TILE_WIDTH; column++)\n"
     r"\1            *cell++ = tile++;\n"
     r"\1        *cell++ = 0;\n\1        *cell++ = 0;\n\1    }\n\1}\n"
     r"\1IO_WRITE16(BGCNT_256_COLORS | BGCNT_SCREEN_BASE(6)"),
    # The two functions after the map screen are the engine's own.
    (r"\n// On the World Map, shows only the scene's actors.*$", "\n"),
]
IN_FILE["shared/b1_credits.c"] = [
    # Its own functions take Book 1's names; the picture decoder it copies to
    # RAM is the engine's (The Lost Age kept the routine).
    (r"\bmnCredits(?!DecodeBackground)(\w+)", r"scB1Credits\1"),
    (r"\bmnCreditsDecodeBackground\b", "mnCreditsDecodeBackgroundCode"),
    (r'#include "menu/credits.h"\n', ""),
    (r"\bgmFlag(Get|Set)Stub\b", r"gmFlag\1"),
    # Declared and defined in the flash library's cell (below).
    (r"extern Uint16 CreditsScrollPosition;\n", ""),
    (r'#include "sdk/flash.h"\n', ""),
    (r'#include "sdk/flash_data.h"\n', ""),
    (r'#include "battle/battle_state.h"\n', ""),
    # Shown from the File Screen (B1_TITLE_CREDITS_VIEWED), B or Start ends the
    # credits: their waits watch the buttons and leave for the end.
    (r"\nSint32 scB1CreditsRun\(void\)\n",
     "\n// Set when B or Start ended the credits shown from the File Screen.\n"
     "Sint32 B1CreditsSkipped;\n\n"
     "// Waits as sySynch does. Shown from the File Screen, B or Start ends the wait: 1 then.\n"
     "static Sint32 scB1CreditsWait(Sint32 ticks)\n"
     "{\n"
     "    while (ticks-- > 0)\n"
     "    {\n"
     "        if (MainRoutineStateWork.entrance == B1_TITLE_CREDITS_VIEWED\n"
     "            && (PerPush & (KEY_B | KEY_START)))\n"
     "        {\n"
     "            B1CreditsSkipped = 1;\n"
     "            return 1;\n"
     "        }\n"
     "        sySynch(1);\n"
     "    }\n"
     "    return 0;\n"
     "}\n\n"
     "Sint32 scB1CreditsRun(void)\n"),
    (r"sySynch\((300|4|267)\);", r"if (scB1CreditsWait(\1))\n            goto skipped;"),
    (r"(    IO_WRITE16\(0, &REG_BLDCNT\);\n    IO_WRITE16\(DISPCNT_OBJ_1D_MAP \| DISPCNT_OBJ_ON, &REG_DISPCNT\);\n    syWindowLoadGraphics\(\);)",
     r"skipped:\n\1"),
]
IN_FILE["test_rows.c"] = []
IN_FILE["debug_test.c"] = [
    # The Lost Age's debug shop takes no argument (The Broken Seal's ignored its own).
    (r"mnShopOpenDebugShop\(1\)", "mnShopOpenDebugShop()"),
]
IN_FILE["debug_level.c"] = [
    (r"\bsyImportActorSetAnimation\(", "fdActorSetAnimationById("),
    # An unused function's call, which names no exit.
    (r"syImportScriptSetExitRequest\(\);", "syImportScriptSetExitRequest(0);"),
]
IN_FILE["shared/b1_title_scene.c"] = [
    (r"\bmnTitle(\w+)", r"scB1Title\1"),
    (r"syImportTitleShowCamelotLogo\(0\)", "scB1TitleShowCamelotLogo()"),
    # The staff credits are The Lost Age's until The Broken Seal's are brought over.
    # The credits' last lines stay through the fade; their events are stopped
    # before the scene is left (The Lost Age's engine does not clear them).
    (r"(fdScriptWait\(240\);)", r"fdScriptWait(B1CreditsSkipped ? 30 : 240);\n        scB1CreditsStop();"),
    # The staff credits are The Broken Seal's own (shared/b1_credits.c).
    (r"syImportCreditsRun\(0\)", "scB1CreditsRun()"),
    (r"\bgmPartyEndChildhood\(\)", "gmBook1EndChildhood()"),
    # After "To Be Continued" the book is handed on to Book 2 (the Clear
    # scene's CLEAR_BOOK1_HANDOFF) rather than run again from the logos.
    (r"fdScriptSetDestination\(SCENE_TITLE, TITLE_AFTER_RUN\);",
     "fdScriptSetDestination(SCENE_FILE_SCREEN, 3);"),
    (r"\n\s*syDummyNoOperationHook\(RESOURCE_TITLE_STUBS\);", ""),
    # The expanded build keeps every staff roll for the end of Book 2: the
    # book's ending goes straight to its save, and the credits play from the
    # New Game menu or after Book 2's epilogue (book1/scene_ids.h).
    (r"( *)if \(MainRoutineStateWork\.entrance == TITLE_FROM_LEMURIAN_SHIP\)\n *\{\n",
     r"\1if (MainRoutineStateWork.entrance == TITLE_FROM_LEMURIAN_SHIP)\n"
     r"\1{\n"
     r"\1    fdScriptSetDestination(SCENE_FILE_SCREEN, FILE_SCREEN_FROM_TITLE);\n"
     r"\1    return 0;\n"
     r"\1}\n"
     r"\1if (MainRoutineStateWork.entrance == B1_TITLE_CREDITS_VIEWED\n"
     r"\1    || MainRoutineStateWork.entrance == B1_TITLE_CREDITS_AFTER_BOOK_2)\n"
     r"\1{\n"),
    (r"( *)sySoundPlay\(MUS_SILENCE\);\n *fdScriptSetDestination\(SCENE_FILE_SCREEN, FILE_SCREEN_FROM_TITLE\);",
     r"\1sySoundPlay(MUS_SILENCE);\n"
     r"\1if (MainRoutineStateWork.entrance == B1_TITLE_CREDITS_VIEWED)\n"
     r"\1{\n"
     r"\1    // Shown from the New Game menu: back to the File Screen.\n"
     r"\1    fdScriptSetDestination(SCENE_FILE_SCREEN, 1);\n"
     r"\1    return 0;\n"
     r"\1}\n"
     r"\1fdScriptSetDestination(SCENE_FILE_SCREEN, FILE_SCREEN_FROM_TITLE);"),
    (r"\bRESOURCE_(GOLDEN_SUN_LOGO|TO_BE_CONTINUED_LETTERING)\b", r"RESOURCE_B1_\1"),
    (r'#include "menu/title_intro.h"\n', ""),
    (r'#include "debug/debug.h"\n', ""),
    (r'#include "sound/sound_driver_symbols.h"\n', ""),
    # The copy sits beside the shared files it includes.
    (r'#include "shared/(\w*entrances\w*\.c)"', r'#include "\1"'),
    (r'#include "scene/title.h"\n', ""),
    (r"\)->flags = DISPCNT_", ")->dispcnt = DISPCNT_"),
]
IN_FILE["shared/b1_title_intro.c"] = [
    (r"\bmnTitle(\w+)", r"scB1Title\1"),
    (r'#include "menu/title_intro.h"\n', ""),
    (r"\bRESOURCE_(INTRO_SUN|INTRO_PEAK|TITLE_SCREEN)\b", r"RESOURCE_B1_\1"),
    (r"\bTitle(FlareColumns|PromptBlendLevels|PromptTiles)\b", r"B1Title\1"),
]

HAND_WRITTEN = {"Title": "games/tla/src/book1/scene/b1_title"}

PRELUDE = '#include "book1/prelude.h"\n'
PREPARE_MAP = (
    "\n/// The Lost Age's seventh scene routine, which The Broken Seal's scenes\n"
    "/// have no use for.\n"
    "Sint32 scPrepareMap(void)\n{\n    return 0;\n}\n"
)


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def rewritten(relative):
    """One file of scene/, as Book 1 compiles it."""
    ours = OURS / relative
    if ours.exists():
        return ours.read_text()
    text = (TBS_SCENES / relative).read_text()
    for pattern, replacement in EVERYWHERE + IN_FILE.get(str(relative), []):
        text, count = re.subn(pattern, replacement, text, flags=re.S)
        if (pattern, replacement) in IN_FILE.get(str(relative), []) and not count:
            raise SystemExit(f"{relative}: nothing matches {pattern}")
    return text


def overlay_sources():
    """The Broken Seal's overlays that are one scene source: {overlay: file},
    and the part those declared with SCENE_AND keep in an object of their own
    (a list of packed pictures), by its path under games/tbs/src:
    {overlay: part}."""
    text = (ROOT / "games/tbs/src/system/overlay/overlay.ld").read_text()
    sources = dict(re.findall(r"defined\(OVERLAY_(\w+)\)\nSCENE\((\w+)\)", text))
    parts = {}
    for overlay, source, part in re.findall(
            r"defined\(OVERLAY_(\w+)\)\nSCENE_AND\((\w+), *([\w/.]+)\)", text):
        sources[overlay] = source
        parts[overlay] = part
    # A debug room is src/debug/NAME.c; here it is scene/debug_NAME.c.
    for overlay, name in re.findall(r"defined\(OVERLAY_(\w+)\)\nDEBUG_ROOM\((\w+)\)", text):
        sources[overlay] = "debug_" + name
    return sources, parts


def main():
    ported = []
    for line in (ROOT / "tools/gs-book1/scenes.txt").read_text().split("\n"):
        line = line.split("#")[0].strip()
        if line:
            ported.append(line)
    sources, parts = overlay_sources()

    for path in sorted((TBS_SCENES / "shared").glob("*")):
        relative = path.relative_to(TBS_SCENES)
        write(OUT / "scene" / relative, rewritten(relative))
    # Code from outside The Broken Seal's scenes that a Book 1 scene compiles
    # as part of itself.
    for source, relative in BORROWED.items():
        text = (ROOT / "games/tbs/src" / source).read_text()
        for pattern, replacement in EVERYWHERE + IN_FILE[relative]:
            text = re.sub(pattern, replacement, text, flags=re.S)
        write(OUT / "scene" / relative, text)
    for path in sorted(TBS_SCENES.glob("*.h")):
        relative = path.relative_to(TBS_SCENES)
        write(OUT / "scene" / relative, rewritten(relative))
    for overlay in ported:
        if overlay not in sources:
            raise SystemExit(f"{overlay}: not an overlay of one scene source")
        relative = Path(sources[overlay] + ".c")
        if sources[overlay].startswith("debug_"):
            room = (ROOT / "games/tbs/src/debug" / (sources[overlay][6:] + ".c")).read_text()
            for pattern, replacement in EVERYWHERE + IN_FILE.get(str(relative), []):
                room = re.sub(pattern, replacement, room, flags=re.S)
            text = PRELUDE + room
        else:
            text = PRELUDE + rewritten(relative)
        if "scPrepareMap" not in text:
            text += PREPARE_MAP
        write(OUT / "scene" / relative, text)

    ld = [
        "/* Book 1's overlays, written by tools/gs-book1/port_scenes.py: do not",
        "   edit. B1Stub is the placeholder every scene not yet brought over",
        "   loads. */",
        "#if defined(OVERLAY_B1Stub)",
        "BOOK1_OVERLAY(games/tla/src/book1/scene/b1_stub)",
    ]
    stream = ["@ Book 1's overlays' packed streams, written by",
              "@ tools/gs-book1/port_scenes.py: do not edit.",
              "\t.section .rodata"]
    rows = ["@ Book 1's overlays' rows of the resource directory, written by",
            "@ tools/gs-book1/port_scenes.py: do not edit.",
            "\toverlay B1Stub"]
    for overlay, source in HAND_WRITTEN.items():
        ld += [f"#elif defined(OVERLAY_B1{overlay})", f"BOOK1_OVERLAY({source})"]
        rows.append(f"\toverlay B1{overlay}")
    for overlay in ["Stub"] + list(HAND_WRITTEN) + ported:
        if overlay not in HAND_WRITTEN and overlay != "Stub":
            block = f"BOOK1_OVERLAY(games/book1/src/scene/{sources[overlay]})"
            if overlay in parts:
                # The part is The Broken Seal's own object, built as it is.
                block = (f"BOOK1_OVERLAY_AND(games/book1/src/scene/{sources[overlay]}, "
                         f"games/tbs/src/{parts[overlay]})")
            ld += [f"#elif defined(OVERLAY_B1{overlay})", block]
            rows.append(f"\toverlay B1{overlay}")
        stream += ["\t.balign 4", f"\t.global OverlayB1{overlay}",
                   f"OverlayB1{overlay}:",
                   f'\t.incbin "overlays/B1{overlay}.lz"']
    ld += ["#endif", ""]
    stream += ["\t.balign 4", ""]
    write(OUT / "overlay.ld", "\n".join(ld))
    write(OUT / "overlays.s", "\n".join(stream))
    write(OUT / "overlay_rows.inc", "\n".join(rows) + "\n")


if __name__ == "__main__":
    main()
