# SPDX-License-Identifier: GPL-3.0-only
# flat showroom floor, mirror reflection, open panels, windows, lights and spinning 351M wheels
import math
from pathlib import Path
import random
from PIL import Image, ImageDraw, ImageFilter

from draw import BLUE, LIGHT, RED, font

ART = Path(__file__).resolve().parent.parent / "art"
FINE = 4  # draw fine headlight and glass geometry at 4x and downsample cleanly
RED_GLOW = (255, 24, 18)
RED_CORE = (255, 126, 102)
ICE_WHITE = (224, 244, 255)
XENON_WHITE = (242, 248, 255)
WARM_FOG = (255, 248, 232)
CABIN_DEEP = (10, 12, 16)
GLASS_EDGE = (196, 210, 224)

# exact F10 LCI eyebrow and flat-bottomed corona U-rings measured on art/f10-msport.png (680x374)
EYEBROW = ((201, 231.5), (225, 229.0), (254, 228.0), (268, 230.0))
INNER_RING = (
    (209.5, 236.5), (208.5, 240.0), (209.5, 243.5), (212.0, 245.5),
    (217.5, 245.5), (220.0, 243.5), (221.0, 240.0), (219.5, 236.5),
)
OUTER_RING = (
    (229.5, 236.0), (228.0, 240.5), (229.5, 244.5), (232.5, 246.5),
    (239.0, 246.5), (242.0, 244.5), (243.0, 240.5), (241.5, 236.0),
)
RIGHT_RING = ((96.5, 200.5), (100.5, 203.5), (100.5, 211.5), (98.0, 213.5), (94.5, 209.0), (94.5, 203.0))

# exact left side glass apertures measured on art/f10-msport.png (680x374), excluding mirror and Hofmeister quarter glass
FRONT_WIN_FULL = (
    (395, 142), (401, 121), (409, 107), (420, 96), (434, 88), (446, 85),
    (456, 135), (423, 148), (418, 143), (406, 141),
)
FRONT_WIN_HALF = (
    (402, 121), (409, 107), (420, 96), (434, 88), (446, 85), (451, 109),
)
FRONT_WIN_EDGE = ((402, 121), (451, 109))

REAR_WIN_FULL = ((455, 83), (474, 79), (493, 79), (502, 118), (465, 132))
REAR_WIN_HALF = ((455, 83), (474, 79), (493, 79), (498, 98), (460, 108))
REAR_WIN_EDGE = ((460, 108), (498, 98))

# exact 351M wheel rim ellipses measured around the BMW center caps on art/f10-msport.png
FRONT_WHEEL = ((268, 232, 80, 86), 307.8, 274.4, 26.5, 34.5, 14.0)
REAR_WHEEL = ((514, 158, 62, 72), 544.4, 193.7, 21.0, 28.0, 11.0)
SPIN_BANDS = ((8.0, 9), (24.0, 21))
SPIN_PHASES = (0.0, 18.0, 36.0, 54.0)


def empty(size):
    return Image.new("RGBA", size, (0, 0, 0, 0))


def compact(img, colors=256):
    return img.quantize(colors=colors, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).convert("RGBA")


def base_art():
    return Image.open(ART / "f10-msport.png").convert("RGBA")


def art_layer(box, *filenames):
    size = (box[2], box[3])
    frames = [empty(size)]
    for name in filenames:
        img = Image.open(ART / name).convert("RGBA")
        assert img.size == size, f"{name}: expected {size}, got {img.size}"
        frames.append(compact(img))
    return box, frames


def local(points, box):
    ox, oy = box[0], box[1]
    return [((x - ox) * FINE, (y - oy) * FINE) for x, y in points]


def poly_layer(size, pts, color, alpha, blur=0):
    mask = Image.new("L", (size[0] * FINE, size[1] * FINE), 0)
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    mask = mask.resize(size, Image.Resampling.BOX)
    if blur:
        mask = mask.filter(ImageFilter.GaussianBlur(blur))
    mask = mask.point(lambda v: min(255, round(v * alpha)))
    layer = Image.new("RGBA", size, color)
    layer.putalpha(mask)
    return layer


def stroke_layer(size, pts, width, color, alpha, blur=0, closed=False):
    mask = Image.new("L", (size[0] * FINE, size[1] * FINE), 0)
    path = list(pts) + ([pts[0]] if closed else [])
    ImageDraw.Draw(mask).line(path, fill=255, width=max(1, round(width * FINE)), joint="curve")
    mask = mask.resize(size, Image.Resampling.BOX)
    if blur:
        mask = mask.filter(ImageFilter.GaussianBlur(blur))
    mask = mask.point(lambda v: min(255, round(v * alpha)))
    layer = Image.new("RGBA", size, color)
    layer.putalpha(mask)
    return layer


def dot_layer(size, box, center, rx, ry, color, alpha, blur=0):
    mask = Image.new("L", (size[0] * FINE, size[1] * FINE), 0)
    cx, cy = (center[0] - box[0]) * FINE, (center[1] - box[1]) * FINE
    ImageDraw.Draw(mask).ellipse([cx - rx * FINE, cy - ry * FINE, cx + rx * FINE, cy + ry * FINE], fill=255)
    mask = mask.resize(size, Image.Resampling.BOX)
    if blur:
        mask = mask.filter(ImageFilter.GaussianBlur(blur))
    mask = mask.point(lambda v: min(255, round(v * alpha)))
    layer = Image.new("RGBA", size, color)
    layer.putalpha(mask)
    return layer


def composite(size, layers):
    out = empty(size)
    for layer in layers:
        out.alpha_composite(layer)
    return out


# flat seamless showroom floor per theme (Dark Studio, Winter Ice, Summer Amber), fading cleanly to transparent edges
def themed_floor(car, pool_outer, pool_inner, tint, shadow_rgb):
    w, h = car.size
    box = (0, 0, w, h)
    src = car.load()
    refl = empty((w, h))
    dst = refl.load()
    tr, tg, tb = tint
    for x in range(96, 592):
        ground = 286.0 + (x - 115.0) * 31.0 / 193.0 if x <= 308 else 317.0 - (x - 308.0) * 89.0 / 237.0
        y0, y1 = max(0, int(ground)), min(358, int(ground + 56))
        for y in range(y0, y1):
            dy = y - ground
            sy = int(round(ground - dy * 1.05))
            if 0 <= sy < h:
                r, g, b, a = src[x, sy]
                if a:
                    fade = max(0.0, 1.0 - dy / 54.0) ** 1.85
                    edge = min(1.0, max(0.0, (358.0 - y) / 16.0))
                    na = int(a * fade * edge * 0.25)
                    if na > 1:
                        dst[x, y] = (int(r * 0.78 + tr * 0.22), int(g * 0.78 + tg * 0.22), int(b * 0.78 + tb * 0.22), na)
    refl = refl.filter(ImageFilter.GaussianBlur(2.2))

    floor = composite((w, h), [
        dot_layer((w, h), box, (338, 294), 232, 44, pool_outer[0], pool_outer[1], 24),
        dot_layer((w, h), box, (316, 300), 156, 26, pool_inner[0], pool_inner[1], 16),
        refl,
        dot_layer((w, h), box, (345, 292), 182, 26, shadow_rgb, 0.45, 14),
        dot_layer((w, h), box, (132, 286), 34, 10, shadow_rgb, 0.66, 5),
        dot_layer((w, h), box, (308, 318), 46, 12, shadow_rgb, 0.78, 6),
        dot_layer((w, h), box, (545, 229), 34, 10, shadow_rgb, 0.72, 5),
    ])
    draw = ImageDraw.Draw(floor)
    for idx, color in enumerate((LIGHT, BLUE, RED)):
        x0 = 232 + idx * 72
        draw.rectangle([x0, 369, x0 + 71, 370], fill=color)
    return floor


def showroom_floors():
    car = base_art()
    return (0, 0, 680, 374), [
        themed_floor(car, ((46, 56, 72), 0.34), ((88, 102, 124), 0.16), (255, 255, 255), (3, 5, 8)),
        themed_floor(car, ((78, 146, 218), 0.32), ((154, 212, 255), 0.22), (130, 195, 255), (2, 5, 11)),
        themed_floor(car, ((194, 118, 52), 0.28), ((244, 182, 102), 0.19), (255, 195, 125), (8, 5, 3)),
    ]


# 0 dark/off, 1 static winter arctic frost ambiance (zero choppy redraw), 2 static summer golden sheen
def theme_atmosphere():
    box = (0, 0, 680, 352)
    size = (box[2], box[3])
    rng = random.Random(42)
    frost_soft = empty(size)
    df = ImageDraw.Draw(frost_soft)
    for _ in range(38):
        fx, fy = rng.uniform(24, 654), rng.uniform(14, 316)
        fr, fa = rng.uniform(1.1, 2.4), rng.randint(36, 108)
        edge = min(fx / 46.0, (size[0] - fx) / 46.0, fy / 30.0, (size[1] - fy) / 46.0, 1.0)
        a = int(fa * max(0.0, edge))
        if a > 4:
            df.ellipse([fx - fr, fy - fr, fx + fr, fy + fr], fill=(214, 238, 255, a))
    frost_crisp = empty(size)
    dc = ImageDraw.Draw(frost_crisp)
    for _ in range(18):
        fx, fy = rng.uniform(32, 646), rng.uniform(18, 300)
        fr, fa = rng.uniform(0.9, 1.6), rng.randint(72, 155)
        edge = min(fx / 46.0, (size[0] - fx) / 46.0, fy / 30.0, (size[1] - fy) / 46.0, 1.0)
        a = int(fa * max(0.0, edge))
        if a > 4:
            dc.ellipse([fx - fr, fy - fr, fx + fr, fy + fr], fill=(236, 248, 255, a))
    winter = composite(size, [
        dot_layer(size, box, (320, 34), 260, 86, (72, 138, 212), 0.16, 38),
        frost_soft.filter(ImageFilter.GaussianBlur(1.3)),
        frost_crisp.filter(ImageFilter.GaussianBlur(0.3)),
    ])

    dust = empty(size)
    dd = ImageDraw.Draw(dust)
    rng2 = random.Random(77)
    for _ in range(24):
        sx, sy = rng2.uniform(30, 560), rng2.uniform(16, 170)
        sr, sa = rng2.uniform(1.0, 2.2), rng2.randint(24, 78)
        dd.ellipse([sx - sr, sy - sr, sx + sr, sy + sr], fill=(255, 218, 152, sa))
    summer = composite(size, [
        dot_layer(size, box, (190, 26), 240, 88, (235, 148, 62), 0.16, 36),
        dot_layer(size, box, (135, 22), 130, 46, (255, 206, 124), 0.14, 22),
        dust.filter(ImageFilter.GaussianBlur(1.2)),
    ])
    return box, [empty(size), winter, summer]


def corner_mark():
    img = empty((144, 24))
    draw = ImageDraw.Draw(img)
    f10_font = font(18, "Medium")
    msport_font = font(15, "Medium")
    draw.text((2, 19), "F10", (152, 162, 176, 172), font=f10_font, anchor="ls")
    x = 34.0
    for ch in "M SPORT":
        draw.text((round(x), 19), ch, (116, 126, 140, 142), font=msport_font, anchor="ls")
        x += msport_font.getlength(ch) + 1.4
    return img


def window_states(box, half_poly, edge_line, full_poly):
    size = (box[2], box[3])
    half = composite(size, [
        poly_layer(size, local(half_poly, box), CABIN_DEEP, 0.88, 0.6),
        stroke_layer(size, local(edge_line, box), 2.2, GLASS_EDGE, 0.42, 1.0),
        stroke_layer(size, local(edge_line, box), 1.1, (235, 242, 248), 0.78, 0.2),
    ])
    full = poly_layer(size, local(full_poly, box), CABIN_DEEP, 0.88, 0.6)
    return box, [empty(size), half, full]


def brake_glow():
    box = (480, 40, 200, 250)
    size = (box[2], box[3])
    on = composite(size, [
        dot_layer(size, box, (596, 140), 40, 50, RED_GLOW, 0.50, 16),
        dot_layer(size, box, (590, 128), 26, 34, RED_GLOW, 0.82, 10),
        dot_layer(size, box, (582, 236), 46, 14, RED_GLOW, 0.44, 13),
        dot_layer(size, box, (584, 235), 24, 7, RED_CORE, 0.28, 7),
        dot_layer(size, box, (589, 124), 10, 15, RED_CORE, 0.95, 4),
    ])
    return box, [empty(size), on]


def floor_light():
    box = (0, 236, 356, 130)
    size = (box[2], box[3])
    on = composite(size, [
        dot_layer(size, box, (164, 312), 88, 20, XENON_WHITE, 0.20, 18),
        dot_layer(size, box, (216, 320), 62, 14, ICE_WHITE, 0.16, 13),
        dot_layer(size, box, (116, 296), 42, 10, WARM_FOG, 0.12, 10),
    ])
    return box, [empty(size), on]


def sample_bilinear(px, w, h, x, y):
    x0 = max(0, min(w - 2, int(math.floor(x))))
    y0 = max(0, min(h - 2, int(math.floor(y))))
    fx, fy = x - x0, y - y0
    c00, c10 = px[x0, y0], px[x0 + 1, y0]
    c01, c11 = px[x0, y0 + 1], px[x0 + 1, y0 + 1]
    w00, w10 = (1.0 - fx) * (1.0 - fy), fx * (1.0 - fy)
    w01, w11 = (1.0 - fx) * fy, fx * fy
    return (
        c00[0] * w00 + c10[0] * w10 + c01[0] * w01 + c11[0] * w11,
        c00[1] * w00 + c10[1] * w10 + c01[1] * w01 + c11[1] * w11,
        c00[2] * w00 + c10[2] * w10 + c01[2] * w01 + c11[2] * w11,
    )


def spin_frame(car, spec, phase_deg, blur_half_deg, samples):
    box, cx, cy, rx, ry, tilt_deg = spec
    ox, oy, bw, bh = box
    w, h = car.size
    src = car.load()
    out = empty((bw, bh))
    dst = out.load()
    ct, st = math.cos(math.radians(tilt_deg)), math.sin(math.radians(tilt_deg))
    angles = [
        math.radians(phase_deg + blur_half_deg * (2.0 * i / (samples - 1) - 1.0))
        for i in range(samples)
    ]
    trig = [(math.cos(a), math.sin(a)) for a in angles]

    for ly in range(bh):
        dy = (oy + ly) - cy
        for lx in range(bw):
            dx = (ox + lx) - cx
            u = (dx * ct + dy * st) / rx
            v = (-dx * st + dy * ct) / ry
            r = math.hypot(u, v)
            if r < 0.17 or r > 0.96:
                continue
            inner = min(1.0, (r - 0.17) / 0.08)
            outer = min(1.0, (0.96 - r) / 0.12)
            alpha = int(round(255.0 * inner * outer))
            if alpha <= 2:
                continue
            sr = sg = sb = 0.0
            for ca, sa in trig:
                # inverse counter-clockwise rotation rolls top of wheel left (forward)
                su = u * ca - v * sa
                sv = u * sa + v * ca
                sx = cx + (su * rx) * ct - (sv * ry) * st
                sy = cy + (su * rx) * st + (sv * ry) * ct
                cr, cg, cb = sample_bilinear(src, w, h, sx, sy)
                sr += cr
                sg += cg
                sb += cb
            inv = 1.0 / samples
            dst[lx, ly] = (int(sr * inv), int(sg * inv), int(sb * inv), alpha)
    return compact(out, colors=128)


def wheel_states(spec):
    car = base_art()
    box = spec[0]
    frames = [empty((box[2], box[3]))]
    for blur_half, samples in SPIN_BANDS:
        for phase in SPIN_PHASES:
            frames.append(spin_frame(car, spec, phase, blur_half, samples))
    return box, frames


def front_wheel_spin():
    return wheel_states(FRONT_WHEEL)


def rear_wheel_spin():
    return wheel_states(REAR_WHEEL)


def passenger_front_door():
    return art_layer((148, 50, 86, 118), "pass-front-open.png")


def passenger_rear_door():
    return art_layer((310, 12, 76, 86), "pass-rear-open.png")


def trunk_open():
    return art_layer((432, 8, 160, 112), "trunk-open.png")


def hood_open():
    return art_layer((96, 46, 264, 190), "hood-open.png")


def sunroof_states():
    return art_layer((306, 46, 144, 46), "sunroof-tilted.png", "sunroof-open.png")


def driver_front_door():
    return art_layer((362, 82, 186, 200), "driver-front-open.png")


def driver_rear_door():
    return art_layer((452, 72, 160, 172), "driver-rear-open.png")


def driver_front_window():
    return window_states((390, 80, 72, 74), FRONT_WIN_HALF, FRONT_WIN_EDGE, FRONT_WIN_FULL)


def driver_rear_window():
    return window_states((450, 74, 58, 64), REAR_WIN_HALF, REAR_WIN_EDGE, REAR_WIN_FULL)


def parking_lights():
    box = (84, 192, 198, 66)
    size = (box[2], box[3])
    on = composite(size, [
        stroke_layer(size, local(INNER_RING, box), 2.4, ICE_WHITE, 0.65, 2.0),
        stroke_layer(size, local(OUTER_RING, box), 2.6, ICE_WHITE, 0.65, 2.0),
        stroke_layer(size, local(INNER_RING, box), 1.3, (255, 255, 255), 0.98, 0.4),
        stroke_layer(size, local(OUTER_RING, box), 1.4, (255, 255, 255), 0.98, 0.4),
        stroke_layer(size, local(EYEBROW, box), 2.4, ICE_WHITE, 0.60, 1.8),
        stroke_layer(size, local(EYEBROW, box), 1.2, (255, 255, 255), 0.92, 0.4),
        stroke_layer(size, local(RIGHT_RING, box), 2.0, ICE_WHITE, 0.70, 1.8, closed=True),
        stroke_layer(size, local(RIGHT_RING, box), 1.0, (255, 255, 255), 0.95, 0.3, closed=True),
    ])
    return box, [empty(size), on]


# fills only the round outer projector circle inside the outer angel eye ring
def low_beam():
    box = (82, 190, 202, 70)
    size = (box[2], box[3])
    on = composite(size, [
        dot_layer(size, box, (235.5, 241.0), 6.4, 5.2, XENON_WHITE, 0.78, 2.2),
        dot_layer(size, box, (235.5, 241.0), 5.0, 4.1, (255, 255, 255), 0.98, 0.6),
        dot_layer(size, box, (97.5, 206.5), 3.6, 5.2, XENON_WHITE, 0.78, 1.8),
        dot_layer(size, box, (97.5, 206.5), 2.4, 3.8, (255, 255, 255), 0.98, 0.5),
    ])
    return box, [empty(size), on]


# fills the round inner projector circle inside the inner angel eye ring (paired with low_beam)
def high_beam():
    box = (80, 188, 206, 74)
    size = (box[2], box[3])
    on = composite(size, [
        dot_layer(size, box, (214.5, 240.5), 6.0, 4.8, ICE_WHITE, 0.85, 2.4),
        dot_layer(size, box, (214.5, 240.5), 4.6, 3.7, (255, 255, 255), 1.0, 0.6),
        dot_layer(size, box, (235.5, 241.0), 6.8, 5.5, ICE_WHITE, 0.72, 2.4),
        dot_layer(size, box, (97.5, 206.5), 4.2, 6.0, ICE_WHITE, 0.82, 2.0),
        dot_layer(size, box, (97.5, 206.5), 2.8, 4.4, (255, 255, 255), 1.0, 0.5),
    ])
    return box, [empty(size), on]


def front_fog():
    box = (82, 240, 156, 66)
    size = (box[2], box[3])
    on = composite(size, [
        dot_layer(size, box, (221.5, 290.5), 6.4, 5.6, WARM_FOG, 0.75, 2.4),
        dot_layer(size, box, (221.5, 290.5), 4.2, 3.8, (255, 255, 255), 0.98, 0.7),
        dot_layer(size, box, (95.5, 252.5), 4.6, 5.2, WARM_FOG, 0.75, 2.2),
        dot_layer(size, box, (95.5, 252.5), 2.8, 3.3, (255, 255, 255), 0.96, 0.6),
    ])
    return box, [empty(size), on]


LAYERS = (
    (201, 55001, brake_glow),
    (202, 55003, passenger_front_door),
    (203, 55005, passenger_rear_door),
    (204, 55007, trunk_open),
    (205, 55009, hood_open),
    (206, 55011, sunroof_states),
    (207, 55014, driver_front_door),
    (208, 55016, driver_rear_door),
    (209, 55018, parking_lights),
    (210, 55020, low_beam),
    (211, 55022, high_beam),
    (212, 55024, front_fog),
    (213, 55026, driver_front_window),
    (214, 55029, driver_rear_window),
    (215, 55032, floor_light),
    (216, 55034, front_wheel_spin),
    (217, 55043, rear_wheel_spin),
)
