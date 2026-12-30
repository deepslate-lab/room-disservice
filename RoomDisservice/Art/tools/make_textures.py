"""Paints every wall, floor and outside texture of the hotel. Nothing is downloaded. Run: python make_textures.py"""
import os, math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "textures")
R = np.random.default_rng(13)


def noise(w, h, cells, octaves=4, stretch=(1, 1)):
    """Soft noise from 0 to 1 that repeats without a seam."""
    total, weight = np.zeros((h, w)), 0.0
    for o in range(octaves):
        cx, cy = max(1, int(cells * 2 ** o * stretch[0])), max(1, int(cells * h / w * 2 ** o * stretch[1]))
        g = R.random((cy, cx))
        y, x = np.arange(h) * cy / h, np.arange(w) * cx / w
        yi, xi = y.astype(int), x.astype(int)
        fy, fx = (y - yi)[:, None], (x - xi)[None, :]
        fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
        a, b = g[yi % cy][:, xi % cx], g[yi % cy][:, (xi + 1) % cx]
        c, d = g[(yi + 1) % cy][:, xi % cx], g[(yi + 1) % cy][:, (xi + 1) % cx]
        total += ((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy) / 2 ** o
        weight += 1 / 2 ** o
    total /= weight
    return np.clip((total - 0.5) * 1.8 + 0.5, 0, 1)


def flat(w, h, colour):
    return np.ones((h, w, 3)) * np.array(colour, float)


def shade(img, amount):
    return img * amount[..., None]


def blend(img, colour, mask):
    m = np.clip(mask, 0, 1)[..., None]
    return img * (1 - m) + np.array(colour, float) * m


def save(name, img, alpha=None):
    img = np.clip(img, 0, 255).astype(np.uint8)
    im = Image.fromarray(img)
    if alpha is not None:
        im.putalpha(Image.fromarray((np.clip(alpha, 0, 1) * 255).astype(np.uint8)))
    im.save(os.path.join(OUT, "T_%s.png" % name))


def mask_of(w, h, paint, soft=0.7):
    im = Image.new("L", (w * 2, h * 2), 0)
    paint(ImageDraw.Draw(im), 2)
    return np.asarray(im.resize((w, h), Image.LANCZOS).filter(ImageFilter.GaussianBlur(soft)), float) / 255


def leaf(d, s, x, y, angle, long, wide, fill=255):
    pts = []
    for i in range(25):
        t = i / 24
        pts.append((t * long, wide * math.sin(math.pi * t ** 0.75)))
    pts += [(px, -py) for px, py in reversed(pts)]
    c, k = math.cos(angle), math.sin(angle)
    d.polygon([((x + px * c - py * k) * s, (y + px * k + py * c) * s) for px, py in pts], fill=fill)


def damask(w, h, cw, ch):
    """A flowery old-fashioned pattern, every other column half a step lower."""
    def paint(d, s):
        for col in range(-1, w // cw + 1):
            for row in range(-1, h // ch + 2):
                x, y = (col + 0.5) * cw, (row + 0.5 * (col % 2)) * ch
                u = ch / 200.0
                for side in (-1, 1):
                    for a, l, b in ((-68, 74, 17), (40, 52, 12)):
                        r = math.radians(-90 + side * (a + 90))
                        leaf(d, s, x + side * 4 * u, y, r, l * u, b * u)
                    for r0, fill in ((21, 255), (14, 0)):   # a curl on each side
                        q, z = x + side * 38 * u, y - 2 * u
                        d.ellipse([(q - r0 * u) * s, (z - r0 * u) * s, (q + r0 * u) * s, (z + r0 * u) * s], fill=fill)
                    d.ellipse([(x + side * 38 * u - 5 * u) * s, (y - 7 * u) * s, (x + side * 38 * u + 5 * u) * s, (y + 3 * u) * s], fill=255)
                d.ellipse([(x - 9 * u) * s, (y - 9 * u) * s, (x + 9 * u) * s, (y + 9 * u) * s], fill=0)
                d.ellipse([(x - 5 * u) * s, (y - 5 * u) * s, (x + 5 * u) * s, (y + 5 * u) * s], fill=255)
                leaf(d, s, x, y - 14 * u, math.radians(-90), 70 * u, 15 * u)
                leaf(d, s, x, y + 14 * u, math.radians(90), 66 * u, 8 * u)
    return mask_of(w, h, paint)


def wood(w, h, colour, across=True, cells=5):
    """Grain that runs along x if across, else along y."""
    n = noise(w, h, cells, 5, (0.5, 14) if across else (14, 0.5))
    fine = noise(w, h, cells * 3, 3, (0.4, 22) if across else (22, 0.4))
    return shade(flat(w, h, colour), 0.72 + 0.38 * n + 0.18 * fine)


def bevel(img, x0, y0, x1, y1, t, up=True, k=0.30):
    """Light on the top and left edge, shadow on the others."""
    a, b = (1 + k, 1 - k) if up else (1 - k, 1 + k)
    img[y0:y0 + t, x0:x1] *= a
    img[y1 - t:y1, x0:x1] *= b
    img[y0:y1, x0:x0 + t] *= 1 + (a - 1) * 0.7
    img[y0:y1, x1 - t:x1] *= 1 + (b - 1) * 0.7


def panelling(img, y0, colour, panels):
    """Wooden panels from y0 to the floor."""
    h, w = img.shape[:2]
    img[y0:] = wood(w, h - y0, colour, False, 6)
    img[y0:y0 + 22] = wood(w, 22, [c * 1.25 for c in colour])
    img[y0:y0 + 4] *= 1.35
    img[y0 + 18:y0 + 30] *= 0.55
    foot = h - 40
    img[foot:] = wood(w, 40, [c * 0.8 for c in colour])
    img[foot:foot + 4] *= 1.5
    img[foot - 5:foot] *= 0.55
    step = w // panels
    for i in range(panels):
        x0, x1, a, b = i * step + 22, (i + 1) * step - 22, y0 + 50, foot - 26
        img[a:b, x0:x1] *= 0.86
        bevel(img, x0, a, x1, b, 6, False)
        bevel(img, x0 + 22, a + 22, x1 - 22, b - 22, 5, True)
        img[y0 + 30:foot - 5, i * step:i * step + 2] *= 0.5


def wall(name, paper, pattern, trim, tint=False):
    """680 x 340 cm: paper above, panels below, a wooden rail near the ceiling. The alpha says what may be painted."""
    w, h, rail = 2048, 1024, 724
    img = flat(w, h, paper)
    m = damask(w, h, 128, 172)
    img = blend(img, pattern, m * 0.75)
    stripes = (np.arange(w) // 64 % 2)[None, :] * np.ones((h, 1))
    img = shade(img, 0.97 + 0.05 * stripes)
    img = shade(img, 0.84 + 0.26 * noise(w, h, 5, 5))
    # Damp has been running down for sixty years
    drips = noise(w, h, 24, 3, (1, 0.05)) * np.linspace(1, 0.15, h)[:, None]
    img = shade(img, 1 - 0.30 * np.clip(drips - 0.42, 0, 1) * 2)
    a = np.zeros((h, w))
    a[60:rail] = 1
    for _ in range(3):   # torn corners of paper, with old plaster behind
        cx, cy = int(R.integers(80, w - 80)), int(R.integers(150, 560))
        yy, xx = np.mgrid[0:h, 0:w]
        d = np.hypot((xx - cx) / 1.0, (yy - cy) / 1.7) + 46 * (noise(w, h, 40, 2) - 0.5)
        tear, edge = d < 26, (d >= 26) & (d < 31)
        img[tear] = (np.array([176, 160, 132]) * (0.8 + 0.3 * noise(w, h, 60, 2)[tear][:, None]))
        img[edge] *= 1.35
    panelling(img, rail, trim, 8)
    img[:46] = wood(w, 46, trim)
    img[:10] *= 1.2; img[30:34] *= 1.4; img[42:58] *= 0.6
    save(name, img, a if tint else None)


def carpet(name, base, ring, dot, thread):
    n = 1024
    yy, xx = np.mgrid[0:n, 0:n].astype(float)
    img = flat(n, n, base)
    c = n / 4
    for ox, oy in ((0, 0), (c / 2, c / 2)):
        u, v = (xx - ox + c / 2) % c - c / 2, (yy - oy + c / 2) % c - c / 2
        r, t = np.hypot(u, v), np.arctan2(v, u)
        edge = 86 + 15 * np.cos(4 * t)
        img = blend(img, ring, (np.abs(r - edge) < 8) * 0.95)
        img = blend(img, dot, (np.abs(r - edge + 20) < 2.5) * 0.9)
        flower = 30 + 14 * np.cos(8 * t)
        img = blend(img, thread, (r < flower) * 0.9)
        img = blend(img, dot, (r < 11) * 1.0)
    img = shade(img, 0.80 + 0.28 * noise(n, n, 5, 5))
    img = shade(img, 0.90 + 0.2 * R.random((n, n)))
    img[::4] *= 0.90
    save(name, img)


def boards(name, colour, n=1024, rows=12):
    img = np.zeros((n, n, 3))
    edges = [round(i * n / rows) for i in range(rows + 1)]
    for i in range(rows):
        y0, y1 = edges[i], edges[i + 1]
        cut = sorted(int(v) for v in (R.integers(40, n // 2 - 40), R.integers(n // 2 + 40, n - 40)))
        strip = wood(n, y1 - y0, colour, True, 4)
        tone = R.uniform(0.74, 1.12, 2)
        strip[:, cut[0]:cut[1]] *= tone[0]
        strip[:, :cut[0]] *= tone[1]; strip[:, cut[1]:] *= tone[1]
        for x in cut:
            strip[:, x:x + 3] *= 0.3
            for q in (14, y1 - y0 - 18):
                for dx in (-14, 14):
                    strip[q:q + 5, x + dx:x + dx + 5] *= 0.3
        strip[:3] *= 0.3; strip[3:6] *= 1.25
        img[y0:y1] = strip
    save(name, shade(img, 0.88 + 0.2 * noise(n, n, 4, 4)))


def cracks(n, many, seed_len=260, width=1.2):
    def paint(d, s):
        for _ in range(many):
            x, y, a = R.uniform(0, n), R.uniform(0, n), R.uniform(0, 6.28)
            for _ in range(int(R.uniform(0.3, 1) * seed_len / 8)):
                a += R.normal(0, 0.45)
                q, w = x + 8 * math.cos(a), y + 8 * math.sin(a)
                for ox in (-n, 0, n):
                    for oy in (-n, 0, n):
                        d.line([((x + ox) * s, (y + oy) * s), ((q + ox) * s, (w + oy) * s)], fill=255, width=int(width * s))
                x, y = q % n, w % n
    return mask_of(n, n, paint, 0.4)


def tiles():
    n, k = 1024, 4
    img, s = np.zeros((n, n, 3)), n // k
    for i in range(k):
        for j in range(k):
            c = np.array([206, 200, 184]) if (i + j) % 2 else np.array([48, 62, 66])
            img[i * s:(i + 1) * s, j * s:(j + 1) * s] = c * R.uniform(0.9, 1.06)
            bevel(img, j * s + 4, i * s + 4, (j + 1) * s - 4, (i + 1) * s - 4, 5, True, 0.16)
    marble = np.abs(noise(n, n, 5, 5) - 0.5) < 0.012
    img = blend(img, [140, 140, 138], marble * 0.45)
    img = blend(img, [40, 36, 30], cracks(n, 5, 200) * 0.8)
    for i in range(k):
        for q in range(-3, 4):
            img[(i * s + q) % n] = [70, 64, 54]; img[:, (i * s + q) % n] = [70, 64, 54]
    save("Tiles", shade(img, 0.80 + 0.26 * noise(n, n, 4, 5)))


def plaster():
    n = 1024
    img = shade(flat(n, n, (186, 176, 154)), 0.90 + 0.16 * noise(n, n, 6, 6))
    img = blend(img, [92, 80, 62], cracks(n, 7, 420) * 0.6)
    yy, xx = np.mgrid[0:n, 0:n]
    for cx, cy, r in ((300, 330, 120), (760, 700, 90)):
        d = np.hypot(xx - cx, yy - cy) + 70 * (noise(n, n, 9, 3) - 0.5)
        img = blend(img, [142, 112, 66], (d < r) * 0.28)
        img = blend(img, [112, 82, 44], (np.abs(d - r) < 5) * 0.45)
    save("Plaster", img)


def blocks(name, rows, across, colour, mortar, gap, wob, w=1024, h=1024, offset=0.5, spread=0.18, moss=0.0):
    img, rh = flat(w, h, mortar), h / rows
    img = shade(img, 0.8 + 0.4 * noise(w, h, 40, 2))
    grain = 0.78 + 0.42 * noise(w, h, 14, 5)
    for r in range(rows):
        shift = (r % 2) * offset + (R.uniform(-0.1, 0.1) if wob else 0)
        cuts = [i + (R.uniform(-wob, wob) if wob else 0) for i in range(across)]
        for i in range(across):
            x0, x1 = (cuts[i] + shift) / across * w, ((cuts[(i + 1) % across] + (across if i == across - 1 else 0)) + shift) / across * w
            x0, x1, y0, y1 = int(x0 + gap), int(x1 - gap), int(r * rh + gap), int((r + 1) * rh - gap)
            tone = np.array(colour) * R.uniform(1 - spread, 1 + spread) * R.uniform(0.96, 1.04, 3)
            xs = np.arange(x0, x1) % w
            piece = tone * grain[y0:y1][:, xs][..., None]
            t = 4
            piece[:t] *= 1.25; piece[-t:] *= 0.68; piece[:, :t] *= 1.12; piece[:, -t:] *= 0.78
            img[np.ix_(range(y0, y1), xs)] = piece
    if moss:
        low = np.clip(np.linspace(-1.2, 1, h), 0, 1)[:, None]
        img = blend(img, [62, 82, 44], (noise(w, h, 9, 5) * low > 0.40) * moss)
        drips = noise(w, h, 26, 3, (1, 0.05))
        img = shade(img, 1 - 0.30 * np.clip(drips - 0.55, 0, 1) * 2)
    save(name, img)


def ochre():
    """Kitchen and dining room: cream tiles below, greasy paint above."""
    w, h, rail = 2048, 1024, 640
    img = flat(w, h, (176, 126, 66))
    diamond = (np.abs((np.arange(w) % 128) - 64)[None, :] + np.abs((np.arange(h) % 128) - 64)[:, None])
    img = blend(img, (196, 150, 84), (np.abs(diamond - 64) < 4) * 0.8)
    img = blend(img, (142, 74, 40), (diamond < 11) * 0.8)
    img = shade(img, 0.84 + 0.26 * noise(w, h, 5, 5))
    s = 64
    for i, y in enumerate(range(rail, h - 40, s)):
        for x in range(0, w, s):
            c = np.array([150, 62, 44]) if i == 0 else np.array([212, 202, 174])
            img[y:min(y + s, h), x:x + s] = c * R.uniform(0.90, 1.05)
            bevel(img, x + 2, y + 2, x + s - 2, min(y + s - 2, h), 4, True, 0.18)
        img[y:y + 2] = [112, 98, 74]
    for x in range(0, w, s): img[rail:h - 40, x:x + 2] = [112, 98, 74]
    img[rail:] = shade(img[rail:], 0.82 + 0.24 * noise(w, h - rail, 7, 4))
    img[rail - 12:rail] = wood(w, 12, (96, 52, 26)); img[h - 40:] = wood(w, 40, (74, 40, 20)); img[h - 40:h - 36] *= 1.5
    img[:46] = wood(w, 46, (96, 52, 26)); img[30:34] *= 1.4; img[42:58] *= 0.65
    save("WallOchre", img)


def ground():
    n = 1024
    img = shade(flat(n, n, (52, 74, 44)), 0.55 + 0.75 * noise(n, n, 7, 6))
    def blades(d, s):
        for _ in range(9000):
            x, y, a = R.uniform(0, n), R.uniform(0, n), R.uniform(-2.2, -0.9)
            d.line([(x * s, y * s), ((x + 13 * math.cos(a)) * s, (y + 13 * math.sin(a)) * s)], fill=int(R.uniform(70, 255)), width=3)
    img = blend(img, (96, 124, 66), mask_of(n, n, blades, 0.3) * 0.55)
    img = blend(img, (72, 58, 40), np.clip(noise(n, n, 5, 4) - 0.66, 0, 1) * 3)
    save("Grass", img)
    img = shade(flat(n, n, (58, 60, 66)), 0.78 + 0.34 * noise(n, n, 6, 6)) * (0.90 + 0.2 * R.random((n, n, 1)))
    save("Road", blend(img, (24, 24, 27), cracks(n, 9, 420, 2) * 0.9))
    # Cobbles: every pixel belongs to its nearest stone
    k = 14
    gx, gy = np.meshgrid(np.arange(-1, k + 1), np.arange(-1, k + 1))
    jx, jy, tone = R.uniform(0.2, 0.8, (k, k)), R.uniform(0.2, 0.8, (k, k)), R.uniform(0.72, 1.15, (k, k))
    m = 512
    yy, xx = np.mgrid[0:m, 0:m] * k / m
    best, second, col = np.full((m, m), 9.0), np.full((m, m), 9.0), np.ones((m, m))
    for ix, iy in zip(gx.ravel(), gy.ravel()):
        d = np.hypot(xx - ix - jx[iy % k, ix % k], yy - iy - jy[iy % k, ix % k])
        near = d < best
        second = np.where(near, best, np.minimum(second, d))
        col = np.where(near, tone[iy % k, ix % k], col); best = np.where(near, d, best)
    gap = np.clip((second - best) * 4, 0, 1)
    img = shade(flat(m, m, (112, 108, 104)), col * (0.30 + 0.75 * gap) * (0.85 + 0.25 * noise(m, m, 20, 3)))
    save("Cobbles", np.asarray(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((n, n), Image.BICUBIC), float))
    def hedge(d, s):
        for _ in range(5200):
            leaf(d, s, R.uniform(0, n), R.uniform(0, n), R.uniform(0, 6.28), 26, 7, int(R.uniform(60, 255)))
    img = shade(flat(n, n, (26, 44, 26)), 0.7 + 0.5 * noise(n, n, 6, 4))
    save("Hedge", blend(img, (74, 104, 52), mask_of(n, n, hedge, 0.3)))


def slates():
    n, rows, across = 1024, 12, 8
    img, rh, cw = np.zeros((n, n, 3)), n / rows, n / across
    for r in range(rows):
        for i in range(across):
            x0, y0, y1 = int((i + 0.5 * (r % 2)) * cw), int(r * rh), int((r + 1) * rh)
            xs = np.arange(x0, x0 + int(cw)) % n
            p = np.ones((y1 - y0, len(xs), 3)) * np.array([66, 62, 82]) * R.uniform(0.72, 1.2)
            p[:9] *= 0.45; p[-5:] *= 1.35; p[:, :3] *= 0.4
            img[np.ix_(range(y0, y1), xs)] = p
    save("Slates", shade(img, 0.75 + 0.4 * noise(n, n, 10, 5)))


def windows():
    for name, seed in (("Window0", 0), ("Window1", 1), ("Window2", 2)):
        w, h = 256, 512
        yy, xx = np.mgrid[0:h, 0:w]
        glow = np.exp(-(((xx - 128) / 150.0) ** 2 + ((yy - 210) / 260.0) ** 2))
        img = shade(flat(w, h, (255, 196, 104)), 0.45 + 0.65 * glow)
        fold = 0.55 + 0.25 * np.sin(xx / 5.0)
        drape = 74 - 34 * np.sin(np.clip(yy / h, 0, 1) * math.pi)
        curtain = (xx < drape) | (xx > w - drape) | (yy < 46 + 12 * np.abs(np.sin(xx / 24.0)))
        img = np.where(curtain[..., None], np.array([150, 34, 34]) * fold[..., None] * (0.5 + 0.7 * glow[..., None]), img)
        if seed:
            def ghost(d, s):
                x, y = (128, 300) if seed == 1 else (140, 250)
                d.ellipse([(x - 34) * s, (y - 62) * s, (x + 34) * s, (y + 20) * s], fill=255)
                d.polygon([((x - 34) * s, (y - 20) * s), ((x + 34) * s, (y - 20) * s), ((x + 52) * s, h * s), ((x - 52) * s, h * s)], fill=255)
                for e in (-13, 13): d.ellipse([(x + e - 7) * s, (y - 34) * s, (x + e + 7) * s, (y - 18) * s], fill=0)
                if seed == 2: d.ellipse([(x - 10) * s, (y - 8) * s, (x + 10) * s, (y + 16) * s], fill=0)
            img = blend(img, (44, 26, 30), mask_of(w, h, ghost, 1.6) * 0.88 * (1 - curtain * 0.7))
        for x in (0, 124, 248): img[:, x:x + 8] = (40, 26, 18)
        for y in (0, 164, 334, 504): img[y:y + 8] = (40, 26, 18)
        save(name, img)


WIDE = 1.58   # the sky is stretched this much sideways when it is wrapped round


def sky():
    """All the way round: stars, thin cloud, a fat moon and dead trees on the hills."""
    w, h = 2048, 1024
    t = np.linspace(0, 1, h)[:, None]
    img = np.zeros((h, w, 3))
    for i, (a, b) in enumerate(((7, 40), (10, 54), (28, 82))): img[..., i] = a + (b - a) * t ** 1.6
    stars = R.random((h, w))
    img += ((stars > 0.9992) * R.uniform(90, 255, (h, w)) * (1 - t))[..., None]
    big = np.asarray(Image.fromarray(((stars > 0.99992) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.3)), float)
    img += (big * 5 * (1 - t))[..., None]
    yy, xx = np.mgrid[0:h, 0:w]
    mx, my, r = 1130, 380, 62
    d = np.hypot((xx - mx) * WIDE, yy - my)
    img += (np.exp(-d / 150.0) * 95)[..., None] * np.array([0.8, 0.95, 1.0])
    face = np.clip((r - d) / 1.5, 0, 1)
    craters = 0.80 + 0.28 * noise(w, h, 40, 4)
    img = img * (1 - face[..., None]) + face[..., None] * np.array([238, 236, 214]) * craters[..., None]
    cloud = np.clip(noise(w, h, 5, 6, (1, 2.4)) - 0.52, 0, 1) * 1.7 * np.exp(-((yy - 480) / 210.0) ** 2)
    img = blend(img, (64, 80, 116), cloud * (0.6 + 0.5 * np.exp(-d / 300.0)))
    def hills(dr, s):
        for base, amp, f, p in ((800, 42, 3, 0.0), (850, 30, 7, 1.0)):
            pts = [(x * s, (base + amp * math.sin(2 * math.pi * f * x / w + p) + 9 * math.sin(2 * math.pi * 23 * x / w)) * s) for x in range(0, w + 8, 8)]
            dr.polygon(pts + [(w * s, h * s), (0, h * s)], fill=255)
        def tree(x, y, a, l, n):
            q, z = x + l * math.cos(a) / WIDE, y + l * math.sin(a)
            dr.line([(x * s, y * s), (q * s, z * s)], fill=255, width=max(2, int(n * 1.3 * s)))
            if n > 0:
                for _ in range(3): tree(q, z, a + R.uniform(-0.75, 0.75), l * R.uniform(0.6, 0.8), n - 1)
        for _ in range(34):
            x = R.uniform(60, w - 60)
            tree(x, 810 + 34 * math.sin(2 * math.pi * 3 * x / w), -math.pi / 2, R.uniform(18, 34), 4)
    img = blend(img, (5, 8, 16), mask_of(w, h, hills, 0.5))
    save("Sky", img)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    WALNUT = (94, 54, 32)
    wall("WallGreen", (72, 116, 100), (96, 146, 124), WALNUT)
    wall("WallPlum", (92, 58, 104), (122, 80, 134), WALNUT)
    wall("WallRoom", (214, 206, 190), (240, 234, 220), (106, 64, 38), True)
    ochre()
    carpet("Carpet", (116, 26, 34), (150, 44, 44), (196, 146, 62), (86, 18, 30))
    carpet("UpRug", (52, 44, 104), (78, 64, 146), (184, 150, 84), (36, 30, 80))
    carpet("Rug", (30, 44, 88), (176, 134, 58), (210, 176, 96), (112, 32, 38))
    boards("Wood", (128, 78, 42))
    tiles(); plaster()
    blocks("StoneWall", 8, 5, (92, 92, 98), (46, 44, 44), 5, 0.22, moss=0.55)
    blocks("StoneFloor", 6, 5, (88, 88, 94), (40, 38, 38), 5, 0.25)
    blocks("Brick", 28, 9, (124, 58, 46), (120, 108, 94), 3, 0, spread=0.26)
    blocks("Trim", 4, 3, (150, 142, 126), (92, 84, 72), 3, 0, spread=0.08)
    ground(); slates(); windows(); sky()
    print("painted", len(os.listdir(OUT)))
