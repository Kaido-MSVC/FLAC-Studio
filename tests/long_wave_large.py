"""Opt-in acceptance run. Use a new directory on a volume with at least 30 GiB free."""

import hashlib
import json
import pathlib
import shutil
import struct
import subprocess
import sys
import time


GIB = 1 << 30
RATE = 48000
FRAME_BYTES = 4
BLOCK = b"".join(struct.pack("<hh", sample, -sample) for sample in range(-128, 128)) * 8192
FMT = struct.pack("<4sIHHIIHH", b"fmt ", 16, 1, 2, RATE, RATE * FRAME_BYTES, 4, 16)
CLI = pathlib.Path(sys.argv[1]).resolve(strict=True)
ROOT = pathlib.Path(sys.argv[2]).resolve()
assert shutil.disk_usage(ROOT.parent).free >= 30 * GIB
ROOT.mkdir()


def run(*args, expected=0):
    print("Running", *args, flush=True)
    start = time.perf_counter()
    result = subprocess.run([CLI, *map(str, args), "--json"], capture_output=True, timeout=1800)
    assert result.returncode == expected, (result.returncode, result.stdout, result.stderr)
    report = json.loads(result.stdout)
    report["elapsed_seconds"] = round(time.perf_counter() - start, 3)
    with (ROOT / "results.jsonl").open("a", encoding="utf-8") as log:
        print(json.dumps({"args": list(map(str, args)), "result": report}), file=log)
    return report


def make_source(path, size, marker):
    header_size = 44 if marker == b"RIFF" else 80
    remaining = size - header_size
    assert not remaining % FRAME_BYTES
    header = struct.pack("<4sI4s", marker, size - 8 if marker == b"RIFF" else 0xFFFFFFFF, b"WAVE")
    if marker == b"BW64":
        header += struct.pack("<4sIQQQI", b"ds64", 28, size - 8, remaining, 0, 0)
    header += FMT + struct.pack("<4sI", b"data", remaining if marker == b"RIFF" else 0xFFFFFFFF)
    sha = hashlib.sha256(b"FLACStudio-PCM-v1\0" + struct.pack("<IIII", RATE, 16, 2, 3))
    md5 = hashlib.md5()
    with path.open("xb") as output:
        output.write(header)
        while remaining:
            block = BLOCK[:remaining]
            remaining -= len(block)
            output.write(block)
            sha.update(block)
            md5.update(block)
    assert path.stat().st_size == size
    return sha.hexdigest(), md5.hexdigest()


def check_output(path, kind, frames, expected_md5):
    with path.open("rb") as source:
        marker, size, form = struct.unpack("<4sI4s", source.read(12))
        assert (marker, form) == (kind, b"WAVE")
        if kind == b"RF64":
            assert size == 0xFFFFFFFF
            assert struct.unpack("<4sIQQQI", source.read(36)) == (
                b"ds64", 28, path.stat().st_size - 8, frames * FRAME_BYTES, frames, 0)
        else:
            assert size == path.stat().st_size - 8
        while True:
            chunk_id, chunk_size = struct.unpack("<4sI", source.read(8))
            if chunk_id == b"data":
                assert chunk_size == (0xFFFFFFFF if kind == b"RF64" else frames * FRAME_BYTES)
                break
            source.seek(chunk_size + chunk_size % 2, 1)
        md5 = hashlib.md5()
        total = 0
        for block in iter(lambda: source.read(len(BLOCK)), b""):
            total += len(block)
            md5.update(block)
        assert total == frames * FRAME_BYTES and md5.hexdigest() == expected_md5


# Maximum RIFF size for 44 header bytes and 4-byte frames, then an 8 GiB BW64.
for name, file_size, input_kind, output_kind in (
    ("near-riff-limit", 4 * GIB + 4, b"RIFF", b"RIFF"),
    ("eight-gib", 8 * GIB, b"BW64", b"RF64"),
):
    source = ROOT / f"{name}-source.wav"
    encoded = ROOT / f"{name}.flac"
    decoded = ROOT / f"{name}-automatic.wav"
    print("Writing fixture", source, file_size, flush=True)
    sha, md5 = make_source(source, file_size, input_kind)
    pcm = run("convert", source, encoded, "--level", 0, "--threads", 2)["pcm"]
    assert (pcm["pcm_sha256"], pcm["pcm_md5"]) == (sha, md5)
    if input_kind == b"BW64":
        strict = ROOT / "strict.wav"
        failure = run("convert", encoded, strict, "--format", "wav", expected=3)
        assert "RIFF WAV" in failure["error"] and "RF64" in failure["error"]
        assert not strict.exists() and not list(ROOT.glob(".flac-studio-*.part"))
        # 清掉 STREAMINFO 的取樣數，保留完整影格及 MD5，測試串流結束時換成 RF64。
        with encoded.open("r+b") as stream:
            stream.seek(18)
            packed = int.from_bytes(stream.read(8), "big")
            stream.seek(18)
            stream.write((packed & ~((1 << 36) - 1)).to_bytes(8, "big"))
    result = run("convert", encoded, decoded, "--format", "auto")["pcm"]
    assert result["frames"] == pcm["frames"]
    assert (result["pcm_sha256"], result["pcm_md5"]) == (sha, md5)
    check_output(decoded, output_kind, pcm["frames"], md5)
    with (ROOT / "results.jsonl").open("a", encoding="utf-8") as log:
        print(json.dumps({"fixture": name, "source_bytes": file_size, "frames": pcm["frames"],
                          "independent_pcm_md5": md5, "independent_pcm_sha256": sha,
                          "decoded_format": result["format"],
                          "decoded_bytes": result["file_bytes"]}), file=log)
    print("Independent PCM and header checks passed for", name, flush=True)
