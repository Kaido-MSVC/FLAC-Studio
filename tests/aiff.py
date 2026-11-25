import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def cli(*args, expected=0):
    result = subprocess.run([sys.argv[1], *(str(arg) for arg in args), "--json", "--lang", "en-US"],
                            capture_output=True, timeout=20)
    assert result.returncode == expected, (args, result.returncode, result.stdout, result.stderr)
    return json.loads(result.stdout)


def iff_chunk(name, payload):
    return name + struct.pack(">I", len(payload)) + payload + b"\0" * (len(payload) % 2)


def aiff_bytes(bits, rate, channels, frames, *, compression=None, offset=0, metadata=b"",
               ssnd_first=False):
    exponent = rate.bit_length() - 1
    extended = struct.pack(">HQ", 16383 + exponent, rate << (63 - exponent))
    common = struct.pack(">HIH", channels, len(frames), bits) + extended
    width = (bits + 7) // 8
    samples = b"".join((sample << (width * 8 - bits)).to_bytes(
        width, "little" if compression == b"sowt" else "big", signed=True)
        for frame in frames for sample in frame)
    sound = iff_chunk(b"SSND", struct.pack(">II", offset, 0) + b"x" * offset + samples)
    if compression is None:
        form = b"AIFF"
    else:
        form = b"AIFC" + iff_chunk(b"FVER", struct.pack(">I", 0xA2805140))
        common += compression + b"\x03PCM"
    chunks = iff_chunk(b"COMM", common)
    chunks = sound + chunks if ssnd_first else chunks + sound
    return iff_chunk(b"FORM", form + metadata + chunks)


def samples(bits, channels):
    # 每個聲道使用不同訊號，避免聲道交換仍通過。
    floor = -(1 << (bits - 1))
    return [tuple((floor, -floor - 1, -1, 0, 1)[(frame + channel) % 5]
                  for channel in range(channels)) for frame in range(103)]


def check_pcm(report, bits, rate, channels, frames):
    mask = {1: 4, 2: 3, 3: 7}[channels]
    assert (report["bits_per_sample"], report["sample_rate"], report["channels"],
            report["channel_mask"], report["frames"]) == (bits, rate, channels, mask, len(frames))
    pcm = b"".join(sample.to_bytes((bits + 7) // 8, "little", signed=True)
                   for frame in frames for sample in frame)
    assert report["pcm_md5"] == hashlib.md5(pcm).hexdigest()
    sha_prefix = b"FLACStudio-PCM-v1\0" + struct.pack("<IIII", rate, bits, channels, mask)
    assert report["pcm_sha256"] == hashlib.sha256(sha_prefix + pcm).hexdigest()


def reject(root, name, data):
    source = root / f"{name}.aif"
    source.write_bytes(data)
    target = root / f"{name}.flac"
    cli("convert", source, target, expected=3)
    assert source.read_bytes() == data and not target.exists()


def patch(data, position, value):
    return data[:position] + value + data[position + len(value):]


with tempfile.TemporaryDirectory(prefix="FLAC-Studio-AIFF-") as temp:
    root = Path(temp)
    source_dir = root / "測試 日本語" / ("a" * 112) / ("b" * 112)
    source_dir.mkdir(parents=True)
    for i, rate in enumerate((44100, 48000, 88200, 96000, 176400, 192000)):
        for bits in (8, 16, 20, 24, 32):
            channels = 1 + i % 3
            frames = samples(bits, channels)
            source = source_dir / f"{bits}-{rate}.AIFF"
            source.write_bytes(aiff_bytes(bits, rate, channels, frames))
            aiff = root / f"{bits}-{rate}.aif"
            flac = root / f"{bits}-{rate}.flac"
            wav = root / f"{bits}-{rate}.wav"
            assert cli("info", source)["format"] == "AIFF"
            check_pcm(cli("convert", source, flac)["pcm"], bits, rate, channels, frames)
            check_pcm(cli("convert", source, wav)["pcm"], bits, rate, channels, frames)
            first = flac if i % 2 else wav
            check_pcm(cli("convert", first, aiff)["pcm"], bits, rate, channels, frames)
            assert aiff.read_bytes() == aiff_bytes(bits, rate, channels, frames)
            assert cli("verify", source, aiff)["pcm_equal"]

    frames = samples(24, 2)
    for compression in (b"sowt", b"NONE"):
        source = root / (compression.decode() + ".aifc")
        extra = iff_chunk(b"NAME", b"Title") + iff_chunk(b"AUTH", b"Artist") + iff_chunk(b"UNKN", b"x")
        source.write_bytes(aiff_bytes(24, 48000, 2, frames, compression=compression, offset=7,
                                      metadata=extra, ssnd_first=True))
        assert cli("info", source)["format"] == "AIFF-C"
        for ext in ("wav", "flac"):
            target = root / (compression.decode() + "." + ext)
            report = cli("convert", source, target)
            assert report["warnings"]
            check_pcm(report["pcm"], 24, 48000, 2, frames)
            tags = cli("info", target)["text_tags" if ext == "wav" else "vorbis_comments"]
            assert tags == ["TITLE=Title", "ARTIST=Artist"]
            converted = root / f"{compression.decode()}-from-{ext}.aiff"
            cli("convert", target, converted)
            assert cli("info", converted)["text_tags"] == tags

    batch_dir = root / "batch"
    nested = batch_dir / "再帰"
    nested.mkdir(parents=True)
    (nested / "content.aIFC").write_bytes(aiff_bytes(24, 48000, 2, frames, compression=b"NONE"))
    (nested / "content.aif").write_bytes(aiff_bytes(24, 48000, 2, frames))
    out = root / "converted"
    entries = cli("batch", batch_dir, "--output-dir", out, "--format", "wav", "--recursive",
                  "--preserve-folders", "--suffix")["items"]
    assert len(entries) == 2 and all(item["status"] == "succeeded" for item in entries)
    assert (out / "再帰" / "content.wav").is_file() and (out / "再帰" / "content-2.wav").is_file()
    assert len(cli("benchmark", nested / "content.aif", "--levels", "0,8")["trials"]) == 2
    mismatch_name = root / "actually-aiff.wav"
    mismatch_name.write_bytes(aiff_bytes(24, 48000, 2, frames))
    assert cli("info", mismatch_name)["format"] == "AIFF"
    cli("batch", source_dir / "16-44100.AIFF", "--output-dir", out, "--format", "aifc", expected=2)

    data = aiff_bytes(24, 48000, 2, frames)
    reject(root, "truncated", data[:-2])
    reject(root, "chunk-overflow", patch(data, 16, b"\xff" * 4))
    reject(root, "frame-overflow", patch(data, 22, b"\xff" * 4))
    reject(root, "invalid-offset", patch(data, 46, b"\xff" * 4))
    reject(root, "negative-rate", patch(data, 28, b"\xc0"))
    reject(root, "fractional-rate", patch(data, 37, b"\x01"))
    reject(root, "ambiguous-layout", patch(data, 20, b"\x00\x04"))
    reject(root, "unsupported-float", aiff_bytes(24, 48000, 2, frames, compression=b"fl32"))
    aifc = aiff_bytes(24, 48000, 2, frames, compression=b"sowt")
    reject(root, "invalid-version", patch(aifc, 20, b"\0" * 4))
    reject(root, "missing-version", patch(aifc, 12, b"UNKN"))
    reject(root, "invalid-compression-name", patch(aifc, 54, b"\xff"))
    pad = aiff_bytes(20, 48000, 2, samples(20, 2))
    reject(root, "nonzero-pcm-padding", patch(pad, 56, bytes([pad[56] | 1])))

    # 只改測試檔的 STREAMINFO 樣本數，即可驗證輸出大小在寫入 PCM 前遭拒。
    original = (root / "32-192000.flac").read_bytes()
    packed = int.from_bytes(original[18:26], "big")
    advertised = (packed & ~((1 << 36) - 1)) | (1 << 31)
    oversized = root / "advertised-too-large.flac"
    oversized.write_bytes(patch(original, 18, advertised.to_bytes(8, "big")))
    rejected_target = root / "too-large.aiff"
    result = cli("convert", oversized, rejected_target, expected=3)
    assert "AIFF" in result["error"] and "32" in result["error"], result
    assert not rejected_target.exists()
