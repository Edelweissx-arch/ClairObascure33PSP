#!/usr/bin/env python3
# ============================================================================
# generate_art.py — чиби пиксель-арт с обводкой, как в референсе.
#
# ЧТО ДЕЛАЕТ:
#   Голова — эллипс (не прямоугольник). Пропорция чиби 1:2 — голова занимает
#   половину спрайта. Волосы с бликами и тенью, глаза с бликом, чёрная
#   обводка по всему силуэту. Генерирует PNG и src/graphics/sprite_data.h.
#
# КАК ПОЛЬЗОВАТЬСЯ:
#   python tools\generate_art.py
#
# ЗАВИСИМОСТИ: только стандартная библиотека Python 3.8+.
# ============================================================================

import argparse
import struct
import zlib
from pathlib import Path

PNG_SIG = b"\x89PNG\r\n\x1a\n"
CW = 32
CH = 44
COLS = 16
ROWS = 5
OUTLINE = (12, 10, 16, 255)

# Палитры по референсам оригинала
CHARS = {
    "maelle": {
        "hair":  (0x8B, 0x45, 0x26), "hair_d": (0x5E, 0x2C, 0x16),
        "hair_l":(0xB8, 0x6A, 0x3E),
        "skin":  (0xF2, 0xCB, 0xA4), "skin_d": (0xD0, 0xA2, 0x7C),
        "eye":   (0x4A, 0x6B, 0x8A),
        "coat":  (0x4A, 0x3A, 0x6B), "coat_d": (0x30, 0x24, 0x4A),
        "trim":  (0xC9, 0xA2, 0x27), "accent": (0x9A, 0x7A, 0xC0),
        "legs":  (0x35, 0x35, 0x3E), "boots":  (0x1C, 0x1C, 0x24),
        "weap":  (0xD4, 0xAF, 0x37), "metal":  (0xB8, 0xB8, 0xC0),
        "style": "ponytail",
    },
    "gustave": {
        "hair":  (0x2A, 0x20, 0x18), "hair_d": (0x16, 0x10, 0x0A),
        "hair_l":(0x46, 0x38, 0x2A),
        "skin":  (0xD4, 0xA5, 0x74), "skin_d": (0xA8, 0x80, 0x55),
        "eye":   (0x3A, 0x4A, 0x5A),
        "coat":  (0x2A, 0x2A, 0x2E), "coat_d": (0x16, 0x16, 0x1A),
        "trim":  (0xC9, 0xA2, 0x27), "accent": (0x8C, 0x97, 0xA3),
        "legs":  (0x22, 0x22, 0x26), "boots":  (0x10, 0x10, 0x14),
        "weap":  (0x8C, 0x97, 0xA3), "metal":  (0xB0, 0x8D, 0x57),
        "style": "beard",
    },
    "lune": {
        "hair":  (0x16, 0x14, 0x1C), "hair_d": (0x0A, 0x08, 0x10),
        "hair_l":(0x32, 0x2E, 0x40),
        "skin":  (0x8B, 0x6F, 0x47), "skin_d": (0x66, 0x50, 0x30),
        "eye":   (0x3C, 0xB3, 0xE4),
        "coat":  (0x24, 0x3B, 0x5A), "coat_d": (0x14, 0x24, 0x3C),
        "trim":  (0x3C, 0xB3, 0xE4), "accent": (0xE4, 0xB3, 0x3C),
        "legs":  (0x1A, 0x1A, 0x24), "boots":  (0x8B, 0x6F, 0x47),
        "weap":  (0x3C, 0xB3, 0xE4), "metal":  (0xE4, 0xB3, 0x3C),
        "style": "long",
    },
    "sciel": {
        "hair":  (0x2A, 0x1C, 0x14), "hair_d": (0x16, 0x0E, 0x08),
        "hair_l":(0x48, 0x34, 0x24),
        "skin":  (0xA8, 0x80, 0x60), "skin_d": (0x80, 0x5E, 0x44),
        "eye":   (0x4A, 0x6B, 0x5A),
        "coat":  (0x1A, 0x1A, 0x1E), "coat_d": (0x0C, 0x0C, 0x10),
        "trim":  (0xC9, 0xA2, 0x27), "accent": (0xD8, 0xD2, 0xC4),
        "legs":  (0x1A, 0x1A, 0x1E), "boots":  (0x10, 0x10, 0x14),
        "weap":  (0xC0, 0xB8, 0xD8), "metal":  (0x4A, 0x3A, 0x28),
        "style": "bun",
    },
    "verso": {
        "hair":  (0x24, 0x1C, 0x18), "hair_d": (0x12, 0x0C, 0x08),
        "hair_l":(0x3E, 0x32, 0x28),
        "skin":  (0xE8, 0xC3, 0x9E), "skin_d": (0xC0, 0x9C, 0x78),
        "eye":   (0x5A, 0x6B, 0x7A),
        "coat":  (0x22, 0x22, 0x26), "coat_d": (0x10, 0x10, 0x14),
        "trim":  (0xC9, 0xA2, 0x27), "accent": (0x6B, 0x4A, 0x8A),
        "legs":  (0x18, 0x18, 0x1C), "boots":  (0x10, 0x10, 0x14),
        "weap":  (0xD8, 0xD2, 0xC4), "metal":  (0xB8, 0xB8, 0xC0),
        "style": "streak",
    },
    "monoco": {
        "hair":  (0xC8, 0xC0, 0xB0), "hair_d": (0x96, 0x8E, 0x80),
        "hair_l":(0xE8, 0xE4, 0xDC),
        "skin":  (0x3A, 0x30, 0x28), "skin_d": (0x22, 0x1C, 0x16),
        "eye":   (0xC9, 0xA2, 0x27),
        "coat":  (0x2A, 0x24, 0x18), "coat_d": (0x18, 0x14, 0x0C),
        "trim":  (0x8A, 0x62, 0x36), "accent": (0xB0, 0x8D, 0x57),
        "legs":  (0x6A, 0x5A, 0x42), "boots":  (0x2A, 0x24, 0x18),
        "weap":  (0x4A, 0x3A, 0x28), "metal":  (0xB0, 0x8D, 0x57),
        "style": "fur",
    },
}

ORDER = ["maelle", "gustave", "lune", "sciel", "verso", "monoco"]


def chunk(tag, data):
    return (struct.pack(">I", len(data)) + tag + data +
            struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def write_png(path, w, h, buf):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw.extend(buf[y * w * 4:(y + 1) * w * 4])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    blob = (PNG_SIG + chunk(b"IHDR", ihdr) +
            chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(blob)


def rgba(c, a=255):
    return (c[0], c[1], c[2], a)


def mix(c, d):
    return (max(0, min(255, c[0] + d)),
            max(0, min(255, c[1] + d)),
            max(0, min(255, c[2] + d)))


class Canvas:
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w = w
        self.h = h
        self.buf = bytearray(bytes(fill) * (w * h))

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            o = (y * self.w + x) * 4
            return tuple(self.buf[o:o + 4])
        return (0, 0, 0, 0)

    def px(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            o = (y * self.w + x) * 4
            self.buf[o:o + 4] = bytes(c)

    def rect(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w):
                self.px(x + i, y + j, c)

    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                dx = (x - cx) / float(rx)
                dy = (y - cy) / float(ry)
                if dx * dx + dy * dy <= 1.02:
                    self.px(x, y, c)

    def outline(self, color=OUTLINE):
        snap = bytes(self.buf)
        w, h = self.w, self.h
        for y in range(h):
            for x in range(w):
                o = (y * w + x) * 4
                if snap[o + 3] != 0:
                    continue
                hit = False
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h:
                        no = (ny * w + nx) * 4
                        if snap[no + 3] != 0:
                            hit = True
                            break
                if hit:
                    self.buf[o:o + 4] = bytes(color)

    def blit(self, other, ox, oy):
        for y in range(other.h):
            for x in range(other.w):
                c = other.get(x, y)
                if c[3] != 0:
                    self.px(ox + x, oy + y, c)

    def save(self, path):
        write_png(path, self.w, self.h, self.buf)


def draw_eyes(cv, p, direction):
    if direction == 3:
        return
    eye = rgba(p["eye"])
    dark = rgba(mix(p["eye"], -70))
    white = (245, 245, 245, 255)
    if direction == 0:
        xs = [11, 18]
    elif direction == 1:
        xs = [9, 15]
    else:
        xs = [14, 20]
    for x in xs:
        cv.rect(x, 15, 3, 4, dark)
        cv.rect(x, 16, 3, 3, eye)
        cv.px(x, 16, white)
        cv.px(x + 2, 18, rgba(mix(p["eye"], -40)))


def draw_hair(cv, p, direction):
    hair = rgba(p["hair"])
    hd = rgba(p["hair_d"])
    hl = rgba(p["hair_l"])
    style = p["style"]

    cv.ellipse(15, 12, 10, 10, hair)
    cv.ellipse(15, 10, 9, 7, hair)

    if direction != 3:
        cv.ellipse(15, 16, 7, 7, rgba(p["skin"]))
        cv.rect(9, 20, 13, 3, rgba(p["skin"]))
        cv.ellipse(15, 15, 7, 6, rgba(p["skin"]))
        cv.rect(8, 12, 15, 3, hair)
        cv.rect(9, 11, 13, 2, hair)
        cv.px(11, 12, hl)
        cv.px(12, 11, hl)
        cv.px(13, 11, hl)
        cv.rect(8, 13, 2, 7, hair)
        cv.rect(21, 13, 2, 7, hair)
        cv.rect(9, 22, 13, 1, rgba(p["skin_d"]))
    else:
        cv.ellipse(15, 14, 9, 9, hair)
        cv.rect(7, 12, 17, 8, hair)

    cv.rect(10, 4, 5, 1, hl)
    cv.rect(9, 5, 3, 1, hl)
    cv.rect(20, 6, 2, 4, hd)
    cv.rect(7, 8, 1, 6, hd)

    if style == "ponytail":
        cv.ellipse(25, 14, 3, 6, hair)
        cv.ellipse(26, 20, 2, 4, hair)
        cv.px(24, 11, hl)
        cv.px(25, 12, hl)
        cv.rect(27, 18, 1, 5, hd)
    elif style == "long":
        cv.rect(5, 12, 3, 16, hair)
        cv.rect(23, 12, 3, 16, hair)
        cv.rect(5, 26, 3, 2, hd)
        cv.rect(23, 26, 3, 2, hd)
        cv.px(6, 14, hl)
        cv.px(6, 16, hl)
    elif style == "beard":
        if direction != 3:
            cv.rect(10, 20, 11, 3, hair)
            cv.rect(11, 23, 9, 1, hd)
            cv.rect(9, 17, 2, 4, hair)
            cv.rect(20, 17, 2, 4, hair)
    elif style == "bun":
        cv.ellipse(15, 3, 4, 3, hair)
        cv.px(14, 2, hl)
        cv.rect(12, 5, 7, 1, hd)
    elif style == "streak":
        cv.rect(12, 3, 3, 9, (238, 234, 226, 255))
        cv.rect(12, 12, 2, 3, (238, 234, 226, 255))
        cv.px(13, 4, (255, 255, 255, 255))
    elif style == "fur":
        for i in range(9):
            x = 7 + i * 2
            cv.px(x, 2 + (i % 2), hl)
            cv.px(x, 21 - (i % 2), hd)
        cv.rect(6, 10, 1, 8, hl)
        cv.rect(24, 10, 1, 8, hd)


def draw_body(cv, p, direction, frame):
    coat = rgba(p["coat"])
    cd = rgba(p["coat_d"])
    trim = rgba(p["trim"])
    acc = rgba(p["accent"])
    skin = rgba(p["skin"])
    bob = 1 if frame == 1 else 0

    cv.rect(11, 23 + bob, 9, 2, skin)
    cv.ellipse(15, 29 + bob, 6, 5, coat)
    cv.rect(9, 27 + bob, 13, 7, coat)
    cv.rect(9, 33 + bob, 13, 1, cd)
    cv.rect(10, 26 + bob, 11, 1, trim)

    if p["style"] == "streak":
        cv.rect(9, 30 + bob, 13, 2, acc)
    elif p["style"] == "ponytail":
        cv.rect(13, 27 + bob, 5, 5, acc)
        cv.rect(14, 28 + bob, 3, 1, trim)
    elif p["style"] == "beard":
        cv.rect(10, 29 + bob, 11, 1, trim)
        cv.rect(10, 32 + bob, 11, 1, trim)
    elif p["style"] == "fur":
        cv.rect(12, 27 + bob, 7, 6, rgba(p["trim"]))
        cv.rect(13, 28 + bob, 5, 1, trim)
    else:
        cv.rect(14, 27 + bob, 3, 6, trim)

    cv.rect(7, 28 + bob, 2, 5, coat)
    cv.rect(22, 28 + bob, 2, 5, coat)
    cv.rect(7, 33 + bob, 2, 2, skin)
    cv.rect(22, 33 + bob, 2, 2, skin)

    la = 1 if frame == 1 else 0
    lb = 0 if frame == 1 else 1
    cv.rect(11, 34 + la, 3, 5 - la, rgba(p["legs"]))
    cv.rect(17, 34 + lb, 3, 5 - lb, rgba(p["legs"]))
    cv.rect(10, 38 + la, 4, 2, rgba(p["boots"]))
    cv.rect(17, 38 + lb, 4, 2, rgba(p["boots"]))


def draw_weapon(cv, name, p, direction, frame):
    sway = 1 if frame == 1 else 0
    left = (direction == 1)
    bx = 3 if left else 26
    w = rgba(p["weap"])
    m = rgba(p["metal"])
    t = rgba(p["trim"])

    if name == "maelle":
        cv.rect(bx, 14 + sway, 1, 22, w)
        cv.rect(bx - 2, 32 + sway, 5, 1, t)
        cv.rect(bx - 1, 33 + sway, 3, 2, t)
    elif name == "gustave":
        cv.rect(4, 28 + sway, 4, 8, m)
        cv.rect(4, 30 + sway, 4, 1, mix(m, -50) + (255,))
        cv.rect(4, 33 + sway, 4, 1, mix(m, -50) + (255,))
        cv.rect(24, 30 + sway, 4, 2, w)
        cv.rect(26, 28 + sway, 2, 2, w)
    elif name == "lune":
        cv.rect(3, 20 + sway, 3, 3, rgba(p["trim"]))
        cv.rect(26, 23 - sway, 3, 3, rgba(p["accent"]))
        cv.rect(5, 34 - sway, 2, 2, rgba(p["accent"]))
        cv.rect(25, 36 + sway, 2, 2, rgba(p["trim"]))
    elif name == "sciel":
        cv.rect(bx, 8 + sway, 2, 30, m)
        if left:
            cv.rect(bx - 6, 8 + sway, 8, 2, w)
            cv.rect(bx - 6, 10 + sway, 3, 2, w)
            cv.rect(bx - 4, 12 + sway, 2, 2, w)
        else:
            cv.rect(bx, 8 + sway, 8, 2, w)
            cv.rect(bx + 5, 10 + sway, 3, 2, w)
            cv.rect(bx + 4, 12 + sway, 2, 2, w)
    elif name == "verso":
        cv.rect(bx, 16 + sway, 2, 20, w)
        cv.rect(bx - 2, 33 + sway, 6, 1, t)
        cv.rect(bx, 34 + sway, 2, 2, t)
    elif name == "monoco":
        cv.rect(bx, 6 + sway, 2, 32, w)
        cv.rect(bx - 3, 6 + sway, 7, 2, w)
        cv.rect(bx - 3, 8 + sway, 1, 3, t)
        cv.rect(bx - 6, 11 + sway, 7, 6, m)
        cv.rect(bx - 6, 17 + sway, 7, 1, mix(m, -50) + (255,))
        cv.rect(bx - 4, 18 + sway, 3, 2, mix(m, -70) + (255,))


def draw_back_extra(cv, name, p):
    if name == "monoco":
        cv.rect(11, 26, 9, 10, rgba((0x8A, 0x36, 0x26)))
        cv.rect(12, 27, 7, 8, rgba((0x36, 0x6B, 0x45)))
        cv.rect(13, 29, 5, 1, rgba(p["trim"]))
        cv.rect(13, 31, 5, 1, rgba(p["trim"]))


def render_cell(name, direction, frame):
    cv = Canvas(CW, CH)
    p = CHARS[name]
    cv.rect(10, 40, 12, 2, (0, 0, 0, 60))
    draw_body(cv, p, direction, frame)
    draw_hair(cv, p, direction)
    draw_eyes(cv, p, direction)
    if direction == 3:
        draw_back_extra(cv, name, p)
    draw_weapon(cv, name, p, direction, frame)
    cv.outline()
    return cv


def scale(cv, k):
    out = Canvas(cv.w * k, cv.h * k)
    for y in range(cv.h):
        for x in range(cv.w):
            out.rect(x * k, y * k, k, k, cv.get(x, y))
    return out


def build(root, srcdir):
    cells = []
    atlas = Canvas(COLS * CW, ROWS * CH)
    prev = Canvas(6 * 4 * 64, 2 * 88, (16, 16, 22, 255))

    for ci, name in enumerate(ORDER):
        for d in range(4):
            for f in range(2):
                cv = render_cell(name, d, f)
                idx = (ci * 4 + d) * 2 + f
                cells.append(cv)
                atlas.blit(cv, (idx % COLS) * CW, (idx // COLS) * CH)
                prev.blit(scale(cv, 2), (ci * 4 + d) * 64, f * 88)
        scale(render_cell(name, 0, 0), 8).save(
            root / "sprites" / (name + "_big.png"))
        scale(render_cell(name, 3, 0), 8).save(
            root / "sprites" / (name + "_back.png"))
        print("  " + name)

    atlas.save(root / "sprites" / "atlas_characters.png")
    prev.save(root / "sprites" / "preview_characters.png")

    lines = ["/* Generated by tools/generate_art.py. Do not edit. */",
             "#ifndef CO_SPRITE_DATA_H",
             "#define CO_SPRITE_DATA_H",
             "#define SPRITE_DATA_CELLS 48",
             "#define SPRITE_DATA_W 32",
             "#define SPRITE_DATA_H 44",
             "static const unsigned int sprite_cell_pixels[48][1408] = {"]
    for cv in cells:
        words = struct.unpack("<%dI" % (CW * CH), bytes(cv.buf))
        lines.append("{")
        for i in range(0, len(words), 12):
            part = ",".join("0x%08X" % x for x in words[i:i + 12])
            lines.append(part + ("," if i + 12 < len(words) else ""))
        lines.append("},")
    lines.append("};")
    lines.append("#endif")
    out = Path(srcdir) / "graphics" / "sprite_data.h"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("  wrote " + str(out))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="assets")
    ap.add_argument("--src", default="src")
    a = ap.parse_args()
    print("Drawing chibi sprites...")
    build(Path(a.out), a.src)
    print("Done.")


if __name__ == "__main__":
    main()#!/usr/bin/env python3
# ============================================================================
# generate_art.py — чиби-спрайты с явной попиксельной картой.
#
# ЧТО ДЕЛАЕТ:
#   Спрайт задан картой символов: каждый символ = один пиксель.
#   Обводка K прописана вручную, лицо читаемое, причёски разные.
#   Генерирует PNG-превью и src/graphics/sprite_data.h для игры.
#
# КАК ПОЛЬЗОВАТЬСЯ:
#   python tools\generate_art.py
#
# ЗАВИСИМОСТИ: только стандартная библиотека Python 3.8+.
# ============================================================================

import argparse
import struct
import zlib
from pathlib import Path

SIG = b"\x89PNG\r\n\x1a\n"
CW, CH = 32, 44
COLS, ROWS = 16, 5
OY = 4

# Базовая карта: K обводка, H волосы, L блик, D тень волос,
# S кожа, s тень кожи, E контур глаза, I радужка, W блик глаза,
# C одежда, T отделка, A акцент, P штаны, B обувь
BASE = [
    "..........KKKKKKKK..............",
    "........KKHHHHHHKK..............",
    ".......KHHHHHHHHHHK.............",
    "......KHHLLHHHHHHHHK............",
    "......KHLLHHHHHHHHHK............",
    "......KHHHKKKKKKKKHHHK..........",
    "......KHHKSSSSSSSSKHHK..........",
    "......KHKSSSSSSSSSSKHK..........",
    "......KHKSEESSSSEESKHK..........",
    "......KHKSIWSSSSWISKHK..........",
    "......KHKSSSSSSSSSSKHK..........",
    "......KHKSSSSssSSSSKHK..........",
    ".......KKSSSSSSSSSSKK...........",
    "........KSSSSSSSSSSK............",
    ".........KKSSSSSSKK.............",
    "...........KSSSSK...............",
    "..........KTTTTTTK..............",
    ".........KCCTTTTCCK.............",
    "........KCCCAAAACCCK............",
    ".......KSCCCAAAACCCSK...........",
    ".......KSCCCCAACCCCSK...........",
    ".......KsCCCCCCCCCCsK...........",
    "........KCCCCCCCCCCK............",
    "........KCCTTTTTTCCK............",
    "........KCCCCCCCCCCK............",
    ".........KCCCCCCCCK.............",
    ".........KPPPKKPPPK.............",
    ".........KPPK..KPPK.............",
    ".........KPPK..KPPK.............",
    ".........KPPK..KPPK.............",
    ".........KBBK..KBBK.............",
    ".........KBBK..KBBK.............",
    "..........KKK..KKK..............",
]

PAL = {
    "maelle": {
        'K': (18, 14, 20), 'H': (139, 69, 38), 'L': (184, 106, 62),
        'D': (94, 44, 22), 'S': (242, 203, 164), 's': (208, 162, 124),
        'E': (40, 28, 24), 'I': (74, 107, 138), 'W': (250, 250, 250),
        'C': (74, 58, 107), 'T': (201, 162, 39), 'A': (154, 122, 192),
        'P': (53, 53, 62), 'B': (28, 28, 36),
        'M': (212, 175, 55), 'X': (201, 162, 39),
    },
    "gustave": {
        'K': (14, 12, 16), 'H': (42, 32, 24), 'L': (70, 56, 42),
        'D': (22, 16, 10), 'S': (212, 165, 116), 's': (168, 128, 85),
        'E': (26, 20, 16), 'I': (58, 74, 90), 'W': (245, 245, 245),
        'C': (42, 42, 46), 'T': (201, 162, 39), 'A': (60, 60, 66),
        'P': (34, 34, 38), 'B': (16, 16, 20),
        'M': (176, 141, 87), 'X': (140, 151, 163),
    },
    "lune": {
        'K': (12, 10, 16), 'H': (22, 20, 28), 'L': (50, 46, 64),
        'D': (10, 8, 16), 'S': (139, 111, 71), 's': (102, 80, 48),
        'E': (16, 12, 8), 'I': (60, 179, 228), 'W': (245, 245, 245),
        'C': (36, 59, 90), 'T': (228, 179, 60), 'A': (60, 179, 228),
        'P': (26, 26, 36), 'B': (139, 111, 71),
        'M': (228, 179, 60), 'X': (60, 179, 228),
    },
    "sciel": {
        'K': (12, 10, 12), 'H': (42, 28, 20), 'L': (72, 52, 36),
        'D': (22, 14, 8), 'S': (168, 128, 96), 's': (128, 94, 68),
        'E': (20, 14, 10), 'I': (74, 107, 90), 'W': (245, 245, 245),
        'C': (26, 26, 30), 'T': (201, 162, 39), 'A': (46, 46, 52),
        'P': (26, 26, 30), 'B': (16, 16, 20),
        'M': (74, 58, 40), 'X': (192, 184, 216),
    },
    "verso": {
        'K': (12, 10, 14), 'H': (36, 28, 24), 'L': (62, 50, 40),
        'D': (18, 12, 8), 'S': (232, 195, 158), 's': (192, 156, 120),
        'E': (26, 20, 16), 'I': (90, 107, 122), 'W': (250, 250, 250),
        'C': (34, 34, 38), 'T': (201, 162, 39), 'A': (107, 74, 138),
        'P': (24, 24, 28), 'B': (16, 16, 20),
        'M': (216, 210, 196), 'X': (201, 162, 39),
    },
    "monoco": {
        'K': (14, 12, 12), 'H': (200, 192, 176), 'L': (232, 228, 220),
        'D': (150, 142, 128), 'S': (58, 48, 40), 's': (34, 28, 22),
        'E': (16, 12, 8), 'I': (201, 162, 39), 'W': (240, 240, 240),
        'C': (42, 36, 24), 'T': (138, 98, 54), 'A': (58, 52, 36),
        'P': (106, 90, 66), 'B': (42, 36, 24),
        'M': (176, 141, 87), 'X': (74, 58, 40),
    },
}

ORDER = ["maelle", "gustave", "lune", "sciel", "verso", "monoco"]


def put(g, x, y, ch):
    if 0 <= y < len(g) and 0 <= x < len(g[y]):
        g[y][x] = ch


def box(g, x, y, w, h, ch):
    for j in range(h):
        for i in range(w):
            put(g, x + i, y + j, ch)


def hair_pass(g, name):
    if name == "maelle":
        box(g, 21, 4, 4, 1, 'K')
        box(g, 21, 5, 1, 9, 'K')
        box(g, 24, 5, 1, 9, 'K')
        box(g, 22, 5, 2, 9, 'H')
        put(g, 22, 6, 'L')
        put(g, 22, 7, 'L')
        box(g, 22, 12, 2, 2, 'D')
        box(g, 21, 14, 4, 1, 'K')
    elif name == "lune":
        box(g, 4, 5, 1, 15, 'K')
        box(g, 7, 5, 1, 15, 'K')
        box(g, 5, 5, 2, 15, 'H')
        box(g, 21, 5, 1, 15, 'K')
        box(g, 24, 5, 1, 15, 'K')
        box(g, 22, 5, 2, 15, 'H')
        put(g, 5, 7, 'L')
        put(g, 5, 9, 'L')
        box(g, 5, 18, 2, 2, 'D')
        box(g, 22, 18, 2, 2, 'D')
        box(g, 4, 20, 4, 1, 'K')
        box(g, 21, 20, 4, 1, 'K')
    elif name == "gustave":
        box(g, 8, 11, 13, 1, 'H')
        box(g, 9, 12, 11, 2, 'H')
        box(g, 10, 14, 9, 1, 'D')
        put(g, 12, 12, 'D')
        put(g, 16, 12, 'D')
        box(g, 7, 8, 1, 4, 'H')
        box(g, 21, 8, 1, 4, 'H')
    elif name == "sciel":
        box(g, 11, 0, 8, 1, 'K')
        box(g, 10, 1, 1, 2, 'K')
        box(g, 19, 1, 1, 2, 'K')
        box(g, 11, 1, 8, 2, 'H')
        put(g, 12, 1, 'L')
        put(g, 13, 1, 'L')
    elif name == "verso":
        box(g, 11, 1, 3, 1, 'K')
        box(g, 11, 2, 3, 5, 'W')
        box(g, 11, 7, 2, 2, 'W')
        put(g, 12, 2, 'W')
    elif name == "monoco":
        for i in range(7):
            put(g, 8 + i * 2, 0, 'K')
            put(g, 8 + i * 2, 1, 'L')
        box(g, 6, 6, 1, 8, 'L')
        box(g, 22, 6, 1, 8, 'D')
        box(g, 9, 6, 11, 1, 'D')


def torso_pass(g, name):
    if name == "gustave":
        box(g, 9, 19, 11, 1, 'A')
        box(g, 9, 22, 11, 1, 'A')
        box(g, 10, 23, 9, 1, 'T')
        box(g, 7, 19, 2, 4, 'M')
        box(g, 7, 23, 2, 1, 'K')
    elif name == "verso":
        box(g, 8, 21, 12, 2, 'A')
        box(g, 9, 23, 10, 1, 'T')
    elif name == "sciel":
        box(g, 13, 18, 3, 6, 'T')
        box(g, 9, 23, 11, 1, 'T')
    elif name == "lune":
        box(g, 13, 18, 3, 5, 'T')
        box(g, 10, 23, 9, 1, 'A')
    elif name == "monoco":
        box(g, 11, 18, 7, 6, 'T')
        box(g, 12, 19, 5, 1, 'A')
        box(g, 12, 21, 5, 1, 'A')


def weapon_pass(g, name, left):
    bx = 2 if left else 26
    if name == "maelle":
        box(g, bx, 12, 1, 20, 'M')
        box(g, bx - 2, 29, 5, 1, 'X')
        box(g, bx - 1, 30, 3, 2, 'X')
    elif name == "gustave":
        box(g, 3, 19, 4, 8, 'M')
        box(g, 3, 21, 4, 1, 'K')
        box(g, 3, 24, 4, 1, 'K')
        box(g, 25, 21, 4, 2, 'X')
        box(g, 27, 19, 2, 2, 'X')
    elif name == "lune":
        box(g, 2, 14, 3, 3, 'X')
        box(g, 27, 17, 3, 3, 'M')
        box(g, 4, 27, 2, 2, 'M')
        box(g, 26, 29, 2, 2, 'X')
    elif name == "sciel":
        box(g, bx, 4, 2, 28, 'M')
        if left:
            box(g, bx - 6, 4, 8, 2, 'X')
            box(g, bx - 6, 6, 3, 2, 'X')
        else:
            box(g, bx, 4, 8, 2, 'X')
            box(g, bx + 5, 6, 3, 2, 'X')
    elif name == "verso":
        box(g, bx, 14, 2, 18, 'M')
        box(g, bx - 2, 30, 6, 1, 'X')
        box(g, bx, 31, 2, 2, 'X')
    elif name == "monoco":
        box(g, bx, 3, 2, 30, 'X')
        box(g, bx - 3, 3, 7, 2, 'X')
        box(g, bx - 3, 5, 1, 3, 'T')
        box(g, bx - 6, 8, 7, 6, 'M')
        box(g, bx - 6, 14, 7, 1, 'K')
        box(g, bx - 4, 15, 3, 2, 'K')


def make_grid(name, direction, frame):
    g = [list(r) for r in BASE]
    hair_pass(g, name)
    torso_pass(g, name)

    if direction == 3:
        for y in range(len(g)):
            for x in range(len(g[y])):
                if g[y][x] in ('S', 's', 'E', 'I', 'W'):
                    g[y][x] = 'H' if g[y][x] != 's' else 'D'
        if name == "monoco":
            box(g, 11, 18, 8, 9, 'K')
            box(g, 12, 19, 6, 7, 'T')
            box(g, 13, 20, 4, 1, 'A')
            box(g, 13, 22, 4, 1, 'A')
    elif direction in (1, 2):
        shift = -2 if direction == 1 else 2
        for y in (8, 9):
            row = g[y]
            old = [(x, row[x]) for x in range(len(row))
                   if row[x] in ('E', 'I', 'W')]
            for x, _ in old:
                row[x] = 'S'
            for x, ch in old:
                put(g, x + shift, y, ch)
        if direction == 1:
            box(g, 19, 6, 3, 7, 'H')
        else:
            box(g, 7, 6, 3, 7, 'H')

    if frame == 1:
        for y in range(26, 32):
            for x in range(9, 14):
                if y + 1 < len(g):
                    g[y + 1][x] = BASE[y][x] if x < len(BASE[y]) else '.'
        for y in range(26, 32):
            for x in range(9, 14):
                g[y][x] = '.'
        box(g, 9, 27, 4, 5, 'P')
        box(g, 9, 31, 4, 2, 'B')

    weapon_pass(g, name, direction == 1)
    return g


def chunk(tag, data):
    return (struct.pack(">I", len(data)) + tag + data +
            struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def write_png(path, w, h, buf):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw.extend(buf[y * w * 4:(y + 1) * w * 4])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    blob = (SIG + chunk(b"IHDR", ihdr) +
            chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(blob)


class Img:
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w, self.h = w, h
        self.buf = bytearray(bytes(fill) * (w * h))

    def px(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            o = (y * self.w + x) * 4
            self.buf[o:o + 4] = bytes(c)

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            o = (y * self.w + x) * 4
            return tuple(self.buf[o:o + 4])
        return (0, 0, 0, 0)

    def rect(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w):
                self.px(x + i, y + j, c)

    def blit(self, o, ox, oy):
        for y in range(o.h):
            for x in range(o.w):
                c = o.get(x, y)
                if c[3]:
                    self.px(ox + x, oy + y, c)

    def save(self, p):
        write_png(p, self.w, self.h, self.buf)


def render(name, direction, frame):
    img = Img(CW, CH)
    pal = PAL[name]
    g = make_grid(name, direction, frame)
    img.rect(10, 38, 12, 2, (0, 0, 0, 55))
    for y, row in enumerate(g):
        for x, ch in enumerate(row):
            if ch == '.' or ch == ' ':
                continue
            c = pal.get(ch)
            if c:
                img.px(x, y + OY, (c[0], c[1], c[2], 255))
    return img


def scale(img, k):
    out = Img(img.w * k, img.h * k)
    for y in range(img.h):
        for x in range(img.w):
            out.rect(x * k, y * k, k, k, img.get(x, y))
    return out


def build(root, src):
    cells = []
    atlas = Img(COLS * CW, ROWS * CH)
    prev = Img(6 * 4 * 64, 2 * 88, (18, 18, 24, 255))
    for ci, name in enumerate(ORDER):
        for d in range(4):
            for f in range(2):
                im = render(name, d, f)
                idx = (ci * 4 + d) * 2 + f
                cells.append(im)
                atlas.blit(im, (idx % COLS) * CW, (idx // COLS) * CH)
                prev.blit(scale(im, 2), (ci * 4 + d) * 64, f * 88)
        scale(render(name, 0, 0), 8).save(root / "sprites" / (name + "_big.png"))
        scale(render(name, 3, 0), 8).save(root / "sprites" / (name + "_back.png"))
        print("  " + name)
    atlas.save(root / "sprites" / "atlas_characters.png")
    prev.save(root / "sprites" / "preview_characters.png")

    L = ["/* Generated by tools/generate_art.py. Do not edit. */",
         "#ifndef CO_SPRITE_DATA_H", "#define CO_SPRITE_DATA_H",
         "#define SPRITE_DATA_CELLS 48",
         "#define SPRITE_DATA_W 32", "#define SPRITE_DATA_H 44",
         "static const unsigned int sprite_cell_pixels[48][1408] = {"]
    for im in cells:
        w = struct.unpack("<%dI" % (CW * CH), bytes(im.buf))
        L.append("{")
        for i in range(0, len(w), 12):
            L.append(",".join("0x%08X" % v for v in w[i:i + 12]) +
                     ("," if i + 12 < len(w) else ""))
        L.append("},")
    L += ["};", "#endif"]
    out = Path(src) / "graphics" / "sprite_data.h"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(L) + "\n", encoding="utf-8")
    print("  wrote " + str(out))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="assets")
    ap.add_argument("--src", default="src")
    a = ap.parse_args()
    print("Drawing sprites...")
    build(Path(a.out), a.src)
    print("Done.")


if __name__ == "__main__":
    main()