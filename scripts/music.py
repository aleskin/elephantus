#!/usr/bin/env python3
"""Songs written as text -> MIDI -> FluidSynth -> looped OGG music for the game (CEL-00044).

  music.py render [--only a,b] [--soundfont F] [--songs DIR] [--out DIR]
                                art/music/<ID>.txt -> assets/sounds/music/<ID>.ogg (in git)

The tunes are Polina's: she hummed them, the notes were read from the recordings, which stay out
of git (art/private/music/). Needs `fluidsynth`, `ffmpeg` and the FluidR3 GM sound font (Ubuntu:
fluidsynth, fluid-soundfont-gm); the build and the game do not need them.

A song file: [song] - tempo (quarters a minute), order (the parts one after another), loudness
(LUFS), pickup (the eighths of the end that lead into the beginning: the file starts with
them), swing (the share of a quarter its first eighth takes, 0.5 if not given); [instrument] -
id, program (General MIDI, from 0) or drum (its key), volume, pan, octave;
[part] - id, chords (one or two a bar) and one line for every instrument that plays:
  A4:2 C#5/Bb4 - A3+E4:4   notes, lengths in eighths (1 if not given), `-` a rest,
                           C#5/Bb4 a quick C#5 before Bb4, A3+E4 together
  @ 1 . 5 - 135 8          a bar of chord notes, repeated over the chords: 1 3 5 the chord, 8 the
                           octave, 7 the seventh of C7, Cm7, Cmaj7 or Cdim, 135 together, `.` a
                           rest, `-` hold; 8, 16 or 12 (triplets) steps to a bar
                           (in C7no5 the 5 is the seventh, as in clown.txt)
  X..x..x.                 a drum: X loud, x soft, . silent; 8, 16 or 12 steps to a bar
"""

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import ROOT, read_kv  # noqa: E402

SONGS = os.path.join(ROOT, "art", "music")
OUT = os.path.join(ROOT, "assets", "sounds", "music")
SOUNDFONT = "/usr/share/sounds/sf2/FluidR3_GM.sf2"
RATE = 44100
TICKS = 480  # a quarter
EIGHTH = TICKS // 2
BAR = 8 * EIGHTH
GRACE = 50
DRUMS = 9
STEPS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
CHORDS = {"": (0, 4, 7), "m": (0, 3, 7), "7": (0, 4, 7, 10), "7no5": (0, 4, 10),
          "dim": (0, 3, 6, 9), "maj7": (0, 4, 7, 11), "m7": (0, 3, 7, 10)}


def step_size(steps, line):
    if not steps or BAR % len(steps):
        sys.exit(f"music: {len(steps)} steps do not divide a bar evenly: {line}")
    return BAR // len(steps)


def check(name, song, instruments, parts):
    """Stops at a name that is not there: a misspelt instrument would just be silent."""
    known = {"id", "chords"} | {i["id"] for i in instruments}
    for part in parts.values():
        if extra := set(part) - known:
            sys.exit(f"music: {name}: part {part['id']}: no instrument {', '.join(sorted(extra))}")
    if missing := set(song["order"].split()) - set(parts):
        sys.exit(f"music: {name}: order: no part {', '.join(sorted(missing))}")


def pitch(name):
    if not re.fullmatch(r"[A-G][#b]?\d", name):
        sys.exit(f"music: no such note: {name}")
    step = STEPS[name[0]] + name.count("#") - name.count("b")
    return 12 * (int(name[-1]) + 1) + step


def chord(name):
    root = name[:2] if name[1:2] in ("#", "b") else name[:1]
    if name[len(root):] not in CHORDS:
        sys.exit(f"music: no such chord: {name}")
    base = pitch(root + "3")
    return [base + i for i in CHORDS[name[len(root):]]]


def written(line, start):
    """(tick, length, key, velocity) of notes written out one by one."""
    at = start
    for token in line.split():
        what, _, length = token.partition(":")
        ticks = round(float(length or 1) * EIGHTH)
        if what != "-":
            grace, _, main = what.rpartition("/")
            lead = GRACE if grace else 0
            if ticks <= lead + 12:
                sys.exit(f"music: the note is too short: {token}")
            if grace:
                yield at, GRACE, pitch(grace), 88
            accent = 104 if (at - start) % BAR == 0 else 92
            for name in main.split("+"):
                yield at + lead, ticks - lead - 12, pitch(name), accent
        at += ticks


def chord_key(chords, bar, share, digit):
    here = chords[bar].split("|")
    name = here[int(share * len(here))]
    root, third, fifth, *seventh = chord(name)
    keys = {"1": root, "3": third, "5": fifth, "8": root + 12}
    if seventh:
        keys["7"] = seventh[0]
    if digit not in keys:
        sys.exit(f"music: {name} has no {digit}")
    return keys[digit]


def patterned(line, start, chords):
    """A one-bar figure over the chords of the part."""
    steps = line.split()[1:]
    size = step_size(steps, line)
    for bar in range(len(chords)):
        for i, step in enumerate(steps):
            if step in ".-":
                continue
            held = 1
            while i + held < len(steps) and steps[i + held] == "-":
                held += 1
            for digit in step:
                key = chord_key(chords, bar, i / len(steps), digit)
                yield start + bar * BAR + i * size, held * size - 12, key, 96 if i == 0 else 82


def drummed(line, start, bars, key):
    steps = "".join(line.split())
    if set(steps) - set("Xx."):
        sys.exit(f"music: a drum line is X, x and dots only: {line}")
    size = step_size(steps, line)
    for bar in range(bars):
        for i, step in enumerate(steps):
            if step != ".":
                yield start + bar * BAR + i * size, size - 5, key, 112 if step == "X" else 72


def swung(notes, share):
    """The first eighth of every quarter takes `share` of it, the second one the rest."""
    def moved(tick):
        beat, inside = divmod(tick, TICKS)
        first = share * TICKS
        if inside <= EIGHTH:
            return round(beat * TICKS + inside / EIGHTH * first)
        return round(beat * TICKS + first + (inside - EIGHTH) / EIGHTH * (TICKS - first))

    return [(moved(at), moved(at + length) - moved(at), key, loud)
            for at, length, key, loud in notes]


def part_notes(part, instrument, start, swing=0.5):
    line = part.get(instrument["id"])
    if not line:
        return []
    chords = part["chords"].split()
    if "drum" in instrument:
        notes = list(drummed(line, start, len(chords), int(instrument["drum"])))
        return notes if len("".join(line.split())) == 12 else swung(notes, swing)
    shift = 12 * int(instrument.get("octave", 0))
    if line.startswith("@"):
        notes = list(patterned(line, start, chords))
        if len(line.split()) == 13:  # `@` and 12 steps: triplets swing already
            swing = 0.5
    else:
        notes = list(written(line, start))
        end = sum(float(t.partition(":")[2] or 1) for t in line.split())
        if end != 8 * len(chords):
            sys.exit(f"music: part {part['id']}, {instrument['id']}: {end} eighths, "
                     f"{8 * len(chords)} wanted")
    return [(at, length, key + shift, loud) for at, length, key, loud in swung(notes, swing)]


def number(value):
    """A MIDI variable-length number."""
    out = [value & 0x7F]
    while value > 0x7F:
        value >>= 7
        out.append(value & 0x7F | 0x80)
    return bytes(reversed(out))


def setup(instrument, channel):
    """The events that choose the instrument, its volume, place and echo."""
    yield 0, 0, bytes([0xC0 | channel, int(instrument["program"])])
    for control, name, usual in ((7, "volume", 90), (10, "pan", 64), (91, "reverb", 50)):
        yield 0, 0, bytes([0xB0 | channel, control, int(instrument.get(name, usual))])


def played(instrument, channel, order, parts, swing):
    """The note events of one instrument through the whole song."""
    gain = int(instrument.get("volume", 90)) / 100 if channel == DRUMS else 1
    at = 0
    for name in order:
        for start, length, key, loud in part_notes(parts[name], instrument, at, swing):
            hit = max(1, min(127, round(loud * gain)))
            yield start, 2, bytes([0x90 | channel, key, hit])
            yield start + length, 1, bytes([0x80 | channel, key, 0])
        at += BAR * len(parts[name]["chords"].split())


def midi(song, instruments, parts, rounds):
    """The whole song `rounds` times; the length of one round in ticks."""
    swing = float(song.get("swing", 0.5))
    if not 0.5 <= swing <= 0.8:
        sys.exit(f"music: swing = {swing:g}, 0.5 to 0.8 wanted")
    tempo = round(6e7 / float(song["tempo"]))
    events = [(0, 0, b"\xff\x51\x03" + struct.pack(">I", tempo)[1:])]
    free = iter(c for c in range(16) if c != DRUMS)
    order = song["order"].split() * rounds
    for instrument in instruments:
        channel = DRUMS if "drum" in instrument else next(free)
        if channel != DRUMS:
            events += setup(instrument, channel)
        events += played(instrument, channel, order, parts, swing)
    events.sort(key=lambda e: e[:2])
    track, now = b"", 0
    for at, _, data in events:
        track += number(at - now) + data
        now = at
    track += number(0) + b"\xff\x2f\x00"
    head = b"MThd" + struct.pack(">IHHH", 6, 0, 1, TICKS)
    return head + b"MTrk" + struct.pack(">I", len(track)) + track, at_end(order, parts) // rounds


def at_end(order, parts):
    return sum(BAR * len(parts[name]["chords"].split()) for name in order)


def render(path, soundfont, out_dir):
    sections = read_kv(path)
    song = next(s for s in sections if "tempo" in s)
    parts = {s["id"]: s for s in sections if "chords" in s}
    instruments = [s for s in sections if "program" in s or "drum" in s]
    check(os.path.basename(path), song, instruments, parts)
    # Played three times over; one round is kept: it begins with the ring of the end, so
    # the loop has no seam.
    data, ticks = midi(song, instruments, parts, 3)
    samples = round(ticks / TICKS * 60 / float(song["tempo"]) * RATE)
    pickup = float(song.get("pickup", 0))
    if not 0 <= pickup < ticks / EIGHTH:
        sys.exit(f"music: {os.path.basename(path)}: pickup = {pickup:g} is not within the song")
    begin = samples - round(pickup * 30 / float(song["tempo"]) * RATE)
    name = os.path.splitext(os.path.basename(path))[0]
    os.makedirs(out_dir, exist_ok=True)
    ogg = os.path.join(out_dir, name + ".ogg")
    with tempfile.TemporaryDirectory() as tmp:
        mid, wav = os.path.join(tmp, "song.mid"), os.path.join(tmp, "song.wav")
        with open(mid, "wb") as f:
            f.write(data)
        subprocess.run(["fluidsynth", "-niq", "-g", "0.5", "-r", str(RATE), "-F", wav, soundfont,
                        mid], check=True, stdout=subprocess.DEVNULL)
        cut = f"atrim=start_sample={begin}:end_sample={begin + samples},asetpts=PTS-STARTPTS"
        gain = float(song.get("loudness", -18)) - loudness(wav, cut)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", wav, "-af",
                        f"{cut},volume={gain:.2f}dB,alimiter=limit=0.9:level=0:latency=1",
                        "-c:a", "libvorbis", "-q:a", "4", "-map_metadata", "-1", ogg], check=True)
    print(f"music: {name}: {samples / RATE:.1f} s -> {os.path.relpath(ogg, ROOT)}")


def loudness(wav, cut):
    log = subprocess.run(["ffmpeg", "-hide_banner", "-i", wav, "-af", f"{cut},ebur128", "-f",
                          "null", "-"], check=True, capture_output=True, text=True).stderr
    return float(log.rsplit("I:", 1)[1].split()[0])


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("cmd", choices=["render"])
    parser.add_argument("--only")
    parser.add_argument("--soundfont", default=SOUNDFONT)
    parser.add_argument("--songs", default=SONGS)
    parser.add_argument("--out")
    args = parser.parse_args()
    if not os.path.isdir(args.songs):
        sys.exit(f"music: no folder {args.songs}")
    if args.songs != SONGS and not args.out:
        sys.exit("music: --songs needs --out: assets/ is for the songs of the game")
    for tool in ("fluidsynth", "ffmpeg"):
        if not shutil.which(tool):
            sys.exit(f"music: no {tool} - install it first")
    if not os.path.isfile(args.soundfont):
        sys.exit(f"music: no sound font {args.soundfont}")
    names = args.only.split(",") if args.only else sorted(
        os.path.splitext(f)[0] for f in os.listdir(args.songs) if f.endswith(".txt"))
    for name in names:
        render(os.path.join(args.songs, name + ".txt"), args.soundfont, args.out or OUT)


if __name__ == "__main__":
    main()
