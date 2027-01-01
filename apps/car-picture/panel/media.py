# SPDX-License-Identifier: GPL-3.0-only
# theme-matched rounded right-side AACP media card, static/animated equalizer, status header and playback buttons
from PIL import Image, ImageDraw

from draw import BLUE, LIGHT, RED, font, label

FINE = 4
CARD_BOX = (736, 52, 272, 266)
EQ_BOX = (754, 70, 46, 46)
HEAD_BOX = (808, 70, 128, 46)
PREV_BOX = (754, 250, 72, 46)
TOGGLE_BOX = (836, 250, 72, 46)
NEXT_BOX = (918, 250, 72, 46)

# paused frame stays low and still; four playing frames pulse smoothly
EQ_BARS = (
    ((10, 29, 35), (17, 27, 35), (23, 29, 35), (29, 27, 35), (36, 29, 35)),
    ((10, 25, 35), (17, 15, 35), (23, 21, 35), (29, 12, 35), (36, 23, 35)),
    ((10, 18, 35), (17, 24, 35), (23, 13, 35), (29, 21, 35), (36, 16, 35)),
    ((10, 23, 35), (17, 12, 35), (23, 26, 35), (29, 16, 35), (36, 25, 35)),
    ((10, 14, 35), (17, 22, 35), (23, 17, 35), (29, 25, 35), (36, 13, 35)),
)

# Dark Studio, Winter Frost, Summer Classic Amber card palettes
CARD_THEMES = (
    ((20, 25, 35, 192), (255, 255, 255, 34), (180, 210, 245, 36)),
    ((17, 25, 38, 196), (150, 215, 255, 58), (132, 208, 255, 68)),
    ((28, 22, 19, 196), (245, 178, 96, 56), (245, 174, 88, 66)),
)
COOL_ACCENT = ((129, 196, 255), "#81c4ff", (32, 44, 62, 228))
WARM_ACCENT = ((245, 174, 88), "#f5ae58", (58, 43, 30, 232))


def empty(size):
    return Image.new("RGBA", size, (0, 0, 0, 0))


def draw_card(fill, outline, sheen):
    _, _, w, h = CARD_BOX
    canvas = Image.new("RGBA", (w * FINE, h * FINE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    draw.rounded_rectangle([2, 2, w * FINE - 3, h * FINE - 3], radius=18 * FINE, fill=fill, outline=outline, width=FINE)
    draw.rounded_rectangle([18 * FINE, 2, (w - 18) * FINE, 5], radius=2, fill=sheen)
    mx0, my0, mw, mh = 18 * FINE, 74 * FINE, (w - 36) * FINE, 2 * FINE
    seg = mw // 3
    draw.rounded_rectangle([mx0, my0, mx0 + seg, my0 + mh], radius=FINE, fill=LIGHT)
    draw.rectangle([mx0 + seg - 2, my0, mx0 + 2 * seg + 2, my0 + mh], fill=BLUE)
    draw.rounded_rectangle([mx0 + 2 * seg, my0, mx0 + mw, my0 + mh], radius=FINE, fill=RED)
    return canvas.resize((w, h), Image.Resampling.LANCZOS)


def rounded_cards():
    _, _, w, h = CARD_BOX
    return CARD_BOX, [empty((w, h)), *(draw_card(*palette) for palette in CARD_THEMES)]


def draw_eq(bars, playing, accent_rgb):
    _, _, w, h = EQ_BOX
    canvas = Image.new("RGBA", (w * FINE, h * FINE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    draw.rounded_rectangle(
        [2, 2, w * FINE - 3, h * FINE - 3],
        radius=12 * FINE,
        fill=(25, 31, 42, 236),
        outline=(*accent_rgb, 96 if playing else 44),
        width=FINE,
    )
    for idx, (off, top, bot) in enumerate(bars):
        if playing:
            col = (*accent_rgb, 245) if idx in (1, 3) else (234, 240, 248, 225)
        else:
            col = (142, 152, 168, 185)
        draw.rounded_rectangle([(off - 2) * FINE, top * FINE, (off + 2) * FINE, bot * FINE], radius=2 * FINE, fill=col)
    return canvas.resize((w, h), Image.Resampling.LANCZOS)


def media_equalizer():
    _, _, w, h = EQ_BOX
    frames = [empty((w, h))]
    for accent_rgb, _, _ in (COOL_ACCENT, WARM_ACCENT):
        for idx, bars in enumerate(EQ_BARS):
            frames.append(draw_eq(bars, idx > 0, accent_rgb))
    return EQ_BOX, frames


def draw_header(source_text, playing, accent_hex):
    _, _, w, h = HEAD_BOX
    dot_canvas = Image.new("RGBA", (w * FINE, h * FINE), (0, 0, 0, 0))
    dot_col = (88, 228, 146, 255) if playing else (232, 176, 84, 235)
    ImageDraw.Draw(dot_canvas).ellipse([2 * FINE, 8 * FINE, 9 * FINE, 15 * FINE], fill=dot_col)
    img = dot_canvas.resize((w, h), Image.Resampling.LANCZOS)
    face = font(14, "Medium")
    draw = ImageDraw.Draw(img)
    x = 14.0
    for ch in source_text:
        draw.text((round(x), 17), ch, "#9aaac0", font=face, anchor="ls")
        x += face.getlength(ch) + 0.6
    status = "PLAYING" if playing else "PAUSED"
    label(img, status, 2, 39, 13, spacing=0.6, color=accent_hex if playing else "#98a4b4")
    return img


def media_header():
    _, _, w, h = HEAD_BOX
    frames = [empty((w, h))]
    for _, accent_hex, _ in (COOL_ACCENT, WARM_ACCENT):
        frames.extend([
            draw_header("CARPLAY", True, accent_hex),
            draw_header("CARPLAY", False, accent_hex),
            draw_header("ANDROID AUTO", True, accent_hex),
            draw_header("ANDROID AUTO", False, accent_hex),
        ])
    return HEAD_BOX, frames


def draw_button(box, kind, accent=COOL_ACCENT):
    _, _, w, h = box
    accent_rgb, _, center_fill = accent
    canvas = Image.new("RGBA", (w * FINE, h * FINE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    center = kind in ("pause", "play")
    draw.rounded_rectangle(
        [2, 2, w * FINE - 3, h * FINE - 3],
        radius=13 * FINE,
        fill=center_fill if center else (26, 33, 45, 218),
        outline=(*accent_rgb, 125) if center else (255, 255, 255, 36),
        width=FINE,
    )
    cx, cy = w * FINE // 2, h * FINE // 2
    col = (246, 250, 255, 255) if center else (208, 218, 232, 235)
    if kind == "prev":
        draw.rounded_rectangle([cx - 10 * FINE, cy - 7 * FINE, cx - 7 * FINE, cy + 7 * FINE], radius=FINE, fill=col)
        draw.polygon([(cx - 6 * FINE, cy), (cx + 3 * FINE, cy - 7 * FINE), (cx + 3 * FINE, cy + 7 * FINE)], fill=col)
        draw.polygon([(cx + 2 * FINE, cy), (cx + 11 * FINE, cy - 7 * FINE), (cx + 11 * FINE, cy + 7 * FINE)], fill=col)
    elif kind == "pause":
        draw.rounded_rectangle([cx - 7 * FINE, cy - 8 * FINE, cx - 2 * FINE, cy + 8 * FINE], radius=2 * FINE, fill=col)
        draw.rounded_rectangle([cx + 2 * FINE, cy - 8 * FINE, cx + 7 * FINE, cy + 8 * FINE], radius=2 * FINE, fill=col)
    elif kind == "play":
        draw.polygon([(cx - 6 * FINE, cy - 8 * FINE), (cx + 9 * FINE, cy), (cx - 6 * FINE, cy + 8 * FINE)], fill=col)
    else:
        draw.polygon([(cx - 11 * FINE, cy - 7 * FINE), (cx - 2 * FINE, cy), (cx - 11 * FINE, cy + 7 * FINE)], fill=col)
        draw.polygon([(cx - 3 * FINE, cy - 7 * FINE), (cx + 6 * FINE, cy), (cx - 3 * FINE, cy + 7 * FINE)], fill=col)
        draw.rounded_rectangle([cx + 7 * FINE, cy - 7 * FINE, cx + 10 * FINE, cy + 7 * FINE], radius=FINE, fill=col)
    return canvas.resize((w, h), Image.Resampling.LANCZOS)


def media_prev():
    _, _, w, h = PREV_BOX
    return PREV_BOX, [empty((w, h)), draw_button(PREV_BOX, "prev")]


def media_toggle():
    _, _, w, h = TOGGLE_BOX
    return TOGGLE_BOX, [
        empty((w, h)),
        draw_button(TOGGLE_BOX, "pause", COOL_ACCENT),
        draw_button(TOGGLE_BOX, "play", COOL_ACCENT),
        draw_button(TOGGLE_BOX, "pause", WARM_ACCENT),
        draw_button(TOGGLE_BOX, "play", WARM_ACCENT),
    ]


def media_next():
    _, _, w, h = NEXT_BOX
    return NEXT_BOX, [empty((w, h)), draw_button(NEXT_BOX, "next")]


MEDIA_CARD_LAYERS = (
    (218, 55062, rounded_cards),
    (219, 55066, media_equalizer),
    (220, 55077, media_header),
)
MEDIA_BUTTON_LAYERS = (
    (221, 55086, media_prev),
    (222, 55088, media_toggle),
    (223, 55093, media_next),
)
