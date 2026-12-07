import math, os, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

S = 2400          # supersampled canvas
OUT = 600         # 1 in @ 600 DPI
OUTDIR = sys.argv[1]
FONTS = "/System/Library/Fonts/Supplemental/"
BLACKF = FONTS + "Arial Black.ttf"
IMPACT = FONTS + "Impact.ttf" if os.path.exists(FONTS + "Impact.ttf") else BLACKF

def font(path, size): return ImageFont.truetype(path, size)

def save(img, name):
    img = img.convert("RGB").resize((OUT, OUT), Image.LANCZOS)
    img.save(os.path.join(OUTDIR, name), "JPEG", quality=95, dpi=(600, 600), subsampling=0)

# ---------- vector sock ----------
def sock(u, body, stripe, accent, cuff, outline=(15, 15, 25), ow=0.28, angle=0, stripe2=None):
    W, H = int(10 * u), int(12 * u)
    ox, oy = W / 2 - 0.9 * u, H / 2 + 1.1 * u
    P = lambda x, y: (ox + x * u, oy + y * u)
    def box(x0, y0, x1, y1): return [*P(x0, y0), *P(x1, y1)]
    mask = Image.new("L", (W, H), 0)
    m = ImageDraw.Draw(mask)
    m.rounded_rectangle(box(-2, -5, 1.2, 2), radius=0.4 * u, fill=255)
    m.rounded_rectangle(box(-2, 0, 4.2, 3), radius=1.5 * u, fill=255)
    m.ellipse(box(-2.2, 0, 0.8, 3), fill=255)
    m.rounded_rectangle(box(-2.25, -5.5, 1.45, -3.9), radius=0.3 * u, fill=255)
    col = Image.new("RGBA", (W, H), body)
    d = ImageDraw.Draw(col)
    for i, y in enumerate([-3.4, -2.4, -1.4]):
        c = stripe if (i % 2 == 0 or stripe2 is None) else stripe2
        d.rectangle(box(-3, y, 2, y + 0.55), fill=c)
    d.rectangle(box(2.9, -1, 5, 4), fill=accent)                 # toe
    d.ellipse(box(-3.2, 0.9, -0.3, 3.9), fill=accent)            # heel
    d.rectangle(box(-3, -6, 2, -3.9), fill=cuff)                 # cuff
    dark = tuple(max(0, int(v * 0.8)) for v in cuff[:3])
    x = -1.9
    while x < 1.4:
        d.rectangle(box(x, -5.3, x + 0.12, -4.1), fill=dark)
        x += 0.42
    # sheen
    hl = tuple(min(255, int(v + (255 - v) * 0.55)) for v in body[:3])
    sock_img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sock_img.paste(col, (0, 0), mask)
    # outline via blur + threshold
    om = mask.filter(ImageFilter.GaussianBlur(ow * u * 0.6)).point(lambda v: 255 if v > 8 else 0)
    om = om.filter(ImageFilter.GaussianBlur(2)).point(lambda v: 255 if v > 128 else 0)
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    out.paste(Image.new("RGBA", (W, H), outline), (0, 0), om)
    out.alpha_composite(sock_img)
    # inner line at cuff seam
    dd = ImageDraw.Draw(out)
    dd.line([P(-2.2, -3.9), P(1.4, -3.9)], fill=outline, width=max(2, int(0.12 * u)))
    if angle:
        out = out.rotate(angle, resample=Image.BICUBIC, expand=True)
    return out

def paste_center(base, img, cx, cy):
    base.alpha_composite(img, (int(cx - img.width / 2), int(cy - img.height / 2)))

# ---------- text helpers ----------
def text_center(d, xy, s, f, fill, stroke=0, sfill=None):
    d.text(xy, s, font=f, fill=fill, anchor="mm", stroke_width=stroke, stroke_fill=sfill)

def arc_text(base, s, f, cx, cy, r, fill, stroke, sfill, top=True, spacing=1.0):
    ws = [f.getlength(ch) * spacing for ch in s]
    total = sum(ws) / r
    a = -total / 2
    for ch, w in zip(s, ws):
        th = a + (w / 2) / r
        a += w / r
        if ch == " ":
            continue
        sz = int(f.size * 2)
        g = Image.new("RGBA", (sz, sz), (0, 0, 0, 0))
        ImageDraw.Draw(g).text((sz / 2, sz / 2), ch, font=f, fill=fill, anchor="mm",
                               stroke_width=stroke, stroke_fill=sfill)
        if top:
            g = g.rotate(-math.degrees(th), resample=Image.BICUBIC)
            x, y = cx + r * math.sin(th), cy - r * math.cos(th)
        else:
            g = g.rotate(math.degrees(th), resample=Image.BICUBIC)
            x, y = cx + r * math.sin(th), cy + r * math.cos(th)
        paste_center(base, g, x, y)

def gradient(w, h, stops, horizontal=False):
    g = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(g)
    n = w if horizontal else h
    for i in range(n):
        t = i / max(1, n - 1)
        for j in range(len(stops) - 1):
            t0, c0 = stops[j]; t1, c1 = stops[j + 1]
            if t0 <= t <= t1:
                k = (t - t0) / (t1 - t0)
                c = tuple(int(c0[q] + (c1[q] - c0[q]) * k) for q in range(3)) + (255,)
                break
        if horizontal: d.line([(i, 0), (i, h)], fill=c)
        else: d.line([(0, i), (w, i)], fill=c)
    return g

def gradient_text(base, xy, s, f, stops, stroke, sfill, shadow=None):
    x, y = xy
    if shadow:
        ImageDraw.Draw(base).text((x + shadow[0], y + shadow[1]), s, font=f, fill=shadow[2], anchor="mm",
                                  stroke_width=stroke, stroke_fill=shadow[2])
    ImageDraw.Draw(base).text(xy, s, font=f, fill=sfill, anchor="mm", stroke_width=stroke, stroke_fill=sfill)
    m = Image.new("L", base.size, 0)
    ImageDraw.Draw(m).text(xy, s, font=f, fill=255, anchor="mm")
    bb = m.getbbox()
    g = gradient(bb[2] - bb[0], bb[3] - bb[1], stops)
    layer = Image.new("RGBA", base.size, (0, 0, 0, 0))
    layer.paste(g, bb[:2])
    base.paste(layer, (0, 0), m)

def circle(d, cx, cy, r, **kw):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], **kw)

def star(d, cx, cy, r, fill):
    pts = []
    for i in range(10):
        a = math.pi / 5 * i - math.pi / 2
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=fill)

def new(): return Image.new("RGBA", (S, S), (255, 255, 255, 255))

C = S / 2
INK = (18, 16, 32)

# ---------- 1: classic round badge ----------
def v1():
    im = new(); d = ImageDraw.Draw(im)
    circle(d, C, C, 1150, fill=INK)
    circle(d, C, C, 1100, fill=(255, 64, 129))
    circle(d, C, C, 790, fill=INK)
    circle(d, C, C, 760, fill=(28, 36, 92))
    for (x, y, r) in [(-520, -300, 40), (480, -380, 34), (560, 200, 28), (-560, 260, 30), (-200, -600, 24), (260, 590, 26)]:
        star(d, C + x, C + y, r, (255, 230, 90))
    sk = sock(150, (245, 245, 250), (255, 64, 129), (41, 182, 246), (255, 214, 0), angle=-12, stripe2=(41, 182, 246))
    paste_center(im, sk, C + 20, C + 20)
    f = font(BLACKF, 300)
    arc_text(im, "SOCK", f, C, C, 945, (255, 230, 90), 18, INK, top=True, spacing=1.05)
    arc_text(im, "GAMES", f, C, C, 945, (255, 230, 90), 18, INK, top=False, spacing=1.0)
    for x in (-945, 945):
        star(d, C + x, C, 70, (255, 230, 90))
    save(im, "sock_games_1_badge.jpg")

# ---------- 2: 8-bit pixel ----------
PIX_SOCK = [
    "...KKKKKKK.......",
    "...KWWWWWK.......",
    "...KGWGWGK.......",
    "...KWWWWWK.......",
    "...KRRRRRK.......",
    "...KWWWWWK.......",
    "...KBBBBBK.......",
    "...KWWWWWK.......",
    "...KRRRRRK.......",
    "...KWWWWWK.......",
    "...KWWWWWWKKKKK..",
    "..KRRWWWWWWWWWRK.",
    "..KRRRWWWWWWWRRRK",
    "..KRRRWWWWWWWRRRK",
    "...KKKKKKKKKKKKK.",
]
FONT5 = {
    "S": [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "C": [".####", "#....", "#....", "#....", "#....", "#....", ".####"],
    "K": ["#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"],
    "G": [".####", "#....", "#....", "#.###", "#...#", "#...#", ".###."],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    "E": ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
}

def pixel_text(d, s, cx, top, px, fill, shadow=None):
    w = (len(s) * 6 - 1) * px
    x0 = cx - w / 2
    for i, ch in enumerate(s):
        for ry, row in enumerate(FONT5[ch]):
            for rx, c in enumerate(row):
                if c == "#":
                    x = x0 + (i * 6 + rx) * px; y = top + ry * px
                    if shadow: d.rectangle([x + px // 2, y + px // 2, x + px + px // 2 - 1, y + px + px // 2 - 1], fill=shadow)
    for i, ch in enumerate(s):
        for ry, row in enumerate(FONT5[ch]):
            for rx, c in enumerate(row):
                if c == "#":
                    x = x0 + (i * 6 + rx) * px; y = top + ry * px
                    d.rectangle([x, y, x + px - 1, y + px - 1], fill=fill)

def v2():
    im = new(); d = ImageDraw.Draw(im)
    d.rounded_rectangle([40, 40, S - 40, S - 40], radius=260, fill=(10, 10, 18))
    d.rounded_rectangle([110, 110, S - 110, S - 110], radius=200, outline=(0, 240, 255), width=40)
    # scanline stars
    for (x, y) in [(380, 360), (1960, 420), (1960, 900), (380, 980), (1750, 620)]:
        d.rectangle([x, y, x + 24, y + 24], fill=(255, 255, 255))
    pal = {"K": (0, 230, 255), "W": (250, 250, 250), "G": (180, 180, 190), "R": (255, 50, 80), "B": (0, 200, 255)}
    px = 60
    gw, gh = len(PIX_SOCK[0]), len(PIX_SOCK)
    x0 = C - gw * px / 2 + 30; y0 = 230
    # outline glow block
    for ry, row in enumerate(PIX_SOCK):
        for rx, c in enumerate(row):
            if c != ".":
                d.rectangle([x0 + rx * px, y0 + ry * px, x0 + (rx + 1) * px - 1, y0 + (ry + 1) * px - 1], fill=pal[c])
    # cuff outline brighter so it reads on black
    pixel_text(d, "SOCK", C, 1210, 56, (255, 220, 0), shadow=(255, 50, 80))
    pixel_text(d, "GAMES", C, 1210 + 56 * 9, 56, (255, 220, 0), shadow=(255, 50, 80))
    save(im, "sock_games_2_8bit.jpg")

# ---------- 3: arcade cabinet ----------
def v3():
    im = new(); d = ImageDraw.Draw(im)
    circle(d, C, C, 1160, fill=(255, 196, 0))
    circle(d, C, C, 1100, fill=(255, 230, 120))
    # sunburst
    for i in range(24):
        a0 = i * 2 * math.pi / 24; a1 = a0 + math.pi / 24
        d.polygon([(C, C), (C + 1100 * math.cos(a0), C + 1100 * math.sin(a0)), (C + 1100 * math.cos(a1), C + 1100 * math.sin(a1))], fill=(255, 210, 60))
    mask = Image.new("L", (S, S), 0); circle(ImageDraw.Draw(mask), C, C, 1100, fill=255)
    bg = Image.new("RGBA", (S, S), (255, 196, 0, 255)); bg.paste(im, (0, 0), mask)
    ring = Image.new("L", (S, S), 0); circle(ImageDraw.Draw(ring), C, C, 1160, fill=255); circle(ImageDraw.Draw(ring), C, C, 1100, fill=0)
    bg.paste(Image.new("RGBA", (S, S), INK), (0, 0), ring)
    im = Image.new("RGBA", (S, S), (255, 255, 255, 255))
    outer = Image.new("L", (S, S), 0); circle(ImageDraw.Draw(outer), C, C, 1160, fill=255)
    im.paste(bg, (0, 0), outer)
    d = ImageDraw.Draw(im)
    P = (120, 50, 200); PD = (80, 30, 140)
    o = 26
    # cabinet body
    body = [(C - 620, 330), (C + 620, 330), (C + 620, 1250), (C + 760, 1500), (C + 760, 2050), (C - 760, 2050), (C - 760, 1500), (C - 620, 1250)]
    d.polygon(body, fill=P, outline=INK, width=o)
    d.polygon([(C - 760, 1500), (C + 760, 1500), (C + 620, 1250), (C - 620, 1250)], fill=PD, outline=INK, width=o)
    # marquee
    d.rounded_rectangle([C - 660, 290, C + 660, 640], radius=50, fill=(255, 64, 129), outline=INK, width=o)
    f = font(BLACKF, 250)
    text_center(d, (C, 470), "SOCK", f, (255, 240, 120), 16, INK)
    # screen
    d.rounded_rectangle([C - 520, 700, C + 520, 1200], radius=60, fill=INK)
    d.rounded_rectangle([C - 480, 735, C + 480, 1165], radius=40, fill=(20, 60, 90))
    for y in range(745, 1160, 22):
        d.line([(C - 470, y), (C + 470, y)], fill=(25, 75, 110), width=8)
    sk = sock(52, (250, 250, 250), (255, 64, 129), (0, 220, 255), (255, 214, 0), angle=-10, ow=0.35)
    paste_center(im, sk, C, 950)
    d = ImageDraw.Draw(im)
    # controls
    circle(d, C - 400, 1330, 30, fill=INK)
    d.line([(C - 400, 1335), (C - 400, 1400)], fill=INK, width=26)
    circle(d, C - 400, 1290, 62, fill=(255, 50, 60), outline=INK, width=18)
    for i, cc in enumerate([(0, 220, 255), (255, 214, 0), (80, 230, 120)]):
        circle(d, C + 120 + i * 150, 1390 - i * 10, 50, fill=cc, outline=INK, width=16)
    # lower panel text
    f2 = font(BLACKF, 290)
    d.rounded_rectangle([C - 700, 1580, C + 700, 1960], radius=40, fill=INK)
    text_center(d, (C, 1765), "GAMES", f2, (0, 230, 255), 0)
    save(im, "sock_games_3_cabinet.jpg")

# ---------- 4: joystick sock ----------
def v4():
    im = new(); d = ImageDraw.Draw(im)
    circle(d, C, C, 1160, fill=INK)
    circle(d, C, C, 1110, fill=(0, 190, 170))
    circle(d, C, C, 1060, fill=(0, 150, 140))
    for r in range(1000, 0, -120):
        circle(d, C, C - 150, r, outline=(0, 165, 152), width=30)
    # base
    d.rounded_rectangle([C - 560, 1300, C + 560, 1640], radius=90, fill=(40, 40, 50), outline=INK, width=30)
    d.rounded_rectangle([C - 560, 1220, C + 560, 1520], radius=90, fill=(70, 70, 85), outline=INK, width=30)
    d.ellipse([C - 230, 1300, C + 230, 1440], fill=(30, 30, 40), outline=INK, width=24)
    circle(d, C + 400, 1360, 70, fill=(255, 64, 90), outline=INK, width=20)
    circle(d, C - 400, 1360, 70, fill=(255, 214, 0), outline=INK, width=20)
    # stick + sock upside down (toe up, cuff in base)
    d.rectangle([C - 45, 1150, C + 45, 1380], fill=(120, 120, 130), outline=INK, width=22)
    sk = sock(120, (250, 250, 250), (255, 64, 90), (255, 214, 0), (255, 64, 90), angle=180 - 15, stripe2=(0, 120, 255))
    paste_center(im, sk, C + 60, 700)
    d = ImageDraw.Draw(im)
    # ribbon banner
    rb = [(C - 1080, 1640), (C + 1080, 1640), (C + 1000, 1790), (C + 1080, 1940), (C - 1080, 1940), (C - 1000, 1790)]
    d.polygon([(x, y + 30) for x, y in rb], fill=INK)
    d.polygon(rb, fill=(255, 214, 0), outline=INK, width=26)
    text_center(d, (C, 1790), "SOCK GAMES", font(BLACKF, 220), INK, 0)
    for x, y in ((-780, 620), (760, 560), (-640, 1000)):
        star(d, C + x, y, 60, (255, 255, 255))
    save(im, "sock_games_4_joystick.jpg")

# ---------- 5: synthwave sunset ----------
def v5():
    im = new()
    disc = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    sky = gradient(S, S, [(0, (20, 10, 60)), (0.55, (90, 20, 120)), (1, (20, 10, 60))])
    disc.paste(sky, (0, 0))
    d = ImageDraw.Draw(disc)
    # sun
    sun = gradient(1100, 1100, [(0, (255, 230, 80)), (0.6, (255, 90, 120)), (1, (220, 40, 160))])
    sm = Image.new("L", (1100, 1100), 0); circle(ImageDraw.Draw(sm), 550, 550, 550, fill=255)
    sd = ImageDraw.Draw(sm)
    for i, y in enumerate(range(640, 1100, 90)):
        sd.rectangle([0, y, 1100, y + 14 + i * 8], fill=0)
    disc.paste(sun, (int(C - 550), 330), sm)
    # grid floor
    hz = 1380
    d.rectangle([0, hz, S, S], fill=(25, 5, 45))
    for i in range(-14, 15):
        d.line([(C + i * 40, hz), (C + i * 330, S)], fill=(255, 60, 200), width=12)
    y, step = hz, 30
    while y < S:
        d.line([(0, y), (S, y)], fill=(255, 60, 200), width=12)
        step *= 1.45; y += step
    d.line([(0, hz), (S, hz)], fill=(0, 240, 255), width=18)
    # sock silhouette on sun
    sk = sock(105, (250, 250, 255), (0, 230, 255), (255, 60, 200), (255, 230, 80), angle=-14, stripe2=(255, 60, 200))
    paste_center(disc, sk, C + 40, 820)
    # text
    gradient_text(disc, (C, 1560), "SOCK", font(IMPACT, 420), [(0, (200, 255, 255)), (0.5, (255, 255, 255)), (0.52, (255, 120, 220)), (1, (140, 40, 200))], 22, INK, shadow=(14, 14, (0, 240, 255)))
    gradient_text(disc, (C, 1930), "GAMES", font(IMPACT, 330), [(0, (200, 255, 255)), (0.5, (255, 255, 255)), (0.52, (255, 120, 220)), (1, (140, 40, 200))], 20, INK, shadow=(12, 12, (0, 240, 255)))
    dm = Image.new("L", (S, S), 0); circle(ImageDraw.Draw(dm), C, C, 1100, fill=255)
    d0 = ImageDraw.Draw(im)
    circle(d0, C, C, 1160, fill=(0, 240, 255))
    circle(d0, C, C, 1120, fill=INK)
    im.paste(disc, (0, 0), dm)
    save(im, "sock_games_5_synthwave.jpg")

for fn in (v1, v2, v3, v4, v5):
    fn()
print("ok")
