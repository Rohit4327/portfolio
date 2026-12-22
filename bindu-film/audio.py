"""Score + sound design for the Bindu film. Everything synthesised here except CC0 tabla hits (Sonic Pi) and the Kokoro voice."""
import numpy as np, soundfile as sf, sys
from scipy.signal import butter, sosfilt, resample_poly, fftconvolve
SR = 48000; DUR = 28.0; N = int(SR * DUR); rs = np.random.RandomState(7)
VOICE = sys.argv[1] if len(sys.argv) > 1 else "hm_omega"
bus = {k: np.zeros((N, 2)) for k in ("music", "drum", "sfx", "vo", "send")}
T = lambda d: np.arange(int(SR * d)) / SR
def filt(x, kind, f, o=2): return sosfilt(butter(o, f, kind, fs=SR, output="sos"), x, axis=0)
def put(b, x, t, g=1., pan=0., send=0.):
    i = int(t * SR);
    if i < 0: x = x[-i:]; i = 0
    x = x[:max(0, N - i)]
    if x.ndim == 1: x = np.stack([x * np.cos((pan + 1) * np.pi / 4), x * np.sin((pan + 1) * np.pi / 4)], 1) * 1.414
    bus[b][i:i + len(x)] += x * g
    if send: bus["send"][i:i + len(x)] += x * g * send
def env(n, a, r):
    e = np.ones(n); A, B = int(a * SR), int(r * SR); e[:A] = np.linspace(0, 1, A) ** 2 if A else 1; e[-B:] *= np.linspace(1, 0, B) ** 1.5 if B else 1; return e
hz = lambda m: 440 * 2 ** ((m - 69) / 12)

# ---- instruments
def pluck(m, d=1.6, br=.5):                                   # santoor-like: two detuned struck strings
    t = T(d); f = hz(m); x = 0
    for det in (0, .9):
        for k in range(1, 9): x = x + np.sin(2 * np.pi * (f * k * (1 + .0004 * k * k) + det) * t + k) * np.exp(-t * (2.2 + k * 1.5)) * br ** (k - 1)
    n = rs.normal(0, 1, len(t)) * np.exp(-t * 420) * .35; return (x * .35 + filt(n, "high", 2500)) * env(len(t), .001, .08)
def pad(ms, d, a=.6, r=.8, cut=1400, saw=.6):
    t = T(d); L = np.zeros(len(t)); Rr = np.zeros(len(t))
    for m in ms:
        for j, dt in enumerate((-.10, .07, .0)):
            f = hz(m + dt); ph = rs.rand() * 6; s = sum(np.sin(2 * np.pi * f * k * t + ph * k) / k ** (2 - saw) for k in range(1, 9));
            if j != 1: L += s
            if j != 0: Rr += s
    x = np.stack([L, Rr], 1) / (len(ms) * 3); return filt(x, "low", cut) * env(len(t), a, r)[:, None]
def sub(m, d, a=.01, r=.12): t = T(d); f = hz(m); return (np.sin(2 * np.pi * f * t) + .25 * np.sin(4 * np.pi * f * t)) * env(len(t), a, r)
def boom(d=1.8, f0=120, f1=34, dr=2.6): t = T(d); f = f1 + (f0 - f1) * np.exp(-t * 16); return np.tanh(1.7 * np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * dr)) * env(len(t), .001, .2)
def noise(d): return rs.normal(0, 1, int(SR * d))
def whoosh(d, lo=300, hi=5000, peak=.6, w=.35):               # band sweeps through noise
    n = noise(d); t = np.linspace(0, 1, len(n)); out = np.zeros(len(n)); B = 14; c = np.geomspace(lo, hi, B); pos = np.interp(t, [0, peak, 1], [0, 1, .35])
    for i, f in enumerate(c): out += filt(n, "band", [f * .8, min(f * 1.25, 20000)], 1) * np.exp(-((pos - i / (B - 1)) / .22) ** 2)
    e = np.exp(-((t - peak) / w) ** 2) * np.minimum(1, t * 12) * np.minimum(1, (1 - t) * 10); x = out * e; return x / (abs(x).max() + 1e-9)
def tick(f=3200, d=.03): t = T(d); return (np.sin(2 * np.pi * f * t) * np.exp(-t * 260) + .5 * filt(noise(d), "high", 4000) * np.exp(-t * 500))
def key(): d = .06; t = T(d); f = 1500 + rs.rand() * 900; return filt(noise(d), "band", [900, 6500]) * np.exp(-t * 170) * .8 + np.sin(2 * np.pi * 190 * t) * np.exp(-t * 90) * .5 + np.sin(2 * np.pi * f * t) * np.exp(-t * 400) * .3
def shutter(): x = np.zeros(int(.09 * SR)); a = filt(noise(.02), "band", [1500, 9000]) * np.exp(-T(.02) * 260); x[:len(a)] += a; i = int(.034 * SR); x[i:i + len(a)] += a * .7; return x
def tok(): t = T(.5); return np.sin(2 * np.pi * np.cumsum(360 + 420 * np.exp(-t * 70)) / SR) * np.exp(-t * 17) + .35 * filt(noise(.5), "band", [700, 3000]) * np.exp(-t * 230)
def rumble(d): x = filt(noise(d), "low", 130, 3) * 5 + filt(noise(d), "band", [130, 700]) * .6 * (1 + .5 * np.sin(2 * np.pi * 13 * T(d)) * filt(noise(d), "low", 8) * 20); c = filt(noise(d), "high", 1200) * (rs.rand(int(d * SR)) > .994) * 3; return np.tanh(x * .8) + filt(np.repeat(c[:, None], 1, 1)[:, 0], "low", 6000)
TB = {}
def tb(n):
    if n not in TB: a, s = sf.read(f"tabla/tabla_{n}.flac"); TB[n] = resample_poly(a, 160, 147) / max(1e-6, abs(a).max())
    return TB[n]
def hit(t, g=1., big=True):
    put("sfx", boom(), t, .85 * g, 0, .15); put("sfx", filt(noise(.5), "band", [200, 3500]) * np.exp(-T(.5) * 14), t, .22 * g, 0, .5)
    if big: put("drum", tb("ghe3"), t, .7 * g, 0, .3)

# ---- grid: 128 bpm, locked to the countdown
B = .46875; G = lambda k: 15.5 + k * B                         # beat k counted from "3"
beats = lambda a, b: [k for k in np.arange(-34, 26, .25) if a <= G(k) < b]

# ==== 1. eye 0 - 2.0
put("music", pad([33, 45, 52], 2.4, .3, .4, 420), 0, .8); put("sfx", boom(1.2, 70, 40, 4), .10, .5); put("sfx", boom(1.0, 64, 38, 5), .32, .35)
put("sfx", whoosh(.5, 200, 1800, .55), .10, .16); w = whoosh(.75, 200, 7000, .86, .3); put("sfx", w, .72, .42, 0, .3); put("sfx", whoosh(.34, 900, 9000, .4), 1.10, .30, .2, .3)
for t, p in ((1.36, -.3), (1.36 + 3 / 24, .3), (1.36 + 5 / 24, -.2), (1.36 + 8 / 24, 0), (1.36 + 12 / 24, .3), (1.36 + 14 / 24, -.3)): put("sfx", shutter(), t, .5, p, .2); put("drum", tb("te1" if p < 0 else "ke1"), t, .45, p)
hit(1.36 + 8 / 24, .45, False)
# ==== 2. cream 2.0 - 7.2  (raga-ish pentatonic, warm)
SC = [57, 60, 62, 64, 67, 69, 72, 74, 76, 79]
riff = [0, 3, 4, 5, 3, 4, 7, 5, 1, 3, 5, 6, 4, 3, 2, 1]
hit(2.0, .5, False); put("sfx", whoosh(.4, 500, 5000, .5), 2.24, .18); put("drum", tb("ghe1"), 2.42, .8, 0, .2); put("sfx", tick(1800), 2.42, .3)
def groove(a, b, g=1., dens=0):
    pat = {0: ("ghe1", .8), .75: ("na_s", .35), 1: ("na", .5), 1.5: ("ke1", .45), 2: ("tun2", .42), 2.5: ("ghe1", .5), 2.75: ("te1", .35), 3: ("na", .5), 3.5: ("te_ne", .4)}
    if dens: pat.update({.25: ("te1", .3), .5: ("te_ne", .35), 1.25: ("ke1", .3), 1.75: ("te1", .32), 2.25: ("na_s", .3), 3.25: ("te1", .3), 3.75: ("ke1", .4)})
    for k in beats(a, b):
        n = pat.get(round(k % 4, 2))
        if n: put("drum", tb(n[0]), G(k) + rs.uniform(-.004, .004), n[1] * g * rs.uniform(.85, 1.1), rs.uniform(-.25, .25), .12)
def arp(a, b, g, tr=0, step=.5):
    for k in beats(a, b):
        if abs(k / step - round(k / step)) < 1e-6: j = int(round(k / step)); put("music", pluck(SC[riff[j % 16]] + 12 + tr), G(k), g * (1. if j % 4 == 0 else .7), .35 * (-1) ** j, .35)
arp(2.3, 7.0, .20); groove(3.28, 6.55, .75)
put("music", pad([45, 52, 60, 64], 2.7, .4, .6, 1100), 2.0, .5, 0, .3); put("music", pad([41, 53, 57, 60, 64], 2.8, .4, .5, 1500), 4.3, .55, 0, .3)
for t, m, d in ((2.0, 33, 1.9), (3.9, 36, 1.4), (5.3, 29, 1.3)): put("music", sub(m, d), t, .32)
put("sfx", shutter(), 3.30, .55, 0, .2); put("sfx", whoosh(.6, 300, 4000, .45), 3.70, .20, .2)
for i in range(34): p = i / 34; t = 4.36 + (1 - (1 - p) ** (1 / 3)) * 1.0; put("sfx", tick(2300 + 900 * p, .02), t, .14 + .06 * p, rs.uniform(-.3, .3))
for i in range(24): put("sfx", shutter() * .5, 3.95 + rs.rand() * 1.1, .10, rs.uniform(-.8, .8), .3)
put("drum", tb("tun1"), 5.36, .5, 0, .3); put("sfx", tick(3400, .05), 5.36, .3, 0, .3)
w = whoosh(1.25, 180, 8000, .62, .4); put("sfx", w, 6.12, .46, 0, .3); hit(7.16, .30, False)
# ==== 3. the search 7.2 - 10.1
put("music", pad([45, 52, 57], 3.0, .5, .5, 700), 7.0, .5, 0, .3)
for k in beats(7.4, 9.5):
    if k % 1 == 0: put("music", pluck(57 if k % 2 else 52, .5, .35), G(k), .22, -.3 if k % 2 else .3, .4)
    if k % .5 == 0: put("sfx", tick(1500, .02), G(k), .13, .5 if k % 1 else -.5)
for t in (7.02, 7.94, 8.70): put("sfx", whoosh(.55, 400, 3000, .55), t, .16, rs.uniform(-.4, .4))
for t, m in ((7.62, 69), (8.36, 72)): put("sfx", tick(900, .06), t, .35); put("music", pluck(m, .9), t, .2, 0, .4)
for i, m in enumerate((76, 79, 84)): put("music", pluck(m, 1.6), 9.14 + i * .055, .26, .2 * i, .6)
put("drum", tb("na"), 9.14, .5, 0, .3); w = whoosh(.95, 150, 7000, .8, .32); put("sfx", w, 9.36, .5, 0, .3); hit(10.12, .55, False)
# ==== 4. just ask 10.1 - 14.05
put("music", pad([33, 45, 52, 59], 4.3, .3, .6, 520), 10.1, .85, 0, .3)
for k in beats(10.2, 14.0):
    if k % 1 == 0: put("music", sub(33, .30, .005, .15), G(k), .30); put("sfx", tick(5200, .015), G(k) + B / 2, .06, .4)
for i in range(12): put("sfx", tick(2600 + 80 * i, .014), 10.2 + i * .045, .10, -.3 + .05 * i)
put("sfx", whoosh(.45, 300, 3000, .5), 11.28, .20, 0, .3); put("music", pluck(69, 1.2), 11.42, .2, 0, .5); put("music", pluck(76, 1.2), 11.50, .2, 0, .5)
Q = "i pe bindu kyun hota hai?"
for i, ch in enumerate(Q): put("sfx", key(), 11.95 + (i + 1) / len(Q) * 1.62, .34 if ch != " " else .22, rs.uniform(-.2, .2), .06)
put("sfx", tok(), 13.92, .35, .3, .3); put("music", pluck(81, 1.2), 13.96, .22, .3, .5)
# ==== 5. carousel 14.05 - 15.5
w = whoosh(1.0, 200, 9000, .22, .3); put("sfx", w, 13.95, .55, 0, .3)
for i in range(18): p = i / 18; t = 14.12 + (1 - (1 - p) ** .55) * .98; put("sfx", shutter(), t, .10 + .25 * p, (-1) ** i * .5 * (1 - p), .15); put("drum", tb("te1" if i % 2 else "ke1"), t, .22 + .3 * p, (-1) ** i * .3)
put("drum", tb("dhec"), 15.05, .7, 0, .3); put("sfx", tick(2600, .05), 15.05, .4, 0, .3); r = whoosh(.5, 200, 8000, .92, .3); put("sfx", r, 15.0, .5)
# ==== 6. three two one
n = T(3.9); r = rumble(3.9); g = np.interp(n, [0, 1.9, 3.3, 3.42, 3.9], [.06, .22, .55, 1, .85]); put("sfx", np.stack([r, np.roll(r, 700)], 1) * g[:, None], 15.5, .42)
for t, m, k in ((15.5, 33, 1.), (16.42, 33, 1.05), (17.38, 33, 1.1)):
    hit(t, k); put("music", pad([m + 12, m + 19, m + 24, m + 31], 1.0, .01, .5, 2200, .9), t, .55, 0, .4)
    for j, q in enumerate((.5, .75, 1.0, 1.25, 1.5, 1.75)): put("drum", tb(("na_s", "te1", "ghe1", "ke1", "na", "te_ne")[j]), t + q * B, .38 + .03 * j, (-1) ** j * .3, .15)
for i in range(3): put("sfx", whoosh(.22, 700, 8000, .7), (15.46, 16.36, 17.32)[i], .22)
for i in range(16): put("drum", tb(("te1", "ke1", "na_s", "te_ne")[i % 4]), 18.31 + i * .55 / 16, .2 + .035 * i, (-1) ** i * .3, .1)
t = T(1.45); put("music", filt(sum(np.sin(2 * np.pi * np.cumsum(hz(m) * 2 ** (t / 1.45 * 1.0)) / SR) for m in (57, 64, 69)) * (t / 1.45) ** 2.4, "low", 5000), 17.42, .10, 0, .5)
# ==== 7. lift-off, flight 18.86 - 21.26
hit(18.86, 1.25); r = rumble(2.6); put("sfx", np.stack([r, np.roll(r, 900)], 1) * np.interp(T(2.6), [0, .05, 1.2, 2.6], [0, 1, .5, .18])[:, None], 18.86, .42)
put("sfx", whoosh(1.1, 200, 9000, .3, .35), 18.8, .5, 0, .3)
CH = [(19.25, [45, 57, 60, 64, 67], 33), (21.125, [41, 57, 60, 65, 69], 29), (22.3, [43, 55, 59, 62, 67], 31)]
for i, (t, c, b) in enumerate(CH): d = (CH[i + 1][0] if i < 2 else 23.36) - t; put("music", pad(c + [c[1] + 12], d + .12, .06, .12 if i == 2 else .3, 2600, .8), t, .85, 0, .35)
for k in beats(18.9, 23.3):
    if k % 1 == 0: ch = [c for c in CH if c[0] <= G(k) + .01]; put("music", sub(ch[-1][2] if ch else 33, .36, .004, .1), G(k), .42)
groove(18.9, 23.3, 1.0, 1); arp(19.2, 23.3, .19, 0, .5); arp(19.2, 23.3, .10, 12, .25)
for t in (19.42, 19.80, 20.06, 20.36, 20.60, 20.86, 21.04): put("sfx", shutter(), t, .38, 0, .2); put("sfx", whoosh(.24, 500, 6000, .4), t - .06, .16, rs.uniform(-.4, .4))
# ==== 8. match cuts: one stroke per circle
MC = [21.26, 21.50, 21.74, 21.98, 22.18, 22.38, 22.56, 22.74]
for i, t in enumerate(MC): put("drum", tb("na" if i % 2 else "ghe1"), t, .75, 0, .2); put("sfx", shutter(), t, .3); put("music", pluck(SC[i] + 12, 1.0), t, .30, 0, .4)
hit(22.74, .55); put("sfx", whoosh(.62, 200, 8000, .93, .35), 22.74, .34)
# ==== 9. the dot lands
hit(23.36, .5, False); put("sfx", whoosh(.62, 500, 3500, .6), 23.46, .12)
LAND = 24.08; put("sfx", tok(), LAND, .95, 0, .45); put("sfx", tok(), LAND + .2, .22, 0, .4); put("drum", tb("tun1"), LAND, .75, 0, .5)
put("music", pad([33, 45, 52, 57, 60, 64], 3.8, .02, 2.4, 1500), LAND, .75, 0, .5)
for i, m in enumerate((69, 72, 76, 81)): put("music", pluck(m, 2.4), LAND + .02 + i * .07, .22, -.3 + .2 * i, .6)
for i in range(26): put("sfx", tick(3600, .010), 24.61 + i * .022, .035, -.4 + .03 * i)

# ==== voice: pieces of one recorded take -> (start in take, end in take, time in film)
TAKE = "vo/take.wav"
CUT = [(.23, 1.25, .12), (2.67, 4.00, 1.98), (5.15, 6.78, 3.88), (7.14, 8.37, 5.72), (9.32, 10.13, 8.30), (11.00, 11.77, 10.24), (12.81, 14.66, 11.93),
       (15.47, 15.97, 15.55), (16.52, 17.06, 16.47), (17.67, 18.21, 17.43), (18.97, 20.03, 19.36), (20.46, 21.27, 20.58), (22.18, 22.73, 23.72), (23.40, 24.14, 24.68), (24.58, 25.79, 25.60)]
vad = np.zeros(N); full, _s = sf.read(TAKE); assert _s == SR
full = filt(full, "high", 75); full = full + .12 * filt(full, "high", 4500)
sp = lambda x: np.sqrt(np.mean(x[abs(x) > .02 * abs(x).max()] ** 2))
ref = np.median([sp(full[int(p * SR):int(q * SR)]) for p, q, _ in CUT])
for i, (p, q, t) in enumerate(CUT):
    pre, post = .05, .14; x = full[int((p - pre) * SR):int((q + post) * SR)].copy(); r = sp(full[int(p * SR):int(q * SR)])
    x *= (ref / r) ** (.8 if i else .9) * (.175 / ref); x = np.tanh(x * 1.5) / 1.5 * 1.12; x *= env(len(x), .02, .10); put("vo", x, t - pre, 1.12, 0, .05)
    k = int(t * SR); vad[max(0, k - 1500):k + int((q - p) * SR)] = 1; print(f"VO {i:2d} {t:.2f}-{t + q - p:.2f}  raw {20 * np.log10(r):.1f} dB")

# ==== space, ducking, master
L = int(1.9 * SR); ir = np.stack([rs.normal(0, 1, L), rs.normal(0, 1, L)], 1) * np.exp(-np.arange(L) / SR * 3.6)[:, None]; ir = filt(filt(ir, "high", 250), "low", 6500); ir /= np.sqrt((ir ** 2).sum(0))
wet = np.stack([fftconvolve(bus["send"][:, c], ir[:, c])[:N] for c in (0, 1)], 1) * .55
k = np.exp(-np.arange(int(.35 * SR)) / (.09 * SR)); k /= k.sum(); d = fftconvolve(vad, k)[:N]; d = np.clip(np.maximum(d, np.roll(d, -int(.05 * SR))), 0, 1)[:, None]
lvl = lambda x: np.sqrt((x ** 2).mean())
m = bus["music"] * .62 * (1 - .66 * d) + bus["drum"] * .55 * (1 - .55 * d) + bus["sfx"] * .55 * (1 - .60 * d) + wet * .6 * (1 - .5 * d) + bus["vo"] * 1.0
m = filt(m, "high", 28); m[-int(.35 * SR):] *= np.linspace(1, 0, int(.35 * SR))[:, None] ** 1.5
import pyloudnorm as pyln
mt = pyln.Meter(SR); g = 10 ** ((-14 - mt.integrated_loudness(m)) / 20); m *= g
def limit(x, c=.84):
    from scipy.ndimage import maximum_filter1d, uniform_filter1d
    p = maximum_filter1d(abs(x).max(1), 480); q = np.minimum(1, c / np.maximum(p, 1e-9)); return x * uniform_filter1d(q, 480)[:, None]
for _ in range(3): m = limit(m); m *= 10 ** ((-14 - mt.integrated_loudness(m)) / 20)
m = np.clip(limit(m), -.89, .89); sf.write("mix.wav", m, SR, subtype="PCM_24"); sf.write("vo_only.wav", bus["vo"] * .8, SR)
v = vad > 0; print("LUFS", round(mt.integrated_loudness(m), 2), "peak", round(20 * np.log10(abs(m).max()), 2), "VO-over-bed dB", round(20 * np.log10(lvl(bus["vo"][v] * g) / lvl(m[v] - bus["vo"][v] * g)), 1))

from scipy.signal import butter
bp = lambda x: filt(filt(x.mean(1), "high", 250), "low", 5000)
A_, B_ = bp(bus["vo"] * g), bp(m - bus["vo"] * g)
print("speech-band margin per piece dB:", [round(20 * np.log10(lvl(A_[int(t * SR):int((t + q - p) * SR)]) / lvl(B_[int(t * SR):int((t + q - p) * SR)])), 1) for p, q, t in CUT])
