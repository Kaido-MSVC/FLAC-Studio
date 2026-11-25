import argparse
from pathlib import Path
import struct
import subprocess
import tempfile


SIZES = (16, 24, 32, 48, 64, 128, 256)
EMBED_PNG = (16, 32, 256)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--magick", default="magick", help="Path to ImageMagick 7")
    args = parser.parse_args()
    assets = Path(__file__).resolve().parents[1] / "assets"
    with tempfile.TemporaryDirectory() as tmp:
        frames = []
        for size in SIZES:
            png = Path(tmp) / f"studio-{size}.png"
            subprocess.run(
                [args.magick, "-background", "none", str(assets / "studio.svg"),
                 "-resize", f"{size}x{size}", "-strip", f"PNG32:{png}"],
                check=True,
            )
            content = png.read_bytes()
            frames.append(content)
            if size in EMBED_PNG:
                (assets / png.name).write_bytes(content)

    header = bytearray(struct.pack("<HHH", 0, 1, len(SIZES)))
    offset = 6 + 16 * len(SIZES)
    for size, png in zip(SIZES, frames):
        dimension = size % 256
        header += struct.pack("<BBBBHHII", dimension, dimension, 0, 0, 1, 32, len(png), offset)
        offset += len(png)
    (assets / "studio.ico").write_bytes(header + b"".join(frames))


if __name__ == "__main__":
    main()
