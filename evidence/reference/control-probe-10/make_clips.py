"""Writes the clips of the Animation probe to clips/.

Frame n is a block of the color (20 n + 20, 200, 40) in a field of magenta, so
a program can read from the screen which frame a control shows.

Usage: python -B make_clips.py
"""

import struct
from pathlib import Path

WIDTH, HEIGHT = 40, 30
FOLDER = Path(__file__).parent / "clips"


def chunk(tag, data):
    return tag + struct.pack("<I", len(data)) + data + b"\0" * (len(data) % 2)


def rows(frame):
    for y in range(HEIGHT):
        inside = 8 <= y < 22
        yield bytes(
            frame + 1 if inside and 10 <= x < 30 else 0 for x in range(WIDTH)
        )


def plain(frame):
    return b"".join(rows(frame))


def rle(frame):
    out = bytearray()
    for row in rows(frame):
        x = 0
        while x < WIDTH:
            run = 1
            while x + run < WIDTH and row[x + run] == row[x]:
                run += 1
            out += bytes((run, row[x]))
            x += run
        out += bytes((0, 0))
    out[-2:] = bytes((0, 1))
    return bytes(out)


def true_color(frame):
    colors = {0: b"\xff\x00\xff", frame + 1: bytes((40, 200, 20 * frame + 20))}
    return b"".join(colors[value] for row in rows(frame) for value in row)


def clip(frames, kind="rle", step=150000, sound=False):
    encode = {"rle": rle, "plain": plain, "true": true_color, "cvid": rle}
    data = [encode[kind](n) for n in range(frames)]
    size = max(len(item) for item in data)
    handler = {"rle": b"RLE ", "cvid": b"cvid"}.get(kind, b"DIB ")
    compression = {"rle": 1, "cvid": struct.unpack("<I", b"cvid")[0]}.get(kind, 0)
    bits = 24 if kind == "true" else 8
    streams = 2 if sound else 1
    avih = struct.pack("<14I", step, size * 7, 0, 0x10, frames, 0, streams,
                       size, WIDTH, HEIGHT, 0, 0, 0, 0)
    strh = struct.pack("<4s4sIHHIIIIIIIIhhhh", b"vids", handler, 0, 0, 0, 0,
                       step, 1000000, 0, frames, size, 0xFFFFFFFF, 0, 0, 0,
                       WIDTH, HEIGHT)
    strf = struct.pack("<IiiHHIIiiII", 40, WIDTH, HEIGHT, 1, bits, compression,
                       size, 0, 0, 0 if bits == 24 else 256, 0)
    if bits == 8:
        palette = [(255, 0, 255)] + [(40, 200, 20 * n + 20) for n in range(10)]
        palette += [(0, 0, 0)] * (256 - len(palette))
        strf += b"".join(bytes(color) + b"\0" for color in palette)
    body = chunk(b"LIST", b"strl" + chunk(b"strh", strh) + chunk(b"strf", strf))
    tag = b"00db" if kind in ("plain", "true") else b"00dc"
    items = [(tag, item) for item in data]
    if sound:
        wave = struct.pack("<HHIIHH", 1, 1, 8000, 8000, 1, 8)
        strh = struct.pack("<4sIIHHIIIIIIIIhhhh", b"auds", 0, 0, 0, 0, 0, 1,
                           8000, 0, 1600 * frames, 1600, 0xFFFFFFFF, 1, 0, 0,
                           0, 0)
        body += chunk(b"LIST",
                      b"strl" + chunk(b"strh", strh) + chunk(b"strf", wave))
        items = [entry for item in items
                 for entry in ((b"01wb", b"\x80" * 1600), item)]
    header = chunk(b"LIST", b"hdrl" + chunk(b"avih", avih) + body)
    movi, index, offset = b"", b"", 4
    for name, item in items:
        index += struct.pack("<4sIII", name, 0x10, offset, len(item))
        movi += chunk(name, item)
        offset = 4 + len(movi)
    content = (b"AVI " + header + chunk(b"LIST", b"movi" + movi)
               + chunk(b"idx1", index))
    return b"RIFF" + struct.pack("<I", len(content)) + content


def main():
    FOLDER.mkdir(exist_ok=True)
    wave = struct.pack("<HHIIHH", 1, 1, 8000, 8000, 1, 8)
    body = b"WAVE" + chunk(b"fmt ", wave) + chunk(b"data", b"\x80" * 80)
    files = {
        "rle.avi": clip(8),
        "plain.avi": clip(8, "plain"),
        "true.avi": clip(3, "true"),
        "cvid.avi": clip(3, "cvid"),
        "sound.avi": clip(3, sound=True),
        "one.avi": clip(1),
        "cut.avi": clip(8)[:700],
        "head.avi": b"RIFF\x04\x00\x00\x00AVI ",
        "empty.avi": b"",
        "text.avi": b"This is no clip.\r\n",
        "sound.wav": b"RIFF" + struct.pack("<I", len(body)) + body,
    }
    for name, data in files.items():
        (FOLDER / name).write_bytes(data)


if __name__ == "__main__":
    main()
