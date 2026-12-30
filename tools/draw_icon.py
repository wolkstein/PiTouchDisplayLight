#!/usr/bin/env python3
"""Draws the app's pictures for the Home Assistant app store, standard library only.

    python3 tools/draw_icon.py

writes pi_touch_display_light/icon.png (256x256) and logo.png (500x200): shapes are drawn at four
times the size and averaged down. The same source gives the same bytes.

The standard library cannot set type, so the name in the logo was drawn once and is kept beside
this script as draw_icon_name.png: two lines in Montserrat Bold (SIL Open Font License), 44 px,
8 bits of coverage per pixel. To make it again, from the repository root:

    docker run --rm -i alpine:3.22 sh -c 'apk add -q python3 py3-pillow font-montserrat >&2 && python3 -' \
        > tools/draw_icon_name.png <<'END'
    import struct, sys, zlib
    from PIL import Image, ImageDraw, ImageFont
    font = ImageFont.truetype("/usr/share/fonts/montserrat/Montserrat-Bold.otf", 44)
    img = Image.new("L", (600, 200))
    for i, line in enumerate(("Pi Touch", "Display Light")):
        ImageDraw.Draw(img).text((10, 10 + 54 * i), line, fill=255, font=font)
    img = img.crop(img.getbbox())
    w, h = img.size
    raw = img.tobytes()
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    rows = b"".join(b"\0" + raw[y * w:(y + 1) * w] for y in range(h))   # filter 0, what read_name() reads
    sys.stdout.buffer.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 0, 0, 0, 0))
                            + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))
    END
"""
import math
import os
import struct
import zlib

S = 4   # supersampling
BG, CARD, TEXT, DIM, BLUE = 0x0f1318, 0x1a2029, 0xe6e9ee, 0x8b949e, 0x4a9eff
GREEN, ORANGE, TRACK, FRAME = 0x3fb950, 0xf0883e, 0x2a323d, 0x3a4350
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def canvas(w, h):
    return [[(0, 0, 0, 0)] * (w * S) for _ in range(h * S)]


def rgb(hexv, a=1.0):
    return ((hexv >> 16) & 255, (hexv >> 8) & 255, hexv & 255, a)


def over(dst, src):
    sr, sg, sb, sa = src
    dr, dg, db, da = dst
    a = sa + da * (1 - sa)
    if a <= 0:
        return (0, 0, 0, 0)
    f = lambda s, d: (s * sa + d * da * (1 - sa)) / a
    return (f(sr, dr), f(sg, dg), f(sb, db), a)


def rrect(c, x, y, w, h, r, col):
    """A rectangle with round corners."""
    x, y, w, h, r = [v * S for v in (x, y, w, h, r)]
    for py in range(max(0, int(y)), min(len(c), int(y + h) + 1)):
        for px in range(max(0, int(x)), min(len(c[0]), int(x + w) + 1)):
            cx, cy = px + .5, py + .5
            if not (x <= cx <= x + w and y <= cy <= y + h):
                continue
            dx = max(x + r - cx, 0, cx - (x + w - r))
            dy = max(y + r - cy, 0, cy - (y + h - r))
            if dx * dx + dy * dy <= r * r:
                c[py][px] = over(c[py][px], col)


def arc(c, cx, cy, r, width, a0, a1, col):
    """Part of a ring from a0 to a1 degrees (clockwise from the right) with round ends."""
    cx, cy, r, width = [v * S for v in (cx, cy, r, width)]
    ends = [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))) for a in (a0, a1)]
    for py in range(max(0, int(cy - r - width)), min(len(c), int(cy + r + width) + 1)):
        for px in range(max(0, int(cx - r - width)), min(len(c[0]), int(cx + r + width) + 1)):
            dx, dy = px + .5 - cx, py + .5 - cy
            a = math.degrees(math.atan2(dy, dx)) % 360
            ring = abs(math.hypot(dx, dy) - r) <= width / 2 and (a0 <= a <= a1 or a0 <= a + 360 <= a1)
            if ring or any(math.hypot(px + .5 - ex, py + .5 - ey) <= width / 2 for ex, ey in ends):
                c[py][px] = over(c[py][px], col)


def panel(c, x, y, w, h):
    """A portrait panel in the app's colours: frame, a gauge, a bar, two tiles, a footer row."""
    u = w / 100.0
    rrect(c, x, y, w, h, 12 * u, rgb(FRAME))
    rrect(c, x + 4 * u, y + 4 * u, w - 8 * u, h - 8 * u, 9 * u, rgb(BG))
    ix, iy, iw = x + 11 * u, y + 12 * u, w - 22 * u
    rrect(c, ix, iy, iw, 52 * u, 7 * u, rgb(CARD))                                      # gauge card
    arc(c, ix + iw / 2, iy + 33 * u, 20 * u, 7 * u, 150, 390, rgb(TRACK))
    arc(c, ix + iw / 2, iy + 33 * u, 20 * u, 7 * u, 150, 315, rgb(GREEN))
    by = iy + 59 * u                                                                    # bar
    rrect(c, ix, by, iw, 20 * u, 6 * u, rgb(CARD))
    rrect(c, ix + 7 * u, by + 7 * u, iw - 14 * u, 6 * u, 3 * u, rgb(TRACK))
    rrect(c, ix + 7 * u, by + 7 * u, (iw - 14 * u) * .62, 6 * u, 3 * u, rgb(ORANGE))
    ty, tw = by + 27 * u, (iw - 7 * u) / 2                                              # two tiles
    rrect(c, ix, ty, tw, 30 * u, 6 * u, rgb(BLUE))
    rrect(c, ix + tw + 7 * u, ty, tw, 30 * u, 6 * u, rgb(CARD))
    rrect(c, ix + 9 * u, ty + 12 * u, tw - 18 * u, 5 * u, 2.5 * u, rgb(BG, .55))
    rrect(c, ix + tw + 16 * u, ty + 12 * u, tw - 18 * u, 5 * u, 2.5 * u, rgb(DIM, .7))
    fy, fw = y + h - 30 * u, (iw - 10 * u) / 3                                          # footer
    for i in range(3):
        fx = ix + i * (fw + 5 * u)
        rrect(c, fx, fy, fw, 17 * u, 5 * u, rgb(BLUE))
        rrect(c, fx + 1.8 * u, fy + 1.8 * u, fw - 3.6 * u, 17 * u - 3.6 * u, 3.6 * u, rgb(CARD if i != 1 else BLUE))


def read_name():
    """Width, height and coverage rows of draw_icon_name.png (8 bit grey, filter 0 only)."""
    with open(os.path.join(ROOT, "tools", "draw_icon_name.png"), "rb") as f:
        data = f.read()
    pos, idat, w, h = 8, b"", 0, 0
    while pos < len(data):
        n, kind = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            w, h, depth, colour = struct.unpack_from(">IIBB", body)
            assert (depth, colour) == (8, 0), "the name must be 8 bit grey"
        elif kind == b"IDAT":
            idat += body
        pos += n + 12
    raw = zlib.decompress(idat)
    assert len(raw) == (w + 1) * h and not any(raw[::w + 1]), "the name must be written with filter 0"
    return w, h, [raw[y * (w + 1) + 1:(y + 1) * (w + 1)] for y in range(h)]


def text(c, x, y, rows, col):
    """Paints coverage rows, given at the final size, with their top left corner at x, y."""
    for j, row in enumerate(rows):
        for i, cov in enumerate(row):
            if cov:
                for py in range((y + j) * S, (y + j + 1) * S):
                    for px in range((x + i) * S, (x + i + 1) * S):
                        c[py][px] = over(c[py][px], rgb(col, cov / 255))


def save(c, name):
    h, w = len(c) // S, len(c[0]) // S
    rows = b""
    for y in range(h):
        row = bytearray([0])
        for x in range(w):
            r = g = b = a = 0.0
            for j in range(S):
                for i in range(S):
                    p = c[y * S + j][x * S + i]
                    r += p[0] * p[3]
                    g += p[1] * p[3]
                    b += p[2] * p[3]
                    a += p[3]
            row += bytes([round(r / a), round(g / a), round(b / a), round(255 * a / (S * S))] if a else [0, 0, 0, 0])
        rows += bytes(row)

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))

    with open(os.path.join(ROOT, "pi_touch_display_light", name), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def main():
    c = canvas(256, 256)
    panel(c, 60, 8, 136, 240)
    save(c, "icon.png")

    # The logo carries its own dark plate: the store shows it on a light or on a dark page.
    w, h, rows = read_name()
    pw, ph, gap = 96, 170, 28
    left = (500 - pw - gap - w) // 2
    c = canvas(500, 200)
    rrect(c, 0, 0, 500, 200, 20, rgb(BG))
    panel(c, left, (200 - ph) // 2, pw, ph)
    text(c, left + pw + gap, (200 - h) // 2, rows, TEXT)
    save(c, "logo.png")


if __name__ == "__main__":
    main()
