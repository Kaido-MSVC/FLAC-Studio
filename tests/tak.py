"""Generate bounded TAK fixtures locally and compare both vendor and studio decoders."""

import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile


def run(*args, cwd=None, code=0, env=None, output=False):
    result = subprocess.run(args, cwd=cwd, env=env, capture_output=True, timeout=30)
    assert result.returncode == code, (args, result.returncode, result.stdout, result.stderr)
    if code == 0:
        return result.stdout
    return (result.stdout if output else result.stderr).decode("utf-8", errors="replace")


def riff_pcm(path):
    data = path.read_bytes()
    assert data[:4] == b"RIFF" and data[8:12] == b"WAVE", path
    offset = 12
    while offset + 8 <= len(data):
        name, count = struct.unpack_from("<4sI", data, offset)
        offset += 8
        if name == b"data":
            assert offset + count <= len(data), path
            return data[offset : offset + count]
        offset += count + (count % 2)
    raise AssertionError(f"No data chunk in {path}")


def fixture(path, width, valid, rate, channels, mask, frames, extensible):
    block = channels * width
    bits = width * 8
    fmt = struct.pack("<HHIIHH", 0xFFFE if extensible else 1, channels, rate, rate * block, block, bits)
    if extensible:
        fmt += struct.pack("<HHI", 22, valid, mask) + bytes.fromhex("0100000000001000800000aa00389b71")
    period = 4096
    pcm, signed = bytearray(), bytearray()
    limit = 1 << (valid - 1)
    output_width = (valid + 7) // 8
    for frame in range(period):
        for channel in range(channels):
            value = ((frame * (199 + channel * 40) + channel * 73) % (limit * 2)) - limit
            if frame == 1:
                value = limit - 1
            stored = value << (bits - valid)
            pcm.extend((stored + 128 if width == 1 else stored).to_bytes(width, "little", signed=width != 1))
            signed.extend(value.to_bytes(output_width, "little", signed=True))
    cycles, tail = divmod(frames, period)
    raw = pcm * cycles + pcm[:tail * block]
    normalized = signed * cycles + signed[:tail * channels * output_width]
    content = b"WAVEfmt " + struct.pack("<I", len(fmt)) + fmt + b"data" + struct.pack("<I", len(raw)) + raw
    content += b"\0" * (len(raw) % 2)
    path.write_bytes(b"RIFF" + struct.pack("<I", len(content)) + content)
    return raw, normalized


def main(probe, sdk, evidence):
    evidence.mkdir(exist_ok=True)
    takc = sdk / "Applications" / "Takc.exe"
    dll64 = sdk / "Deco_Lib" / "x64" / "tak_deco_lib.dll"
    dll86 = sdk / "Deco_Lib" / "x86" / dll64.name
    report = {}
    with tempfile.TemporaryDirectory(prefix="flac-studio-tak-", dir=evidence) as directory:
        work = Path(directory)
        driver = Path(shutil.copy2(probe, work))
        # ASan 建置的執行階段依 CTest 環境解析，測試目錄只放各案例要求的 TAK DLL。
        dll = work / dll64.name
        shutil.copy2(dll64, dll)
        metrics = []
        cases = [
            ("mono8", 1, 8, 44100, 1, 0x4, "0", True),
            ("stereo16", 2, 16, 48000, 2, 0x3, "2m", False),
            ("surround24", 3, 24, 96000, 6, 0x60F, "4m", True),
            ("stereo24", 3, 24, 192000, 2, 0x3, "1", True),
            ("valid20", 3, 20, 48000, 2, 0x3, "2", True),
            ("custom", 2, 16, 48000, 4, 0x603, "2", True),
            ("bounded", 3, 24, 96000, 6, 0x60F, "0", True),
        ]
        for name, width, valid, rate, channels, mask, preset, md5 in cases:
            frames = 4_194_305 if name == "bounded" else 32771
            wave, tak, independent = [work / f"{name}.{suffix}" for suffix in ("wav", "tak", "oracle.wav")]
            raw, signed = fixture(wave, width, valid, rate, channels, mask, frames, channels > 2 or valid != width * 8)
            switches = ["-md5"] if md5 else []
            run(takc, "-e", f"-p{preset}", *switches, wave, tak)
            if name != "bounded":
                run(takc, "-d", *switches, tak, independent)
                assert riff_pcm(independent) == raw, name
            if name == "mono8":
                unicode_path = work / "音訊_日本語_🎵"
                unicode_path.mkdir()
                tak = tak.rename(unicode_path / "解碼_測試_🎶.tak")
                sdk_metrics = json.loads(run(driver, "sdk", tak))
                assert sdk_metrics == {
                    "file_w": True, "md5_present": True,
                    "seek_a": int.from_bytes(signed[127:128], "little", signed=True),
                    "seek_b": int.from_bytes(signed[16407:16408], "little", signed=True),
                }, sdk_metrics
                report["sdk"] = sdk_metrics
            if name == "stereo16":
                assert json.loads(run(driver, "sdk", tak))["md5_present"] is False
            output = tak.with_suffix(".flac")
            if name == "custom":
                message = run(driver, "convert", tak, output, code=1)
                assert "Streamable Subset" in message and not output.exists(), message
            result = json.loads(run(driver, name if name == "custom" else "convert", tak, output))
            expected = {
                "rate": rate, "bits": valid, "channels": channels, "mask": mask, "frames": frames,
                "tak_md5": hashlib.md5(raw).hexdigest() if md5 else "",
                "pcm_md5": hashlib.md5(signed).hexdigest(),
                "pcm_sha256": hashlib.sha256(
                    b"FLACStudio-PCM-v1\0" + struct.pack("<IIII", rate, valid, channels, mask) + signed
                ).hexdigest(),
            }
            assert all(result[k] == v for k, v in expected.items()), (name, result, expected)
            with output.open("rb") as stream:
                assert stream.read(4) == b"fLaC"
            metrics.append(result | {"case": name, "preset": preset, "raw_pcm_bytes": len(raw),
                                     "tak_bytes": tak.stat().st_size, "flac_bytes": output.stat().st_size})
        report["conversions"] = metrics
        unsupported = work / "surround8ch.wav"
        fixture(unsupported, 2, 16, 48000, 8, 0x63F, 32771, True)
        report["vendor_rejects_8ch"] = run(
            takc, "-e", "-p3", unsupported, unsupported.with_suffix(".tak"), code=2, output=True
        ).strip()
        assert "Audio format not supported" in report["vendor_rejects_8ch"]

        good = work / "stereo16.tak"
        target = work / "rejected.flac"
        first_bytes = good.read_bytes()
        invalid_samples = {
            "invalid": b"Not an audio file",
            "truncated": first_bytes[: len(first_bytes) // 2],
            "truncated_tail": first_bytes[:-1],
            "damaged": first_bytes[: len(first_bytes) // 2] + bytes(64) + first_bytes[len(first_bytes) // 2 + 64 :],
        }
        for label, data in invalid_samples.items():
            source = work / f"{label}.tak"
            source.write_bytes(data)
            message = run(driver, "convert", source, target, code=1)
            assert "TAK" in message and not target.exists(), message
            report[label] = message.strip()

        # Use two vendor-written MD5 blocks, keeping the donor's block CRC intact.
        original = (work / "valid20.tak").read_bytes()
        original_pcm = riff_pcm(work / "valid20.wav")
        original_digest = hashlib.md5(original_pcm).digest()
        donor_wave, donor_tak = work / "donor.wav", work / "donor.tak"
        waveform = (work / "valid20.wav").read_bytes()
        pcm_start = waveform.index(original_pcm)
        donor_pcm = bytearray(original_pcm)
        donor_pcm[0] ^= 0x10
        donor_wave.write_bytes(waveform[:pcm_start] + donor_pcm + waveform[pcm_start + len(donor_pcm):])
        run(takc, "-e", "-md5", donor_wave, donor_tak)
        donor = donor_tak.read_bytes()
        old_offset = original.index(original_digest)
        new_offset = donor.index(hashlib.md5(donor_pcm).digest())
        assert original[old_offset - 4:old_offset] == donor[new_offset - 4:new_offset]
        assert original[old_offset - 4] == 6  # TAK metadata type for the MD5 block
        end = old_offset + 19  # 16-byte digest and three-byte block CRC
        mismatch = work / "mismatched-md5.tak"
        mismatch.write_bytes(original[:old_offset] + donor[new_offset:new_offset + 19] + original[end:])
        report["wrong_source_md5"] = run(driver, "convert", mismatch, target, code=1).strip()
        assert "differs from the stored source MD5" in report["wrong_source_md5"] and not target.exists()

        report["cancel"] = run(driver, "cancel", good, target, code=3).strip()
        assert not target.exists()
        target.write_bytes(b"existing")
        report["existing_output"] = run(driver, "convert", good, target, code=1).strip()
        assert target.read_bytes() == b"existing"
        target.unlink()

        # 完成轉換的程序已卸載 DLL；在同一實例內再次以 SDK 測試開啟與定位。
        assert json.loads(run(driver, "sdk", good))["file_w"]
        nearby = work / "untrusted"
        nearby.mkdir()
        dll.rename(nearby / dll.name)
        env = os.environ.copy()
        env["PATH"] = str(nearby) + os.pathsep + env["PATH"]
        report["missing_dll"] = run(driver, "convert", good, target, cwd=nearby, code=1, env=env).strip()
        assert "unavailable" in report["missing_dll"] and not target.exists()
        shutil.copy2(dll86, dll)
        report["x86_dll"] = run(driver, "convert", good, target, code=1).strip()
        assert "x64" in report["x86_dll"] and not target.exists()
        original = dll64.read_bytes()
        dll.write_bytes(original[:-1] + bytes([original[-1] ^ 1]))
        report["wrong_dll_hash"] = run(driver, "convert", good, target, code=1).strip()
        assert "SHA-256" in report["wrong_dll_hash"] and not target.exists()
        assert not any(entry.name.lower().startswith(".flac-studio") for entry in work.iterdir())
    (evidence / "tak-results.json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    print(json.dumps(report, ensure_ascii=True))


if __name__ == "__main__":
    main(*(Path(arg).resolve() for arg in sys.argv[1:]))
