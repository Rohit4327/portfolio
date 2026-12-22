"""Bindu brand film. One timeline, two shapes (16:9 and 9:16). Pure code: skia + OpenCV."""
import sys, os, math, subprocess, functools
import numpy as np, cv2, skia

V = os.environ.get("SHAPE", "h") == "v"
W, H = (1080, 1920) if V else (1920, 1080)
FPS, DUR = 24, 28.0
CX, CY = W / 2, H / 2
TY = 880 if V else 540          # optical centre for words
rnd = np.random.RandomState

CREAM, CREAM2, INK, INK2, INK3 = 0xFFF4EFE6, 0xFFE2DBCF, 0xFF0E0F12, 0xFF2A2C31, 0xFF3A3D45
RED, RED2, G5, G6 = 0xFFE2412B, 0xFFB5301E, 0xFF8A8E96, 0xFF5C5F66

# ---------- maths ----------
cl = lambda x, a=0., b=1.: a if x < a else b if x > b else x
def pr(t, a, b): return cl((t - a) / (b - a))
eo = lambda x: 1 - (1 - x) ** 3
eo5 = lambda x: 1 - (1 - x) ** 5
ei = lambda x: x ** 3
eio = lambda x: 4 * x ** 3 if x < .5 else 1 - (-2 * x + 2) ** 3 / 2
def back(x, s=1.6): return 1 + (s + 1) * (x - 1) ** 3 + s * (x - 1) ** 2
mix = lambda a, b, t: a + (b - a) * t

# ---------- skia helpers ----------
def P(color=INK, a=1., **k):
    p = skia.Paint(AntiAlias=True, Color=color, **k)
    if a < 1: p.setAlphaf(max(0., a) * ((color >> 24) / 255))
    return p
LIN = skia.SamplingOptions(skia.FilterMode.kLinear, skia.MipmapMode.kLinear)
def toimg(bgr, mip=True):
    if bgr.shape[2] == 4: a = cv2.cvtColor(bgr, cv2.COLOR_BGRA2RGBA)
    else: a = cv2.cvtColor(bgr, cv2.COLOR_BGR2RGBA)
    im = skia.Image.fromarray(np.ascontiguousarray(a), colorType=skia.kRGBA_8888_ColorType)
    return im.withDefaultMipmaps() if mip else im
R = skia.Rect.MakeXYWH
TF = {w: skia.Typeface.MakeFromFile(f"BG{w}.ttf") for w in (800, 700, 600, 500)}
@functools.lru_cache(None)
def font(size, w=800):
    f = skia.Font(TF[w], size); f.setSubpixel(True); f.setEdging(skia.Font.Edging.kAntiAlias); return f
def adv(s, size, w=800, ls=0.):
    f = font(size, w); xs = [0.]
    for i, ch in enumerate(s): xs.append(f.measureText(s[:i + 1]) + ls * size * (i + 1))
    return xs
def text(c, s, x, y, size, color=INK, w=800, ls=-.04, anchor="m", a=1., reveal=None, tint=None, colors=None):
    """reveal(i)->0..1 : each letter rises from behind a mask."""
    xs = adv(s, size, w, ls); tw = xs[-1] - ls * size
    x0 = x - tw / 2 if anchor == "m" else x - tw if anchor == "r" else x
    f = font(size, w)
    if reveal:
        c.save(); c.clipRect(R(x0 - size, y - size * 1.0, tw + 2 * size, size * 1.27), True)
    for i, ch in enumerate(s):
        if ch == " ": continue
        col = colors[i] if colors else color; dy = 0; al = a
        if reveal:
            r = reveal(i)
            if r <= 0: continue
            dy = size * 1.15 * (1 - eo(r)); al = a * cl(r * 3)
            if tint and r < .98: col = tint
        c.drawString(ch, x0 + xs[i], y + dy, f, P(col, al))
    if reveal: c.restore()
    return x0, tw, xs
def cover(c, im, x, y, w, h, a=1., zoom=1., fx=.5, fy=.5, paint=None):
    iw, ih = im.width(), im.height(); s = max(w / iw, h / ih) * zoom
    sw, sh = w / s, h / s; sx = (iw - sw) * fx; sy = (ih - sh) * fy
    p = paint or P(0xFF000000);
    if a < 1: p.setAlphaf(a)
    c.drawImageRect(im, R(sx, sy, sw, sh), R(x, y, w, h), LIN, p)
def glow(c, x, y, r, color=RED, a=1., plus=False):
    col = color & 0xFFFFFF
    sh = skia.GradientShader.MakeRadial((x, y), r, [(int(255 * cl(a)) << 24) | col, (int(95 * cl(a)) << 24) | col, col], [0, .35, 1])
    p = skia.Paint(AntiAlias=True, Shader=sh)
    if plus: p.setBlendMode(skia.BlendMode.kPlus)
    c.drawCircle(x, y, r, p)

# ---------- assets ----------
@functools.lru_cache(None)
def raw(name): return cv2.imread(f"img/{name}.jpg")
CROP = {"loc_bombay22": (.05, .08, .95, .95), "loc_calcutta": (.12, .16, .9, .8), "loc_station": (.05, .06, .93, .86), "loc_madras": (.1, .1, .92, .9),
        "loc_office": (.18, .16, .82, .6), "cma_1932_119": (.02, .03, .98, .97), "cma_1938_301_4_a": (.2, .12, .8, .88), "ss_13LWXSWZKN": (0, .02, 1, .5),
        "ss_DZIZGF80RG": (0, .6, 1, 1), "loc_pydownee": (.02, .03, .98, .96)}
@functools.lru_cache(None)
def pic(name, w=480, ar=4 / 3, blur=0):
    """photo cropped to a frame shape, optionally defocused"""
    if name.startswith("clip:"):
        _, d, n = name.split(":"); im = cv2.imread(f"clips/{d}/{int(n):03d}.jpg")
    elif name == "target": im = target_bgr()
    else: im = raw(name)
    if name in CROP:
        x0, y0, x1, y1 = CROP[name]; h, ww = im.shape[:2]; im = im[int(y0 * h):int(y1 * h), int(x0 * ww):int(x1 * ww)]
    h, ww = im.shape[:2]
    if ww / h > ar: k = int(h * ar); o = (ww - k) // 2; im = im[:, o:o + k]
    else: k = int(ww / ar); o = int((h - k) * .4); im = im[o:o + k]
    im = cv2.resize(im, (w, int(w / ar)), interpolation=cv2.INTER_AREA if im.shape[1] > w else cv2.INTER_CUBIC)
    if blur:
        m = int(blur * 3); im = cv2.cvtColor(im, cv2.COLOR_BGR2BGRA)
        im = cv2.copyMakeBorder(im, m, m, m, m, cv2.BORDER_CONSTANT, value=(0, 0, 0, 0)); f = im.astype(np.float32); f[..., :3] *= f[..., 3:] / 255
        f = cv2.GaussianBlur(f, (0, 0), blur); a = np.maximum(f[..., 3:], 1); f[..., :3] = f[..., :3] * 255 / a; im = np.clip(f, 0, 255).astype(np.uint8)
    return toimg(im)
def card(c, name, x, y, w, ar=4 / 3, a=1., rot=0., blur=0., src=480):
    """photo centred at x,y"""
    c.save(); c.translate(x, y)
    if rot: c.rotate(rot)
    h = w / ar
    if blur:
        im = pic(name, src, ar, blur); k = w / src; m = int(blur * 3) * k
        c.drawImageRect(im, R(-w / 2 - m, -h / 2 - m, w + 2 * m, h + 2 * m), LIN, P(0xFF000000, a))
    else: c.drawImageRect(pic(name, src, ar), R(-w / 2, -h / 2, w, h), LIN, P(0xFF000000, a))
    c.restore()

NAMES = """cma_1999_227_a loc_vt ss_3HY6QI9UFT ss_CPMOIDD6HK loc_bombay22 ss_OA7Y4F0QFK cma_1955_49 ss_0XJAC8WFT0 loc_station ss_8LC5H9IZIU
clip:case:10 ss_2G3VPGYPBQ cma_1999_226_a loc_pydownee ss_R8N7JNCDF6 ss_65IZ00R6EP ss_MOGHVUSJIE cma_1971_82 clip:keys:8 ss_9KKTMNC9TP loc_esplanade ss_IMUB39JBN1
cma_1925_500 ss_ND9JSEK2QN loc_loop clip:rolls:5 ss_RQ2OSZQHW9 cma_2011_212 loc_rickshaw ss_CSRIF40R4V ss_TNYTJ4YJBD ss_BDUTHMGVCP loc_madras ss_X8CPTKKQEX
clip:six:12 cma_1967_243_a ss_9XY7V4YM5J ss_QHDM4P7AWV loc_mosque ss_ELZU79WHYI ss_WXYINWDULE cma_1927_376 clip:press:6 ss_LE8PCMM4GS loc_calcutta ss_ZZBUGRU9DD
ss_XXNJAOGTCN loc_barber ss_XBIQEOQM0O cma_1999_225 ss_2EJYQBPJUU clip:pick:9 ss_QDNG1EOEU4 ss_RLKEERS2KW cma_1938_301_4_a ss_ENTBVSVWWR loc_office ss_KIQZK3COIU
ss_UNVCFEO2HD ss_LGBWHXHMEQ cma_1936_17 ss_MGEIK1MVQX""".split()

@functools.lru_cache(8)
def plate(kind, i):
    i = int(cl(i, 16, 129))
    return toimg(cv2.imread({"pl": f"pl/{i:03d}.jpg", "duo": f"duo/{min(max(i, 38), 72):03d}.jpg"}[kind]), False)
@functools.lru_cache(8)
def front(kind, i):
    i = int(cl(i, 16, 129))
    return toimg(cv2.imread(f"front/{i:03d}.png" if kind == "pl" else f"duo/f{min(max(i, 38), 72):03d}.png", -1), False)

# ---------- the "i" on the pad ----------
if V: IW, IHT, GND, DR, GAP = 224, 760, 1600, 142, 62
else: IW, IHT, GND, DR, GAP = 188, 545, 1012, 116, 48
ITOP = GND - IHT; DOTY = ITOP - GAP - DR
def drawplate(c, im, a=1.):
    s = 1.18 if V else 1.; w, h = 1920 * s, 1683 * s; y = (H + (30 if V else 0)) - h
    c.drawImageRect(im, R(CX - w / 2, y, w, h), LIN, P(0xFF000000, a))
def soft_i(c, col, key=None):
    r = R(CX - IW / 2, ITOP, IW, IHT + 300)
    if key: c.drawRect(R(CX - IW / 2 - 16, ITOP - 16, IW + 32, IHT + 300), P(key))
    c.drawRect(r, P(col))
def flame(c, x, y, r, t, power=1., ang=0., seed=3, length=9.):
    """exhaust under the bindu, additive"""
    rs = rnd(seed + int(t * 24)); n = 46
    c.save(); c.translate(x, y); c.rotate(ang)
    for i in range(n):
        k = i / n; yy = r * (.35 + k * length * power); sp = r * (.16 + .55 * k)
        xx = rs.normal(0, 1) * sp * .42; rr = r * (1.02 - .15 * k + .75 * k * k) * (.75 + .5 * rs.rand())
        col = 0xFFF1C0 if k < .16 else 0xFFB45A if k < .36 else 0xF0592E if k < .66 else 0x7A241C
        glow(c, xx, yy, rr * 1.25, col, (.62 * (1 - k) ** 1.15 + .02) * min(1, power * 1.4), True)
    c.restore()
def dot(c, x, y, r, light=0., a=1.):
    c.drawCircle(x, y, r, P(RED, a))
    if light:
        sh = skia.GradientShader.MakeLinear([(x, y - r), (x, y + r)], [0x00FFC27A, 0x00FFC27A, (int(150 * light) << 24) | 0xFFC27A], [0, .45, 1])
        c.drawCircle(x, y, r, skia.Paint(AntiAlias=True, Shader=sh))
def numeral(c, s, x, y, size, col, p):
    """slices slide into place"""
    if p >= 1: text(c, s, x, y, size, col, ls=0); return
    n = 14; rs = rnd(ord(s)); e = eo(p)
    for k in range(n):
        y0 = y - size * .80 + size * .86 * k / n
        c.save(); c.clipRect(R(-200, y0, W + 400, size * .86 / n + .8), False)
        text(c, s, x + (rs.rand() * 2 - 1.15) * size * .55 * (1 - e), y, size, col, ls=0, a=.25 + .75 * e); c.restore()
def launch(c, t, n=None, duo=False, src=None, cam=1., cam_y=None, np_=1., lift=0., numx=None):
    k = "duo" if duo else "pl"; i = src if src is not None else 20 + (t - 15.5) * 24
    c.save(); cyy = cam_y if cam_y is not None else H * .62
    c.translate(CX, cyy); c.scale(cam, cam); c.translate(-CX, -cyy)
    c.clear(CREAM if duo else 0xFF1B1C2C); drawplate(c, plate(k, i))
    if n:
        sz = ((470 if duo else 540) if V else 900); ny = (ITOP + 520 if V else 850)
        numeral(c, n, numx if numx is not None else CX - (290 if V else 392), ny, sz, INK if duo else CREAM, np_)
    if duo:
        c.drawCircle(CX, DOTY, DR + 16, P(CREAM)); soft_i(c, INK, CREAM); dot(c, CX, DOTY, DR)
    else:
        soft_i(c, CREAM); fire = cl((i - 24) / 40)
        r = R(CX - IW / 2, ITOP, IW, IHT + 300)
        sh = skia.GradientShader.MakeLinear([(0, ITOP), (0, GND)], [0x3A2A2440, 0x18FF9A55, (int(60 + 130 * fire) << 24) | 0xF0653A], [0, .5, 1]); c.drawRect(r, skia.Paint(Shader=sh))
        sh = skia.GradientShader.MakeLinear([(CX - IW / 2, 0), (CX + IW / 2, 0)], [0x480E0F12, 0x000E0F12, 0x000E0F12, 0x360E0F12], [0, .28, .7, 1]); c.drawRect(r, skia.Paint(Shader=sh))
        if lift > 0: flame(c, CX, DOTY - lift, DR, t, min(1, .35 + lift / 300))
        dot(c, CX, DOTY - lift, DR, .5 * fire + .5 * cl(lift / 40))
    drawplate(c, front(k, i)); c.restore()

@functools.lru_cache(None)
def target_bgr():
    a = np.zeros((H, W, 4), np.uint8); s = skia.Surface(a, colorType=skia.kRGBA_8888_ColorType)
    with s as c: launch(c, 0, src=52)
    return cv2.cvtColor(a, cv2.COLOR_RGBA2BGR)

# ---------- 1. the eye ----------
UL = np.float32([(300, 385), (345, 350), (385, 315), (420, 270), (470, 235), (530, 215), (590, 208), (650, 212), (700, 225), (750, 250), (790, 285), (815, 320), (838, 346)])
LL = np.float32([(300, 385), (345, 395), (400, 403), (450, 412), (520, 420), (600, 428), (670, 425), (730, 405), (780, 380), (810, 354), (838, 346)])
@functools.lru_cache(4)
def eye_img(o):
    im = raw("ss_ATX4KHFRHK").astype(np.float32); h, w = im.shape[:2]; xs = np.arange(w)
    sm = lambda v: cv2.GaussianBlur(v.astype(np.float32).reshape(1, -1), (0, 0), 9).ravel()
    yu = sm(np.interp(xs, UL[:, 0], UL[:, 1])); yl = sm(np.interp(xs, LL[:, 0], LL[:, 1])); d = np.maximum(0, (yl - yu)) * (1 - o)
    Y = np.repeat(np.arange(h, dtype=np.float32)[:, None], w, 1); nu = yu + d; band = 30.; yc = np.minimum(yu - 100, 180)
    A = Y - d; f = (Y - yc) / np.maximum(1, nu - band - yc); B = yc + f * (yu - band - yc)
    src = np.where(Y >= nu, Y, np.where(Y >= nu - band, A, np.where(Y >= yc, B, Y)))
    X = np.repeat(xs[None].astype(np.float32), h, 0); out = cv2.remap(im, X, src.astype(np.float32), cv2.INTER_CUBIC, borderMode=cv2.BORDER_REFLECT)
    if o < 1:
        zone = np.clip((nu - 26 - Y) / 40, 0, 1) * np.clip((Y - yc + 30) / 60, 0, 1) * np.clip(d / 40, 0, 1) * np.clip((X - 330) / 60, 0, 1) * np.clip((830 - X) / 60, 0, 1)
        skin = np.repeat(cv2.GaussianBlur(im[60:120], (0, 0), 25)[30:31], h, 0); ph = np.clip((Y - yc) / np.maximum(1, nu - yc), 0, 1)
        shade = .80 + .34 * np.exp(-((ph - .55) / .28) ** 2) * np.exp(-((X - 575) / 210) ** 2); tex = cv2.GaussianBlur(rnd(3).normal(0, 1, (h, w)).astype(np.float32), (0, 0), 1.6) * 14
        crease = 1 - .30 * np.exp(-((Y - yc - 14) / 9) ** 2); lidc = (skin * shade[..., None] + tex[..., None]) * crease[..., None]; zone = cv2.GaussianBlur(zone.astype(np.float32), (0, 0), 7)[..., None]; out = out * (1 - zone * .9) + lidc * zone * .9
    g = cv2.cvtColor(np.clip(out, 0, 255).astype(np.uint8), cv2.COLOR_BGR2GRAY).astype(np.float32) / 255
    # ink-to-cream print look, iris keeps a little amber
    X2, Y2 = X - 585, Y - 313; rr = np.sqrt(X2 ** 2 + Y2 ** 2); vig = np.clip(1.18 - (np.sqrt((X2 / 470) ** 2 + (Y2 / 300) ** 2)) ** 1.6 * .8, .1, 1)
    base = np.clip((g - .30) / .70, 0, 1) ** 1.75 * .80
    t = np.clip(base * vig, 0, 1)[..., None]; tone = np.float32([18, 15, 14]) * (1 - t) + np.float32([214, 226, 234]) * t
    iris = np.clip((110 - rr) / 6, 0, 1) * (Y >= nu); col = np.clip(out * .62 - 12, 0, 255); k = (iris * .8)[..., None]
    f = tone * (1 - k) + col * k
    lid = np.clip(1 - np.abs(Y - nu) / 9, 0, 1) * (d > 4) * (X > 310) * (X < 830); f *= (1 - .55 * lid)[..., None]
    return toimg(np.clip(f, 0, 255).astype(np.uint8))
def s_eye(c, t):
    o = eio(pr(t, .16, .50)); o = round(o * 40) / 40
    z = 1 + .10 * eo(pr(t, 0, .8)) + 1.9 * ei(pr(t, .72, 1.12)); s = (2.75 if V else 2.62) * z
    c.clear(INK); c.save(); c.translate(CX, TY if V else CY); c.scale(s, s); c.translate(-585, -313)
    im = eye_img(o)
    if V:                                      # extend skin up and down
        c.drawImageRect(im, R(0, 0, 960, 6), R(0, -400, 960, 401), LIN, P()); c.drawImageRect(im, R(0, 634, 960, 6), R(0, 640, 960, 400), LIN, P())
    c.drawImage(im, 0, 0, LIN)
    a = eo(pr(t, .42, .66))
    if a > 0:                                  # what the eye saw
        r = 46 * (.6 + .4 * a); c.save(); p = skia.Path(); p.addCircle(585, 313, r); c.clipPath(p, True)
        ar = W / H; w = 150 if not V else 95; c.drawImageRect(pic("target", 640, ar), R(585 - w / 2, 313 - w / ar / 2 + (4 if not V else 12), w, w / ar), LIN, P(0xFF000000, a)); c.restore()
        c.drawCircle(585, 313, r, P(INK, a, Style=skia.Paint.kStroke_Style, StrokeWidth=5))
    c.restore()
    c.drawPaint(P(INK, eo(pr(t, .92, 1.12))))
    a = eo(pr(t, .12, .26)) * (1 - pr(t, .9, 1.02))
    text(c, "Dhyaan se dekho.", CX, (1330 if V else 958), 62 if V else 52, CREAM, 600, -.01, a=a)
def s_streak(c, t):
    p = pr(t, 1.08, 1.36); c.clear(INK); w = math.sin(math.pi * cl(p * 1.05)); y0 = TY if V else CY
    for k in range(27):
        o = (k - 13) / 13; path = skia.Path(); amp = 74 * w
        for j in range(0, 41):
            x = j / 40 * W; y = y0 + o * amp * (1 + .35 * math.sin(j / 40 * 6.3 * 1.4 + p * 9 + o)) + 6 * math.sin(j * .5 + k)
            path.moveTo(x, y) if j == 0 else path.lineTo(x, y)
        sh = skia.GradientShader.MakeLinear([(0, 0), (W, 0)], [0x10F4EFE6, 0xFFF4EFE6, 0xFFE2412B, 0x10E2412B], [0, .42, .6, 1])
        q = skia.Paint(AntiAlias=True, Style=skia.Paint.kStroke_Style, StrokeWidth=2.6, Shader=sh); q.setBlendMode(skia.BlendMode.kPlus); q.setAlphaf(cl(.15 + w) * (1 - abs(o) * .6)); c.drawPath(path, q)
    glow(c, CX, y0, 420 * w + 60, 0xF4EFE6, .5 * w, True)
@functools.lru_cache(40)
def clipf(d, n): return toimg(cv2.imread(f"clips/{d}/{max(1, int(n)):03d}.jpg"), False)
FLASH = [("clip", "case", 8, 3), ("img", "cma_1999_227_a", 1.25, 2), ("clip", "keys", 4, 3), ("launch", None, 0, 4), ("clip", "rolls", 5, 2), ("img", "ss_8LC5H9IZIU", 1.1, 2)]
def s_flash(c, t):
    f = (t - 1.36) * 24; acc = 0; c.clear(INK)
    for kind, n, z, d in FLASH:
        if f < acc + d or n == FLASH[-1][1]:
            if kind == "clip": cover(c, clipf(n, z + f - acc), 0, 0, W, H, zoom=1.04)
            elif kind == "img": cover(c, pic(n, 1280, 4 / 3), 0, 0, W, H, zoom=z + (f - acc) * .02); c.drawPaint(P(INK, .28))
            else: launch(c, 0, src=50 + (f - acc), cam=1.02 + .01 * (f - acc))
            return
        acc += d

# ---------- 2. the question ----------
def ground(c): c.clear(CREAM)
def s_question(c, t):
    ground(c); out = ei(pr(t, 3.12, 3.32)); a = 1 - out; sz = 132 if V else 146; S2 = 172 if V else 286
    y1 = TY - (70 if V else 84); r = lambda i: pr(t, 2.02 + i * .035, 2.02 + i * .035 + .22)
    c.save(); c.translate(0, -60 * out)
    text(c, "Tumhe woh", CX, y1, sz, INK, 700, -.035, reveal=r, tint=RED, a=a)
    p = eo5(pr(t, 2.40, 2.66)); s = "bindu dikha?"; xs = adv(s, S2, 800, -.045); tw = xs[-1]; pad = 40
    x0 = CX - tw / 2 - pad; y2 = y1 + S2 * 1.02 + 26; top = y2 - S2 * .84; h = S2 * 1.13
    if p > 0:
        c.drawRect(R(x0, top, (tw + 2 * pad) * p, h), P(RED, a)); c.save(); c.clipRect(R(x0, top, (tw + 2 * pad) * p, h), True)
        text(c, s, CX, y2, S2, INK, 800, -.045, reveal=lambda i: pr(t, 2.42 + i * .022, 2.42 + i * .022 + .2), a=a); c.restore()
    c.restore()

# ---------- 3. the pile ----------
def slots():
    rs = rnd(11); out = []; n = 0
    cols, rows = (4, 9) if V else (8, 5)
    for r in range(rows):
        for q in range(cols):
            x = (q + .5) / cols * (W + 260) - 130 + rs.uniform(-80, 80) + (70 if r % 2 else -70); y = (r + .5) / rows * (H + 170) - 85 + rs.uniform(-62, 62)
            dx, dy = x - CX, y - TY
            if abs(dx) < (480 if V else 590) and abs(dy) < (285 if V else 240): continue
            z = rs.choice([0, 0, 1, 2]); out.append((x, y, z, NAMES[(n * 1 + 1) % len(NAMES)], rs.uniform(0, 1))); n += 1
    return out
SL = slots(); HERO = min(range(len(SL)), key=lambda i: math.hypot(SL[i][0] - CX * .72, SL[i][1] - (TY - (430 if V else 330))))
SL[HERO] = (SL[HERO][0], SL[HERO][1], 0, "cma_1999_227_a", 0)
def crop_marks(c, x, y, w, h, L, sw, a=1., col=INK):
    q = P(col, a, Style=skia.Paint.kStroke_Style, StrokeWidth=sw)
    for sx in (-1, 1):
        for sy in (-1, 1):
            px, py = x + sx * w / 2, y + sy * h / 2; c.drawLine(px, py, px - sx * L, py, q); c.drawLine(px, py, px, py - sy * L, q)
def odometer(c, val, x, y, size, a=1., dx=0):
    """val may be fractional; digits roll"""
    s = "2,304"; xs = adv(s, size, 800, -.03); x0 = x - xs[-1] / 2; f = font(size, 800); place = {0: 1000, 2: 100, 3: 10, 4: 1}
    c.save(); c.clipRect(R(-W, y - size * .82, 2 * W, size * .98), True)
    for i, ch in enumerate(s):
        wd = xs[i + 1] - xs[i]
        if ch == ",": c.drawString(ch, x0 + xs[i], y, f, P(INK, a * cl(val / 900))); continue
        if place[i] > 1 and val < place[i] * .9: continue
        v = val / place[i]; d = math.floor(v) % 10; fr = v - math.floor(v)
        fr = fr if place[i] == 1 else cl((fr - (1 - 1 / 10)) * 10)
        for k, off in ((d, -fr), ((d + 1) % 10, 1 - fr)):
            g = str(k); c.drawString(g, x0 + xs[i] + (wd + .03 * size - f.measureText(g)) / 2, y + off * size * .95, f, P(INK, a * (1 - min(1, abs(off)) * .75)))
    c.restore()
def wallscale(t): return math.exp(mix(math.log(10.), 0, eio(pr(t, 6.34, 7.16))))
def s_pile(c, t):
    ground(c); k = wallscale(t) / 10; c.save()
    if k < 1: c.translate(CX, TY); c.scale(k ** .8, k ** .8); c.translate(-CX, -TY)
    al = 1 - pr(k, .55, .28) if k < .55 else 1
    drift = (t - 4) * 9
    for i, (x, y, z, n, d) in enumerate(SL):
        if i == HERO: continue
        p = eo5(pr(t, 3.74 + d * .80, 3.74 + d * .80 + .55));
        if p <= 0: continue
        ww = (252, 182, 122)[z] * (1.08 if V else 1); m = 1 + (1 - p) * .7
        px = CX + (x - CX) * m + (x - CX) * drift * .0011 * (3 - z); py = TY + (y - TY) * m + (y - TY) * drift * .0011 * (3 - z)
        card(c, n, px, py, ww, blur=(0, 5, 11)[z], a=al * cl(p * 2) * (1, .9, .75)[z])
    hx, hy = SL[HERO][0], SL[HERO][1]; e = eio(pr(t, 3.72, 4.25)); w0 = 860 if V else 760; ap = eo5(pr(t, 3.28, 3.52))
    x, y, w = mix(CX, hx, e), mix(TY, hy, e), mix(w0 * (.86 + .14 * ap) * (1 + .03 * (t - 3.3)), 225, e)
    x += (hx - CX) * drift * .0033 * e; y += (hy - TY) * drift * .0033 * e
    card(c, "cma_1999_227_a", x, y, w, a=al * cl(ap * 2), src=1000 if w > 480 else 480)
    if e < 1 and ap > 0: crop_marks(c, x, y, w + 34, w * .75 + 34, 34, 4, (1 - e) * ap)
    c.restore()
    q = eo(pr(t, 4.35, 5.35))
    if t > 4.35 and k > .32:
        c.save(); s = max(.35, k ** .55); c.translate(CX, TY); c.scale(s, s); a = eo(pr(t, 4.35, 4.6)) * (1 - pr(t, 6.5, 6.75)); g = pr(t, 6.36, 6.7)
        n = 10 if g > 0 else 1; rs = rnd(5 + int(t * 24))
        for j in range(n):
            c.save()
            if n > 1: c.clipRect(R(-W, -260 + j * 48, 2 * W, 48.6), False); c.translate((rs.rand() - .5) * 300 * g, 0)
            odometer(c, 2304 * q if q < 1 else 2304, 0, 50, 300 if V else 310, a)
            text(c, "tasveerein", 0, 152, 80 if V else 74, INK, 700, -.03, reveal=(lambda i: pr(t, 5.1 + i * .02, 5.35 + i * .02)), a=a, tint=RED); c.restore()
        c.restore()
    if k < 1: wall(c, t, wallscale(t), pr(t, 6.36, 6.62)); c.drawPaint(P(CREAM, .72 * math.sin(math.pi * pr(t, 6.36, 7.16)) ** .7))
COLS, ROWS = (36, 64) if V else (64, 36)           # exactly 2,304 frames
@functools.lru_cache(None)
def order(): return rnd(2).randint(0, len(NAMES), COLS * ROWS)
def wall(c, t, z, a):
    if a <= 0: return
    cell = 30 * z; o = order(); px = P(0xFF000000, a); w, h = cell * .82, cell * .615; src = 480 if w > 130 else 96
    i0, i1 = max(0, int((-CX) / cell + COLS / 2)), min(COLS, int((W - CX) / cell + COLS / 2) + 1); j0, j1 = max(0, int(-CY / cell + ROWS / 2)), min(ROWS, int((H - CY) / cell + ROWS / 2) + 1)
    for j in range(j0, j1):
        for i in range(i0, i1):
            x = CX + (i + .5 - COLS / 2) * cell; y = CY + (j + .5 - ROWS / 2) * cell
            c.drawImageRect(pic(NAMES[o[j * COLS + i]], src), R(x - w / 2, y - h / 2, w, h), LIN, px)

# ---------- 4. the search ----------
STOPS = [(.17, .40), (.40, .24), (.56, .585)] if not V else [(.24, .30), (.68, .40), (.46, .555)]
STOPN = ["ss_3HY6QI9UFT", "loc_vt", "target"]
def scatter():
    rs = rnd(8); pts = [(x * W, y * H, n, 1., 0.) for (x, y), n in zip(STOPS, STOPN)]; tries = 0; k = 0
    while len(pts) < (62 if not V else 58) and tries < 6000:
        tries += 1; x, y = rs.uniform(0, W), rs.uniform(0, H)
        if all(abs(x - p[0]) > 128 or abs(y - p[1]) > 98 for p in pts):
            k += 1; n = NAMES[(k * 7) % len(NAMES)]; pts.append((x, y, n if n not in STOPN else "cma_1977_62_b", rs.choice([1., .8, .5, .3]), rs.uniform(-5, 5)))
    return pts
SC = scatter()
def field(c, t, fade=1.):
    a = eo(pr(t, 7.2, 7.9)) * fade
    wall(c, t, 1., mix(1, .13, eo(pr(t, 7.2, 7.75))) * fade)
    for x, y, n, o, r in SC: card(c, n, x, y, 104, a=a * o, rot=r)
def s_search(c, t):
    ground(c); fin = eio(pr(t, 9.42, 10.02)); field(c, t, 1 - eo(pr(t, 9.36, 9.7)))
    K = [(6.95, -260, H * .72), (7.62, STOPS[0][0] * W, STOPS[0][1] * H), (7.92, STOPS[0][0] * W + 10, STOPS[0][1] * H - 4), (8.36, STOPS[1][0] * W, STOPS[1][1] * H), (8.68, STOPS[1][0] * W + 10, STOPS[1][1] * H + 3), (9.12, STOPS[2][0] * W, STOPS[2][1] * H), (12, STOPS[2][0] * W, STOPS[2][1] * H)]
    for (t0, x0, y0), (t1, x1, y1) in zip(K, K[1:]):
        if t <= t1 or t1 == 12: p = eio(pr(t, t0, t1)); x, y = mix(x0, x1, p), mix(y0, y1, p); sp = p * (1 - p) * 4 * (1 if t1 - t0 > .35 else 0); break
    r0 = 176 if not V else 190; grow = fin; lx, ly = mix(x, CX, grow), mix(y, CY, grow); r = r0 * (1 + .12 * eo(pr(t, 9.1, 9.35))) * math.exp(2.3 * ei(pr(t, 9.5, 10.12))) * (1 + .5 * fin)
    mag = 5.2
    c.save(); p = skia.Path(); p.addCircle(lx, ly, r); c.clipPath(p, True); c.clear(CREAM)
    if t > 9.12:                                       # inside: the found frame, live
        ar = W / H; w = max(r * 2.12, r * 2.12 * ar) if not V else r * 2.3; hh = w / ar
        im = pic("target", W, ar); c.drawImageRect(im, R(lx - w / 2, ly - hh * (.5 if not V else .46), w, hh), LIN, P())
    else:
        c.translate(lx, ly); c.scale(mag, mag); c.translate(-x, -y)
        wall(c, t, 1., .16)
        for qx, qy, n, o, rot in SC:
            if abs(qx - x) < 100 and abs(qy - y) < 90: card(c, n, qx, qy, 104, a=1, src=640)
    c.restore()
    c.save(); p = skia.Path(); p.addCircle(lx, ly, r); c.clipPath(p, True); c.drawPaint(P(INK, eo(pr(t, 9.72, 10.08)))); c.restore()
    hw = 1 - pr(t, 9.45, 9.75); ang = math.radians(52 + 14 * sp * (1 if t < 8.5 else -1)); q = P(INK, 1, Style=skia.Paint.kStroke_Style, StrokeWidth=20 * (r / r0) ** .5); q.setStrokeCap(skia.Paint.kRound_Cap)
    if hw > 0: q2 = skia.Paint(q); q2.setStrokeWidth(30); L0, L1 = r + 14, r + 14 + 130 * hw; c.drawLine(lx + math.cos(ang) * L0, ly + math.sin(ang) * L0, lx + math.cos(ang) * L1, ly + math.sin(ang) * L1, q2)
    c.drawCircle(lx, ly, r, q)

# ---------- 5. just ask ----------
def night(c, k=1.): c.clear(INK); glow(c, W * .5, H * 1.02, max(W, H) * .62, RED2, .20 * k)
def s_ask(c, t):
    night(c, eo(pr(t, 10.1, 10.6))); out = ei(pr(t, 11.2, 11.38)); s = "Bas pooch lo."; sz = 168 if V else 184
    xs = adv(s, sz, 800, -.045); cols = [CREAM] * 4 + [RED] * 5 + [CREAM] * 3 + [RED]; r = lambda i: pr(t, 10.2 + i * .045, 10.2 + i * .045 + .26)
    c.save(); c.translate(CX, TY); q = 1 + .04 * pr(t, 10.2, 11.4) - .06 * out; c.scale(q, q)
    text(c, s, 0, sz * .3, sz, CREAM, 800, -.045, reveal=r, colors=cols, a=1 - out); c.restore()
    if t > 10.95:                                       # the full stop leaves the line and becomes the mark in the box
        pass
QUERY = "i pe bindu kyun hota hai?"
PW, PH = (936, 138) if V else (1240, 158)
def typed(t): return int(cl((t - 11.95) / 1.62) * len(QUERY) + 1e-6)
def pill(c, t, x, y):
    s = eo5(pr(t, 11.34, 11.72)); w = mix(PH, PW, s); a = cl(s * 2); rr = skia.RRect.MakeRectXY(R(x - w / 2, y - PH / 2, w, PH), PH / 2, PH / 2)
    glow(c, x - w * .36, y, PH * 1.9, RED, .22 * a); glow(c, x + w * .36, y, PH * 1.9, RED, .30 * a)
    c.drawRRect(rr, P(0xFF15161A, a)); c.drawRRect(rr, P(INK3, a, Style=skia.Paint.kStroke_Style, StrokeWidth=3))
    path = skia.Path(); path.addRRect(rr); m = skia.PathMeasure(path, False); L = m.getLength(); u = ((t - 11.4) * .62) % 1    # a light runs the rim
    for j in range(46):
        k = j / 46; q = m.getPosTan(((u - k * .30) % 1) * L); pt = q[0]
        c.drawCircle(pt.x(), pt.y(), 3.4 * (1 - k) + 1.2, P(0xFFFF8A6A if j < 5 else RED, a * (1 - k) ** 1.4))
    q = m.getPosTan(u * L)[0]; glow(c, q.x(), q.y(), 64, 0xFF7A55, .75 * a, True)
    if s < .7: return
    b = pr(s, .7, 1); lx = x - PW / 2 + PH * .5; fs = 56 if V else 74
    dot(c, lx, y, (19 if V else 24) * back(b), 0)
    n = typed(t); s_ = QUERY[:n]; tx = x - PW / 2 + PH * .88; xs = adv(QUERY, fs, 600, -.025)
    text(c, s_, tx, y + fs * .33, fs, CREAM, 600, -.025, "l")
    if t < 13.75 and (n < len(QUERY) and n > 0 or int(t * 4) % 2 == 0): c.drawRect(R(tx + xs[n] + 5, y - fs * .48, 4, fs * .98), P(RED))
    bx = x + PW / 2 - PH * .5; br = PH * .345 * b; k = eo(pr(t, 13.62, 13.84)); press = 1 - .12 * math.sin(math.pi * pr(t, 13.88, 14.06)); c.drawCircle(bx, y, br * press, P(RED))
    if k < 1:
        for j in range(5): hh = br * (.22 + .62 * abs(math.sin(t * 13 + j * 1.3)) * (1 if 0 < n < len(QUERY) else .25)); c.drawRoundRect(R(bx - br * .5 + j * br * .22, y - hh / 2, br * .11, hh), 3, 3, P(INK, 1 - k))
    if k > 0:
        q = P(INK, k, Style=skia.Paint.kStroke_Style, StrokeWidth=br * .15); q.setStrokeCap(skia.Paint.kRound_Cap); q.setStrokeJoin(skia.Paint.kRound_Join); g = br * .42 * k
        c.drawLine(bx - g, y, bx + g, y, q); pp = skia.Path(); pp.moveTo(bx + g * .25, y - g * .75); pp.lineTo(bx + g, y); pp.lineTo(bx + g * .25, y + g * .75); c.drawPath(pp, q)
def s_pill(c, t):
    night(c); z = 1 + .035 * pr(t, 11.4, 14.05); c.save(); c.translate(CX, TY); c.scale(z, z); pill(c, t, 0, 0); c.restore()
@functools.lru_cache(1)
def pillshot():
    s = skia.Surface(W, PH + 120)
    with s as c: c.clear(0); c.scale(1.035, 1.035); pill(c, 14.04, CX / 1.035, (PH / 2 + 60) / 1.035)
    return s.makeImageSnapshot()
def shred(c, t):
    p = pr(t, 14.05, 14.42);
    if p >= 1: return
    im = pillshot(); h = im.height(); rs = rnd(4); n = 44; bh = h / n
    for k in range(n):
        d = rs.rand(); q = cl((p - d * .25) / .75); off = ei(q) * W * (1.1 + d) ; st = 1 + 3.5 * q
        c.drawImageRect(im, R(0, k * bh, W, bh), R(off - (st - 1) * W * .15, TY - h / 2 + k * bh, W * st, bh + .6), LIN, P(0xFF000000, 1 - q))

# ---------- 6. the carousel ----------
RING = ["loc_rickshaw", "ss_R8N7JNCDF6", "ss_CPMOIDD6HK", "loc_vt", "ss_MOGHVUSJIE", "cma_1999_226_a", "target", "ss_3HY6QI9UFT", "ss_65IZ00R6EP", "ss_8LC5H9IZIU", "clip:case:12", "ss_OA7Y4F0QFK", "loc_bombay22", "cma_1955_49"]
def s_ring(c, t):
    night(c); shred(c, t); N = len(RING); ar = W / H; cw = 760 if not V else 520; ch = cw / ar; rad = cw * N / (2 * math.pi) * 1.10
    p = pr(t, 14.12, 15.12); rot = (1 - eo(p) ** .9) * 3.9; tilt = math.radians(24) * (1 - eo(p)); F = 1500; z = eio(pr(t, 15.02, 15.5)); a0 = eo(pr(t, 14.14, 14.4))
    F_ = F; items = []
    for i in range(N):
        th = (i - 6) / N * 2 * math.pi + rot; pts = []; zs = 0
        for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            ph = sx * cw * .5 / rad; X = rad * math.sin(th) + math.cos(th) * sx * cw / 2; Z = rad - (rad * math.cos(th) - math.sin(th) * sx * cw / 2); Y = sy * ch / 2 + 90 * (1 - eo(p))
            Y, Zr = Y * math.cos(tilt) - (Z - rad) * math.sin(tilt) * .55, Z * math.cos(tilt) + Y * math.sin(tilt); k = F_ / (F_ + Zr); pts.append((CX + X * k, (TY if V else CY) + Y * k)); zs += Zr
        items.append((zs / 4, i, pts))
    for zz, i, pts in sorted(items, reverse=True):
        if zz > rad * 1.9 or zz < -F * .8: continue
        dim = cl(1.15 - zz / (rad * 1.35), .06, 1); al = a0 * dim * (1 if i == 6 else 1 - z)
        if al <= .01: continue
        if i == 6 and p > .5:                                  # target faces us, then fills the frame
            w = mix(cw * F / (F + 0), W, z);
        im = pic(RING[i], 900, ar); iw, ih = im.width(), im.height()
        if i == 6 and z > 0:
            q0 = [(CX - W / 2, CY - H / 2), (CX + W / 2, CY - H / 2), (CX + W / 2, CY + H / 2), (CX - W / 2, CY + H / 2)]; pts = [(mix(a[0], b[0], z), mix(a[1], b[1], z)) for a, b in zip(pts, q0)]
        M = skia.Matrix(); M.setPolyToPoly([skia.Point(0, 0), skia.Point(iw, 0), skia.Point(iw, ih), skia.Point(0, ih)], [skia.Point(*q) for q in pts])
        sel = eo(pr(t, 14.98, 15.14)) if i == 6 else 0
        if sel and z < 1: glow(c, CX, TY if V else CY, cw * .95, RED, .38 * sel * (1 - z))
        c.save(); c.concat(M); c.drawImage(im, 0, 0, LIN, P(0xFF000000, al))
        c.drawRect(R(0, 0, iw, ih), P(RED if sel else CREAM, (al * .5 if not sel else 1 - z), Style=skia.Paint.kStroke_Style, StrokeWidth=3 + 11 * sel)); c.restore()

# ---------- 7. three, two, one ----------
def s_count(c, t):
    if t < 16.42: launch(c, t, "3", src=max(20, 52 - 0) if False else mix(52, 60, pr(t, 15.5, 16.42)), np_=pr(t, 15.55, 15.8), cam=1 + .04 * pr(t, 15.5, 16.42))
    elif t < 17.38:
        q = pr(t, 16.42, 17.38); launch(c, t, "2", duo=True, src=mix(44, 66, q), np_=pr(t, 16.44, 16.68), cam=(1.32 if not V else 1.2) + .06 * q, cam_y=DOTY + (260 if not V else 420), numx=CX - (345 if not V else 272))
    else:
        l = max(0., t - 18.86); lift = 60 * eo(pr(t, 18.72, 18.95)) * 0 + 2900 * l ** 2.1
        j = 9 * math.sin(t * 160) * (1 - pr(t, 18.86, 18.98)) if 18.86 < t < 18.98 else 0
        c.save(); c.translate(0, j); launch(c, t, "1" if t < 18.5 else None, src=mix(66, 116, pr(t, 17.38, 19.45)), np_=pr(t, 17.4, 17.64), cam=1.0 + .10 * eio(pr(t, 17.38, 19.4)), lift=lift, numx=CX - (318 if not V else 285)); c.restore()
        if 18.32 < t < 18.6:
            pass

# ---------- 8. flight, cut against the press ----------
@functools.lru_cache(None)
def sky():
    im = cv2.imread("pl/100.jpg")[60:700, 420:1500]; im = cv2.GaussianBlur(cv2.resize(im, (480, 480)), (0, 0), 26); return toimg(im)
@functools.lru_cache(None)
def puff(k):
    im = cv2.imread(f"pl/{(100, 112, 90)[k]:03d}.jpg")[1000:1560, (60, 1180, 40)[k]:(760, 1880, 740)[k]]; im = cv2.GaussianBlur(cv2.resize(im, (700, 560)), (0, 0), 3)
    y, x = np.mgrid[0:560, 0:700].astype(np.float32); d = np.sqrt(((x - 350) / 330) ** 2 + ((y - 280) / 260) ** 2); a = np.clip(1 - d, 0, 1) ** 1.3 * 1.5
    lum = im.mean(2) / 255; a = np.clip(a * (.35 + lum), 0, 1); return toimg(np.dstack([im, (a * 255).astype(np.uint8)]).astype(np.uint8))
def flight(c, t, t0, x, y, r, ang, sp, dark=0., dx=0., dy=0.):
    k = t - t0; cover(c, sky(), 0, 0, W, H, zoom=1.2); c.drawPaint(P(INK, .12 + dark)); rs = rnd(int(t0 * 100))
    for q in range(7):                                   # smoke falling away
        z = rs.uniform(.6, 1.5); yy = ((rs.rand() + k * sp * .55 * z) % 1.7 - .35) * H; xx = (rs.rand() * 1.3 - .15) * W; w = 900 * z * (W / 1920 if not V else 1)
        c.save(); c.translate(xx, yy); c.rotate(rs.uniform(0, 360)); c.drawImageRect(puff(q % 3), R(-w / 2, -w * .4, w, w * .8), LIN, P(0xFF000000, .5)); c.restore()
    for q in range(26):
        px = rs.rand() * W; py = ((rs.rand() + k * sp * rs.uniform(1.4, 2.6)) % 1.2 - .1) * H; L = 90 + 160 * rs.rand(); c.drawLine(px, py, px - math.sin(math.radians(ang)) * L, py - L, P(CREAM, .22, StrokeWidth=2.4))
    px, py = CX + x + dx * k, H * y + dy * k; glow(c, px, py, r * 5.5, 0xF0592E, .33); flame(c, px, py, r, t, 1.05, ang, length=11); dot(c, px, py, r, .8)
def film_cut(c, d, n, fx=.5): cover(c, clipf(d, n), 0, 0, W, H, zoom=1.06, fx=fx); c.drawPaint(P(INK, .10))
CUTS = [(19.42, 19.80, "A"), (19.80, 20.06, "hand"), (20.06, 20.36, "B"), (20.36, 20.60, "press"), (20.60, 20.86, "C"), (20.86, 21.04, "rolls"), (21.04, 21.26, "D")]
def s_flight(c, t):
    for a, b, n in CUTS:
        if t < b or n == "D":
            f = (t - a) * 24 + 3
            if n == "A": flight(c, t, a, 0, .56, 92, 0, 1.0, dy=-560)
            elif n == "B": flight(c, t, a, -60, .50, 128, 16, 1.5, dx=240, dy=-330)
            elif n == "C": flight(c, t, a, 40, .52, 72, 28, 1.9, .12, dx=420, dy=-620)
            elif n == "D": flight(c, t, a, -30, .50, 210, 38, 2.4, .2, dx=260, dy=-180)
            else: film_cut(c, n, f + 4)
            return

# ---------- 9. every circle is the same dot ----------
MR = 268
MC = [("ss_DZIZGF80RG", 272, 1168, 72, .24), ("ss_RGK6MWAYJK", 326, 226, 112, .24), ("cma_1977_62_b", 454, 425, 290, .24), ("ss_LU11OEKZEZ", 586, 361, 197, .20), ("ss_R8N7JNCDF6", 441, 330, 96, .20), ("ss_K2K4F0SJ4F", 500, 318, 146, .18), ("ss_13LWXSWZKN", 372, 352, 194, .18), ("ms_print", 1589, 787, 114.5, 1.0)]
@functools.lru_cache(None)
def matched(i):
    n, x, y, r, _ = MC[i]; s = MR / r * 1.0; M = np.float32([[s, 0, CX * 1.1 - x * s], [0, s, (TY if V else CY) + H * .05 - y * s]])
    im = cv2.warpAffine(raw(n), M, (int(W * 1.1), int(H * 1.1)), flags=cv2.INTER_CUBIC if s > 1 else cv2.INTER_AREA, borderMode=cv2.BORDER_REFLECT_101)
    if n in ("cma_1977_62_b", "ss_13LWXSWZKN", "ss_K2K4F0SJ4F"):         # plain backgrounds: extend the backdrop, don't mirror the object
        src = raw(n); sz = (int(W * 1.1), int(H * 1.1)); sm = cv2.GaussianBlur(cv2.copyMakeBorder(src[8:-8, 8:-8], 8, 8, 8, 8, cv2.BORDER_REPLICATE), (0, 0), 30)
        bg = cv2.warpAffine(sm, M, sz, borderMode=cv2.BORDER_REPLICATE); hh, ww = src.shape[:2]; mk = np.zeros((hh, ww), np.float32); mk[14:-14, 14:-14] = 1; mk = cv2.GaussianBlur(mk, (0, 0), 6)
        mk = cv2.warpAffine(mk, M, sz)[..., None]; im = (im * mk + bg * (1 - mk)).astype(np.uint8)
    return toimg(im, False)
MC0 = 21.26
def s_match(c, t):
    a = MC0
    for i, m in enumerate(MC):
        if t < a + m[4] or i == len(MC) - 1: break
        a += m[4]
    k = (t - a); z = 1 + .22 * k if i < len(MC) - 1 else 1 + .05 * eo(pr(k, 0, .5)); y0 = TY if V else CY
    c.clear(CREAM if i == len(MC) - 1 else INK); c.save(); c.translate(CX, y0); c.scale(z, z); c.translate(-CX * 1.1, -(y0 + H * .05)); c.drawImage(matched(i), 0, 0, LIN); c.restore()
    return i, a, z
END0 = MC0 + sum(m[4] for m in MC[:-1])               # manuscript appears
E1 = END0 + .62                                       # page clears to cream
WS = 236 if V else 272
def s_end(c, t):
    y0 = TY if V else CY; ground(c)
    p = eo(pr(t, E1, E1 + .30))
    if p < 1: s_match(c, t); c.drawPaint(P(CREAM, p))
    word = "bindu"; xs = adv(word, WS, 800, -.04); f = font(WS, 800); dw = f.measureText("."); tw = xs[-1] + dw; x0 = CX - tw / 2; by = y0 + WS * .16
    gb = f.getBounds(f.textToGlyphs("."))[0]; fx = x0 + xs[-1] + .02 * WS + gb.centerX(); fr = max(gb.width(), gb.height()) / 2 * 1.02; fy = by - fr
    r = eo(pr(t, E1 + .35, E1 + 1.1))                     # faint rays, crop marks
    RR = 480 if V else 500
    if r > 0:
        for k in range(44):
            an = k / 44 * 2 * math.pi + (t - E1) * .035; c.drawLine(CX + math.cos(an) * RR, y0 + math.sin(an) * RR, CX + math.cos(an) * mix(RR, 1700, r), y0 + math.sin(an) * mix(RR, 1700, r), P(CREAM2, .8, StrokeWidth=2.5))
        crop_marks(c, CX, CY, W - 112, H - 112, 44, 4, r)
        c.drawCircle(CX, y0, 0, P(CREAM))
    g = eio(pr(t, E1 + .16, E1 + .72)); b = pr(t, E1 + .72, E1 + .92); R0 = MR * 1.05
    x, y = mix(CX, fx, g), mix(y0, fy, g) - math.sin(math.pi * g) * 150 - math.sin(math.pi * b) * 13; rr = math.exp(mix(math.log(R0), math.log(fr), g))
    text(c, word, x0, by, WS, INK, 800, -.04, "l", reveal=lambda i: pr(t, E1 + .42 + i * .055, E1 + .42 + i * .055 + .28))
    if t >= E1: c.drawCircle(x, y, rr, P(RED, cl(p * 3)))
    s = "ONE DOT. INFINITE STORIES."; ts = 34 if V else 36
    text(c, s, CX, by + WS * .62, ts, G6, 600, .30, reveal=lambda i: pr(t, E1 + 1.25 + i * .022, E1 + 1.25 + i * .022 + .25), tint=RED)

# ---------- captions for lines that are only spoken ----------
CAPS = [(8.30, 9.42, "Dhoondhna hai?", True), (19.42, 21.26, "Har bindu mein, ek kahaani.", False)]
def captions(c, t):
    for a, b, s, box in CAPS:
        if a <= t < b:
            sz = 64 if V else 54; y = (1446 if box else 1330) if V else 968; al = eo(pr(t, a, a + .16)) * (1 - pr(t, b - .10, b)); xs = adv(s, sz, 600, -.015); w = xs[-1]
            if box: c.drawRect(R(CX - w / 2 - 30, y - sz * .98, w + 60, sz * 1.44), P(INK, al))
            else: c.drawPath(skia.Path().addRect(R(CX - w / 2 - 60, y - sz * 1.3, w + 120, sz * 2)), skia.Paint(Color=INK, Alphaf=.62 * al, MaskFilter=skia.MaskFilter.MakeBlur(skia.kNormal_BlurStyle, 34)))
            text(c, s, CX, y, sz, CREAM, 600, -.015, a=al)

# ---------- timeline ----------
TL = [(1.08, s_eye, 3), (1.36, s_streak, 3), (2.0, s_flash, 1), (3.28, s_question, 3), (7.16, s_pile, 4), (10.12, s_search, 4), (11.36, s_ask, 3), (14.05, s_pill, 2), (15.5, s_ring, 6), (19.42, s_count, 2), (MC0, s_flight, 3), (E1, s_match, 1), (99, s_end, 4)]
def scene(t):
    for e, f, n in TL:
        if t < e: return f, n
FASTPILE = lambda t: 8 if 6.3 < t < 7.45 else 2 if 4.9 < t < 6.3 else 4
@functools.lru_cache(None)
def noise(): return rnd(1).normal(0, 1, (H + 256, W + 256, 1)).astype(np.float32)
@functools.lru_cache(None)
def vig():
    y, x = np.mgrid[0:H, 0:W].astype(np.float32); d = np.sqrt(((x - CX) / (W * .62)) ** 2 + ((y - CY) / (H * .62)) ** 2); return np.clip(1.12 - .42 * d ** 2.2, .35, 1)[..., None]
BUF = np.zeros((H, W, 4), np.uint8)
def frame(i, sub=None):
    t = i / FPS; f, n = scene(t); n = FASTPILE(t) if f is s_pile else n
    if f is s_search and t < 7.45: n = 7
    if f is s_ring and t < 14.75: n = 14
    if f is s_search and t > 9.6: n = 9
    if f is s_end and t < E1 + .8: n = 8
    n = sub or n; acc = np.zeros((H, W, 3), np.float32)
    for k in range(n):
        tt = t + (k / n) * .62 / FPS
        if scene(tt)[0] is not f: tt = t
        s = skia.Surface(BUF, colorType=skia.kRGBA_8888_ColorType)
        with s as c: c.save(); f(c, tt); c.restore(); captions(c, tt)
        acc += BUF[..., :3]
    acc /= n; arch = f in (s_eye, s_streak, s_flash, s_count, s_flight) or (f is s_match)
    if f in (s_eye, s_streak, s_flash, s_count, s_flight): acc *= vig() if not (f is s_count and 16.42 <= t < 17.38) else 1
    r = rnd(i); a, b = r.randint(0, 255, 2); acc += noise()[a:a + H, b:b + W] * (7.5 if arch else 3.4)
    return np.clip(acc, 0, 255).astype(np.uint8)
def main():
    a, b, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    ff = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-pix_fmt", "yuv420p", "-threads", "1", out], stdin=subprocess.PIPE)
    for i in range(a, b): ff.stdin.write(frame(i).tobytes())
    ff.stdin.close(); ff.wait()
if __name__ == "__main__":
    cv2.setNumThreads(1)
    if sys.argv[1] == "stills":
        for s in sys.argv[3:]:
            t = float(s); cv2.imwrite(f"{sys.argv[2]}/{t:06.3f}.jpg", cv2.cvtColor(frame(int(round(t * FPS)), 1 if os.environ.get("Q") else None), cv2.COLOR_RGB2BGR), [1, 90])
    else: main()
