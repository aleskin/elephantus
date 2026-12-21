#!/usr/bin/env python3
"""Ringmaster lines -> Together AI text-to-speech -> WAV files for the game (CEL-00128).

  voice.py voices [--lang ru]          speech models and their voices for one language
  voice.py try ID [--voices a,b]       one line in several voices -> art/voice/candidates/ID/
               [--model M]               (index.html there to listen and compare)
  voice.py say [--only a,b]            every line with its chosen model and voice
                                         -> assets/sounds/voice/<ID>.wav (in git)
  voice.py check [--only a,b]          the game files through speech-to-text: is it the right text?

Inputs:  art/voice/lines.txt, .env (TOGETHER_API_KEY). The [voice] section is the voice prompt:
the description of our ringmaster and the settings every line inherits (model, voice, emotion,
speed, pitch, tempo, takes, pick); a line section may override any of them. `say` makes `takes`
versions of a line, listens to each through speech-to-text and keeps the clearest one - or,
with `pick = lively`, the clear one whose pitch swings the most (a shout of joy, not a mumble).
`pitch` (semitones) and `tempo` (x) are applied here, after the AI, so they work for any model.
The sound is generated once and kept in git; the build never calls the AI. Run `say` again
only to change a line or the voice. The files are 16-bit mono PCM with the silence cut off.
Only the standard library is needed.
"""

import argparse
import array
import difflib
import html
import json
import math
import os
import struct
import sys
import urllib.error
import urllib.request
import uuid

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import ROOT, API, api_key, read_kv, slug  # noqa: E402

LINES = os.path.join(ROOT, "art", "voice", "lines.txt")
CANDIDATES = os.path.join(ROOT, "art", "voice", "candidates")
OUT = os.path.join(ROOT, "assets", "sounds", "voice")
SILENCE = 0.02
PEAK = 0.9


def lines():
    if not os.path.exists(LINES):
        sys.exit(f"voice: no {os.path.relpath(LINES, ROOT)}")
    sections = read_kv(LINES)
    base = next((s for s in sections if s["id"] == "voice"), {})
    return {
        s["id"]: {**{k: v for k, v in base.items() if k != "id"}, **s}
        for s in sections
        if s["id"] != "voice"
    }


def headers(content_type="application/json"):
    return {
        "Authorization": "Bearer " + api_key(),
        "Content-Type": content_type,
        "User-Agent": "elephantus-voice/1",
    }


def speak(line, model, voice):
    body = {"model": model, "input": line["text"], "voice": voice, "response_format": "wav"}
    if line.get("language"):
        body["language"] = line["language"]
    if model.startswith("cartesia/"):
        config = {k: line[k] for k in ("emotion",) if line.get(k)}
        config.update({k: float(line[k]) for k in ("speed", "volume") if line.get(k)})
        if config:
            body["generation_config"] = config
    elif line.get("description"):
        body["instructions"] = line["description"][:500]
    req = urllib.request.Request(
        API + "/audio/speech", data=json.dumps(body).encode(), method="POST", headers=headers()
    )
    try:
        with urllib.request.urlopen(req, timeout=300) as resp:
            return resp.read()
    except urllib.error.HTTPError as err:
        sys.exit(f"voice: {model} / {voice}: HTTP {err.code} {err.read()[:300].decode(errors='replace')}")


def read_wav(data):
    """Samples as floats -1..1 and the rate. Streamed WAVs carry 0xFFFFFFFF sizes."""
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        sys.exit("voice: the answer is not a WAV file")
    pos = 12
    fmt = None
    while pos + 8 <= len(data):
        tag, size = data[pos:pos + 4], struct.unpack("<I", data[pos + 4:pos + 8])[0]
        body = pos + 8
        if tag == b"fmt ":
            fmt = struct.unpack("<HHIIHH", data[body:body + 16])
        elif tag == b"data":
            end = len(data) if size == 0xFFFFFFFF else min(len(data), body + size)
            return samples(fmt, data[body:end])
        pos = body + size + (size & 1)
    sys.exit("voice: no data in the WAV answer")


def samples(fmt, raw):
    if fmt is None:
        sys.exit("voice: no format in the WAV answer")
    kind, channels, rate, _, _, bits = fmt
    if kind == 3 and bits == 32:
        values = array.array("f")
        scale = 1.0
    elif kind == 1 and bits == 16:
        values = array.array("h")
        scale = 32768.0
    else:
        sys.exit(f"voice: WAV format {kind}/{bits} bit is not supported")
    raw = raw[:len(raw) - len(raw) % values.itemsize]
    values.frombytes(raw)
    if sys.byteorder == "big":
        values.byteswap()
    mono = [sum(values[i:i + channels]) / channels / scale for i in range(0, len(values), channels)]
    return mono, rate


def trim(mono, rate):
    loud = [i for i, v in enumerate(mono) if abs(v) > SILENCE]
    if not loud:
        return mono
    pad = int(rate * 0.03)
    return mono[max(0, loud[0] - pad):loud[-1] + pad]


def resample(mono, ratio):
    """Plays the sound `ratio` times faster: shorter and higher, like a sped-up tape."""
    count = int(len(mono) / ratio)
    out = []
    for i in range(count):
        pos = i * ratio
        j = int(pos)
        frac = pos - j
        nxt = mono[j + 1] if j + 1 < len(mono) else mono[j]
        out.append(mono[j] * (1.0 - frac) + nxt * frac)
    return out


def stretch(mono, rate, factor):
    """WSOLA: `factor` times faster (shorter) at the same pitch."""
    if abs(factor - 1.0) < 1e-3 or len(mono) < rate // 10:
        return mono
    size = int(rate * 0.03)
    hop = size // 2
    tol = int(rate * 0.008)
    window = [0.5 - 0.5 * math.cos(2 * math.pi * i / size) for i in range(size)]
    count = int((len(mono) - size - tol) / (hop * factor))
    if count < 2:
        return mono
    out = [0.0] * (count * hop + size)
    norm = [0.0] * len(out)
    pos = 0
    for k in range(count):
        if k:
            ideal = int(k * hop * factor)
            natural = mono[pos + hop:pos + hop + size]
            best, best_corr = ideal, -1e18
            for cand in range(max(0, ideal - tol), min(len(mono) - size, ideal + tol) + 1, 2):
                corr = sum(natural[i] * mono[cand + i] for i in range(0, len(natural), 4))
                if corr > best_corr:
                    best, best_corr = cand, corr
            pos = best
        base = k * hop
        for i in range(size):
            out[base + i] += mono[pos + i] * window[i]
            norm[base + i] += window[i]
    return [v / n if n > 1e-3 else v for v, n in zip(out, norm)]


def shape(line, mono, rate):
    """The line's `pitch` (semitones up) and `tempo` (x faster), keeping the other one."""
    ratio = 2.0 ** (float(line.get("pitch") or 0) / 12.0)
    tempo = float(line.get("tempo") or 1)
    if ratio != 1.0:
        mono = resample(mono, ratio)
    return stretch(mono, rate, tempo / ratio)


def write_wav(path, mono, rate):
    peak = max((abs(v) for v in mono), default=0.0) or 1.0
    gain = PEAK / peak
    pcm = array.array("h", (int(max(-1.0, min(1.0, v * gain)) * 32767) for v in mono))
    if sys.byteorder == "big":
        pcm.byteswap()
    data = pcm.tobytes()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE")
        f.write(b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16))
        f.write(b"data" + struct.pack("<I", len(data)) + data)
    return len(mono) / rate


def letters(text):
    """Text reduced to what the ear can check: lower-case letters, no doubled ones."""
    out = []
    for ch in text.lower().replace("ё", "е"):
        if ch.isalpha() and (not out or out[-1] != ch):
            out.append(ch)
    return "".join(out)


def clarity(wanted, heard):
    return difflib.SequenceMatcher(None, letters(wanted), letters(heard)).ratio()


def pitch_track(mono, rate):
    """Voice pitch (Hz) of every voiced 40 ms frame: autocorrelation on an 8 kHz copy."""
    step = max(1, rate // 8000)
    low = mono[::step]
    fs = rate / step
    size = int(fs * 0.04)
    lags = range(int(fs / 600), int(fs / 70))
    loud = max((abs(v) for v in low), default=0.0)
    track = []
    for start in range(0, len(low) - size - lags[-1], size // 2):
        frame = low[start:start + size + lags[-1]]
        energy = sum(v * v for v in frame[:size])
        if energy < size * (0.1 * loud) ** 2:
            continue
        scores = []
        for lag in lags:
            corr = sum(frame[i] * frame[i + lag] for i in range(0, size, 2))
            other = sum(frame[i + lag] ** 2 for i in range(0, size, 2))
            scores.append(corr / math.sqrt(energy / 2 * other + 1e-12))
        top = max(scores)
        if top > 0.6:
            first = next(i for i, v in enumerate(scores) if v >= 0.9 * top)
            track.append(fs / lags[first])
    return track


def liveliness(path):
    """How much the voice jumps up and down, in semitones: a flat voice is near 0, a shout of joy
    swings an octave and more. The top and bottom tenth are dropped as pitch-tracking noise."""
    with open(path, "rb") as f:
        mono, rate = read_wav(f.read())
    track = sorted(pitch_track(mono, rate))
    if len(track) < 4:
        return 0.0
    cut = len(track) // 10
    return 12.0 * math.log2(track[-1 - cut] / track[cut])


def make(line, model, voice, path):
    mono, rate = read_wav(speak(line, model, voice))
    seconds = write_wav(path, trim(shape(line, trim(mono, rate), rate), rate), rate)
    print(f"voice: {line['id']:14} {model} / {voice}: {seconds:.2f} s -> {os.path.relpath(path, ROOT)}")
    return seconds


def make_best(line, model, voice, path):
    """`takes` versions, each heard back through speech-to-text. `pick = clear` keeps the clearest
    (then the shortest); `pick = lively` keeps the one whose voice jumps the most among the takes
    that are still clear (clarity at least `min_clarity`, 0.8)."""
    takes = max(1, int(line.get("takes") or 1))
    lively = line.get("pick", "clear") == "lively"
    floor = float(line.get("min_clarity") or 0.8)
    trials = []
    for take in range(takes):
        trial = path if takes == 1 else f"{path}.take{take}.wav"
        seconds = make(line, model, voice, trial)
        if takes == 1:
            return
        heard = transcribe(trial, line.get("language"))
        score = clarity(line["text"], heard)
        swing = liveliness(trial)
        print(f"voice: {'':14} take {take + 1}/{takes}: heard {heard!r}, clarity {score:.2f}, "
              f"swing {swing:.1f} st")
        trials.append((score, seconds, swing, trial))
    if lively and any(t[0] >= floor for t in trials):
        best = max((t for t in trials if t[0] >= floor), key=lambda t: t[2])
    else:
        best = max(trials, key=lambda t: (t[0], -t[1]))
    for t in trials:
        if t is not best:
            os.remove(t[3])
    os.replace(best[3], path)
    print(f"voice: {line['id']:14} kept the take with clarity {best[0]:.2f}, swing {best[2]:.1f} st, "
          f"{best[1]:.2f} s")


def voice_list():
    req = urllib.request.Request(API + "/voices", headers=headers())
    with urllib.request.urlopen(req, timeout=120) as resp:
        return json.load(resp)["data"]


def cmd_voices(args):
    for entry in voice_list():
        names = [v["name"] for v in entry["voices"] if str(v.get("language", "")).startswith(args.lang)]
        if names:
            print(f"{entry['model']}: " + ", ".join(names))


def chosen(args):
    table = lines()
    ids = args.only.split(",") if getattr(args, "only", None) else list(table)
    for line_id in ids:
        if line_id not in table:
            sys.exit(f"voice: no [{line_id}] in {os.path.relpath(LINES, ROOT)}")
    return [table[i] for i in ids]


def cmd_try(args):
    line = lines().get(args.id) or sys.exit(f"voice: no [{args.id}] in {os.path.relpath(LINES, ROOT)}")
    model = args.model or line["model"]
    voices = args.voices.split(",") if args.voices else [line["voice"]]
    out_dir = os.path.join(CANDIDATES, args.id)
    files = []
    for voice in voices:
        path = os.path.join(out_dir, f"{slug(model)}__{slug(voice)}.wav")
        make_best(line, model, voice, path)
        files.append((voice, os.path.basename(path)))
    rows = "\n".join(
        f"<p>{html.escape(model)} / <b>{html.escape(v)}</b><br><audio controls src='{f}'></audio></p>"
        for v, f in files
    )
    with open(os.path.join(out_dir, "index.html"), "a", encoding="utf-8") as f:
        f.write(f"<h3>{html.escape(line['text'])}</h3>\n{rows}\n")
    print(f"voice: listen   {os.path.relpath(os.path.join(out_dir, 'index.html'), ROOT)}")


def cmd_say(args):
    for line in chosen(args):
        make_best(line, line["model"], line["voice"], os.path.join(OUT, line["id"] + ".wav"))


def transcribe(path, language):
    boundary = uuid.uuid4().hex
    parts = []
    for name, value in (("model", "openai/whisper-large-v3"), ("language", language or "")):
        if value:
            parts.append(f'--{boundary}\r\nContent-Disposition: form-data; name="{name}"\r\n\r\n{value}\r\n'.encode())
    with open(path, "rb") as f:
        audio = f.read()
    parts.append(
        f'--{boundary}\r\nContent-Disposition: form-data; name="file"; filename="{os.path.basename(path)}"\r\n'
        "Content-Type: audio/wav\r\n\r\n".encode() + audio + b"\r\n"
    )
    parts.append(f"--{boundary}--\r\n".encode())
    req = urllib.request.Request(
        API + "/audio/transcriptions",
        data=b"".join(parts),
        method="POST",
        headers=headers("multipart/form-data; boundary=" + boundary),
    )
    with urllib.request.urlopen(req, timeout=300) as resp:
        return json.load(resp).get("text", "").strip()


def cmd_check(args):
    for line in chosen(args):
        path = os.path.join(OUT, line["id"] + ".wav")
        if not os.path.exists(path):
            print(f"voice: {line['id']:14} no {os.path.relpath(path, ROOT)} - run `say` first")
            continue
        heard = transcribe(path, line.get("language"))
        print(f"voice: {line['id']:14} wanted {line['text']!r}, heard {heard!r}, "
              f"clarity {clarity(line['text'], heard):.2f}, swing {liveliness(path):.1f} st")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("voices")
    p.add_argument("--lang", default="en")
    p.set_defaults(func=cmd_voices)
    p = sub.add_parser("try")
    p.add_argument("id")
    p.add_argument("--voices")
    p.add_argument("--model")
    p.set_defaults(func=cmd_try)
    for name, func in (("say", cmd_say), ("check", cmd_check)):
        p = sub.add_parser(name)
        p.add_argument("--only")
        p.set_defaults(func=func)
    args = parser.parse_args()
    sys.exit(args.func(args) or 0)


if __name__ == "__main__":
    main()
