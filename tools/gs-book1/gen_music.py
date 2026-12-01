#!/usr/bin/env python3
"""Book 1's music: The Broken Seal's own songs, voices and samples.

The Lost Age kept many of The Broken Seal's tunes, but as its own files
(they differ byte for byte), played through a larger voice table, a remade
drum kit and remade samples. A Book 1 file plays The Broken Seal's instead:

  games/book1/sound/songs/b1_NAME.mid   its music and jingles, copied
  games/book1/sound/voices.c            its music voices and drum kit, as
                                        Book1SoundBgmVoices and
                                        Book1SoundDrumVoices, with the samples
                                        and wave patterns they play
  games/book1/sound/song_map.s          Book1SongMap: {sound number, song,
                                        player} rows, ended by -1, which sySoundPlay
                                        looks a Book 1 file's music and
                                        jingles up in
  games/book1/sound/songs.ld            the songs' lines of the linker script
  games/book1/include/b1_music.h        the sound numbers of the tunes only
                                        The Broken Seal has

Its sound effects come the same way, through its own effect voices. A tune or
effect only The Broken Seal has takes a sound number among the rows the song
table leaves empty (from FIRST_FREE_MUSIC or FIRST_FREE_EFFECT); the row stays
empty, and the map alone gives its song and its music player.

Usage: tools/gs-book1/gen_music.py
"""
import re
import shutil
from pathlib import Path

import gen_ids

ROOT = Path(__file__).resolve().parents[2]
TBS = ROOT / "games/tbs"
TLA = ROOT / "games/tla"
OUT = ROOT / "games/book1"

# The first of the song table's empty sound effect rows (312 to 511).
FIRST_FREE_EFFECT = 312
# The first of the song table's empty music rows (755 to 798).
FIRST_FREE_MUSIC = 755
LAST_FREE_MUSIC = 798
# The Lost Age's sound for a battle with Isaac in front, which the engine picks
# itself: The Broken Seal's battle theme.
ENGINE_CHOICES = {"MUS_BATTLE_THE_BROKEN_SEAL": "MUS_BATTLE"}


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def file_name(header):
    """SongMusVillageTheme -> mus_village_theme."""
    return re.sub(r"(?<!^)(?=[A-Z])", "_", header[4:]).lower()


def renamed(text):
    """The Broken Seal's sound labels, as Book 1's."""
    return re.sub(r"\bSound([A-Z]\w*)", r"Book1Sound\1", text)


def blocks(path):
    """A sample file's entries: {label: its lines up to the next entry}."""
    found = {}
    label = None
    for line in path.read_text().split("\n"):
        m = re.match(r"\t\.global (\w+)", line)
        if m:
            label = m.group(1)
            found[label] = []
        if label:
            found[label].append(line)
    return found


def main():
    rows = gen_ids.song_rows(TBS / "sound/song_table.s")
    ours = gen_ids.enum_names(TLA / "include/sounds.h", "SND_ID")
    kept = gen_ids.sound_aliases()

    songs = OUT / "sound/songs"
    songs.mkdir(parents=True, exist_ok=True)
    pairs = []      # (sound number, song label, name)
    new = []        # names only The Broken Seal has, in order
    theirs = {value: name for name, value in
              gen_ids.enum_names(TBS / "include/sounds.h", "SND_ID").items()}
    new_effects = 0
    for number, (header, player) in enumerate(rows):
        if not header.startswith(("SongMus", "SongSe")):
            continue
        source = TBS / "sound/songs" / (file_name(header) + ".mid")
        if not source.exists():
            continue
        # The sound's name is its number's in The Broken Seal's list (a file's
        # name may differ from it).
        name = theirs.get(number, file_name(header).upper())
        target = songs / ("b1_" + source.name)
        if not target.exists() or target.read_bytes() != source.read_bytes():
            shutil.copyfile(source, target)
        label = "SongB1" + header[4:]
        if name in kept:
            sound = ours[kept[name]]
        elif name in ours:
            sound = ours[name]
        elif header.startswith("SongSe"):
            # A sound effect only The Broken Seal has: an empty effect row.
            sound = FIRST_FREE_EFFECT + new_effects
            new_effects += 1
            new.append((name, sound))
        else:
            sound = FIRST_FREE_MUSIC + sum(1 for _, n in new if n >= FIRST_FREE_MUSIC)
            if sound > LAST_FREE_MUSIC:
                raise SystemExit("no empty music row left for " + name)
            new.append((name, sound))
        pairs.append((sound, label, name, int(player)))
    by_name = {name: label for _, label, name, _ in pairs}
    for engine, name in ENGINE_CHOICES.items():
        pairs.append((ours[engine], by_name[name], engine, 1))

    out = ["@ A Book 1 file's songs by sound number, written by",
           "@ tools/gs-book1/gen_music.py: do not edit.",
           "\t.section .rodata", "\t.balign 4", "\t.global Book1SongMap", "Book1SongMap:"]
    for sound, label, name, player in sorted(pairs):
        out += [f"\t.4byte {sound}, {label}, {player}\t@ {name}"]
    out += ["\t.4byte -1, 0, 0", ""]
    write(OUT / "sound/song_map.s", "\n".join(out))

    header = ["/* The sound numbers of the tunes only The Broken Seal has, written by",
              " * tools/gs-book1/gen_music.py: do not edit. */",
              "#ifndef BOOK1_MUSIC_H", "#define BOOK1_MUSIC_H"]
    header += [f"#define {name} {sound}" for name, sound in new]
    header += ["#endif", ""]
    write(OUT / "include/b1_music.h", "\n".join(header))

    ld = ["/* Book 1's songs, written by tools/gs-book1/gen_music.py: do not edit. */"]
    ld += [f'        "*/games/book1/sound/songs/b1_{file_name("Song" + label[6:])}.o"(.rodata)'
           for label in sorted(set(label for _, label, _, _ in pairs))]
    write(OUT / "sound/songs.ld", "\n".join(ld) + "\n")

    # The voices: The Broken Seal's music voices and drum kit, and what they play.
    # The voice tables and the wave patterns are C (voices.c); the samples are
    # assembly (voice_samples.s).
    text = (TBS / "sound/voice_groups.c").read_text()
    start = text.index("// The music's voices")
    head = text[:start]
    # Up to the key split tables no voice uses: the music's voices, the drum
    # kit and the sound effects' voices.
    end = text.index("// clang-format off\n// Apparent unused key-split tables")
    body = text[start:end]
    wanted = set(re.findall(r"\bSound(?:Wave|Synth|CgbWave)\w+", body))
    samples = blocks(TBS / "sound/direct_sound_samples.s")
    patterns = {m.group(1): m.group(0) for m in re.finditer(
        r"const u8 ALIGNED\(4\) (\w+)\[16\] = \{[^}]*\};",
        (TBS / "sound/programmable_wave_samples.c").read_text())}
    macros = (TBS / "sound/direct_sound_samples.s").read_text()
    macros = macros[:macros.index("\t.section .rodata")]
    missing = wanted - set(samples) - set(patterns)
    if missing:
        raise SystemExit("no sample for " + " ".join(sorted(missing)))
    code = ["// Book 1's music voices, drum kit and wave patterns: The Broken Seal's, written by",
            "// tools/gs-book1/gen_music.py: do not edit.",
            '#include "macros.h"', '#include "types.h"',
            renamed(head).rstrip("\n"), "// clang-format off"]
    code += [renamed(patterns[label]) for label in sorted(wanted) if label in patterns]
    code += ["// clang-format on", renamed(body).rstrip("\n"), ""]
    out = ["@ Book 1's samples: The Broken Seal's, written by",
           "@ tools/gs-book1/gen_music.py: do not edit.",
           macros[macros.index("\t.macro"):].rstrip("\n"),
           "\t.section .rodata", "\t.balign 4"]
    # A sample The Lost Age holds byte for byte is played from its copy.
    ours = {}
    for label, lines in blocks(ROOT / "games/tla/sound/direct_sound_samples.s").items():
        files = re.findall(r'\.incbin "([^"]+)"', "\n".join(lines))
        if len(files) == 1:
            ours.setdefault((ROOT / files[0]).read_bytes(), label)
    shared = 0
    for label in sorted(wanted - set(patterns)):
        lines = [line for line in samples[label] if line.strip()]
        files = re.findall(r'\.incbin "([^"]+)"', "\n".join(lines))
        same = ours.get((ROOT / files[0]).read_bytes()) if len(files) == 1 and len(lines) == 3 else None
        if same:
            code = [re.sub(r"\b%s\b" % renamed(label), same, line) for line in code]
            shared += 1
            continue
        out += ["\t.balign 4"] + [renamed(line) for line in lines]
    out += ["\t.balign 4", ""]
    write(OUT / "sound/voices.c", "\n".join(code))
    write(OUT / "sound/voice_samples.s", "\n".join(out))
    print(f"{len(pairs)} songs in Book 1's map, {len(new)} of them only The Broken Seal's, "
          f"{shared} samples shared with The Lost Age")


if __name__ == "__main__":
    main()
