"""Makes every sound in the game from maths, so there is nothing to license. Run with ordinary Python, then import with Build.ps1 -Map sounds."""
import os, wave
import numpy as np
R = 44100
rng = np.random.default_rng(7)
HERE = os.path.dirname(os.path.abspath(__file__))


def t(s): return np.arange(int(R * s)) / R
def env(x, a=0.01, r=0.1):
    n = len(x); e = np.ones(n); a = max(1, int(a * R)); r = max(1, int(r * R))
    e[:a] = np.linspace(0, 1, a); e[-r:] *= np.linspace(1, 0, r); return x * e
def tone(freq, s, shape="sine"):
    f = np.broadcast_to(freq, t(s).shape); ph = 2 * np.pi * np.cumsum(f) / R
    return np.sin(ph) if shape == "sine" else 2 * ((ph / (2 * np.pi)) % 1) - 1
def noise(s): return rng.uniform(-1, 1, len(t(s)))
def band(x, lo, hi):
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / R)
    return np.fft.irfft(X * (1 / (1 + (lo / np.maximum(f, 1)) ** 6)) * (1 / (1 + (f / hi) ** 6)), len(x))
def fade(s, k): return np.exp(-t(s) * k)
def save(name, x, vol=0.8):
    x = x / max(1e-6, np.abs(x).max()) * vol
    with wave.open(os.path.join(HERE, name + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x * 32767).astype("<i2").tobytes())


for i, (base, wob) in enumerate(((620, 9), (480, 7), (760, 11))):   # screams: buzzy voice through mouth-like filters
    s = 0.75; tt = t(s)
    f = base * (1 + 0.25 * np.sin(np.pi * tt / s)) * (1 + 0.04 * np.sin(2 * np.pi * wob * tt))
    v = tone(f, s, "saw") + 0.25 * noise(s)
    save("Scream%d" % (i + 1), env(band(v, 700, 1400) + 0.7 * band(v, 2200, 3400), 0.03, 0.25))
s = 0.35; save("Throw", env(band(noise(s), 300, 2200) * np.sin(np.pi * t(s) / s) ** 2, 0.02, 0.1), 0.5)
s = 0.12; save("Grab", env(tone(np.linspace(260, 420, len(t(s))), s), 0.005, 0.06), 0.4)
s = 0.4; save("Thud", tone(np.linspace(130, 45, len(t(s))), s) * fade(s, 12) + 0.4 * band(noise(s), 60, 500) * fade(s, 25), 0.9)
s = 0.7; g = sum(tone(f, s) * fade(s, k) for f, k in ((2900, 9), (3700, 12), (4650, 14), (5900, 18)))
save("Glass", g * 0.3 + band(noise(s), 2500, 9000) * fade(s, 14), 0.7)
s = 1.6; save("Bell", sum(a * tone(f, s) * fade(s, k) for f, a, k in ((2093, 1, 3), (4186, .5, 5), (5650, .3, 8))), 0.6)
s = 0.6; save("Splat", env(band(noise(s), 150, 1500) * fade(s, 9) * (1 + 0.6 * np.sin(2 * np.pi * 22 * t(s))), 0.003, 0.2), 0.8)
s = 0.55; c = np.zeros(len(t(s))); 
for at, f in ((0, 1320), (0.09, 1760), (0.18, 2640)):
    n = int(at * R); m = len(c) - n; c[n:] += (tone(f, s) * fade(s, 8))[:m]
save("Cash", c, 0.5)
s = 1.3; save("PowerDown", env(tone(np.geomspace(420, 28, len(t(s))), s, "saw") * 0.5 + tone(np.geomspace(210, 20, len(t(s))), s), 0.01, 0.3), 0.7)
s = 0.9; save("PowerUp", env(tone(np.geomspace(40, 330, len(t(s))), s, "saw") * 0.4 + tone(np.geomspace(60, 440, len(t(s))), s), 0.05, 0.2), 0.5)
s = 0.06; save("Click", band(noise(s), 800, 5000) * fade(s, 90), 0.5)
s = 1.9; tt = t(s); h = np.zeros(len(tt))   # ghost laugh: falling ha-ha-ha
for i in range(7):
    a = 0.05 + 0.22 * i; g = np.exp(-((tt - a - 0.06) / 0.05) ** 2); h += g * (tone(330 - 22 * i + 12 * np.sin(2 * np.pi * 6 * tt), s, "saw") + 0.4 * noise(s))
h = band(h, 250, 1500); e = np.zeros(len(h)); 
for d, k in ((0.11, .5), (0.23, .35), (0.37, .2)):
    n = int(d * R); e[n:] += h[:-n] * k
save("Laugh", env(h + e, 0.01, 0.2), 0.8)
s = 1.6; tt = t(s); save("Moan", env(band(tone(170 + 50 * np.sin(np.pi * tt / s) + 6 * np.sin(2 * np.pi * 5 * tt), s, "saw"), 180, 700), 0.4, 0.6), 0.6)
s = 2.7; tt = t(s); save("Wash", env((band(noise(s), 200, 1400) * (0.55 + 0.45 * np.sin(2 * np.pi * 3.2 * tt)) + 0.5 * tone(62, s, "saw")), 0.2, 0.3), 0.7)
s = 0.9; save("Angry", env(band(tone(np.linspace(95, 60, len(t(s))), s, "saw") + noise(s) * .6, 60, 900), 0.02, 0.3), 0.9)
# A head with its mouth full: "mmf mm-mmf mmmf"
s = 1.5; tt = t(s); syll = sum(np.exp(-((tt - c) / w) ** 2) for c, w in ((0.15, .07), (0.42, .05), (0.62, .08), (1.05, .14)))
save("Mumble", env(band(tone(135 + 28 * np.sin(2 * np.pi * 1.3 * tt) + 9 * np.sin(2 * np.pi * 7 * tt), s, "saw"), 120, 620) * syll, 0.02, 0.1), 0.75)
# "Mrrow", rising then falling, through the nose
s = 0.9; tt = t(s); f = 420 + 330 * np.sin(np.pi * np.clip(tt / s, 0, 1) ** 0.7) + 12 * np.sin(2 * np.pi * 24 * tt)
save("Meow", env(band(tone(f, s, "saw"), 500 , 2600) + 0.4 * tone(f, s), 0.06, 0.3), 0.6)
s = 1.8; tt = t(s)
save("Burst", env(band(noise(s), 500, 7000) * (0.5 + 0.5 * np.exp(-tt * 4)) + 0.6 * tone(np.linspace(150, 60, len(tt)), s) * np.exp(-tt * 9), 0.004, 0.7), 0.7)
s = 0.55; tt = t(s); save("Creak", env(band(tone(np.linspace(95, 150, len(tt)) + 25 * np.sin(2 * np.pi * 3 * tt), s, "saw") * (0.4 + 0.6 * (np.sin(2 * np.pi * 38 * tt) > 0)), 300, 2400), 0.03, 0.15), 0.6)
s = 0.75; tt = t(s); save("Honk", env((tone(392, s, "saw") + tone(494, s, "saw")) * ((tt < 0.25) | (tt > 0.36)), 0.01, 0.08), 0.5)
s = 1.1; tt = t(s); save("Boom", env(band(noise(s), 30, 900) * np.exp(-tt * 6) + tone(np.linspace(110, 30, len(tt)), s) * np.exp(-tt * 5), 0.002, 0.3), 0.95)
s = 0.28; tt = t(s); save("Quack", env(band(tone(np.linspace(980, 620, len(tt)), s, "saw"), 700, 2600), 0.01, 0.09), 0.5)
s = 2.6; save("Gong", sum(a * tone(f, s) * fade(s, k) for f, a, k in ((98, 1, 1.2), (147, .6, 1.6), (233, .5, 2.2), (311, .35, 3), (466, .2, 4))), 0.8)
s = 1.4; tt = t(s); save("Hum", env(tone(523, s) * (0.6 + 0.4 * np.sin(2 * np.pi * 5 * tt)) + 0.5 * tone(784, s) + 0.3 * tone(1046, s), 0.35, 0.6), 0.4)
s = 0.22; save("Hammer", tone(np.linspace(300, 140, len(t(s))), s) * fade(s, 28) + 0.7 * band(noise(s), 900, 5000) * fade(s, 60), 0.8)
# ---- Version 5: the kitchen, the chores and the dark
s = 1.6; tt = t(s); save("Sizzle", env(band(noise(s), 3000, 11000) * (0.5 + 0.5 * np.abs(band(noise(s), 5, 40)) * 6).clip(0, 1.4), 0.1, 0.5), 0.35)
s = 0.22; tt = t(s); save("Shake", band(noise(s), 4000, 12000) * (np.exp(-((tt - .04) / .02) ** 2) + np.exp(-((tt - .14) / .02) ** 2)), 0.5)
s = 1.0; tt = t(s); save("Pour", env(band(noise(s), 500, 3500) * 0.5 + 0.5 * tone(np.linspace(300, 700, len(tt)) + 90 * np.sin(2 * np.pi * 17 * tt), s), 0.08, 0.2), 0.4)
s = 2.2; tt = t(s); save("Flush", env(band(noise(s), 150, 2600) * (0.6 + 0.4 * np.sin(2 * np.pi * (6 - 2 * tt) * tt)) + 0.5 * tone(np.linspace(180, 55, len(tt)), s) * np.exp(-tt * 1.5), 0.03, 0.8), 0.6)
s = 0.3; tt = t(s); save("Squeak", env(tone(2600 + 700 * np.sin(2 * np.pi * 9 * tt), s) * (np.sin(2 * np.pi * 13 * tt) > 0), 0.01, 0.1), 0.35)
s = 1.0; k = np.zeros(int(R * s))
for at in (0.0, 0.24, 0.55):
    n = int(at * R); h = tone(np.linspace(170, 90, int(R * .2)), 0.2)[:int(R * .2)] * np.exp(-np.arange(int(R * .2)) / R * 30); k[n:n + len(h)] += h[:len(k) - n]
save("Knock", k + 0.15 * band(k, 700, 3000), 0.9)
s = 2.4; tt = t(s); save("Breath", env(band(noise(s), 350, 1500) * (np.exp(-((tt - .6) / .32) ** 2) + 0.8 * np.exp(-((tt - 1.7) / .42) ** 2)) + 0.12 * tone(70, s, "saw") * np.exp(-((tt - 1.7) / .4) ** 2), 0.1, 0.4), 0.6)
s = 0.35; tt = t(s); save("Step", env(tone(np.linspace(95, 48, len(tt)), s) * np.exp(-tt * 16) + 0.25 * band(noise(s), 200, 1200) * np.exp(-tt * 28), 0.002, 0.08), 0.9)
s = 0.6; tt = t(s); save("Zap", env(band(noise(s), 1200, 9000) * (np.sin(2 * np.pi * 50 * tt) > 0) * np.exp(-tt * 5) + tone(np.linspace(900, 60, len(tt)), s, "saw") * np.exp(-tt * 7), 0.002, 0.15), 0.8)
s = 0.3; tt = t(s); save("Slap", band(noise(s), 700, 7000) * np.exp(-tt * 38) + 0.4 * tone(190, s) * np.exp(-tt * 30), 0.95)
s = 0.4; tt = t(s); save("Shutter", band(noise(s), 1500, 9000) * (np.exp(-((tt - .03) / .012) ** 2) + 0.8 * np.exp(-((tt - .17) / .015) ** 2)), 0.6)
s = 1.2; save("Ding", tone(1318, s) * fade(s, 4) + 0.5 * tone(2637, s) * fade(s, 7), 0.45)
s = 0.8; tt = t(s); save("Chew", env(band(noise(s), 200, 2200) * (np.sin(2 * np.pi * 5 * tt) > 0.2), 0.02, 0.1), 0.6)
s = 12.0; tt = t(s)   # quiet spooky drone that loops cleanly: every part repeats a whole number of times
d = sum(a * np.sin(2 * np.pi * round(f * s) / s * tt) * (1 + 0.5 * np.sin(2 * np.pi * k / s * tt + p)) for f, a, k, p in ((55, 1, 1, 0), (82.5, .6, 2, 1), (110.6, .35, 3, 2), (165, .16, 2, 4), (233, .07, 4, 1)))
save("Drone", d, 0.45)


# ---- Two little tunes. Note tails wrap round to the start, so they loop without a gap.
def tune(name, bpm, bars, parts, vol):
    beat = 60 / bpm; total = int(R * beat * 4 * bars); out = np.zeros(total)
    for voice, notes in parts:
        for at, midi, length in notes:
            x = voice(440 * 2 ** ((midi - 69) / 12), length * beat); i = (int(at * beat * R) + np.arange(len(x))) % total
            np.add.at(out, i, x)
    save(name, out, vol)
def vibes(f, s): s += 0.6; return env((tone(f, s) + 0.35 * tone(4 * f, s) * fade(s, 9)) * fade(s, 3.2) * (1 + 0.25 * np.sin(2 * np.pi * 5.5 * t(s))), 0.004, 0.1) * 0.30
def bass(f, s): return env((tone(f, s) + 0.3 * tone(2 * f, s)) * fade(s, 3), 0.008, 0.06) * 0.55
def stab(f, s): s = min(s, 0.16); return env(tone(f, s) + 0.5 * tone(2 * f, s) + 0.25 * tone(3 * f, s), 0.005, 0.08) * 0.10
def pluck(f, s): s = 0.35; return (tone(f, s) + 0.4 * tone(2 * f, s) + 0.2 * tone(3 * f, s)) * fade(s, 13) * 0.4
def tick(f, s): s = 0.05; return band(noise(s), 5000, 12000) * fade(s, 80) * 0.25
def chords(prog, hits): return [(4 * b + h, n, 0.4) for b, c in enumerate(prog) for h in hits for n in c]
Am, Dm, E7, F, C = (57, 60, 64), (57, 62, 65), (56, 59, 62, 64), (57, 60, 65), (55, 60, 64)
prog = [Am, Am, Dm, E7, Am, F, E7, Am]
roots = [45, 45, 38, 40, 45, 41, 40, 45]
low = [(4 * b + h, r + o, 0.8) for b, r in enumerate(roots) for h, o in ((0, 0), (1.5, 7), (2, 12), (3.5, 7))]
lead = [(0, 76, 1), (1.5, 74, .5), (2, 72, 1), (3, 71, 1), (4, 69, 2), (6.5, 72, .5), (7, 76, 1), (8, 77, 1), (9.5, 76, .5), (10, 74, 1), (11, 72, 1), (12, 71, 2), (14.5, 68, .5), (15, 71, 1),
        (16, 72, 1), (17.5, 76, .5), (18, 81, 1.5), (20, 80, .5), (20.5, 81, .5), (21, 77, 1), (22, 72, 2), (24, 71, 1), (25, 74, 1), (26, 80, 1), (27, 76, 1), (28, 81, .5), (29, 76, .5), (30, 69, 1.5)]
tune("Lobby", 116, 8, [(bass, low), (stab, chords(prog, (1, 2.5, 3))), (vibes, lead), (tick, [(i / 2, 60, .1) for i in range(64)])], 0.5)
sneak = [(8 * k + a + (0.17 if (a * 2) % 2 else 0), 45 + n, .3) for k in range(4) for a, n in ((0, 0), (1, 3), (2, 6), (2.5, 7), (4, 0), (5, 3), (6, 2 if k % 2 else 6), (7, -1 if k % 2 else 5))]
answer = [(a, n, .5) for a, n in ((3, 69), (3.5, 68), (11, 72), (11.5, 71), (19, 75), (19.5, 74), (20, 69), (27, 68), (28, 63), (29, 64))]
tune("Sneak", 92, 8, [(pluck, sneak), (vibes, answer), (tick, [(i + 0.5, 60, .1) for i in range(32)])], 0.5)
print(len([f for f in os.listdir(HERE) if f.endswith(".wav")]), "sounds")
