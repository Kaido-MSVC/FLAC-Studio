import hashlib
import json
import pathlib
import struct
import subprocess
import sys
import tempfile
import wave


def run(*args, expected=0, obj=False):
    result = subprocess.run([sys.argv[1], *map(str, args)], capture_output=True, timeout=35)
    assert result.returncode == expected, (args, result.returncode, result.stdout, result.stderr)
    return json.loads(result.stdout) if obj else result.stdout.decode("utf-8")


assert f"FLAC Studio {sys.argv[2]}" in run("--version")
assert "--block-size" in run("--help")
for language, usage in (("zh-TW", "用法"), ("ja-JP", "使い方"), ("en-US", "Usage")):
    assert usage in run("--lang", language, "--help")
run("--lang", "de-DE", "--help", expected=2)
with tempfile.TemporaryDirectory(prefix="FLAC-Studio-CLI-") as temp:
    root = pathlib.Path(temp)
    source = root / "甲" / "臺灣 日本語 ♪.wav"
    source.parent.mkdir()
    errors = [run("info", root / "missing %1.wav", "--lang", lang, "--json", expected=3, obj=True)
              for lang in ("auto", "zh-TW", "ja-JP", "en-US")]
    assert errors.count(errors[0]) == len(errors) and "missing %1.wav" in errors[0]["error"]
    data = b"".join(struct.pack("<hh", n, -n) for n in range(-4000, 4000))
    with wave.open(str(source), "wb") as wav:
        wav.setparams((2, 2, 44100, 0, "NONE", ""))
        wav.writeframes(data)
    output = root / "編碼.flac"
    encoded = run("convert", source, output, "--threads", "2", "--block-size", "1024", "--json", obj=True)
    assert encoded["pcm_equal"] and encoded["pcm"]["pcm_md5"] == hashlib.md5(data).hexdigest()
    prefix = b"FLACStudio-PCM-v1\0" + struct.pack("<IIII", 44100, 16, 2, 3)
    assert encoded["pcm"]["pcm_sha256"] == hashlib.sha256(prefix + data).hexdigest()
    assert run("info", output, "--json", obj=True)["frames"] == 8000
    assert run("verify", source, output, "--json", obj=True)["pcm_equal"]
    raw_flac = output.read_bytes()
    offset = 4
    while True:
        marker = raw_flac[offset]
        end = offset + 4 + int.from_bytes(raw_flac[offset + 1:offset + 4], "big")
        if marker & 127 == 4:
            break
        assert not marker & 128
        offset = end
    tag = b"COMMENT=first\nsecond"
    comment = struct.pack("<I", 4) + b"test" + struct.pack("<II", 1, len(tag)) + tag
    tagged = root / "tagged.flac"
    tagged.write_bytes(raw_flac[:offset] + bytes([marker]) + len(comment).to_bytes(3, "big") +
                       comment + raw_flac[end:])
    text = run("info", tagged)
    assert "COMMENT=first\\u000asecond" in text and "COMMENT=first\nsecond" not in text
    assert run("info", tagged, "--json", obj=True)["vorbis_comments"] == [tag.decode()]
    run("convert", source, output, "--json", expected=3, obj=True)
    run("convert", source, root / "bad.flac", "--verify", "invalid", expected=2)
    invalid_batch = root / "invalid-output"
    run("batch", source, "--output-dir", invalid_batch, "--verify", "invalid", expected=2)
    run("batch", source, "--output-dir", invalid_batch, "--memory", "16", expected=3)
    assert not invalid_batch.exists()
    options = root / "設定.json"
    run("profile-save", options, "--level", "2", "--padding", "0")
    assert json.loads(options.read_text("utf-8"))["encoder"] == {"level": 2, "padding": 0}
    run("profile-save", options, "--level", "8", expected=3)
    hostile = root / "控制字元.json"
    hostile.write_text(json.dumps({"version": 1, "encoder": {"\x1b]0;x\x07\x1b[2K\rOK‮": 1}}), "utf-8")
    result = subprocess.run([sys.argv[1], "--lang", "en-US", "profile-save", root / "x.json", "--profile", hostile],
                            capture_output=True, timeout=35)
    assert result.returncode == 3 and not (root / "x.json").exists(), result
    assert b"\\u001b]0;x\\u0007\\u001b[2K\\u000dOK\\u202e" in result.stderr, result.stderr
    assert not any(byte in result.stderr for byte in b"\x1b\x07") and b"\rOK" not in result.stderr, result.stderr
    assert "\x1b]0;x" in run("profile-save", root / "x.json", "--profile", hostile, "--json", expected=3, obj=True)["error"]
    batch = run("batch", root / "甲", "--profile", options, "--output-dir", root / "批次",
                "--json", obj=True)
    assert batch["failed"] == 0 and batch["items"][0]["status"] == "succeeded"
    collided = run("batch", source, "--output-dir", root / "批次", "--json", expected=3, obj=True)
    assert collided["failed"] == 1

    exported = root / "比較.json"
    levels = run("benchmark", source, "--levels", "0,5,8", "--trials", "2", "--seconds", "20",
                 "--report", exported, "--json", obj=True)
    assert levels == json.loads(exported.read_text("utf-8"))
    assert len(levels["trials"]) == 2 and all(trial["pcm_equal"] for trial in levels["trials"])
    assert len({trial["pcm_sha256"] for trial in levels["trials"]}) == 1
    best = levels["trials"][levels["best_index"]]
    assert best["output_bytes"] == min(trial["output_bytes"] for trial in levels["trials"])
    assert 0 < best["output_metadata_bytes"] < best["output_bytes"] and best["speed_x"] > 0
    search = run("benchmark", source, "--search", "--trials", "3", "--json", obj=True)
    assert len(search["trials"]) == 3 and search["best_index"] is not None
    profile_trial = run("benchmark", source, "--candidate", options, "--json", obj=True)
    assert profile_trial["trials"][0]["encoder"] == {"level": 2, "padding": 0}

    # Sparse STREAMINFO can be legal. A partial final frame cannot be.
    stream = bytearray(output.read_bytes())
    stream[18:26] = (int.from_bytes(stream[18:26], "big") & ~((1 << 36) - 1)).to_bytes(8, "big")
    stream[26:42] = bytes(16)
    unknown_size = root / "無總長度.flac"
    unknown_size.write_bytes(stream)
    assert run("verify", unknown_size, "--json", obj=True)["frames"] == 8000
    tail = root / "尾端截斷.flac"
    tail.write_bytes(stream[:-1])
    run("verify", tail, "--json", expected=3, obj=True)

    # 20 effective bits stored left-aligned in 24-bit WAV containers.
    samples = [-524288, 524287, -1, 0, 1] * 173
    raw = b"".join((sample << 4).to_bytes(3, "little", signed=True) for sample in samples)
    guid = bytes.fromhex("0100000000001000800000aa00389b71")
    fmt = struct.pack("<HHIIHHHHI", 0xfffe, 1, 48000, 144000, 3, 24, 22, 20, 4) + guid
    body = b"WAVEfmt " + struct.pack("<I", len(fmt)) + fmt
    body += b"data" + struct.pack("<I", len(raw)) + raw + bytes(len(raw) % 2)
    extended = root / "有效位元.wav"
    extended.write_bytes(b"RIFF" + struct.pack("<I", len(body)) + body)
    ext_encoded = root / "有效位元.flac"
    ext_decoded = root / "有效位元-解碼.wav"
    converted = run("convert", extended, ext_encoded, "--json", obj=True)
    assert converted["pcm"]["bits_per_sample"] == 20
    packed = b"".join(sample.to_bytes(3, "little", signed=True) for sample in samples)
    assert converted["pcm"]["pcm_md5"] == hashlib.md5(packed).hexdigest()
    run("convert", ext_encoded, ext_decoded)
    assert run("verify", extended, ext_decoded, "--json", obj=True)["pcm_equal"]
    invalid_padding = root / "填補位元錯誤.wav"
    modified = bytearray(extended.read_bytes())
    modified[68] ^= 1
    invalid_padding.write_bytes(modified)
    run("verify", invalid_padding, "--json", expected=3, obj=True)
