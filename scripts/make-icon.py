"""Draws the Captura icon (blue rounded square with four white corner marks, the same design the tray icon
draws at runtime) and writes src/App/Captura.ico and docs/media/icon.png.

Usage: python scripts/make-icon.py
"""
import pathlib
import struct
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
ICON_SIZES = (16, 20, 24, 32, 40, 48, 64, 128, 256)
LOGO_SIZE = 256
SUPERSAMPLE = 4
BACKGROUND = (37, 99, 235)
MARK = (255, 255, 255)


def inside_rounded_square(x, y, size, radius):
    nearest_x = min(max(x, radius), size - radius)
    nearest_y = min(max(y, radius), size - radius)
    return (x - nearest_x) ** 2 + (y - nearest_y) ** 2 <= radius ** 2


def corner_mark_boxes(size):
    inset = size / 5
    arm = size / 4
    stroke = max(1.0, size / 12)
    outer = size - inset
    return [
        (inset, inset, inset + arm, inset + stroke),
        (inset, inset, inset + stroke, inset + arm),
        (outer - arm, inset, outer, inset + stroke),
        (outer - stroke, inset, outer, inset + arm),
        (inset, outer - stroke, inset + arm, outer),
        (inset, outer - arm, inset + stroke, outer),
        (outer - arm, outer - stroke, outer, outer),
        (outer - stroke, outer - arm, outer, outer),
    ]


def sample(x, y, size, boxes):
    if not inside_rounded_square(x, y, size, size / 4):
        return None

    for left, top, right, bottom in boxes:
        if left <= x < right and top <= y < bottom:
            return MARK

    return BACKGROUND


def render(size):
    """Returns RGBA rows, antialiased by averaging SUPERSAMPLE² samples per pixel."""
    boxes = corner_mark_boxes(size)
    step = 1 / SUPERSAMPLE
    rows = []

    for py in range(size):
        row = bytearray()

        for px in range(size):
            red = green = blue = covered = 0

            for sy in range(SUPERSAMPLE):
                for sx in range(SUPERSAMPLE):
                    color = sample(px + (sx + 0.5) * step, py + (sy + 0.5) * step, size, boxes)

                    if color is None:
                        continue

                    red += color[0]
                    green += color[1]
                    blue += color[2]
                    covered += 1

            if covered == 0:
                row += bytes(4)
                continue

            alpha = round(255 * covered / SUPERSAMPLE ** 2)
            row += bytes((red // covered, green // covered, blue // covered, alpha))

        rows.append(bytes(row))

    return rows


def png_chunk(kind, data):
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)


def encode_png(rows, size):
    raw = b"".join(b"\x00" + row for row in rows)
    header = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", header) + png_chunk(b"IDAT", zlib.compress(raw, 9)) +
            png_chunk(b"IEND", b""))


def encode_ico(images):
    """images: list of (size, png bytes). Windows Vista and later read PNG data inside ICO files."""
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = len(header) + 16 * len(images)
    entries = b""
    data = b""

    for size, png in images:
        side = size % 256
        entries += struct.pack("<BBBBHHII", side, side, 0, 0, 1, 32, len(png), offset + len(data))
        data += png

    return header + entries + data


def main():
    images = [(size, encode_png(render(size), size)) for size in ICON_SIZES]
    (ROOT / "src" / "App" / "Captura.ico").write_bytes(encode_ico(images))

    logo = dict(images)[LOGO_SIZE]
    media = ROOT / "docs" / "media"
    media.mkdir(parents=True, exist_ok=True)
    (media / "icon.png").write_bytes(logo)


if __name__ == "__main__":
    main()
