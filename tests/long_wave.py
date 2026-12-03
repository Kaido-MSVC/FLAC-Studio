import hashlib
import json
import pathlib
import struct
import subprocess
import sys
import tempfile


SIZE_MARKER = 0xFFFFFFFF
RATE = 48000
PCM = bytes([0, 128, 255, 17, 200, 127, 1]) * 117
FMT = struct.pack("<HHIIHH", 1, 1, RATE, RATE, 1, 8)
PCM_MD5 = hashlib.md5(bytes(sample ^ 0x80 for sample in PCM)).hexdigest()


def run(*args, expected=0):
    result = subprocess.run([sys.argv[1], *map(str, args), "--json"], capture_output=True, timeout=20)
    assert result.returncode == expected, (args, result.returncode, result.stdout, result.stderr)
    return json.loads(result.stdout)


def chunk(name, data, size=None):
    return struct.pack("<4sI", name, len(data) if size is None else size) + data + bytes(len(data) % 2)


def wave(marker, chunks, table=b"", sample_field=None):
    if marker == b"RIFF":
        return struct.pack("<4sI4s", marker, len(chunks) + 4, b"WAVE") + chunks
    samples = (len(PCM) if marker == b"RF64" else 0) if sample_field is None else sample_field
    size = 4 + 8 + 28 + len(table) + len(chunks)
    ds64 = struct.pack("<QQQI", size, len(PCM), samples, len(table) // 12) + table
    return struct.pack("<4sI4s", marker, SIZE_MARKER, b"WAVE") + chunk(b"ds64", ds64) + chunks


def check_output(path, marker):
    raw = path.read_bytes()
    kind, length, form = struct.unpack_from("<4sI4s", raw)
    assert (kind, form) == (marker, b"WAVE")
    if marker == b"RIFF":
        assert length == len(raw) - 8
        assert struct.unpack_from("<I", raw, len(raw) - len(PCM) - 1 - 4)[0] == len(PCM)
    else:
        assert length == SIZE_MARKER
        assert struct.unpack_from("<4sIQQQI", raw, 12) == (
            b"ds64", 28, len(raw) - 8, len(PCM), len(PCM) if marker == b"RF64" else 0, 0)
        assert struct.unpack_from("<I", raw, len(raw) - len(PCM) - 1 - 4)[0] == SIZE_MARKER
    assert raw.endswith(b"data" + struct.pack("<I", len(PCM) if marker == b"RIFF" else SIZE_MARKER) + PCM + b"\0")


with tempfile.TemporaryDirectory(prefix="FLAC-Studio-long-wave-") as temp:
    root = pathlib.Path(temp)
    fmt_chunk = chunk(b"fmt ", FMT)
    data_chunk = chunk(b"data", PCM, SIZE_MARKER)
    for marker, extra_suffix in ((b"RF64", "rf64"), (b"BW64", "bw64")):
        source = root / f"source-{extra_suffix}.wav"
        output = root / f"decoded.{extra_suffix}"
        encoded = root / f"encoded-{extra_suffix}.flac"
        # 重複的未知 FourCC 依序使用 ds64 大小，並跨過奇數長度補位與 data 後的區塊。
        extras = chunk(b"TEST", b"123", SIZE_MARKER) + chunk(b"TEST", b"45", SIZE_MARKER)
        table = struct.pack("<4sQ4sQ", b"TEST", 3, b"TEST", 2)
        title = chunk(b"LIST", b"INFO" + chunk(b"INAM", b"Long-wave title\0"))
        broadcast = chunk(b"bext", b"broadcast") + chunk(b"axml", b"<adm/>") + chunk(b"chna", b"")
        source.write_bytes(wave(marker, fmt_chunk + extras + data_chunk + title + broadcast, table,
                                sample_field=123 if marker == b"BW64" else None))
        info = run("info", source)
        assert info["format"] == marker.decode() and info["frames"] == len(PCM)
        assert info["text_tags"] == ["TITLE=Long-wave title"]
        assert any("BWF" in warning and "ADM" in warning for warning in info["warnings"])
        assert run("convert", source, encoded)["pcm"]["pcm_md5"] == PCM_MD5
        assert run("convert", encoded, output)["pcm"]["pcm_md5"] == PCM_MD5
        check_output(output, marker)
        assert run("verify", source, output)["pcm_equal"]
        assert run("info", output)["text_tags"] == ["TITLE=Long-wave title"]

    auto = root / "automatic.wav"
    assert run("convert", encoded, auto, "--format", "auto")["pcm"]["format"] == "WAV"
    check_output(auto, b"RIFF")

    explicit = root / "explicit-bw64.wav"
    run("convert", encoded, explicit, "--format", "bw64")
    check_output(explicit, b"BW64")
    run("convert", encoded, root / "mismatch.rf64", "--format", "bw64", expected=3)

    unknown = root / "unknown.flac"
    flac = bytearray(encoded.read_bytes())
    flac[18:26] = (int.from_bytes(flac[18:26], "big") & ~((1 << 36) - 1)).to_bytes(8, "big")
    unknown.write_bytes(flac)
    batch = run("batch", unknown, "--output-dir", root / "batch", "--format", "auto")
    batch_path = pathlib.Path(batch["items"][0]["output"])
    assert batch_path.suffix == ".wav"
    check_output(batch_path, b"RIFF")
    assert batch_path.read_bytes()[12:16] == b"JUNK"

    invalid = root / "invalid.rf64"
    final = root / "invalid.flac"
    normal = wave(b"RF64", fmt_chunk + data_chunk)
    for data in (
        normal[:12] + normal[48:],                          # 無 ds64
        normal[:16] + struct.pack("<I", 20) + normal[20:], # ds64 太短
        normal[:44] + struct.pack("<I", 7) + normal[48:], # 表格項目數與長度不符
        normal[:-1],                                      # 缺少對齊填補
        wave(b"RF64", fmt_chunk + data_chunk, sample_field=len(PCM) + 1),
        wave(b"RF64", fmt_chunk + chunk(b"TEST", b"X", SIZE_MARKER) + data_chunk),
        wave(b"RF64", fmt_chunk + data_chunk, struct.pack("<4sQ", b"TEST", 0)),
    ):
        invalid.write_bytes(data)
        run("convert", invalid, final, expected=3)
        assert not final.exists() and not list(root.glob(".flac-studio-*.part"))
