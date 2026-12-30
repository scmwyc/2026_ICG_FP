# Makes the sound track of the film: music and effects are synthesised here, no samples are used.
#   python3 tools/make_audio.py sound.wav [glitch|valkyrie|drums|hardcore]          (needs numpy and scipy)
# The third argument chooses the music from the dark moment to the explosion.
# The two spoken lines are asset/voice/student.wav and professor.wav (48 kHz, mono): record your own voice over them if you like.
#   ffmpeg -i film.mp4 -i sound.wav -map 0:v -map 1:a -c:v copy -c:a aac -b:a 256k -shortest film_sound.mp4
# The shot times are read from story.cpp, so the sound follows when the cut changes.
import os, re, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, lfilter, fftconvolve
from scipy.ndimage import maximum_filter1d, uniform_filter1d

SR, LEN = 48000, 30.0
N = int(SR * LEN)
rng = np.random.default_rng(7)
here = os.path.dirname(os.path.abspath(__file__))
T = {k: float(v) for k, v in re.findall(r"\bT_(\w+) = ([\d.]+)f", open(os.path.join(here, "..", "story.cpp"), encoding="utf8").read())}
FREEZE = float(re.search(r"FREEZE = ([\d.]+)f", open(os.path.join(here, "..", "story.cpp"), encoding="utf8").read()).group(1))

SAY_STUDENT, SAY_PROFESSOR = (float(re.search(k + r" = ([\d.]+)f", open(os.path.join(here, "..", "story.cpp"), encoding="utf8").read()).group(1)) for k in ("SAY_STUDENT", "SAY_PROFESSOR"))

music, fx, amb, vox = (np.zeros((N, 2)) for _ in range(4))   # four buses
send = np.zeros((N, 2))                                    # to the reverb

# ---------------------------------------------------------------- building blocks
def tl(d): return np.arange(int(d * SR)) / SR
def noise(d): return rng.standard_normal(int(d * SR))
def lp(x, f, o=2): return sosfilt(butter(o, min(f, SR * .45), "low", fs=SR, output="sos"), x, axis=0)
def hp(x, f, o=2): return sosfilt(butter(o, f, "high", fs=SR, output="sos"), x, axis=0)
def bp(x, a, b, o=2): return sosfilt(butter(o, [a, b], "band", fs=SR, output="sos"), x, axis=0)
def curve(d, pts):                                         # breakpoints (time, value)
    p = np.array(pts, float); return np.interp(tl(d), p[:, 0], p[:, 1])
def osc(f, d, kind="sin"):
    ph = np.cumsum(np.broadcast_to(f, int(d * SR))) / SR
    return {"sin": lambda: np.sin(2 * np.pi * ph), "saw": lambda: 2 * (ph % 1) - 1, "sq": lambda: np.sign(np.sin(2 * np.pi * ph)), "tri": lambda: 4 * np.abs(ph % 1 - .5) - 1}[kind]()
def env(x, a=.004, r=.02):
    n = len(x); e = np.ones(n); i, j = min(n, max(1, int(a * SR))), min(n, max(1, int(r * SR)))
    e[:i] *= np.linspace(0, 1, i); e[-j:] *= np.linspace(1, 0, j); return x * e
def dec(d, tau): return np.exp(-tl(d) / tau)
def sweep(d, pts, width=.8, x=None):                       # noise through a moving band: a bank of fixed bands, cross-faded
    x = noise(d) if x is None else x; c = np.log2(curve(d, pts)); out = np.zeros(len(x))
    for k in np.arange(6, 13.6, .5):
        w = np.exp(-((c - k) / (width * .5)) ** 2)
        if w.max() > .01: out += w * bp(x, 2 ** (k - .35), min(2 ** (k + .35), 20000))
    return out
def put(bus, t, x, g=1.0, pan=0.0, rev=0.0):
    i = int(round(t * SR)); pan = np.broadcast_to(pan, len(x)) if x.ndim == 1 else pan
    if x.ndim == 1: x = np.stack([x * np.cos((pan + 1) * np.pi / 4), x * np.sin((pan + 1) * np.pi / 4)], 1) * 1.25
    if i < 0: x = x[-i:]; i = 0
    n = min(len(x), N - i)
    if n > 0:
        bus[i:i + n] += g * x[:n]
        if rev: send[i:i + n] += g * rev * x[:n]
def hz(n):
    m = re.match(r"([A-G])([#b]?)(\d)", n); s = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]]
    return 440 * 2 ** ((s - 9) / 12 + int(m[3]) - 4)

# ---------------------------------------------------------------- instruments
def piano(f, d=2.2, v=1.0):
    x = sum(np.sin(2 * np.pi * f * k * np.sqrt(1 + .0004 * k * k) * tl(d)) * np.exp(-tl(d) * (1.1 + .75 * k) * (f / 300) ** .4) * v ** (k * .5) / k ** 1.25 for k in range(1, 11) if f * k < 16000)
    return env(x + .05 * lp(noise(d), 1500) * dec(d, .012), .002, .15) * .45
def pluck(f, d=.6, damp=.5, g=.993):
    n = int(round(SR / f - .5)); x = np.zeros(int(d * SR)); x[:n] = lp(rng.uniform(-1, 1, n), 5000, 1)
    a = np.zeros(n + 2); a[0] = 1; a[n], a[n + 1] = -g * (1 - damp), -g * damp
    return env(lfilter([1.], a, x), .001, .04)
def pizz(f, d=.32): return env(lp(pluck(f, d, .5, .965), 2600) + .35 * osc(f, d) * dec(d, .07), .001, .05)
def epiano(f, d): return env(np.sin(2 * np.pi * f * tl(d) + 1.3 * dec(d, .25) * np.sin(2 * np.pi * f * tl(d))) * dec(d, .9), .004, .12) * .4
def brass(f, d):
    v = f * (1 + .005 * np.sin(2 * np.pi * 5.5 * tl(d)) * np.clip(tl(d) * 4 - .6, 0, 1)); x = osc(v, d, "saw") + osc(v * 1.004, d, "saw")
    a = np.clip(tl(d) / .05, 0, 1); return env(lp(x, 900) * (1 - a) + lp(x, 3400) * a, .012, .05) * .35
def strings(f, d, trem=0):
    x = sum(osc(f * (1 + c + .003 * np.sin(2 * np.pi * (5 + 9 * c * 40) * tl(d))), d, "saw") for c in (-.004, 0, .005)) / 3
    return env(lp(x, 3000), .08, .12) * ((.55 + .45 * osc(trem, d)) if trem else 1)
def power(f, d, mute=False):
    x = sum(pluck(f * m, d, .5 if mute else .35, .955 if mute else .996) for m in (1, 1.5, 2))
    x = np.tanh(9 * hp(x, 70)); return env(lp(hp(x, 90), 1700 if mute else 3800, 3), .001, .03) * .45
def kick(): d = .3; return env(np.sin(2 * np.pi * np.cumsum(48 + 150 * dec(d, .025)) / SR) * dec(d, .10) + .25 * hp(noise(d), 3000) * dec(d, .004), .001)
def snare(): d = .24; return env(.7 * bp(noise(d), 900, 9000) * dec(d, .06) + .6 * np.sin(2 * np.pi * 190 * tl(d)) * dec(d, .05), .001)
def hat(o=.025): return env(hp(noise(.12), 8000) * dec(.12, o), .001) * .35
def crash(d=1.6): return env(hp(noise(d), 4200) * dec(d, .45), .001, .2) * .5

# ---------------------------------------------------------------- effects
def boom(d=2.0, f0=95, f1=30, dirt=1.0):
    s = np.sin(2 * np.pi * np.cumsum(f1 + (f0 - f1) * dec(d, .10)) / SR) * dec(d, d * .28)
    r = sweep(d, [(0, 2800), (.12, 900), (d * .5, 220), (d, 90)], 1.6) * dec(d, d * .26); c = hp(noise(d), 1500) * dec(d, .018)
    return env(np.tanh(1.5 * (1.1 * s + dirt * 1.5 * r + .5 * c)), .001, .2)
def whoosh(d, lo=300, hi=2500, peak=.5): return env(sweep(d, [(0, lo), (d * peak, hi), (d, lo)], 1.0) * curve(d, [(0, 0), (d * peak, 1), (d, 0)]) ** 1.6, .005, .02) * 1.8
def fire(d):                                               # rumble and crackle
    x = .8 * bp(noise(d), 90, 700) * (1 + .5 * lp(noise(d), 9) * 25); k = np.zeros(int(d * SR)); i = rng.integers(0, len(k), int(d * 34)); k[i] = rng.uniform(.2, 1, len(i)) ** 2
    return env(x + 2.2 * fftconvolve(k, bp(noise(.02), 1200, 7000) * dec(.02, .004))[:len(k)], .03, .08) * .6
def rocket(d): return env(np.tanh(1.8 * (bp(noise(d), 45, 420) * 1.6 + .45 * bp(noise(d), 600, 3500) * (1 + .5 * osc(31., d)))), .02, .05)
def tone(fs, d): return env(sum(osc(f, d) for f in fs) / len(fs), .006, .008)
def metal(f, d, tau): return env(sum(np.sin(2 * np.pi * f * r * tl(d) + i) * dec(d, tau / (1 + .5 * i)) / (1 + .4 * i) for i, r in enumerate((1, 1.51, 2.27, 2.94, 4.13, 5.43))), .001, .03) * .5
def click(f=2500, d=.03): return env(bp(noise(d), f * .6, f * 1.7) * dec(d, .005), .0005, .005) * 2
def debris(d, n, lo=300, hi=2600, fade=1.0):               # stones that hit the floor
    x = np.zeros(int(d * SR) + SR // 4)
    for _ in range(n):
        q = .07; f = np.exp(rng.uniform(np.log(lo), np.log(hi))); s = env(bp(noise(q), f * .75, f * 1.3) * dec(q, .014), .0005, .01) * rng.uniform(.3, 1.2); i = int(rng.random() ** (1 + fade) * d * SR); x[i:i + len(s)] += s
    return x * 1.6
def step(): return env(lp(noise(.09), 420) * dec(.09, .02) * 5 + .5 * click(1600, .09), .001, .02)
def slurp(d): return env(sweep(d, [(0, 900), (d, 2600)], .6) * (.55 + .45 * np.sign(osc(curve(d, [(0, 24), (d, 38)]), d))) * curve(d, [(0, .3), (d * .8, 1), (d, .7)]), .02, .02) * 1.5
def creak(d, f0=210, f1=420): return env(bp(osc(curve(d, [(0, f0), (d * .6, f1), (d, f0 * 1.2)]) * (1 + .05 * lp(noise(d), 30) * 20), d, "saw"), 500, 3200) * (.6 + .4 * osc(23., d)), .02, .05)

VOW = {"a": (800, 1250, 2700), "e": (480, 1950, 2600), "i": (310, 2250, 3000), "o": (500, 900, 2500), "u": (340, 800, 2350), "m": (260, 1000, 2200)}
def voice(syl, f0, size=1.0, breath=.05, rough=0.0, bend=.12):
    """gibberish. syl: (length, vowel, relative pitch, consonant noise 0..1)"""
    out = []
    for d, v, p, c in syl:
        t = tl(d); f = f0 * p * (1 + bend * (.4 - t / d) + .012 * np.sin(2 * np.pi * 6 * t))
        if rough: f = f * (1 + rough * lp(noise(d), 90) * 7)
        s = osc(f, d, "saw") + breath * 3 * noise(d); s = lp(s, 4500, 1); y = np.zeros(len(t))
        for k, F in enumerate(VOW[v]): y += bp(s, F * size * .90, F * size * 1.11, 1) * (1, .75, .35)[k]
        if v == "m": y = lp(y, 700) * 1.4
        y = env(y, .012, min(.045, d * .4))
        if c: y[:int(.03 * SR)] += c * env(bp(noise(.03), 2200, 7000), .002, .01)[:len(y)] * .5
        out.append(y)
    x = np.concatenate(out); return x / (np.abs(x).max() + 1e-9)
def babble(d, seed, rate=.115, tune=None):
    r = np.random.default_rng(seed); s, left = [], d
    while left > .07: q = min(left, rate * r.uniform(.75, 1.3)); s.append((q, r.choice(list("aeiou")), r.uniform(.88, 1.22), r.choice([0, .6, 1]))); left -= q
    return s

def line(name):                                            # a spoken line
    sr, x = wavfile.read(os.path.join(here, "..", "asset", "voice", name + ".wav")); assert sr == SR and x.ndim == 1, "48 kHz mono, please"
    return x / 32768.0

# ---------------------------------------------------------------- the film
def rooftop():
    # wind: loud in the open air, a little less in the close-ups
    d = T["PROF"] + .02; g = curve(d, [(0, 0), (.5, 1), (T["PAPER"], .9), (T["PAPER"] + .1, .55), (T["FACE"], .5), (T["FACE"] + .1, .16), (T["DIAL"] - .5, .22), (T["DIAL"], .45), (d - .03, .5), (d, 0)])
    for s in (-1, 1):
        p = [(x, 560 + 260 * np.sin(x * 1.7 + s) + 150 * np.sin(x * 3.9 + 2 * s)) for x in np.arange(0, d + .2, .1)]
        w = sweep(d, p, 1.1) + .35 * sweep(d, [(x, 1.9 * y) for x, y in p], .35); put(amb, 0, w * g, .50, .7 * s)
    # lonely piano
    for t, n in ((.45, "E5"), (1.05, "D5"), (1.45, "C5"), (2.05, "B4"), (2.45, "C5"), (2.85, "A4"), (3.60, "G#4"), (4.20, "B4")): put(music, t, piano(hz(n), 2.4, .85), .50, .1, .55)
    for t, c in ((.45, ("A2", "E3", "C4")), (2.05, ("F2", "C3", "A3")), (3.60, ("E2", "B2", "D4"))):
        for i, n in enumerate(c): put(music, t + .05 * i, piano(hz(n), 2.8, .6), .40, -.2, .5)
    # the paper, the zoom, the bad news
    for t in (.6, 1.9, 2.8, T["PAPER"] + .10, T["PAPER"] + .5): put(fx, t, whoosh(.22, 2200, 5200) * (.6 + .4 * osc(33., .22)), .13, .2)
    z = T["PAPER"] + .75; put(fx, z, whoosh(.72, 200, 1500, .92), .40)
    h = T["PAPER"] + 1.45; put(fx, h, boom(1.3, 80, 38, .25), .62, 0, .4)
    for n in ("D2", "A2", "D3", "G#3", "D4"): put(music, h, brass(hz(n), .62) * dec(.62, .4), .42, 0, .5)
    # despair: the world goes away. a thin ringing, a low drone, one heart beat; then a deep breath
    f = T["FACE"]; put(fx, f, env(osc(3150., .85), .15, .25), .035); put(music, f, env(lp(osc(55., .95, "saw") + osc(58.3, .95, "saw"), 260), .1, .3), .24, 0, .3)
    for x in (.12, .30): put(fx, f + x, lp(kick(), 160), .55)
    put(fx, f + .80, env(sweep(.36, [(0, 900), (.36, 2600)], 1.1) * curve(.36, [(0, .1), (.3, 1), (.36, .1)]), .02, .03), .75, 0, .1)
    put(fx, f + 1.20, env(sweep(.46, [(0, 1700), (.46, 500)], 1.2) * dec(.46, .2), .02, .1), .90, .1, .1)

def phone_call():
    d = T["DIAL"]; put(fx, d, whoosh(.26, 500, 2600, .7), .35)
    for i, n in enumerate(("A4", "C5", "E5")): put(music, d + .12 + .12 * i, pizz(hz(n), .4), .50, .1 * i, .4)     # hope
    put(fx, d + .56, click(3200), .7); put(fx, d + .58, tone((1209, 770), .10), .26)
    ring = np.concatenate([tone((440, 480), .20), np.zeros(int(.09 * SR)), tone((440, 480), .20)])
    put(fx, d + .76, ring, .16, .1); p = T["PHONE"]; put(fx, p - .02, ring[:int(.46 * SR)], .28, -.3)
    put(fx, p + .44, click(1800), .5, -.3)
    # "professor ... I am so bad at this ... save me!" the bows fall on the last two words and get a rubber "boing"
    a = p + .50; put(vox, T["PHONE"] + SAY_STUDENT, line("student"), 1.35, .05, .04)
    for i in (0, 1):
        t = p + 1.07 + .668 * i; put(fx, t + .02, whoosh(.26, 400, 1700), .16, .1); put(fx, t + .10, env(osc(curve(.24, [(0, 330), (.10, 170), (.24, 380)]) * (1 + .06 * osc(28., .24)), .24, "tri") * dec(.24, .12), .004, .04), .15, .1, .2)
    for i, n in enumerate(("A2", "E3", "C3", "E3", "B2", "E3", "D3", "E3")): put(music, a + .21 * i, pizz(hz(n)), .42, -.2, .25); put(music, a + .105 + .21 * i, pizz(hz(n) * 4, .2), .12, .3, .25)

def bossa(t0, t1, g=1.0):                                  # the harmless world of the professor
    b = .27; out = np.zeros((int((t1 - t0) * SR), 2)); k = 0
    def add(t, x, v, p=0.0):
        i = int(t * SR); n = min(len(x), len(out) - i)
        if n > 0: out[i:i + n] += v * np.stack([x[:n] * (1 - max(p, 0)), x[:n] * (1 + min(p, 0))], 1)
    for c, r in ((("E4", "G4", "B4", "D5"), "C3"), (("F4", "A4", "C5", "E5"), "D3")) * 2:
        for u in (0, 1.5, 2.5):
            for n in c: add((k + u) * b, epiano(hz(n), .42), .20, .2)
        add(k * b, epiano(hz(r) / 1, .5), .6); add((k + 1.5) * b, epiano(hz(r) * .75, .3), .5)
        for u in np.arange(0, 4, .5): add((k + u) * b, hat(.012), .35 if u % 1 else .2, -.3)
        k += 4
    put(music, t0, np.stack([env(out[:, i], .01, .03) for i in (0, 1)], 1), g, 0, .15)

def professor():
    p = T["PROF"]; q = lambda u: p + u / 1.3               # this shot runs 1.3 times faster
    bossa(p, q(2.30), .62)
    put(vox, p + SAY_PROFESSOR, line("professor"), 2.35, 0, .04)                                                                       # "if you fail, you fail"
    put(fx, q(1.62), slurp(.36), .50, .1); put(fx, q(2.16), voice([(.10, "a", 1.0, 0)], 120, .92, .5), .20)
    put(fx, q(2.46), click(900, .06), 1.0, -.2, .1); put(fx, q(2.46), lp(kick(), 300), .40, -.2)

# ---- the angry music: three versions. Every one gets the time of the first dark moment, the fire and the end, and returns a stereo
# buffer that starts at the dark moment. 26 beats from the fire to the wall; beat 10 is the birth of the missile.
class Track:
    def __init__(self, t0, fire, t1): self.x = np.zeros((int((t1 - t0) * SR), 2)); self.o = fire - t0; self.b = (T["IMPACT"] - T["RAGE"] - 1.22) / 26
    def at(self, sec, x, v=1.0, pan=0.0):
        i = int(sec * SR)
        if i < 0: x = x[-i:]; i = 0
        n = min(len(x), len(self.x) - i)
        if n > 0: self.x[i:i + n] += v * np.stack([x[:n] * (1 - max(pan, 0)), x[:n] * (1 + min(pan, 0))], 1)
    def beat(self, b, x, v=1.0, pan=0.0): self.at(self.o + b * self.b, x, v, pan)
def crush(x, bits=5, hold=6): return np.round(np.repeat(x[::hold], hold)[:len(x)] * 2 ** bits) / 2 ** bits
def bell(f, d=.5): return env(np.sin(2 * np.pi * f * tl(d) + 3.2 * dec(d, .06) * np.sin(2 * np.pi * f * 3.5 * tl(d))) * dec(d, d * .3), .001, .03)
def fmbass(f, d): return env(np.tanh(2.2 * np.sin(2 * np.pi * f * tl(d) + (3.5 * dec(d, .07) + .8) * np.sin(2 * np.pi * f * tl(d)))), .002, .02) * .6
def taiko(f=62, d=.7): return env(np.tanh(1.8 * np.sin(2 * np.pi * np.cumsum(f + f * 1.3 * dec(d, .03)) / SR) * dec(d, .17)) + .6 * bp(noise(d), 180, 1400) * dec(d, .025), .001, .05)

def glitch(t0, fire, t1):
    """broken fast drums, FM bass and small bells; an own composition"""
    k = Track(t0, fire, t1); b = k.b; o = k.o; r = np.random.default_rng(11); total = int(round((t1 - fire) / b))
    chords = (("F#2", ("F#4", "A4", "C#5", "E5", "G#5")), ("D2", ("F#4", "A4", "D5", "E5", "A5")), ("B1", ("F#4", "B4", "C#5", "D5", "F#5")), ("C#2", ("F4", "B4", "C#5", "G#5", "B5")))
    # dark: one bell phrase, torn apart, repeated faster and faster until it is only a tone
    t, st, i = 0.0, .15, 0
    while t < o - .01: put_ = crush(bell(hz(chords[0][1][(i * 3) % 5]) / 2, max(st * 1.6, .03)), 4, 9); k.at(t, put_, .16 + .30 * t / o, (-.5, .5)[i % 2]); t += st; st = max(st * .86, .014); i += 1
    for q in np.arange(0, 2 * total) / 2:                                            # half beats
        c = chords[int(q // 4) % 4]; brk = 10 <= q < 12.2                            # breath before the lift-off
        if not brk:
            u = (q * 2) % 16
            if u in (0, 3, 5, 10, 11): k.beat(q, kick(), .95)
            if u in (4, 12): k.beat(q, snare(), .95)
            elif u in (7, 9, 15): k.beat(q, snare(), .32, .3)
            if r.random() < .30:                                                     # stutter
                n = int(r.choice([3, 4, 6])); z = snare() if r.random() < .6 else kick()
                for m in range(n): k.beat(q + .5 * m / n, env(z[:int(b * .5 / n * SR)], .001, .004), .55 * (.5 + .5 * m / n), r.uniform(-.6, .6))
            for m in (0, .25): k.beat(q + m, hat(.012 + .03 * (r.random() < .2)), .7, .25)
            if u % 3 != 2: k.beat(q, fmbass(hz(c[0]) * (2 if u in (5, 13) else 1), b * .46), .70)
        for m in (0, .25):
            j = int(q * 4 + m * 4); n = c[1][(j * 3 + j // 5) % 5]; x = bell(hz(n) * (2 if j % 7 == 0 else 1), .34); x = crush(x, 5, 5) if j % 8 > 5 else x
            if r.random() < .86: k.beat(q + m, x, .30 if not brk else .22, .7 * np.sin(j * 1.9))
    for q in range(0, total, 4):                                                     # wide chords, pumped by the kick
        if q == 8: d = 2 * b
        else: d = 4 * b
        w = 1 - .75 * np.exp(-((tl(d) / b) % 1) * 5)
        for i, n in enumerate(chords[q // 4 % 4][1][:4]): k.beat(q, env(lp(osc(hz(n) * (1 + .003 * (i - 1.5)), d, "saw"), 2600) * w, .01, .03), .085, (-.8, .8, -.4, .4)[i])
    for q in (0, 12.2, 18.6):
        if q < total: k.beat(q, crash(), .7)
    return k.x * .85

def valkyrie(t0, fire, t1):
    """Richard Wagner, Ride of the Valkyries (1856, public domain), own arrangement"""
    k = Track(t0, fire, t1); p = 2 * k.b; e = p / 3; o = k.o                         # p: one dotted quarter
    def horn(n, sec, d, v=1.0):
        for m, g, pan in ((1, 1, -.25), (.5, .8, .25), (1.003, .6, .1)): k.at(sec, brass(hz(n) * m, d), .80 * v * g, pan)
    for n in ("B3", "F#4", "B4"): k.at(0, strings(hz(n), o + .05, 14.) * curve(o + .05, [(0, .1), (o, 1)]), .22, .3)                              # trills in the dark
    k.at(o - .30, taiko(50), .5); k.at(o - .15, taiko(50), .7)
    tune = [("F#3", -1, 1)]
    for bar in (("B3", "F#3", "B3", "D4", "B3"), ("D4", "B3", "D4", "F#4", "D4"), ("F#4", "D4", "F#4", "A4", "A3"), ("D4", "A3", "D4", "F#4", "F#4")):
        x = 3 * (len(tune) // 5) ; tune += [(bar[0], x, .5), (bar[1], x + .5, 1 / 6), (bar[2], x + 2 / 3, 1 / 3), (bar[3], x + 1, 1), (bar[4], x + 2, 1)]
    for n, x, d in tune: horn(n, o + (x + 1) * p, d * p * .96, 1.0 if x == int(x) else .85)
    # strings rush upwards, the low ones gallop
    ch = (("B3", "D4", "F#4", "B4"), ("B3", "D4", "F#4", "B4"), ("D4", "F#4", "A4", "D5"), ("D4", "F#4", "A4", "D5"))
    n = int(np.ceil((t1 - fire) / p))
    for q in range(n):
        c = ch[max(q - 1, 0) // 3 % 4]; low = hz(c[0]) / 4
        for i in range(6): k.at(o + (q + i / 6) * p, strings(hz(c[i % 4]) * (2 if i > 3 else 1) * 2, e * .62), .15, .5)
        for z, g in ((0, 1), (.5, .5), (2 / 3, .7)): k.at(o + (q + z) * p, env(lp(osc(low * 2, e * .8, "saw"), 700), .005, .03), .50 * g, -.3); k.at(o + (q + z) * p, taiko(56 if z == 0 else 70, .4), .55 * g)
        k.at(o + q * p, kick(), .5); k.at(o + (q + 2 / 3) * p, snare(), .22)
        if q % 3 == 1 or q == 0: k.at(o + q * p, crash(), .7)
    return k.x * .80

def drums(t0, fire, t1):
    """no melody at all: big drums and a low pulse leave the room to the effects"""
    k = Track(t0, fire, t1); o = k.o; total = int(round((t1 - fire) / k.b)); t, st = 0.0, .24
    while t < o - .02: k.at(t, taiko(52, .4), .25 + .5 * t / o); t += st; st *= .80 if st > .06 else 1
    for h in range(2 * total):
        u = h % 16; q = h / 2
        if u in (0, 3, 6, 10, 12, 14): k.beat(q, taiko(48 if u in (0, 10) else 66), 1.0 if u in (0, 10) else .7, (-.3, .3)[h % 2])
        if u in (4, 12): k.beat(q, env(bp(noise(.3), 500, 5000) * dec(.3, .07), .001), .55)
        k.beat(q, taiko(110, .16), .22, (-.6, .6)[h % 2]); low = ("D2", "D2", "F2", "C#2")[h // 8 % 4]
        k.beat(q, env(np.tanh(2 * lp(osc(hz(low), k.b * .42, "saw") + osc(hz(low) * 1.006, k.b * .42, "saw"), 480)), .004, .03), .42)
    for q in range(0, total, 8):
        for n in ("D2", "A2", "D#3"): k.beat(q, brass(hz(n), 1.1) * dec(1.1, .5), .45); k.beat(q, crash(), .35)
    return k.x * .95
def hardcore(t0, fire, t1):
    """very fast hardcore, 38 beats from the fire to the wall, a drum roll leads to the lift-off; an own composition"""
    k = Track(t0, fire, t1); o = k.o; k.b *= 26 / 38; b = k.b; total = int(round((t1 - fire) / b)); lift = (T["LAUNCH"] + .35 - fire) / b; full = t1 - fire > 3
    def hard(f=52, d=None): d = d or b * .95; return env(np.tanh(6 * np.sin(2 * np.pi * np.cumsum(f + 330 * dec(d, .016)) / SR) * dec(d, .11)), .001, .015)
    def lead(f, d): x = sum(osc(f * (1 + c), d, "saw") for c in (-.008, -.003, .002, .007)) / 4; return env(np.tanh(1.6 * lp(hp(x, 250), 5200)), .003, .015)
    t, st = 0.0, .20                                                                 # dark: an alarm that gets faster
    while t < o - .01: k.at(t, env(crush(osc(hz("D4") * (1.5 if t > o / 2 else 1), max(st * .5, .02), "sq"), 4, 8), .002, .008), .05 + .14 * t / o); t += st; st = max(st * .84, .03)
    roots = ("D2", "D2", "F2", "G2", "D2", "D2", "A#1", "C2"); tune = ("D5", "A4", "D5", "F5", "E5", "D5", "C5", "A4", "D5", "F5", "A5", "G5", "F5", "E5", "C5", "E5")
    for q in range(total):
        if full and lift - .57 / b <= q < lift - .2: continue                          # room for the drum roll
        k.beat(q, hard(), .85); k.beat(q + .5, hat(.02), 1.0, .3); root = hz(roots[q // 4 % 8])
        k.beat(q + .5, env(np.tanh(3 * lp(osc(root, b * .45, "saw"), 700)), .003, .01), .55)
        if q % 4 == 2: k.beat(q, snare(), .75)
        n = hz(tune[q % 16]); pump = curve(b * .92, [(0, .25), (b * .4, 1), (b * .92, .9)])
        k.beat(q, lead(n, b * .92) * pump, .34, -.3); k.beat(q, lead(n * 1.4983, b * .92) * pump, .16, .4)
        if q % 16 == 0: k.beat(q, crash(), .6)
    if full:
        s0, n = o + lift * b - .57, 18                                                # the roll gets faster and louder and climbs
        for i in range(n): a = 1 - (1 - i / n) ** 1.35; k.at(s0 + .55 * a, env(snare()[:int(.09 * SR)], .001, .03), .25 + .65 * a, .3 * (-1) ** i)
        k.at(s0, lead(hz("D4") * curve(.55, [(0, 1), (.55, 4)]), .55) * curve(.55, [(0, .15), (.55, 1)]), .42)
        k.beat(lift, crash(), .9)
    return k.x * .58
MUSIC = {"hardcore": hardcore, "glitch": glitch, "valkyrie": valkyrie, "drums": drums}

def rage():
    r = T["RAGE"]; m = T["MORPH"]; ig = r + 1.22
    for i in range(3): put(fx, r + .02 + .17 * i, tone((480, 620), .10), .30 * (1 - .22 * i), -.35)                # the line is dead
    # the light goes out: everything is pulled down, then only a drone, two heart beats and the eyes
    d = 1.22 - .40; put(music, r + .40, env(lp(osc(curve(d, [(0, 110), (.40, 41), (d, 38)]), d, "saw") + osc(curve(d, [(0, 116), (.40, 43.5), (d, 40)]), d, "saw"), 420), .08, .02), .30, 0, .35)
    put(fx, r + .42, env(sweep(.55, [(0, 3000), (.55, 120)], 1.2), .05, .2), .55, 0, .3)
    for x in (.62, .78, 1.02): put(fx, r + x, lp(kick(), 150), .60)
    put(fx, r + .88, env(metal(1760, .5, .22) + .4 * hp(noise(.5), 6000) * dec(.5, .08), .02, .1), .20, 0, .7)
    w = whoosh(.34, 300, 3500, .97); put(fx, ig - .34, w, .45)
    # fire
    put(fx, ig, boom(1.4, 120, 42), .85, 0, .25); put(fx, ig, env(sweep(.7, [(0, 500), (.15, 1500), (.7, 300)], 1.5) * dec(.7, .3), .005), 1.0)
    d = T["LAUNCH"] - ig; put(fx, ig, fire(d) * curve(d, [(0, 1), (.8, .7), (d, 1)]), .55)
    put(fx, ig + .10, np.tanh(3 * voice([(.62, "a", 1.0, .5)], 250, 1.1, .5, .35, .25)), .42, 0, .25)                  # his scream
    # the phone dies, the ground bursts, he turns into a missile
    hit = m + .36; put(fx, hit - .16, whoosh(.18, 500, 3000, .85), .5, -.2); put(fx, hit, boom(.6, 140, 55, .7), .75, -.2, .2)
    for i in range(14): put(fx, hit + .012 * i + .02 * rng.random(), metal(rng.uniform(1800, 5200), .16, .035), .20, rng.uniform(-.7, .4), .2)
    put(fx, m + .50, boom(1.0, 90, 34, .8), .55, 0, .2)
    d = 1.95 - .78; put(fx, m + .78, env(osc(curve(d, [(0, 90), (d, 760)]), d, "saw") * .3 + sweep(d, [(0, 300), (d, 5000)], .9), .1, .01) * curve(d, [(0, .15), (d, 1)]) ** 1.5, .60, 0, .2)
    for i in range(60): put(fx, m + .80 + 1.05 * rng.random(), metal(rng.uniform(2400, 7000), .10, .02), .055, rng.uniform(-.9, .9), .3)
    for i in range(9): put(fx, m + .80 + .12 * i, whoosh(.10, 2500, 6000), .13, np.sin(i * 1.4))                    # the paper circles around him
    b = m + 1.95; put(fx, b, boom(1.2, 110, 36), .85, 0, .3); put(fx, b, metal(310, 1.0, .30), .50, 0, .4); put(fx, b + .08, click(1400, .05), 1.1, .1)

def flight():
    l, o, s, w, i = (T[k] for k in ("LAUNCH", "LOOP", "SIDE", "WITNESS", "IMPACT"))
    put(fx, l + .05, env(sweep(.32, [(0, 5000), (.32, 1200)], 1.4), .02, .05), .5); d = o - l - .12
    put(fx, l + .12, rocket(d) * curve(d, [(0, .3), (.23, 1), (d, .9)]), .72); put(fx, l + .35, boom(1.3, 100, 32), .80, 0, .3)
    put(fx, o, rocket(1.02) * curve(1.02, [(0, .75), (.45, .35), (.98, .95), (1.02, .6)]), .55, curve(1.02, [(0, 0), (.4, .7), (1.02, 0)])[:int(1.02 * SR)], .15)
    whistle = osc(curve(.62, [(0, 1500), (.62, 520)]), .62); put(fx, o + .38, env(whistle, .15, .02), .13, .3, .3)     # falls on his own building
    put(fx, o + 1.0, boom(.9, 120, 40), 1.0, 0, .3); put(fx, o + 1.02, debris(.5, 26), .30, 0, .2)
    d = w - s; put(fx, s, rocket(d), .62); put(fx, s, sweep(d, [(0, 1500), (d, 2600)], .9), .45)
    for k in range(4): put(fx, s + .06 + .19 * k, whoosh(.16, 700, 2600), .45, (-.8, .8)[k % 2])                      # lamps and doors fly by
    # the witness: silence, far away something comes closer, it passes, it is gone
    d = i - w; near = i - (5.2 - .35) / 24 - w; g = curve(d, [(0, .02), (near * .5, .08), (near * .8, .30), (near, 1), (d, .75)]); r = rocket(d); far = np.clip(tl(d) / near, 0, 1) ** 3
    put(fx, w, (lp(r, 350) * (1 - far) + r * far) * g, .95, curve(d, [(0, 0), (near - .05, -.1), (near + .05, .3), (d, 0)]), .25)
    put(fx, w, env(osc(curve(d, [(0, 330), (near - .06, 350), (near + .06, 215), (d, 200)]), d, "saw") * g ** 1.5, .1, .01), .14, 0, .2)
    put(amb, w, env(osc(120., near) + .4 * osc(240., near), .05, .3), .020); put(fx, w + near - .12, whoosh(.30, 400, 4000, .45), 1.0, curve(.30, [(0, -.8), (.30, .8)]))

def explosion():
    i = T["IMPACT"]; put(fx, i, boom(.9, 130, 38), .95, 0, .3)
    # slow motion: everything under water
    d = .90; x = lp(fire(d) + .6 * rocket(d), 260) * 2.2 + .5 * lp(debris(d, 40, 200, 900, .2)[:int(d * SR)], 600); put(fx, i + .05, env(x, .10, .03), .62, 0, .2)
    put(fx, i + .30, env(sweep(.60, [(0, 150), (.60, 2500)], 1.2) * curve(.60, [(0, 0), (.60, 1)]) ** 2, .01, .01), .60)
    # 40 ms of nothing, and then
    e = i + .95; put(fx, e, boom(2.6, 150, 28, 1.3), 1.45, 0, .5); put(fx, e + .10, boom(1.8, 90, 30, 1.2), .60, .2, .3); put(fx, e, crash(1.2), .5)
    put(fx, e + .15, debris(2.0, 120, 250, 2600, 1.2), .50, -.3, .25); put(fx, e + .20, debris(2.2, 90, 400, 3600, 1.0), .35, .4, .25)

def aftermath():
    p, q, o, lk = (T[k] for k in ("PROUD", "PLATE", "OOPS", "LOCK"))
    put(amb, p, env(lp(noise(3.4), 500), .4, .5), .10); hit = q + .16
    put(fx, p + .15, whoosh(.3, 300, 900), .25)
    # his victory fanfare ... dies like a tape when the door plate falls down
    f0 = p + .20; tune = np.zeros(int((hit + .30 - f0) * SR))
    for t, n, d in ((0, "G4", .10), (.12, "G4", .10), (.24, "G4", .10), (.36, "C5", .24), (.62, "E5", .75)):
        for m, v in ((1, 1), (.75 if n == "G4" else .7937, .6), (.5, .7)): x = brass(hz(n) * m, d); a = int(t * SR); k = min(len(x), len(tune) - a); tune[a:a + k] += v * x[:k]
    n0 = int((hit - f0) * SR); rate = np.ones(len(tune)); rate[n0:] = np.linspace(1, .05, len(tune) - n0); tune = np.interp(np.cumsum(rate) - 1, np.arange(len(tune)), tune)
    put(music, f0, env(tune, .003, .06), .62, 0, .3)
    for k, n in enumerate(("C7", "E7", "G7", "C7")): put(fx, p + .56 + .05 * k, metal(hz(n), .30, .08), .07, .4, .5)                    # a shiny smile
    put(fx, q, whoosh(.17, 600, 2600, .9), .4); put(fx, hit, metal(540, .9, .22), .85, 0, .3); put(fx, hit, boom(.4, 160, 70, .4), .40)
    for k in range(1, 7): put(fx, hit + .0748 * k, metal(560 + 14 * k, .14, .04), .50 * np.exp(-.67 * k), .1, .2)                     # it wobbles
    put(fx, q + .14, whoosh(.36, 1800, 4200) * (.5 + .5 * osc(19., .36)), .22, .4)
    # E404. nobody says a word. a cricket
    for t in (q + .62, o + .08, o + .72): put(fx, t, env(osc(4350., .20) * (osc(27., .20, "sq") > 0), .02, .03), .075, -.5, .4)
    for t, n in ((q + .58, "E3"), (q + .74, "D#3"), (o + .02, "D3")): put(music, t, pizz(hz(n), .5), .70, 0, .4)
    # the neighbour opens his door, the colleagues come running
    put(fx, o + .28, click(1300, .05), .8, -.4, .3); put(fx, o + .30, creak(.30), .20, -.4, .5)
    for k in range(5): put(fx, o + .55 + .15 * k, step(), .40, -.3, .3)
    for k in range(9): put(fx, o + .85 + .085 * k, step(), .28, .3, .3)
    put(fx, o + 1.04, creak(.20, 150, 260), .30, .2, .1)                                                                           # his neck
    # locked on
    put(fx, lk - .02, whoosh(.24, 500, 4200, .4), .75); bossa(lk + .16, lk + .64, .75)
    put(fx, lk + .30, slurp(.32), .42); put(fx, lk + .46, voice([(.20, "a", 1.15, 0)], 210, 1.0, .6), .20, .4, .2); put(fx, lk + .58, voice([(.24, "o", 1.2, 0)], 340, 1.12, .6), .18, .7, .2)
    put(fx, lk + .60, whoosh(.24, 500, 3500, .85), .55)
    for k, t in enumerate((.62, .72, .80, .87)): put(fx, lk + t, tone((1500 + 100 * k,), .045), .20)
    for k in range(5): put(fx, lk + .95 + .125 * k, tone((2050,), .07), .17)
    d = 1.56 - .90; put(music, lk + .90, sum(strings(hz(n) * curve(d, [(0, 1), (d, 1.12)]), d, 13.) for n in ("A4", "A#4", "E5")) * curve(d, [(0, .25), (d, 1)]), .30, 0, .4)
    put(fx, lk + 1.00, metal(1320, .25, .06), .18, 0, .4)                                                                          # his eyes open
    put(fx, lk + 1.25, env(osc(curve(.13, [(0, 170), (.06, 120), (.13, 330)]), .13), .01, .03), .60, 0, .1)                          # gulp
    for k in range(9): put(fx, lk + 1.27 + .031 * k, metal(2600 + 120 * (k % 2), .05, .012), .22, .1, .1)                          # the mug trembles
    s = lk + 1.57; x = env(sweep(.42, [(0, 1800), (.08, 3600), (.42, 2200)], 1.4) * (1 + .7 * osc(47., .42)) * dec(.42, .16), .003, .05); put(fx, s, x, 1.25, 0, .15)
    put(fx, s, voice([(.07, "u", 1.3, 1), (.26, "a", 1.7, 0)], 135, .95, .3, .1), .34); put(fx, s + .12, debris(.4, 34, 1500, 5000), .15, 0, .2)

def ending(wide):
    e = T["END"]; ig = e + .22
    put(music, e, env(lp(osc(41., .24, "saw"), 300), .01, .02), .8); put(fx, e - .04, whoosh(.28, 300, 3200, .95), .6)
    put(fx, ig, boom(1.0, 120, 42), .80, 0, .2); d = FREEZE - ig; put(fx, ig, fire(d), .6); put(fx, ig + .03, np.tanh(3 * voice([(d - .05, "a", 1.0, .5)], 235, 1.1, .5, .4, -.1)), .32, 0, .2)
    n = int((FREEZE - ig) * SR); x = wide[:n].copy(); x[-200:] *= np.linspace(1, 0, 200)[:, None]; put(music, ig, x, .95)
    # freeze. to be continued
    put(fx, FREEZE, click(2600, .04), 1.2); put(fx, FREEZE + .05, click(1700, .04), .8); put(fx, FREEZE, boom(.8, 100, 40, .3), .60); put(fx, FREEZE + .05, whoosh(.34, 500, 2400, .6), .45, .6)
    for k, nn in enumerate(("A2", "E3", "A3", "B3", "C4", "E4")): put(music, FREEZE + .02 + .022 * k, pluck(hz(nn), .95, .42, .997), .50, -.3 + .12 * k, .4)
    put(music, FREEZE + .42, pluck(hz("G3"), .45, .42, .997), .45, 0, .4); put(music, FREEZE + .56, pluck(hz("E3"), .40, .42, .997), .45, 0, .4)

def main(out, kind="hardcore"):
    rooftop(); phone_call(); professor()
    ig = T["RAGE"] + 1.22; a, b = T["RAGE"] + .42, T["IMPACT"]; wide = MUSIC[kind](a, ig, b); e = T["END"] + .22
    rage(); flight(); explosion(); aftermath(); ending(MUSIC[kind](e, e, FREEZE))
    # the music: loud, but muffled and far away while the camera waits in the corridor
    t = a + np.arange(len(wide)) / SR; w = T["WITNESS"]; k = np.clip((t - w) / .02, 0, 1) * (1 - np.clip((t - w - .45) / .50, 0, 1)); k = k[:, None]
    x = wide * (1 - k) + lp(wide, 320) * .55 * k; x[-240:] *= np.linspace(1, 0, 240)[:, None]; put(music, a, x, .88)
    # reverb: a decaying noise as room
    d = 1.5; ir = np.stack([lp(hp(noise(d), 180), 5200) * dec(d, .32) for _ in (0, 1)], 1); ir /= np.sqrt((ir ** 2).sum(0)); wet = np.stack([fftconvolve(send[:, c], ir[:, c])[:N] for c in (0, 1)], 1)
    # the talking parts a little louder; the music steps back for the lift-off and the crash into the building
    q = np.arange(N) / SR; sec = lambda a, b, g: 1 + (g - 1) * np.clip((q - a) / .02, 0, 1) * np.clip((b - q) / .02, 0, 1)
    talk = (sec(T["DIAL"], T["RAGE"] + .40, 1.45) * sec(T["OOPS"], T["LOCK"], 1.4))[:, None]; music[:] *= talk; fx[:] *= talk
    for h in (T["LAUNCH"] + .35, T["LOOP"] + 1.0): dip = (1 - .75 * np.clip((q - h + .09) / .08, 0, 1) * np.exp(-np.clip(q - h, 0, None) / .22))[:, None]; music[:] *= dip; fx[:] *= 1 - .7 * ((q > h - .05) & (q < h))[:, None]
    # everything else steps back while somebody speaks
    says = uniform_filter1d(maximum_filter1d((np.abs(vox).max(1) > .01).astype(float), int(.16 * SR)), int(.06 * SR))[:, None]
    music[:] *= 1 - .62 * says; amb[:] *= 1 - .70 * says; fx[:] *= 1 - .60 * says
    # the effects push the music down
    lev = lp(np.abs(fx).max(1), 7, 1); duck = 1 / (1 + 1.6 * np.clip(lev - .10, 0, None))
    mix = music * duck[:, None] + fx + amb + vox + .55 * wet
    mix = hp(mix, 36)
    e = T["IMPACT"] + .95; q = np.arange(N) / SR; mix *= (1 - .96 * np.clip((q - (e - .045)) / .008, 0, 1) * (q < e))[:, None]              # the gap before the bang
    # limiter with 4 ms look-ahead
    mix *= .60; pk = np.abs(mix).max(1);
    g = np.minimum(1, .74 / np.maximum(maximum_filter1d(pk, int(.008 * SR)), 1e-6)); g = uniform_filter1d(g, int(.004 * SR)); mix = np.clip(mix * g[:, None], -.78, .78)
    mix *= (np.clip(q / .05, 0, 1) * np.clip((LEN - q) / .32, 0, 1))[:, None]
    wavfile.write(out, SR, (mix * 32767).astype(np.int16))
    print(f"written: {out}  peak {np.abs(mix).max():.2f}  limiter max {20 * np.log10(g.min()):.1f} dB  limited {100 * (g < .9).mean():.0f} %")
    return mix

if __name__ == "__main__": main(*(sys.argv[1:] or ["sound.wav"]))
