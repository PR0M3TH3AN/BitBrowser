#!/usr/bin/env python3
"""Which speech model gets the words right: every model hears the same recordings, at the pace they were spoken.

  say     DIR                              made-up speech with espeak-ng, to see that everything runs
  cut     RECORDING DIR                    one recording of the first twelve sentences, a pause after each, cut into files (needs ffmpeg)
  files   DIR                              check the models' files against files.json (needs google-crc32c)
  hear    DIR --model NAME --at PATH --out FILE [--names] [--threads N]
  table   FILE...                          one line per model

DIR for `hear` holds 01.wav, 02.wav ... (16 kHz, one channel, 16 bit) in the order of sentences.json, and may hold a
sentences.json of its own. One model per process, so that the memory counted is that model's alone.
Words are counted as the kit's try page counts them (NSWP, sites/shared/speak-trial.ts), so both give the same figures.
Nothing here uses the network.
"""
import argparse, base64, json, os, re, statistics, struct, subprocess, sys, time, wave
from pathlib import Path

HERE = Path(__file__).resolve().parent
RATE = 16000
PIECE = RATE // 10
ONES = "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen".split()
TENS = "twenty thirty forty fifty sixty seventy eighty ninety".split()
SAME = {"metres": "meters", "metre": "meter", "colours": "colors", "colour": "color"}
KEYS = ("words", "right", "wrong", "missing", "added", "names", "namesRight")


def wanted(folder):
    own = Path(folder) / "sentences.json"
    return json.loads((own if own.exists() else HERE / "sentences.json").read_text())


def number(m):
    n = int(m[0])
    return ONES[n] if n < 20 else TENS[n // 10 - 2] + (" " + ONES[n % 10] if n % 10 else "") if n < 100 else m[0]


def spoken_words(text, names):
    t = re.sub(r"[’']", "", text.lower())
    for name in names:
        parts = re.split(r"(?<=[a-z])(?=[A-Z])", name)
        if len(parts) > 1:
            t = t.replace(" ".join(parts).lower(), name.lower())
    t = re.sub(r"[0-9]+", number, t)
    return [SAME.get(w, w) for w in re.split(r"[\W_]+", t) if w]


def times(text, name):
    return len(re.findall(r"(?<![^\W_])" + re.escape(name.lower()) + r"(?![^\W_])", text.lower()))


def score(read, heard, names):
    a, b = spoken_words(read, names), spoken_words(heard, names)
    # cost, right, wrong, missing, added; the first of equal ways wins, as on the try page.
    row = [(j, 0, 0, 0, j) for j in range(len(b) + 1)]
    for word in a:
        c, r, w, m, x = row[0]
        nxt = [(c + 1, r, w, m + 1, x)]
        for j, other in enumerate(b, 1):
            o, s, e = row[j - 1], row[j], nxt[j - 1]
            ways = [
                (o[0], o[1] + 1, o[2], o[3], o[4]) if other == word else (o[0] + 1, o[1], o[2] + 1, o[3], o[4]),
                (s[0] + 1, s[1], s[2], s[3] + 1, s[4]),
                (e[0] + 1, e[1], e[2], e[3], e[4] + 1),
            ]
            nxt.append(min(ways, key=lambda y: y[0]))
        row = nxt
    _, right, wrong, missing, added = row[-1]
    n = [(times(read, x), times(heard, x)) for x in names]
    return dict(words=len(a), right=right, wrong=wrong, missing=missing, added=added,
                names=sum(x for x, _ in n), namesRight=sum(min(x, y) for x, y in n))


def sound(path):
    with wave.open(str(path)) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (RATE, 1, 2):
            sys.exit(f"{path}: needs 16 kHz, one channel, 16 bit")
        return w.readframes(w.getnframes())


def begins(pcm):
    """Seconds until somebody speaks: the first 0.1 s that is clearly louder than the quietest."""
    n = len(pcm) // 2
    v = struct.unpack(f"<{n}h", pcm[: n * 2])
    loud = [sum(map(abs, v[i : i + PIECE])) / PIECE for i in range(0, n - PIECE + 1, PIECE)]
    limit = max(120, min(loud, default=0) * 3)
    said = [i for i, x in enumerate(loud) if x > limit]
    return (said[0] * 0.1, (said[-1] + 1) * 0.1) if said else (0.0, n / RATE)


class Vosk:
    def __init__(self, at, names, threads):
        import vosk
        vosk.SetLogLevel(-1)
        self.v, self.m = vosk, vosk.Model(str(at))

    def start(self):
        self.r, self.done = self.v.KaldiRecognizer(self.m, RATE), []

    def give(self, pcm):
        if self.r.AcceptWaveform(pcm):
            self.done.append(json.loads(self.r.Result())["text"])
            return " ".join(filter(None, self.done))
        return " ".join(filter(None, [*self.done, json.loads(self.r.PartialResult())["partial"]]))

    def finish(self):
        return " ".join(filter(None, [*self.done, json.loads(self.r.FinalResult())["text"]]))


class Moonshine:
    ARCH = "TINY_STREAMING"

    def __init__(self, at, names, threads):
        from moonshine_voice.moonshine_api import ModelArch
        from moonshine_voice.transcriber import Transcriber
        self.t = Transcriber(str(at), getattr(ModelArch, self.ARCH), update_interval=0.5)
        if names:
            self.t.set_keyterms(names)

    def start(self):
        self.lines = {}
        self.s = self.t.create_stream()
        self.s.add_listener(self.on)
        self.s.start()

    def on(self, event):
        if event.line is None:
            raise RuntimeError(str(getattr(event, "error", "the model stopped")))
        self.lines[event.line.line_id] = (event.line.start_time, event.line.text)

    def text(self):
        return " ".join(t.strip() for _, t in sorted(self.lines.values()) if t.strip())

    def give(self, pcm):
        self.s.add_audio([x / 32768 for x in struct.unpack(f"<{len(pcm) // 2}h", pcm)], RATE)
        return self.text()

    def finish(self):
        self.s.stop()
        text = self.text()
        self.s.close()
        return text


class MoonshineSmall(Moonshine):
    ARCH = "SMALL_STREAMING"


class StandIn:
    """Hears nothing: says what a file tells it to. Only to try this program itself."""
    def __init__(self, at, names, threads):
        self.says, self.n = json.loads(Path(at).read_text()), -1

    def start(self):
        self.n += 1

    def give(self, pcm):
        return self.says[max(0, self.n - 1)].split(" ")[0]

    def finish(self):
        return self.says[max(0, self.n - 1)]


MODELS = {"vosk-small": Vosk, "vosk-larger": Vosk, "moonshine-tiny": Moonshine, "moonshine-small": MoonshineSmall, "stand-in": StandIn}


def memory(key):
    return next(int(x.split()[1]) / 1024 for x in open("/proc/self/status") if x.startswith(key))


def hear_once(model, pcm):
    model.start()
    began, cpu = time.monotonic(), time.process_time()
    text, first, last, behind = "", None, None, 0.0
    for i in range(0, len(pcm), PIECE * 2):
        due = began + min(i // 2 + PIECE, len(pcm) // 2) / RATE  # a piece can be given once it has been spoken
        wait = due - time.monotonic()
        behind = max(behind, -wait)
        if wait > 0:
            time.sleep(wait)
        now = model.give(pcm[i : i + PIECE * 2])
        if now != text:
            text, last = now, time.monotonic() - began
            first = first if first is not None or not now.strip() else last
    now = model.finish()
    if now != text or last is None:
        text, last = now, time.monotonic() - began
        first = first if first is not None or not now.strip() else last
    return text, first, last, time.process_time() - cpu, behind


def hear(a):
    w = wanted(a.dir)
    files = sorted(Path(a.dir).glob("[0-9][0-9].wav"))
    if len(files) != len(w["sentences"]):
        sys.exit(f"{len(files)} recordings for {len(w['sentences'])} sentences")
    if a.threads:
        os.sched_setaffinity(0, sorted(os.sched_getaffinity(0))[: a.threads])
    before, t = memory("VmRSS"), time.monotonic()
    model = MODELS[a.model](a.at, w["names"] if a.names else [], a.threads)
    load = time.monotonic() - t
    hear_once(model, sound(files[0]))  # once without counting: something may still be read in
    out = []
    for f, read in zip(files, w["sentences"]):
        pcm = sound(f)
        a0, a1 = begins(pcm)
        text, first, last, cpu, behind = hear_once(model, pcm)
        out.append(dict(file=f.name, read=read, heard=text, **score(read, text, w["names"]), seconds=len(pcm) / 2 / RATE,
                        cpu=cpu, behind=behind, first=None if first is None else first - a0, last=None if not text else last - a1))
        print(f"{f.name}  {text}", flush=True)
    Path(a.out).write_text(json.dumps(dict(model=a.model + (" + names" if a.names else ""), voice=Path(a.dir).name, threads=a.threads,
        load=load, memory=memory("VmHWM") - before, sentences=out), indent=1))


def table(a):
    print("| Voice | Model | Cores | Words wrong, left out, added | Names right | First word after | Last word after | Processor per second of sound | Furthest behind | Memory | Loading |\n|" + "---|" * 11)
    for f in a.files:
        r = json.loads(Path(f).read_text())
        s = {k: sum(x[k] for x in r["sentences"]) for k in KEYS}
        mid = lambda k: "never" if not (v := [x[k] for x in r["sentences"] if x[k] is not None]) else f"{statistics.median(v):.1f} s"
        bad = s["wrong"] + s["missing"] + s["added"]
        print(f"| {r['voice']} | {r['model']} | {r['threads'] or 'all'} | {bad / s['words']:.1%} ({s['wrong']}, {s['missing']}, {s['added']} of {s['words']}) "
              f"| {s['namesRight']} of {s['names']} | {mid('first')} | {mid('last')} "
              f"| {sum(x['cpu'] for x in r['sentences']) / sum(x['seconds'] for x in r['sentences']):.2f} s "
              f"| {max(x['behind'] for x in r['sentences']):.1f} s | {r['memory']:.0f} MB | {r['load']:.1f} s |")


def say(a):
    for voice in ("en-us", "en-gb"):
        d = Path(a.dir) / f"made-up-{voice}"
        d.mkdir(parents=True, exist_ok=True)
        for i, s in enumerate(wanted(d)["sentences"], 1):
            raw, out = d / "raw.wav", d / f"{i:02}.wav"
            subprocess.run(["espeak-ng", "-v", voice, "-s", "150", "-w", raw, s], check=True)
            subprocess.run(["sox", "-V1", "-R", raw, "-r", str(RATE), "-c", "1", "-b", "16", out, "pad", "0.5", "1"], check=True)
            raw.unlink()
        print(d)


def cut(a):
    """Cuts at each quiet of a second or more, and only if that gives exactly twelve: a sentence must not slip by one."""
    pcm = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-i", a.recording, "-map", "0:a:0", "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"],
                         check=True, stdout=subprocess.PIPE).stdout
    n = len(pcm) // 2
    v = struct.unpack(f"<{n}h", pcm[: n * 2])
    step = RATE // 20
    loud = [sum(map(abs, v[i : i + step])) / step for i in range(0, n - step + 1, step)]
    limit = max(120, sorted(loud)[len(loud) // 10] * 3) if loud else 0  # the room: as loud as the quietest tenth
    parts = []
    for i, x in enumerate(loud):
        if x > limit:
            if parts and i - parts[-1][1] <= a.pause * 20:
                parts[-1][1] = i
            else:
                parts.append([i, i])
    parts = [(b, e + 1) for b, e in parts if e - b >= 7]  # a click or a knock is no sentence
    print("  ".join(f"{b / 20:.1f}-{e / 20:.1f}" for b, e in parts))
    if len(parts) != 12:
        sys.exit(f"{len(parts)} pieces, not twelve. Nothing was written. Try another --pause than {a.pause}.")
    d = Path(a.dir)
    d.mkdir(parents=True, exist_ok=True)
    for k, (b, e) in enumerate(parts, 1):
        # As the try page keeps it: 0.3 s before and 1.1 s after, but never into the neighbour.
        lo = max(b - 6, parts[k - 2][1] if k > 1 else 0)
        hi = min(e + 22, parts[k][0] if k < 12 else len(loud))
        with wave.open(str(d / f"{k:02}.wav"), "wb") as w:
            w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
            w.writeframes(pcm[lo * step * 2 : hi * step * 2])
    all_ = json.loads((HERE / "sentences.json").read_text())
    (d / "sentences.json").write_text(json.dumps({**all_, "sentences": all_["sentences"][:12]}, indent=1, ensure_ascii=False))


def files(a):
    import google_crc32c
    bad = 0
    for folder, all_ in json.loads((HERE / "files.json").read_text())["moonshine"].items():
        for name, (size, crc) in all_.items():
            p = Path(a.dir) / folder / name
            got = p.read_bytes() if p.exists() else b""
            ok = len(got) == size and base64.b64encode(google_crc32c.Checksum(got).digest()).decode() == crc
            bad += not ok
            print("ok " if ok else "BAD", p)
    sys.exit(bool(bad))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(required=True)
    for name, do in (("say", say), ("files", files), ("hear", hear)):
        q = s.add_parser(name)
        q.add_argument("dir")
        q.set_defaults(do=do)
    q.add_argument("--model", choices=MODELS, required=True)
    q.add_argument("--at", required=True)
    q.add_argument("--out", required=True)
    q.add_argument("--names", action="store_true")
    q.add_argument("--threads", type=int, default=0, help="processor cores it may use; 0 = all")
    q = s.add_parser("cut")
    q.add_argument("recording")
    q.add_argument("dir")
    q.add_argument("--pause", type=float, default=1.0)
    q.set_defaults(do=cut)
    q = s.add_parser("table")
    q.add_argument("files", nargs="+")
    q.set_defaults(do=table)
    a = p.parse_args()
    a.do(a)


if __name__ == "__main__":
    main()
