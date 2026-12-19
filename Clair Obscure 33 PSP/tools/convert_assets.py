#!/usr/bin/env python3
# ============================================================================
# convert_assets.py — конвертер ассетов для PSP-демейка.
#
# ЧТО ДЕЛАЕТ:
#   PNG  -> сырой ABGR-буфер (.bin) + C-массив (.h) для загрузки в VRAM.
#   WAV  -> VAG ADPCM (.vag) + C-массив (.h) для audio_register_vag().
#   Также собирает manifest.json и проверяет JSON-данные игры.
#
# КАК ПОЛЬЗОВАТЬСЯ:
#   python3 tools/convert_assets.py
#   python3 tools/convert_assets.py --input assets --output assets/build
#   python3 tools/convert_assets.py --validate
#
# ЗАВИСИМОСТИ:
#   Только стандартная библиотека Python 3.8+ (zlib, struct, wave, json).
#   Поддерживаются PNG 8-bit без interlace: grayscale, RGB, palette, RGBA.
# ============================================================================

import argparse
import json
import re
import struct
import sys
import wave
import zlib
from pathlib import Path

PNG_SIG = b"\x89PNG\r\n\x1a\n"


def die(msg):
    print("ERROR: " + msg, file=sys.stderr)
    sys.exit(1)


def ident(name):
    s = re.sub(r"[^A-Za-z0-9_]", "_", name)
    if not s or not (s[0].isalpha() or s[0] == "_"):
        s = "asset_" + s
    return s.lower()


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_png(path):
    data = Path(path).read_bytes()
    if not data.startswith(PNG_SIG):
        die(str(path) + " is not a PNG file")
    pos = 8
    width = height = depth = ctype = interlace = 0
    palette = []
    trns = None
    idat = bytearray()
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        ctype_chunk = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if ctype_chunk == b"IHDR":
            width, height, depth, ctype, comp, filt, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8:
                die(str(path) + " must be 8-bit PNG")
            if interlace != 0:
                die(str(path) + " interlaced PNG is not supported")
            if comp != 0 or filt != 0:
                die(str(path) + " invalid PNG compression/filter")
        elif ctype_chunk == b"PLTE":
            palette = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif ctype_chunk == b"tRNS":
            trns = body
        elif ctype_chunk == b"IDAT":
            idat.extend(body)
        elif ctype_chunk == b"IEND":
            break
    if width <= 0 or height <= 0:
        die(str(path) + " has invalid size")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(ctype)
    if channels is None:
        die(str(path) + " has unsupported color type")
    raw = zlib.decompress(bytes(idat))
    stride = width * channels
    expect = (stride + 1) * height
    if len(raw) < expect:
        die(str(path) + " truncated pixel data")
    out = bytearray(width * height * 4)
    prev = bytearray(stride)
    src = 0
    for y in range(height):
        f = raw[src]
        src += 1
        line = bytearray(raw[src:src + stride])
        src += stride
        for x in range(stride):
            a = line[x - channels] if x >= channels else 0
            b = prev[x]
            c = prev[x - channels] if x >= channels else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif f == 4:
                line[x] = (line[x] + paeth(a, b, c)) & 255
            elif f != 0:
                die(str(path) + " unknown PNG filter")
        prev = line
        for x in range(width):
            o = (y * width + x) * 4
            if ctype == 0:
                g = line[x]
                r = g = b = g
                al = 255
                if trns and len(trns) >= 2 and g == trns[1]:
                    al = 0
            elif ctype == 2:
                r, g, b = line[x * 3:x * 3 + 3]
                al = 255
                if trns and len(trns) >= 6:
                    if (r, g, b) == (trns[1], trns[3], trns[5]):
                        al = 0
            elif ctype == 3:
                idx = line[x]
                if idx >= len(palette):
                    die(str(path) + " palette index out of range")
                r, g, b = palette[idx]
                al = trns[idx] if trns and idx < len(trns) else 255
            elif ctype == 4:
                g, al = line[x * 2:x * 2 + 2]
                r = g = b = g
            else:
                r, g, b, al = line[x * 4:x * 4 + 4]
            out[o] = r
            out[o + 1] = g
            out[o + 2] = b
            out[o + 3] = al
    return width, height, bytes(out)


def write_image(path, width, height, rgba, outdir):
    name = ident(Path(path).stem)
    outdir.mkdir(parents=True, exist_ok=True)
    abgr = bytearray(len(rgba))
    for i in range(0, len(rgba), 4):
        abgr[i] = rgba[i]
        abgr[i + 1] = rgba[i + 1]
        abgr[i + 2] = rgba[i + 2]
        abgr[i + 3] = rgba[i + 3]
    binpath = outdir / (name + ".bin")
    binpath.write_bytes(bytes(abgr))
    words = struct.unpack("<%dI" % (len(abgr) // 4), bytes(abgr))
    hpath = outdir / (name + ".h")
    guard = "ASSET_" + name.upper() + "_H"
    lines = []
    lines.append("/* Generated by convert_assets.py. Source: " + Path(path).name + " */")
    lines.append("#ifndef " + guard)
    lines.append("#define " + guard)
    lines.append("#define " + name.upper() + "_WIDTH " + str(width))
    lines.append("#define " + name.upper() + "_HEIGHT " + str(height))
    lines.append("static const unsigned int " + name + "_pixels[" + str(len(words)) + "] = {")
    for i in range(0, len(words), 8):
        chunk = ", ".join("0x%08X" % w for w in words[i:i + 8])
        lines.append("    " + chunk + ("," if i + 8 < len(words) else ""))
    lines.append("};")
    lines.append("#endif")
    hpath.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return {"name": name, "kind": "image", "width": width, "height": height,
            "bin": str(binpath), "header": str(hpath)}


def read_wav_mono(path):
    with wave.open(str(path), "rb") as w:
        nch = w.getnchannels()
        sw = w.getsampwidth()
        rate = w.getframerate()
        n = w.getnframes()
        raw = w.readframes(n)
    if sw == 1:
        vals = [(b - 128) * 256 for b in raw]
    elif sw == 2:
        vals = list(struct.unpack("<%dh" % (len(raw) // 2), raw))
    else:
        die(str(path) + " only 8-bit or 16-bit PCM WAV supported")
    if nch == 1:
        mono = vals
    else:
        mono = []
        for i in range(0, len(vals), nch):
            mono.append(sum(vals[i:i + nch]) // nch)
    return rate, mono


def encode_vag(samples, rate, name):
    header = bytearray(48)
    header[0:4] = b"VAGp"
    struct.pack_into(">I", header, 4, 0x00000020)
    struct.pack_into(">I", header, 12, ((len(samples) + 27) // 28) * 16)
    struct.pack_into(">I", header, 16, rate)
    nm = name.encode("ascii", "ignore")[:16]
    header[32:32 + len(nm)] = nm
    body = bytearray()
    total = ((len(samples) + 27) // 28) * 28
    padded = list(samples) + [0] * (total - len(samples))
    for off in range(0, total, 28):
        block = padded[off:off + 28]
        peak = max(abs(s) for s in block)
        shift = 12
        while shift > 0 and peak * (1 << shift) > 7 * 4096:
            shift -= 1
        nibs = []
        for s in block:
            q = int(round(s * (1 << shift) / 4096.0))
            if q > 7:
                q = 7
            if q < -8:
                q = -8
            nibs.append(q & 0x0F)
        pkt = bytearray(16)
        pkt[0] = shift & 0x0F
        pkt[1] = 1 if off + 28 >= total else 0
        for i in range(14):
            pkt[2 + i] = nibs[i * 2] | (nibs[i * 2 + 1] << 4)
        body.extend(pkt)
    return bytes(header + body)


def write_vag(path, outdir):
    rate, mono = read_wav_mono(path)
    name = ident(Path(path).stem)
    vag = encode_vag(mono, rate, name)
    outdir.mkdir(parents=True, exist_ok=True)
    vpath = outdir / (name + ".vag")
    vpath.write_bytes(vag)
    hpath = outdir / (name + "_vag.h")
    guard = "ASSET_" + name.upper() + "_VAG_H"
    lines = []
    lines.append("/* Generated by convert_assets.py. Source: " + Path(path).name + " */")
    lines.append("#ifndef " + guard)
    lines.append("#define " + guard)
    lines.append("#define " + name.upper() + "_VAG_SIZE " + str(len(vag)))
    lines.append("#define " + name.upper() + "_VAG_RATE " + str(rate))
    lines.append("static const unsigned char " + name + "_vag[" + str(len(vag)) + "] = {")
    for i in range(0, len(vag), 16):
        chunk = ", ".join("0x%02X" % b for b in vag[i:i + 16])
        lines.append("    " + chunk + ("," if i + 16 < len(vag) else ""))
    lines.append("};")
    lines.append("#endif")
    hpath.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return {"name": name, "kind": "vag", "rate": rate, "samples": len(mono),
            "vag": str(vpath), "header": str(hpath)}


def validate_data(root):
    ok = True
    for fn, key in (("enemies.json", "enemies"), ("items.json", "items"), ("quests.json", "quests")):
        p = root / "data" / fn
        if not p.exists():
            print("MISSING " + str(p))
            ok = False
            continue
        try:
            obj = json.loads(p.read_text(encoding="utf-8"))
        except Exception as e:
            print("BAD JSON " + str(p) + ": " + str(e))
            ok = False
            continue
        arr = obj.get(key, [])
        ids = [x.get("id") for x in arr]
        if len(ids) != len(set(ids)):
            print("DUPLICATE IDS in " + fn)
            ok = False
        print("OK %-14s %d entries" % (fn, len(arr)))
    return ok


def main():
    ap = argparse.ArgumentParser(description="Convert PNG/WAV assets for PSP demake")
    ap.add_argument("--input", default="assets")
    ap.add_argument("--output", default="assets/build")
    ap.add_argument("--validate", action="store_true")
    args = ap.parse_args()
    root = Path(args.input)
    out = Path(args.output)
    if args.validate:
        sys.exit(0 if validate_data(root) else 1)
    if not root.exists():
        die("input folder not found: " + str(root))
    manifest = {"images": [], "audio": []}
    for sub, kind in (("sprites", "image"), ("tilemaps", "image"), ("audio", "audio")):
        folder = root / sub
        if not folder.exists():
            continue
        for p in sorted(folder.iterdir()):
            if kind == "image" and p.suffix.lower() == ".png":
                w, h, px = read_png(p)
                manifest["images"].append(write_image(p, w, h, px, out))
                print("PNG  %-28s %dx%d" % (p.name, w, h))
            elif kind == "audio" and p.suffix.lower() == ".wav":
                manifest["audio"].append(write_vag(p, out))
                print("WAV  %-28s -> VAG" % p.name)
    out.mkdir(parents=True, exist_ok=True)
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print("Manifest: " + str(out / "manifest.json"))
    validate_data(root)


if __name__ == "__main__":
    main()