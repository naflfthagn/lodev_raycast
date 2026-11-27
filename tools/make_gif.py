#!/usr/bin/env python3
"""make_gif.py — dependency-free GIF89a writer for PPM frame sequences.

usage: python make_gif.py out.gif frame_0000.ppm frame_0001.ppm ...
       python make_gif.py --fps 24 out.gif dir/   (all *.ppm in dir, sorted)
"""
import glob
import os
import sys

# 6x6x6 colour cube with 8x8 ordered dithering: good enough for a 320x240 demo.
BAYER = [
    [0, 32, 8, 40, 2, 34, 10, 42],
    [48, 16, 56, 24, 50, 18, 58, 26],
    [12, 44, 4, 36, 14, 46, 6, 38],
    [60, 28, 52, 20, 62, 30, 54, 22],
    [3, 35, 11, 43, 1, 33, 9, 41],
    [51, 19, 59, 27, 49, 17, 57, 25],
    [15, 47, 7, 39, 13, 45, 5, 37],
    [63, 31, 55, 23, 61, 29, 53, 21],
]


def read_ppm(path):
    data = open(path, "rb").read()
    fields, pos = [], 0
    while len(fields) < 4:
        while data[pos:pos + 1].isspace():
            pos += 1
        start = pos
        while not data[pos:pos + 1].isspace():
            pos += 1
        fields.append(data[start:pos])
    pos += 1
    w, h = int(fields[1]), int(fields[2])
    return w, h, data[pos:pos + w * h * 3]


class BitWriter:
    def __init__(self):
        self.buf = bytearray()
        self.acc = 0
        self.n = 0

    def write(self, code, bits):
        self.acc |= code << self.n
        self.n += bits
        while self.n >= 8:
            self.buf.append(self.acc & 0xFF)
            self.acc >>= 8
            self.n -= 8

    def flush(self):
        if self.n:
            self.buf.append(self.acc & 0xFF)
            self.acc = 0
            self.n = 0
        return bytes(self.buf)


def lzw_encode(indices, min_code_size=8):
    """GIF LZW with a bounded dictionary.

    Rather than growing the code width to 10/11/12 bits (which needs the encoder
    and decoder to agree on a notoriously subtle off-by-one), we emit a CLEAR as
    soon as the table would need to grow. The stream stays at 9 bits for its
    whole life: still valid GIF, only a few percent larger.
    """
    clear = 1 << min_code_size
    eoi = clear + 1
    code_bits = min_code_size + 1
    limit = (1 << code_bits) - 8   # stay safely below the width change
    table = {}
    out = BitWriter()
    out.write(clear, code_bits)
    if not indices:
        out.write(eoi, code_bits)
        return out.flush()

    next_code = eoi + 1
    prefix = indices[0]
    for ch in indices[1:]:
        key = (prefix, ch)
        if key in table:
            prefix = table[key]
            continue
        out.write(prefix, code_bits)
        table[key] = next_code
        next_code += 1
        if next_code >= limit:
            out.write(clear, code_bits)
            table.clear()
            next_code = eoi + 1
        prefix = ch
    out.write(prefix, code_bits)
    out.write(eoi, code_bits)
    return out.flush()


def quantize(w, h, rgb):
    idx = bytearray(w * h)
    for y in range(h):
        row = y * w
        for x in range(w):
            i = (row + x) * 3
            d = (BAYER[y & 7][x & 7] / 64.0 - 0.5) * 51.0
            r = min(5, max(0, int((rgb[i] + d) / 51.0 + 0.5)))
            g = min(5, max(0, int((rgb[i + 1] + d) / 51.0 + 0.5)))
            b = min(5, max(0, int((rgb[i + 2] + d) / 51.0 + 0.5)))
            idx[row + x] = r * 36 + g * 6 + b
    return idx


def write_gif(path, frames, delay_cs=4):
    w, h = frames[0][0], frames[0][1]
    gct = bytearray()
    for r in range(6):
        for g in range(6):
            for b in range(6):
                gct += bytes((r * 51, g * 51, b * 51))
    gct += bytes(3 * (256 - 216))  # pad to 256 entries

    out = bytearray(b"GIF89a")
    out += bytes((w & 0xFF, w >> 8, h & 0xFF, h >> 8, 0xF7, 0, 0))
    out += gct
    out += b"\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00"
    for (fw, fh, rgb) in frames:
        idx = quantize(fw, fh, rgb)
        data = lzw_encode(idx, 8)
        out += b"\x21\xF9\x04\x04" + bytes((delay_cs & 0xFF, delay_cs >> 8, 0)) + b"\x00"
        out += b"\x2C" + bytes((0, 0, 0, 0, fw & 0xFF, fw >> 8, fh & 0xFF, fh >> 8, 0))
        out += b"\x08"
        for i in range(0, len(data), 255):
            chunk = data[i:i + 255]
            out += bytes((len(chunk),)) + chunk
        out += b"\x00"
    out += b"\x3B"
    open(path, "wb").write(out)


def main(argv):
    fps = 24
    if argv and argv[0] == "--fps":
        fps = int(argv[1])
        argv = argv[2:]
    if len(argv) < 2:
        print(__doc__)
        return 1
    out, src = argv[0], argv[1:]
    if len(src) == 1 and os.path.isdir(src[0]):
        src = sorted(glob.glob(os.path.join(src[0], "*.ppm")))
    frames = [read_ppm(p) for p in src]
    write_gif(out, frames, max(2, int(round(100.0 / fps))))
    print(f"wrote {out}: {len(frames)} frames, {frames[0][0]}x{frames[0][1]}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
