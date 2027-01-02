"""Generate the binary smoke-test assets (PNG maps/token, WAV tones). Python 3 standard library only.

Usage (from DMHelper/src):  python testdata/smoke/tools/make_assets.py
Writes into testdata/smoke/. The output is deterministic, so re-running it reproduces the same files.

Landmarks (see testdata/smoke/README.md): each map has a coloured block in every corner (top-left red, top-right
green, bottom-left blue, bottom-right yellow), a black centre cross, and grid lines every GRID_PX pixels.
"""
import math
import struct
import wave
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent

GRID_PX = 50                      # grid spacing on both maps (set the battle grid Size to this)
SQUARE_MAP = (500, 500)           # 10 x 10 squares
WIDE_MAP = (800, 400)             # 16 x 8 squares
CORNER_PX = 50                    # one grid square
CROSS_HALF_PX = 20
TOKEN_PX = 64
BACKGROUND = (235, 225, 200, 255)
GRID_COLOR = (120, 120, 120, 255)
CROSS_COLOR = (0, 0, 0, 255)
CORNER_COLORS = {"tl": (220, 30, 30, 255), "tr": (30, 160, 30, 255),
                 "bl": (30, 60, 220, 255), "br": (230, 200, 0, 255)}
TOKEN_COLOR = (150, 40, 160, 255)
TRANSPARENT = (0, 0, 0, 0)

SAMPLE_RATE = 22050
TONE_SECONDS = 2
TONE_AMPLITUDE = 12000
TONES = {"smoke-tone-a.wav": 440, "smoke-tone-b.wav": 660}


def write_png(path, width, height, pixel):
    rows = bytearray()
    for y in range(height):
        rows.append(0)  # filter: none
        for x in range(width):
            rows.extend(pixel(x, y))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)  # 8-bit RGBA
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(bytes(rows), 9))
                     + chunk(b"IEND", b""))


def map_pixel(width, height):
    cx, cy = width // 2, height // 2

    def pixel(x, y):
        if x < CORNER_PX and y < CORNER_PX:
            return CORNER_COLORS["tl"]
        if x >= width - CORNER_PX and y < CORNER_PX:
            return CORNER_COLORS["tr"]
        if x < CORNER_PX and y >= height - CORNER_PX:
            return CORNER_COLORS["bl"]
        if x >= width - CORNER_PX and y >= height - CORNER_PX:
            return CORNER_COLORS["br"]
        if (abs(x - cx) <= CROSS_HALF_PX and abs(y - cy) <= 1) or (abs(y - cy) <= CROSS_HALF_PX and abs(x - cx) <= 1):
            return CROSS_COLOR
        if x % GRID_PX == 0 or y % GRID_PX == 0:
            return GRID_COLOR
        return BACKGROUND
    return pixel


def token_pixel(x, y):
    r = TOKEN_PX / 2
    return TOKEN_COLOR if (x - r + 0.5) ** 2 + (y - r + 0.5) ** 2 <= (r - 1) ** 2 else TRANSPARENT


def write_tone(path, frequency):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for i in range(SAMPLE_RATE * TONE_SECONDS):
            frames += struct.pack("<h", int(TONE_AMPLITUDE * math.sin(2 * math.pi * frequency * i / SAMPLE_RATE)))
        w.writeframes(bytes(frames))


def main():
    write_png(OUT / "smoke-map-square.png", *SQUARE_MAP, map_pixel(*SQUARE_MAP))
    write_png(OUT / "smoke-map-wide.png", *WIDE_MAP, map_pixel(*WIDE_MAP))
    write_png(OUT / "smoke-token.png", TOKEN_PX, TOKEN_PX, token_pixel)
    for name, frequency in TONES.items():
        write_tone(OUT / name, frequency)
    print("assets written to", OUT)


if __name__ == "__main__":
    main()
