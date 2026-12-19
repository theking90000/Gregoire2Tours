"""Packs PNG images into one Windows .ico (C36): the icon of Gregoire2Tours.exe.

usage: python3 make-ico.py out.ico in-16.png in-32.png in-48.png in-256.png

Each image is kept as PNG inside the icon (Windows Vista and later read
them), so no image library is needed: only the standard library.
"""

import struct
import sys


def png_size(data: bytes) -> tuple[int, int]:
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("not a PNG")
    return struct.unpack(">II", data[16:24])


def main() -> None:
    out, *sources = sys.argv[1:]
    images = [open(path, "rb").read() for path in sources]
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = len(header) + 16 * len(images)
    entries = b""
    for data in images:
        width, height = png_size(data)
        if width > 256 or height > 256:
            sys.exit(f"{width}x{height}: an icon is at most 256x256")
        # 256 is written 0 in the directory.
        entries += struct.pack("<BBBBHHII", width % 256, height % 256, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    with open(out, "wb") as file:
        file.write(header + entries + b"".join(images))


if __name__ == "__main__":
    main()
