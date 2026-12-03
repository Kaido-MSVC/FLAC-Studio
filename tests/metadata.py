"""Cross-check Metadata with Mutagen and integer PCM with SoundFile/libsndfile.

Requires mutagen, soundfile and numpy on the selected test interpreter.
"""

from collections import Counter, defaultdict
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

import mutagen
from mutagen.flac import FLAC, Picture
from mutagen.id3 import APIC, COMM, ID3, TXXX, UFID, Frames
import numpy as np
import soundfile as sf


EXE = Path(sys.argv[1]).resolve()
RATE = 44100
SAMPLES = np.array([(i * 3571 % 65536 - 32768, 32600 - i * 7121 % 65000)
                    for i in range(3072)], dtype=np.int16)
FIELDS = {
    "TIT2": ("TITLE", ["Noël — 臺灣 日本語 👩‍🚀 e\u0301"]),
    "TPE1": ("ARTIST", ["坂本 龍一", "Björk", "坂本 龍一"]),
    "TALB": ("ALBUM", ["專輯 · Café"]),
    "TPE2": ("ALBUMARTIST", ["演出者 / 藝人"]),
    "TDRC": ("DATE", ["2026-11-24"]),
    "TCON": ("GENRE", ["Ambient", "現代音樂"]),
    "TCOM": ("COMPOSER", ["李泰祥", "Dvořák"]),
    "TSRC": ("ISRC", ["TWA012600001"]),
    "TPUB": ("PUBLISHER", ["北極 Éditions"]),
}
CUSTOM = {
    "YEAR": ["2026"],
    "BARCODE": ["4710001234567"],
    "ASIN": ["B000000001"],
    "CATALOGNUMBER": ["臺-A001"],
    "MUSICBRAINZ_ALBUMID": ["b1bd81f6-7d00-4def-bd59-4ac0d4d4bcd7"],
    "MUSICBRAINZ_ARTISTID": ["d28c2a89-2850-4442-b5ae-140d153b7295"],
    "REPLAYGAIN_TRACK_GAIN": ["-3.15 dB"],
    "REPLAYGAIN_ALBUM_PEAK": ["0.992735"],
    "CUSTOM FIELD": ["élève", "", "東京", "élève", ""],
}
MB_ID = "5b4200a0-2be4-4a6e-9a7c-e761e3a99257"
COMMENT = "中文備註\nRésumé"
TOTALS = {"TRACKNUMBER": ["03"], "TOTALTRACKS": ["12"],
          "DISCNUMBER": ["2"], "TOTALDISCS": ["3"]}
ALIASES = {"MUSICBRAINZ ALBUM ID": "MUSICBRAINZ_ALBUMID",
           "MUSICBRAINZ ARTIST ID": "MUSICBRAINZ_ARTISTID"}

# Original image bytes are generated separately from the application. The JPEG
# fixture is a compact, 1200×1200 baseline image with a constant tone.
def pictures():
    import zlib

    def png_chunk(kind, content):
        payload = kind + content
        return struct.pack(">I", len(content)) + payload + struct.pack(">I", zlib.crc32(payload))

    ihdr = struct.pack(">IIBBBBB", 1, 1, 8, 2, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr) +
           png_chunk(b"IDAT", zlib.compress(b"\x00\x90\xb0\xd0")) + png_chunk(b"IEND", b""))
    # One quantization table, one DC code and one AC EOB code. The image has
    # 150×150 grayscale blocks, each encoded with two zero bits.
    def segment(marker, content):
        return b"\xff" + bytes([marker]) + struct.pack(">H", len(content) + 2) + content

    dht = bytes([1] + [0] * 16)
    jpeg = (b"\xff\xd8" + segment(0xDB, b"\0" + bytes([16]) * 64) +
            segment(0xC0, struct.pack(">BHHBBBB", 8, 1200, 1200, 1, 1, 0x11, 0)) +
            segment(0xC4, b"\0" + dht + b"\x10" + dht) +
            segment(0xDA, b"\x01\x01\x00\x00\x3f\x00") + bytes(5625) + b"\xff\xd9")
    return [(3, "image/jpeg", "前封面 - Café", jpeg), (4, "image/png", "裏面", png)]


IMAGES = pictures()
EXPECTED_IMAGES = [(kind, mime, desc, sha256(data).hexdigest()) for kind, mime, desc, data in IMAGES]
EXPECTED = dict([entry for entry in FIELDS.values()] + list(CUSTOM.items()) + list(TOTALS.items()))
EXPECTED.update(COMMENT=[COMMENT], MUSICBRAINZ_TRACKID=[MB_ID])


def chunk(kind, data, endian):
    return kind + struct.pack(endian + "I", len(data)) + data + b"\0" * (len(data) % 2)


def aiff_bytes(kind=b"AIFF", compression=b"NONE"):
    # 44100 as a big-endian 80-bit extended floating point value.
    common = struct.pack(">hIh", 2, len(SAMPLES), 16) + bytes.fromhex("400eac44000000000000")
    version = b""
    if kind == b"AIFC":
        common += compression + b"\0\0"
        version = chunk(b"FVER", bytes.fromhex("a2805140"), ">")
    pcm = SAMPLES.astype("<i2" if compression == b"sowt" else ">i2").tobytes()
    return chunk(b"FORM", kind + version + chunk(b"COMM", common, ">") +
                 chunk(b"SSND", bytes(8) + pcm, ">"), ">")


def pcm_file(path, compress=b"NONE"):
    if path.suffix == ".aifc":
        path.write_bytes(aiff_bytes(b"AIFC", compress))
    elif path.suffix == ".aiff":
        path.write_bytes(aiff_bytes())
    else:
        sf.write(path, SAMPLES, RATE, format="FLAC" if path.suffix == ".flac" else "WAV", subtype="PCM_16")


def add_chunks(path, *extra):
    data = path.read_bytes()
    endian = "<" if data[:4] == b"RIFF" else ">"
    body = data[8:] + b"".join(chunk(kind, value, endian) for kind, value in extra)
    path.write_bytes(data[:4] + struct.pack(endian + "I", len(body)) + body)


def read_chunks(path):
    endian = "<" if path.suffix == ".wav" else ">"
    stream = BytesIO(path.read_bytes())
    stream.seek(12)
    while header := stream.read(8):
        name, count = struct.unpack(endian + "4sI", header)
        payload = stream.read(count)
        assert len(payload) == count, (path, name)
        yield name, payload
        stream.seek(count % 2, 1)


def id3_fixture():
    tag = ID3()
    for key, (_, values) in FIELDS.items():
        tag.add(Frames[key](encoding=3, text=values))
    tag.add(Frames["TRCK"](encoding=3, text=["03/12"]))
    tag.add(Frames["TPOS"](encoding=3, text=["2/3"]))
    tag.add(COMM(encoding=3, lang="eng", desc="", text=[COMMENT]))
    tag.add(UFID(owner="http://musicbrainz.org", data=MB_ID.encode("ascii")))
    descriptions = {v: k.title().replace("Musicbrainz", "MusicBrainz") for k, v in ALIASES.items()}
    for key, values in CUSTOM.items():
        tag.add(TXXX(encoding=3, desc=descriptions.get(key, key), text=values))
    for kind, mime, desc, data in IMAGES:
        tag.add(APIC(encoding=3, mime=mime, type=kind, desc=desc, data=data))
    buffer = BytesIO()
    tag.save(buffer, padding=lambda _: 0)
    return buffer.getvalue()


DOWNGRADE_SOURCE = {
    "ALBUM": ["Carmen‐Fantasie"],
    "ARTIST": ["Anne‐Sophie Mutter"],
    "TITLE": ["Légende en sol mineur, op. 17"],
    "GENRE": ["Klassik"],
}
# JSON 報告的警告固定使用 zh-TW 清冊（Text::legacy），不隨 --lang 改變。
DOWNGRADED = "原生文字為 ID3 的 ASCII 降級版本，已略過。"
DISAGREE = "ID3 與容器原生文字不一致。不同的原生值已保留在獨立標籤。"


def downgrade_id3():
    tag = ID3()
    for frame_id, key in (("TALB", "ALBUM"), ("TPE1", "ARTIST"), ("TIT2", "TITLE"), ("TCON", "GENRE")):
        tag.add(Frames[frame_id](encoding=3, text=DOWNGRADE_SOURCE[key]))
    buffer = BytesIO()
    tag.save(buffer, padding=lambda _: 0)
    return buffer.getvalue()


def tagged_file(path, compress):
    pcm_file(path, compress)
    if path.suffix == ".flac":
        tagged = FLAC(path)
        for key, values in EXPECTED.items():
            tagged[key] = values
        for kind, mime, desc, data in IMAGES:
            picture = Picture()
            picture.type, picture.mime, picture.desc, picture.data = kind, mime, desc, data
            picture.width = picture.height = 1200 if kind == 3 else 1
            picture.depth = 8 if kind == 3 else 24
            tagged.add_picture(picture)
        tagged.save()
    else:
        add_chunks(path, (b"id3 " if path.suffix == ".wav" else b"ID3 ", id3_fixture()))


def read_metadata(path):
    if path.suffix == ".flac":
        metadata = FLAC(path)
        tags = {key.upper(): list(metadata.tags[key]) for key in metadata.tags.keys()} if metadata.tags else {}
        images = [(img.type, img.mime, img.desc, sha256(img.data).hexdigest()) for img in metadata.pictures]
        return tags, images
    tags = defaultdict(list)
    images = []
    for kind, payload in read_chunks(path):
        if kind.upper() != b"ID3 ":
            continue
        for entry in ID3(BytesIO(payload), translate=False).values():
            if entry.FrameID == "APIC":
                images.append((entry.type, entry.mime, entry.desc, sha256(entry.data).hexdigest()))
            elif entry.FrameID == "UFID":
                assert entry.owner == "http://musicbrainz.org"
                tags["MUSICBRAINZ_TRACKID"].append(entry.data.decode("ascii"))
            elif entry.FrameID == "TXXX":
                key = entry.desc.upper()
                tags[ALIASES.get(key, key)].extend(map(str, entry.text))
            elif entry.FrameID == "COMM":
                tags["COMMENT"].extend(map(str, entry.text))
            elif entry.FrameID in ("TRCK", "TPOS"):
                for value in map(str, entry.text):
                    number, separator, total = value.partition("/")
                    tags["TRACKNUMBER" if entry.FrameID == "TRCK" else "DISCNUMBER"].append(number)
                    if separator:
                        tags["TOTALTRACKS" if entry.FrameID == "TRCK" else "TOTALDISCS"].append(total)
            else:
                tags[FIELDS[entry.FrameID][0]].extend(map(str, entry.text))
    return dict(tags), images


def run(source, dest, *, reject=False):
    digest = sha256(source.read_bytes()).digest()
    result = subprocess.run([EXE, "convert", source, dest, "--json", "--lang", "en-US"], capture_output=True,
                            encoding="utf-8", timeout=35)
    assert sha256(source.read_bytes()).digest() == digest, source
    if reject:
        assert result.returncode == 3 and not dest.exists(), result
        return
    assert result.returncode == 0, result
    actual, rate = sf.read(dest, dtype="int16", always_2d=True)
    assert rate == RATE
    np.testing.assert_array_equal(SAMPLES, actual)
    return json.loads(result.stdout)


def check(path, expected, images=()):
    tags, actual_images = read_metadata(path)
    assert tags == expected, (path, tags, expected)
    assert Counter(actual_images) == Counter(images), (path, actual_images, images)


def synchsafe(size):
    return bytes((size >> shift) & 0x7f for shift in (21, 14, 7, 0))


def frame(identifier, body, version=4):
    return identifier + (synchsafe(len(body)) if version == 4 else struct.pack(">I", len(body))) + b"\0\0" + body


def id3_bytes(body, version=4):
    return b"ID3" + bytes([version, 0, 0]) + synchsafe(len(body)) + body


def corrupted(path):
    pcm_file(path)
    if path.suffix == ".flac":
        data = bytearray(path.read_bytes())
        pos = 4
        while (data[pos] & 127) != 4:
            pos += 4 + int.from_bytes(data[pos + 1:pos + 4], "big")
        vendor_size = int.from_bytes(data[pos + 4:pos + 8], "little")
        data[pos + 8 + vendor_size:pos + 12 + vendor_size] = struct.pack("<I", 4097)
        path.write_bytes(data)
        return
    body = frame(b"TIT2", b"\x03\xff") + frame(b"TPE1", b"\x01\xff\xfe\x00\xd8")
    body += frame(b"APIC", b"\x03image/jpeg\0\x03missing terminator")
    body += b"TALB" + synchsafe(4096) + b"\0\0" + b"\x03"
    add_chunks(path, (b"ID3 ", id3_bytes(body)))


def native_tests(root):
    wav = root / "legacy.wav"
    pcm_file(wav)
    info = b"INFO" + chunk(b"INAM", "Café".encode("latin1") + b"\0", "<")
    info += chunk(b"IART", b"Artist\0", "<") * 2
    add_chunks(wav, (b"LIST", info))
    out = root / "legacy.flac"
    run(wav, out)
    check(out, {"TITLE": ["Café"], "ARTIST": ["Artist", "Artist"]})

    wav = root / "code-page.wav"
    pcm_file(wav)
    info = b"INFO" + chunk(b"IART", "演出者 日本語".encode("utf-8") + b"\0", "<")
    add_chunks(wav, (b"LIST", info), (b"CSET", struct.pack("<4H", 65001, 0, 0, 0)))
    out = root / "code-page.flac"
    run(wav, out)
    check(out, {"ARTIST": ["演出者 日本語"]})

    wav = root / "v23.wav"
    pcm_file(wav)
    body = frame(b"TIT2", b"\x01\xff\xfe" + "Café・繁體".encode("utf-16le"), 3)
    body += frame(b"TYER", b"\x002019", 3)
    body += frame(b"TDAT", b"\x002511", 3)
    body += frame(b"TIME", b"\x001230", 3)
    body += frame(b"TPE1", b"\x00" + "Björk".encode("latin1"), 3)
    add_chunks(wav, (b"ID3 ", id3_bytes(body, 3)))
    out = root / "v23.flac"
    run(wav, out)
    check(out, {"TITLE": ["Café・繁體"], "DATE": ["2019-11-25T12:30"], "ARTIST": ["Björk"]})

    aiff = root / "native.aiff"
    pcm_file(aiff)
    comments = struct.pack(">HIHH", 1, 0, 0, 4) + b"note"
    add_chunks(aiff, (b"NAME", b"Title"), (b"AUTH", b"Author"), (b"(c) ", b"2026"),
               (b"ANNO", b"note"), (b"COMT", comments))
    out = root / "native.flac"
    assert run(aiff, out)["warnings"]
    check(out, {"TITLE": ["Title"], "ARTIST": ["Author"], "COPYRIGHT": ["2026"], "COMMENT": ["note", "note"]})

    wav = root / "conflict.wav"
    pcm_file(wav)
    info = b"INFO" + chunk(b"IART", b"????\0", "<")
    add_chunks(wav, (b"LIST", info), (b"id3 ", id3_fixture()))
    out = root / "conflict.flac"
    assert run(wav, out)["warnings"]
    check(out, EXPECTED | {"RIFF INFO:ARTIST": ["????"]}, EXPECTED_IMAGES)

    # ANSI 標籤工具留下的 ASCII 降級副本會略過；內容真的不同的原生值仍保留成獨立標籤。
    wav = root / "downgraded.wav"
    pcm_file(wav)
    info = b"INFO" + chunk(b"IPRD", b"Carmen?Fantasie\0", "<") + chunk(b"IART", b"Anne?Sophie Mutter\0", "<")
    info += chunk(b"INAM", b"Legende en sol mineur, op. 17\0", "<") + chunk(b"IGNR", b"Classical\0", "<")
    add_chunks(wav, (b"LIST", info), (b"id3 ", downgrade_id3()))
    out = root / "downgraded.flac"
    warnings = run(wav, out)["warnings"]
    assert DOWNGRADED in warnings and DISAGREE in warnings, warnings
    check(out, DOWNGRADE_SOURCE | {"RIFF INFO:GENRE": ["Classical"]})

    aiff = root / "downgraded.aiff"
    pcm_file(aiff)
    add_chunks(aiff, (b"NAME", b"Legende en sol mineur, op. 17"), (b"AUTH", b"Anne?Sophie Mutter"),
               (b"ID3 ", downgrade_id3()))
    out = root / "downgraded-aiff.flac"
    warnings = run(aiff, out)["warnings"]
    assert DOWNGRADED in warnings and DISAGREE not in warnings, warnings
    check(out, DOWNGRADE_SOURCE)

    wav = root / "info-only.wav"
    pcm_file(wav)
    info = b"INFO" + chunk(b"IPRD", b"Carmen?Fantasie\0", "<") + chunk(b"INAM", b"Legende en sol mineur, op. 17\0", "<")
    add_chunks(wav, (b"LIST", info))
    out = root / "info-only.flac"
    warnings = run(wav, out)["warnings"]
    assert DOWNGRADED not in warnings, warnings
    check(out, {"ALBUM": ["Carmen?Fantasie"], "TITLE": ["Legende en sol mineur, op. 17"]})

    wav = root / "v22.wav"
    pcm_file(wav)
    title = b"\x00" + "é".encode("latin1")
    cover = b"\x00JPG\x03Front\0" + IMAGES[0][3]
    body = b"TT2" + len(title).to_bytes(3, "big") + title
    body += b"PIC" + len(cover).to_bytes(3, "big") + cover
    add_chunks(wav, (b"id3 ", id3_bytes(body, 2)))
    out = root / "v22.flac"
    run(wav, out)
    check(out, {"TITLE": ["é"]}, [(3, "image/jpeg", "Front", EXPECTED_IMAGES[0][3])])

    wav = root / "unsynchronized.wav"
    pcm_file(wav)
    payload = b"\x00\xff\xe0"
    data = synchsafe(len(payload)) + payload.replace(b"\xff", b"\xff\0")
    body = b"TIT2" + synchsafe(len(data)) + b"\0\x03" + data
    add_chunks(wav, (b"id3 ", id3_bytes(body)))
    out = root / "unsynchronized.flac"
    run(wav, out)
    check(out, {"TITLE": ["ÿà"]})

    wav = root / "oversized.wav"
    pcm_file(wav)
    add_chunks(wav, (b"id3 ", bytes(32 * 1024 * 1024 + 1)))
    out = root / "oversized.flac"
    assert run(wav, out)["warnings"]
    check(out, {})

    aiff = root / "duplicate-frames.aiff"
    pcm_file(aiff)
    data = frame(b"TPE1", b"\x03Artist") * 2 + frame(b"TPE1", b"\x03Guest")
    add_chunks(aiff, (b"ID3 ", id3_bytes(data)))
    out = root / "duplicate-frames.flac"
    run(aiff, out)
    check(out, {"ARTIST": ["Artist", "Artist", "Guest"]})

    wav = root / "too-many-frames.wav"
    pcm_file(wav)
    add_chunks(wav, (b"id3 ", id3_bytes(frame(b"TPE1", b"\x03Artist") * 4097)))
    out = root / "too-many-frames.flac"
    assert run(wav, out)["warnings"]
    check(out, {"ARTIST": ["Artist"] * 4096})

    aiff = root / "opaque-image.aiff"
    pcm_file(aiff)
    image = b"\x89PNG\r\n\x1a\ntruncated"
    picture = frame(b"APIC", b"\x03image/png\0\x03Damaged pixels\0" + image)
    add_chunks(aiff, (b"ID3 ", id3_bytes(picture)))
    out = root / "opaque-image.flac"
    run(aiff, out)
    check(out, {}, [(3, "image/png", "Damaged pixels", sha256(image).hexdigest())])

    flac = root / "lowercase.flac"
    pcm_file(flac)
    tags = FLAC(flac)
    tags["title"] = ["Café"]
    tags["album artist"] = ["臺灣"]
    tags["tracknumber"] = ["03"]
    tags["tracktotal"] = ["12"]
    tags.save()
    out = root / "lowercase.wav"
    run(flac, out)
    expected = {"TITLE": ["Café"], "ALBUMARTIST": ["臺灣"], "TRACKNUMBER": ["03"], "TOTALTRACKS": ["12"]}
    check(out, expected)
    payload = next(data for kind, data in read_chunks(out) if kind == b"id3 ")
    assert {entry.FrameID for entry in ID3(BytesIO(payload)).values()} == {"TIT2", "TPE2", "TRCK"}


def regression(root):
    assert mutagen.version_string
    print(f"Mutagen {mutagen.version_string}, SoundFile {sf.__version__}, libsndfile {sf.__libsndfile_version__}")
    print("Picture SHA-256:", json.dumps(EXPECTED_IMAGES, ensure_ascii=True))
    routes = (("wav", "flac"), ("flac", "wav"), ("aiff", "flac"), ("flac", "aiff"),
              ("wav", "flac", "wav"), ("aiff", "flac", "aiff"), ("aifc", "flac"), ("flac", "flac"))
    for index, route in enumerate(routes):
        for mode in ("tagged", "bare", "corrupt"):
            folder = root / f"{index}-{mode}"
            folder.mkdir()
            source = folder / ("input." + route[0])
            if mode == "tagged":
                tagged_file(source, b"NONE")
                check(source, EXPECTED, EXPECTED_IMAGES)
            elif mode == "bare":
                pcm_file(source)
            else:
                corrupted(source)
            for step, ext in enumerate(route[1:]):
                output = folder / f"step-{step}.{ext}"
                rejects = mode == "corrupt" and route[0] == "flac"
                report = run(source, output, reject=rejects)
                assert not list(folder.glob("*.tmp")), folder
                if rejects:
                    break
                if mode == "tagged":
                    check(output, EXPECTED, EXPECTED_IMAGES)
                    if ext == "flac":
                        cover = next(image for image in FLAC(output).pictures if image.type == 3)
                        assert (cover.width, cover.height) == (1200, 1200)
                else:
                    check(output, {})
                    if mode == "corrupt" and step == 0:
                        assert report["warnings"]
                source = output
        print(" -> ".join(route), "PCM, fields, pictures, untagged and malformed input passed")
    aifc = root / "sowt.aifc"
    tagged_file(aifc, b"sowt")
    output = root / "sowt.flac"
    run(aifc, output)
    check(output, EXPECTED, EXPECTED_IMAGES)
    native_tests(root)


def editor_workflows(root):
    def command(*args, expected=0):
        run = subprocess.run([EXE, *args, "--json", "--lang", "en-US"], capture_output=True,
                             encoding="utf-8", timeout=35)
        assert run.returncode == expected, run
        return json.loads(run.stdout)

    def flac_parts(path):
        payload = path.read_bytes()
        assert payload[:4] == b"fLaC"
        blocks, index = [], 4
        while True:
            kind = payload[index]
            end = index + 4 + int.from_bytes(payload[index + 1:index + 4], "big")
            blocks.append((kind & 127, payload[index + 4:end]))
            index = end
            if kind & 128:
                return blocks, payload[index:], index

    def make_file(path, blocks, audio):
        with path.open("wb") as file:
            file.write(b"fLaC")
            for index, (kind, data) in enumerate(blocks):
                file.write(bytes([kind | (128 if index == len(blocks) - 1 else 0)]))
                file.write(len(data).to_bytes(3, "big") + data)
            file.write(audio)

    source = root / "來源 日本語.flac"
    tagged_file(source, b"NONE")
    blocks, audio, offset = flac_parts(source)
    extra = [(2, b"studApplication bytes"), (10, b"Reserved block bytes")]
    make_file(source, [*blocks, *extra], audio)
    blocks, audio, offset = flac_parts(source)
    original = source.read_bytes()
    untouched = [block for block in blocks if block[0] not in (1, 4)]
    edited = root / "標籤.flac"
    standard = {"TITLE": "臺灣 日本語 Café 🎵", "ALBUM": "Album", "ALBUMARTIST": "全輯",
                "DATE": "2026-12-03", "TRACKNUMBER": "2", "TRACKTOTAL": "12", "DISCNUMBER": "1",
                "DISCTOTAL": "3", "GENRE": "Ambient", "COMPOSER": "作曲者", "COPYRIGHT": "© 2026"}
    set_options = [part for key, value in standard.items() for part in ("--set-tag", f"{key}={value}")]
    result = command("tag-edit", source, edited, *set_options, "--set-tag", "ARTIST=臺灣",
                     "--set-tag", "artist=日本語", "--append-tag", "ARTIST=English",
                     "--append-tag", "CUSTOM FIELD=再加一筆", "--remove-tag", "COMMENT")
    assert result["pcm_equal"] and result["audio_offset_preserved"]
    assert result["audio_sha256"] == sha256(audio).hexdigest()
    expected = EXPECTED.copy()
    expected.update({key: [value] for key, value in standard.items()})
    expected.update(ARTIST=["臺灣", "日本語", "English"])
    expected["CUSTOM FIELD"] = CUSTOM["CUSTOM FIELD"] + ["再加一筆"]
    del expected["COMMENT"]
    check(edited, expected, EXPECTED_IMAGES)
    assert "TITLE=" + standard["TITLE"] in command("tags", edited)["tags"]
    final_blocks, final_audio, final_offset = flac_parts(edited)
    assert [block for block in final_blocks if block[0] not in (1, 4)] == untouched
    assert final_audio == audio and final_offset == offset
    actual, rate = sf.read(edited, dtype="int16", always_2d=True)
    assert rate == RATE
    np.testing.assert_array_equal(SAMPLES, actual)

    bare = root / "未加標籤.flac"
    make_file(bare, [block for block in blocks if block[0] not in (1, 4, 6)], audio)
    assert command("tags", bare)["tags"] == [] and command("cover-list", bare)["pictures"] == []
    jpeg, png = root / "cover.jpg", root / "cover.png"
    jpeg.write_bytes(IMAGES[0][3])
    png.write_bytes(IMAGES[1][3])
    jpeg_flac, both, replacement, removed = [root / f"{name}.flac" for name in ("jpeg", "both", "replacement", "removed")]
    assert not command("cover-add", bare, jpeg_flac, jpeg, "--description", "表紙")["audio_offset_preserved"]
    command("cover-add", jpeg_flac, both, png, "--picture-type", "4", "--description", "背面")
    entries = command("cover-list", both)["pictures"]
    assert [(p["type"], p["mime"], p["width"], p["height"]) for p in entries] == [
        (3, "image/jpeg", 1200, 1200), (4, "image/png", 1, 1)]
    command("cover-replace", both, replacement, "1", png, "--description", "改版")
    command("cover-remove", replacement, removed, "2")
    final_cover = command("cover-list", removed)["pictures"]
    assert len(final_cover) == 1 and final_cover[0]["description"] == "改版"
    export = root / "封面.png"
    command("cover-export", removed, "1", export)
    assert export.read_bytes() == png.read_bytes()
    command("cover-export", removed, "1", export, expected=3)
    command("cover-remove", removed, root / "missing.flac", "2", expected=3)
    command("tag-edit", edited, source, "--remove-tag", "ARTIST", expected=3)
    assert source.read_bytes() == original
    assert flac_parts(removed)[1] == audio
    broken = root / "無效.png"
    broken.write_bytes(b"not a picture")
    command("cover-add", bare, root / "broken.flac", broken, expected=3)
    assert not (root / "broken.flac").exists()

    batch = root / "batch"
    batch_result = command("tag-batch", source, bare, "--output-dir", batch, "--set-tag", "GENRE=Jazz")
    assert batch_result["failed"] == 0
    check(batch / source.name, dict(EXPECTED, GENRE=["Jazz"]), EXPECTED_IMAGES)
    check(batch / bare.name, {"GENRE": ["Jazz"]})
    assert not list(root.rglob(".flac-studio-*.part"))


if len(sys.argv) > 2 and sys.argv[2] == "--editor":
    with TemporaryDirectory(prefix="studio-flac-editor-") as temporary:
        editor_workflows(Path(temporary))
elif len(sys.argv) > 2:
    destination = Path(sys.argv[2]).resolve()
    destination.mkdir()
    regression(destination)
else:
    with TemporaryDirectory(prefix="studio-metadata-") as temporary:
        regression(Path(temporary))
