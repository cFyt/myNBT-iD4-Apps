# SPDX-License-Identifier: GPL-3.0-only
# generate the AirPlay icon for the iDrive Multimedia screen and the Apps Manager card
import io
import math
from pathlib import Path
import struct
import zlib

ICON_ID = 59100


def _png_chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def _encode_rgba_png(width, height, rgba):
    raw = bytearray()
    stride = width * 4
    for y in range(height):
        raw.append(0)
        raw.extend(rgba[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n"
            + _png_chunk(b"IHDR", ihdr)
            + _png_chunk(b"IDAT", zlib.compress(bytes(raw), 9))
            + _png_chunk(b"IEND", b""))


def _blend(buf, w, h, x, y, r, g, b, a):
    if x < 0 or y < 0 or x >= w or y >= h or a <= 0:
        return
    idx = (y * w + x) * 4
    sa = a / 255.0
    da = buf[idx + 3] / 255.0
    oa = sa + da * (1.0 - sa)
    if oa <= 0:
        return
    buf[idx]     = int((r * sa + buf[idx]     * da * (1.0 - sa)) / oa)
    buf[idx + 1] = int((g * sa + buf[idx + 1] * da * (1.0 - sa)) / oa)
    buf[idx + 2] = int((b * sa + buf[idx + 2] * da * (1.0 - sa)) / oa)
    buf[idx + 3] = int(oa * 255)


def _draw_airplay_glyph(buf, w, h, cx, cy, scale, stroke, accent):
    # Rounded screen rectangle + bottom triangle (classic AirPlay mirroring mark)
    rw, rh = int(116 * scale), int(78 * scale)
    x0, y0 = cx - rw // 2, cy - rh // 2 - int(12 * scale)
    x1, y1 = x0 + rw, y0 + rh
    rad = int(12 * scale)
    gap_half = int(28 * scale)
    for y in range(max(0, y0 - stroke - 2), min(h, y1 + stroke + 2)):
        for x in range(max(0, x0 - stroke - 2), min(w, x1 + stroke + 2)):
            if y > y1 - stroke - 2 and abs(x - cx) < gap_half:
                continue
            dx = max(x0 + rad - x, 0, x - (x1 - rad))
            dy = max(y0 + rad - y, 0, y - (y1 - rad))
            dist = math.hypot(dx, dy) - rad
            if abs(dist) <= stroke * 0.5 + 0.8:
                alpha = max(0.0, min(1.0, (stroke * 0.5 + 0.8 - abs(dist)) / 1.2))
                _blend(buf, w, h, x, y, *accent, int(alpha * 255))
    # Bottom upward triangle
    ty_top = y1 - int(14 * scale)
    ty_bot = y1 + int(28 * scale)
    half_base = int(34 * scale)
    for y in range(ty_top, ty_bot + 1):
        t = (y - ty_top) / max(1, ty_bot - ty_top)
        span = int(half_base * t)
        for x in range(cx - span, cx + span + 1):
            _blend(buf, w, h, x, y, *accent, 255)


def make_icon_png(size=200):
    buf = bytearray(size * size * 4)
    cx, cy = size // 2, size // 2
    rad = size // 2 - 6
    # Subtle dark BMW glass disc with orange-amber ring
    for y in range(size):
        for x in range(size):
            d = math.hypot(x - cx, y - cy)
            if d <= rad:
                shade = int(22 + 16 * max(0.0, 1.0 - (y / size)))
                _blend(buf, size, size, x, y, shade, shade + 4, shade + 10, 230)
            if abs(d - rad) <= 2.2:
                a = int(max(0.0, min(1.0, (2.2 - abs(d - rad)) / 1.2)) * 220)
                _blend(buf, size, size, x, y, 255, 118, 28, a)
    _draw_airplay_glyph(buf, size, size, cx, cy, size / 200.0, max(6, size // 22), (242, 246, 252))
    return _encode_rgba_png(size, size, buf)


def frames():
    return [(ICON_ID, make_icon_png(200))]


def make_manager_card(target):
    w, h = 800, 300
    buf = bytearray(w * h * 4)
    for y in range(h):
        for x in range(w):
            idx = (y * w + x) * 4
            g = y / h
            buf[idx]     = int(14 + 14 * (1.0 - g))
            buf[idx + 1] = int(17 + 16 * (1.0 - g))
            buf[idx + 2] = int(24 + 22 * (1.0 - g))
            buf[idx + 3] = 255
    # Orange BMW iDrive accent bar along top edge
    for y in range(4):
        for x in range(w):
            _blend(buf, w, h, x, y, 255, 118, 28, 255)
    # Concentric wireless rings on right side
    cx, cy = 580, 152
    for radius, alpha in ((112, 40), (88, 65), (64, 90)):
        for y in range(h):
            for x in range(w):
                d = abs(math.hypot(x - cx, y - cy) - radius)
                if d < 1.8:
                    _blend(buf, w, h, x, y, 255, 130, 42, int(alpha * (1.8 - d) / 1.8))
    _draw_airplay_glyph(buf, w, h, cx, cy, 1.05, 9, (240, 245, 255))
    # Left panel menu mock bars (Multimedia -> AirPlay)
    for row, (ry, rw, col) in enumerate(((62, 280, (255, 118, 28)), (118, 320, (52, 62, 78)),
                                         (164, 290, (44, 52, 66)), (210, 240, (44, 52, 66)))):
        for y in range(ry, ry + (28 if row == 0 else 24)):
            for x in range(64, 64 + rw):
                _blend(buf, w, h, x, y, *col, 220 if row == 0 else 190)
    Path(target).write_bytes(_encode_rgba_png(w, h, buf))


if __name__ == "__main__":
    make_manager_card(Path(__file__).resolve().parents[3] / "docs/images/airplay.png")
