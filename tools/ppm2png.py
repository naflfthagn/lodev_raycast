#!/usr/bin/env python3
"""ppm2png.py — dependency-free PPM (P6) to PNG converter + montage helper.

usage:
    python ppm2png.py in.ppm out.png
    python ppm2png.py --montage out.png COLS f1.ppm f2.ppm ...
    python ppm2png.py --scale 2 in.ppm out.png
"""
import struct
import sys
import zlib


def read_ppm(path):
    data = open(path, "rb").read()
    fields, pos = [], 0
    while len(fields) < 4:
        while pos < len(data) and data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            while pos < len(data) and data[pos:pos + 1] != b"\n":
                pos += 1
            continue
        start = pos
        while pos < len(data) and not data[pos:pos + 1].isspace():
            pos += 1
        fields.append(data[start:pos])
    pos += 1
    if fields[0] != b"P6":
        raise SystemExit("not a P6 ppm")
    w, h, maxv = int(fields[1]), int(fields[2]), int(fields[3])
    if maxv != 255:
        raise SystemExit("only 8-bit ppm supported")
    pixels = data[pos:pos + w * h * 3]
    if len(pixels) != w * h * 3:
        raise SystemExit("truncated ppm")
    return w, h, pixels


def write_png(path, w, h, rgb):
    raw = b"".join(b"\x00" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))

    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def scale_image(w, h, rgb, factor):
    out = bytearray(w * factor * h * factor * 3)
    ow = w * factor
    for y in range(h * factor):
        sy = y // factor
        for x in range(ow):
            sx = x // factor
            si = (sy * w + sx) * 3
            di = (y * ow + x) * 3
            out[di:di + 3] = rgb[si:si + 3]
    return ow, h * factor, bytes(out)


def montage(paths, cols, out):
    frames = [read_ppm(p) for p in paths]
    w, h = frames[0][0], frames[0][1]
    rows = (len(frames) + cols - 1) // cols
    W, H = w * cols, h * rows
    canvas = bytearray(b"\x10\x12\x18" * (W * H))
    for i, (fw, fh, fp) in enumerate(frames):
        cx, cy = (i % cols) * w, (i // cols) * h
        for y in range(min(fh, h)):
            di = ((cy + y) * W + cx) * 3
            canvas[di:di + min(fw, w) * 3] = fp[y * fw * 3:(y * fw + min(fw, w)) * 3]
    write_png(out, W, H, bytes(canvas))


def main(argv):
    if not argv:
        print(__doc__)
        return 1
    if argv[0] == "--montage":
        out, cols, *files = argv[1:]
        montage(files, int(cols), out)
        print(f"wrote {out} ({len(files)} tiles)")
        return 0
    if argv[0] == "--scale":
        factor = int(argv[1])
        w, h, px = read_ppm(argv[2])
        W, H, px = scale_image(w, h, px, factor)
        write_png(argv[3], W, H, px)
        print(f"wrote {argv[3]} ({W}x{H})")
        return 0
    w, h, px = read_ppm(argv[0])
    write_png(argv[1], w, h, px)
    print(f"wrote {argv[1]} ({w}x{h})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
