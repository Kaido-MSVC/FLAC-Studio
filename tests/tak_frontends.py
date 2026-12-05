"""Run TAK workflows through the published GUI and CLI entry paths."""

import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

from tak import fixture, run


def ape_tag(items):
    body = b"".join(
        struct.pack("<II", len(value), flags) + key.encode("ascii") + b"\0" + value
        for key, flags, value in items
    )

    def descriptor(flags):
        return struct.pack("<8sIIII8x", b"APETAGEX", 2000, len(body) + 32, len(items), flags)

    return descriptor(0xA0000000) + body + descriptor(0x80000000)


def covers():
    def png_chunk(kind, content):
        block = kind + content
        return struct.pack(">I", len(content)) + block + struct.pack(">I", zlib.crc32(block))

    def jpeg_segment(marker, content):
        return bytes([255, marker]) + struct.pack(">H", len(content) + 2) + content

    png = (b"\x89PNG\r\n\x1a\n" +
           png_chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 2, 0, 0, 0)) +
           png_chunk(b"IDAT", zlib.compress(b"\0\x80\xb0\xd0")) + png_chunk(b"IEND", b""))
    huffman = b"\x01" + bytes(16)
    jpeg = (b"\xff\xd8" + jpeg_segment(0xDB, b"\0" + bytes([16]) * 64) +
            jpeg_segment(0xC0, struct.pack(">BHHBBBB", 8, 8, 8, 1, 1, 0x11, 0)) +
            jpeg_segment(0xC4, b"\0" + huffman + b"\x10" + huffman) +
            jpeg_segment(0xDA, b"\x01\x01\x00\x00\x3f\x00") + b"\x3f\xff\xd9")
    return jpeg, png


def stage(driver, gui, target):
    target.mkdir()
    for binary in (driver, gui):
        shutil.copy2(binary, target)
    for library in driver.parent.glob("Qt6*.dll"):
        shutil.copy2(library, target)
    shutil.copy2(driver.parent / "qt.conf", target)
    for plugins in ("imageformats", "platforms", "styles"):
        shutil.copytree(driver.parent / plugins, target / plugins)
    return target / driver.name, target / gui.name


def main(cli_source, gui_source, sdk, evidence):
    evidence.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="tak-frontends-", dir=evidence) as scratch:
        root = Path(scratch)
        cli, gui = stage(cli_source, gui_source, root / "app")
        dll = cli.parent / "tak_deco_lib.dll"
        shutil.copy2(sdk / "Deco_Lib" / "x64" / dll.name, dll)
        env = os.environ.copy()
        env.update(QT_SCALE_FACTOR="1", QT_PLUGIN_PATH="", QT_QPA_PLATFORM_PLUGIN_PATH="")

        def command(*args, code=0, structured=True):
            flags = ["--json"] if structured else []
            result = subprocess.run([cli, "--lang", "en-US", *args, *flags], capture_output=True, timeout=30)
            assert result.returncode == code, (args, result)
            return json.loads(result.stdout) if structured else result.stdout

        base = root / "base.wav"
        raw, signed = fixture(base, 1, 8, 44100, 1, 4, 32771, False)
        original = root / "base-md5.tak"
        no_md5 = root / "base-no-md5.tak"
        encoder = sdk / "Applications" / "Takc.exe"
        run(encoder, "-e", "-p2", "-md5", base, original)
        run(encoder, "-e", "-p0", base, no_md5)
        source = root / "音樂_試聽"
        source.mkdir()
        first = source / "音訊_日本語_🎵.tak"
        second = source / "另一首.TAK"
        jpeg, png = covers()
        tagged = [
            ("Artist", 0, "藝人一\0作者二".encode()),
            ("Album Artist", 0, "專輯作者".encode()),
            ("Custom Field", 0, "私用標籤\0值二".encode()),
            ("ReplayGain_Track_Gain", 0, b"-7.31 dB"),
            ("ReplayGain_Album_Peak", 0, b"0.980000"),
            ("Track", 0, b"2/12"),
            ("Comment", 0, b"first\nsecond\x1b[2J"),
            ("Cover Art (Front)", 2, "前封面.jpg".encode() + b"\0" + jpeg),
            ("Cover Art (Back)", 2, "裏面.png".encode() + b"\0" + png),
            ("Unmapped Binary", 2, b"\x00\x01\x02"),
            ("External Link", 4, b"example.txt"),
            ("Cover Art (Media)", 2, b"invalid.gif\0GIF89a"),
            ("WAVEFORMATEXTENSIBLE_CHANNEL_MASK", 0, b"0x3"),
            ("Bad UTF8", 0, b"\xff"),
        ]
        first.write_bytes(original.read_bytes() + ape_tag(tagged))
        shutil.copy2(no_md5, second)

        result = command("info", first)
        assert (result["format"], result["sample_rate"], result["bits_per_sample"], result["channels"]) == ("TAK", 44100, 8, 1)
        output = root / "輸出.flac"
        result = command("convert", first, output, "--level", "2", "--block-size", "1024")
        assert result["pcm_equal"] and result["source_tak_md5_verified"]
        assert result["source_tak_md5"] == hashlib.md5(raw).hexdigest()
        digest = hashlib.sha256(b"FLACStudio-PCM-v1\0" + struct.pack("<IIII", 44100, 8, 1, 4) + signed).hexdigest()
        assert result["pcm"]["pcm_sha256"] == digest
        for name in ["Unmapped Binary", "External Link", "Cover Art (Media)",
                     "WAVEFORMATEXTENSIBLE_CHANNEL_MASK", "Bad UTF8"]:
            assert any(name in message for message in result["warnings"]), result["warnings"]
        assert command("verify", base, output)["pcm_equal"]
        comments = command("info", output)["vorbis_comments"]
        assert set(comments) == {
            "Artist=藝人一", "Artist=作者二", "ALBUMARTIST=專輯作者", "Custom Field=私用標籤",
            "Custom Field=值二", "REPLAYGAIN_TRACK_GAIN=-7.31 dB", "REPLAYGAIN_ALBUM_PEAK=0.980000",
            "TRACKNUMBER=2", "TOTALTRACKS=12", "Comment=first\nsecond\x1b[2J",
        }, comments
        text = command("info", output, structured=False)
        assert b"first\\u000asecond\\u001b[2J" in text and b"\x1b" not in text
        pictures = command("cover-list", output)
        for index, (suffix, image) in enumerate((("jpg", jpeg), ("png", png))):
            exported = root / f"export-{index}.{suffix}"
            command("cover-export", output, str(index + 1), exported)
            assert exported.read_bytes() == image

        batch = root / "批次"
        results = command("batch", source, "--output-dir", batch, "--jobs", "2")
        assert results["failed"] == 0 and len(results["items"]) == 2
        assert {record["conversion"]["source_tak_md5_verified"] for record in results["items"]} == {True, False}
        for record in results["items"]:
            converted = record["conversion"]
            assert converted["pcm"]["pcm_sha256"] == digest
            if not converted["source_tak_md5_verified"]:
                assert converted["source_tak_md5"] is None

        assert command("verify", first)["source_tak_md5_verified"]
        assert not command("verify", second)["source_tak_md5_verified"]
        comparison = command("verify", first, second)
        assert comparison["pcm_equal"] and comparison["source_tak_md5_verified"]
        assert comparison["comparison_tak_md5"] is None and not comparison["comparison_tak_md5_verified"]
        for suffix, kind, flags in (("wav", b"RIFF", []), ("rf64", b"RF64", []), ("bw64", b"BW64", []),
                                    ("auto.wav", b"RIFF", ["--format", "auto"])):
            wave = root / f"test.{suffix}"
            report = command("convert", first, wave, *flags)
            assert report["pcm"]["pcm_sha256"] == digest and report["source_tak_md5_verified"]
            assert wave.read_bytes().startswith(kind)
            assert command("verify", wave, first)["comparison_tak_md5_verified"]
        mixed_wave = root / "surround20.wav"
        mixed_pcm, _ = fixture(mixed_wave, 3, 20, 48000, 6, 0x60F, 16001, True)
        mixed_tak = root / "surround20.tak"
        run(encoder, "-e", "-p0", "-md5", mixed_wave, mixed_tak)
        for suffix in ("wav", "rf64", "bw64"):
            decoded = root / f"surround20-out.{suffix}"
            report = command("convert", mixed_tak, decoded)
            assert report["source_tak_md5"] == hashlib.md5(mixed_pcm).hexdigest()
            assert (report["pcm"]["bits_per_sample"], report["pcm"]["channel_mask"]) == (20, 0x60F)
            assert command("verify", decoded, mixed_wave)["pcm_equal"]
        benchmark = command("benchmark", first, "--levels", "0,5")
        assert benchmark["input_bytes"] == first.stat().st_size and len(benchmark["trials"]) == 2
        truncated = root / "截斷.tak"
        truncated.write_bytes(original.read_bytes()[: original.stat().st_size // 2])
        failed_output = root / "failed.flac"
        assert "TAK" in command("convert", truncated, failed_output, code=3)["error"]
        assert not failed_output.exists()
        malformed_tag = root / "malformed-tag.tak"
        malformed_tag.write_bytes(original.read_bytes() + ape_tag([("Title", 0, b"ok")])[:-40] +
                                  ape_tag([("Title", 0, b"ok")])[-32:])
        assert command("tags", malformed_tag)["read_only"]
        refused = root / "malformed-tag-copy.tak"
        command("tag-edit", malformed_tag, refused, "--set-tag", "Title=Rejected", code=3)
        assert not refused.exists()
        malformed_report = command("convert", malformed_tag, root / "malformed-tag.flac")
        assert malformed_report["pcm_equal"] and any("APEv2" in warning for warning in malformed_report["warnings"])
        # 原廠 DLL 遇到最高位元為 1 的項目長度會丟出例外，標籤不得交給 SDK 解析。
        overflow = bytearray(ape_tag([("Title", 0, b"ok"), ("Artist", 0, b"x")]))
        overflow[32:36] = struct.pack("<I", 0x80000000)
        overflow_tag = root / "overflow-tag.tak"
        overflow_tag.write_bytes(original.read_bytes() + bytes(overflow))
        assert command("tags", overflow_tag) == {"read_only": True, "tags": []}
        assert command("cover-list", overflow_tag)["pictures"] == []
        command("tag-edit", overflow_tag, refused, "--set-tag", "Title=Rejected", code=3)
        assert not refused.exists()
        overflow_report = command("convert", overflow_tag, root / "overflow-tag.flac")
        assert overflow_report["pcm"]["pcm_sha256"] == digest
        assert any("APEv2" in warning for warning in overflow_report["warnings"])
        first_before = first.read_bytes()
        edited = root / "edited.tak"
        changes = command("tag-edit", first, edited, "--set-tag", "Custom Field=更新",
                          "--append-tag", "Custom Field=日本語", "--remove-tag", "Track")
        assert changes["pcm"]["pcm_sha256"] == digest and changes["pcm"]["source_tak_md5_verified"]
        assert first.read_bytes() == first_before and edited.read_bytes().startswith(original.read_bytes())
        assert b"Unmapped Binary\0\x00\x01\x02" in edited.read_bytes()
        assert b"External Link\0example.txt" in edited.read_bytes()
        tags = command("tags", edited)["tags"]
        assert "Custom Field=更新" in tags and "Custom Field=日本語" in tags
        assert "ReplayGain_Track_Gain=-7.31 dB" in tags and not any(tag.startswith("Track=") for tag in tags)
        png_file = root / "import.png"
        png_file.write_bytes(png)
        replaced = root / "replaced.tak"
        command("cover-replace", edited, replaced, "1", png_file, "--picture-type", "3")
        exported = root / "edited-cover.png"
        command("cover-export", replaced, "1", exported)
        assert exported.read_bytes() == png
        removed = root / "removed.tak"
        command("cover-remove", replaced, removed, "1")
        assert [cover["type"] for cover in command("cover-list", removed)["pictures"]] == [4]
        with_cover = root / "added-cover.tak"
        command("cover-add", second, with_cover, png_file)
        assert command("cover-list", with_cover)["pictures"][0]["type"] == 3
        tag_batch = command("tag-batch", first, second, output, "--output-dir", root / "tags-batch",
                            "--set-tag", "Title=Batch")
        assert tag_batch["failed"] == 0 and len(tag_batch["items"]) == 3
        gui_output = root / "gui-output"
        run(gui, "--tak-workflow", first, second, gui_output, env=env)
        gui_flac = gui_output / first.with_suffix(".flac").name
        assert command("info", gui_flac)["vorbis_comments"] == comments
        assert command("cover-list", gui_flac) == pictures

        dll.rename(root / dll.name)
        missing = command("convert", first, failed_output, code=3)["error"]
        assert "TAK 功能無法使用" in missing and not failed_output.exists()
        assert command("convert", base, root / "ordinary.flac")["pcm_equal"]
        run(gui, "--tak-missing", first, base, root / "gui-missing", env=env)
        recorded = {"cli_pcm_sha256": digest, "input_tags": comments, "cover_list": pictures,
                    "jpeg_sha256": hashlib.sha256(jpeg).hexdigest(), "png_sha256": hashlib.sha256(png).hexdigest(),
                    "omission_warnings": result["warnings"], "malformed_tag": malformed_report["warnings"],
                    "batch_jobs": len(results["items"]), "missing_dll": missing,
                    "gui": "TAK file picker, folder picker, drag-drop, batch, PCM and missing DLL mixed batch"}
    (evidence / "tak-frontends-results.json").write_text(json.dumps(recorded, ensure_ascii=False, indent=2), "utf-8")
    print(json.dumps(recorded, ensure_ascii=True))


if __name__ == "__main__":
    main(*(Path(arg).resolve() for arg in sys.argv[1:]))
