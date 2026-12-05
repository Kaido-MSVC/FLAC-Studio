#include "tags.hpp"
#include "flac_edit.hpp"
#include <algorithm>
#include <QFileInfo>
#include <QSet>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QtEndian>
#include <Windows.h>

#pragma pack(push, 1)
#include <tak_deco_lib.h>
#pragma pack(pop)

#ifndef _M_X64
#error TAK integration requires the Windows x64 target.
#endif

using namespace Qt::StringLiterals;

namespace studio::detail {
namespace {

static_assert(sizeof(void*) == 8 && sizeof(TtakWideChar) == 2 && sizeof(TtakBool) == 4);
static_assert(sizeof(TtakInt32) == 4 && sizeof(TtakInt64) == 8);
static_assert(tak_InterfaceVersion == 0x020302);
static_assert(sizeof(TtakSSDOptions) == 8 && alignof(TtakSSDOptions) == 1);
static_assert(sizeof(TtakStreamIoInterface) == 72 && alignof(TtakStreamIoInterface) == 1);
static_assert(offsetof(TtakStreamIoInterface, Read) == 24);
static_assert(offsetof(TtakStreamIoInterface, Seek) == 56);
static_assert(offsetof(TtakStreamIoInterface, GetLength) == 64);
static_assert(sizeof(Ttak_str_StreamInfo_V22) == 72 && alignof(Ttak_str_StreamInfo_V22) == 1);
static_assert(offsetof(Ttak_str_StreamInfo_V22, Sizes) == 8);
static_assert(offsetof(Ttak_str_StreamInfo_V22, Audio) == 24);
static_assert(offsetof(Ttak_str_SizeInfo, SampleNum) == 8);
static_assert(offsetof(TtakAudioFormatEx, SpeakerAssignment) == 32);
static_assert(sizeof(Ttak_str_MD5) == 16);
static_assert(sizeof(TtakAPEv2ItemDesc) == 20 && alignof(TtakAPEv2ItemDesc) == 1);
static_assert(sizeof(TtakAPEv2TagDesc) == 24 && alignof(TtakAPEv2TagDesc) == 1);
static_assert(offsetof(TtakAPEv2TagDesc, StreamPos) == 8);
static_assert(offsetof(TtakAPEv2TagDesc, TotSize) == 16);
static_assert(std::is_same_v<decltype(&tak_SSD_ReadAudio),
    TtakResult (__cdecl *)(TtakSeekableStreamDecoder, void*, TtakInt32, TtakInt32*)>);

constexpr qint64 dllBytes = 323072;
constexpr auto dllSha256 = "8f0e97949187adccac9a469c64a0534c6bb296d5d73ac19f6c6e2902585f2a1f";

[[noreturn]] void unavailable(const QString& reason)
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "TAK support is unavailable: %1")).arg(reason)};
}

HMODULE loadModule()
{
    const QDir application(QCoreApplication::applicationDirPath());
    const auto path = application.filePath(u"tak_deco_lib.dll"_s);
    if (application.isRelative()) {
        unavailable(u"cannot determine the executable directory."_s);
    }
    QFile file;
    try {
        // 沿用核心的逐層路徑驗證與唯讀共享，驗證期間不可寫入或更名。
        openSource(file, path);
    } catch (const Error& error) {
        unavailable(error.message.display());
    }
    const auto image = file.size() == dllBytes ? file.read(dllBytes) : QByteArray{};
    if (image.size() != dllBytes || !image.startsWith("MZ")) {
        unavailable(u"expected the official TAK 2.3.3 x64 DLL."_s);
    }
    const auto pe = qFromLittleEndian<quint32>(image.constData() + 0x3c);
    if (pe > quint32(image.size() - 26) || QByteArrayView(image).sliced(pe, 4) != QByteArrayView("PE\0\0", 4) ||
        qFromLittleEndian<quint16>(image.constData() + pe + 4) != IMAGE_FILE_MACHINE_AMD64 ||
        qFromLittleEndian<quint16>(image.constData() + pe + 24) != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        unavailable(u"the DLL is not a Windows x64 PE image."_s);
    }
    if (QCryptographicHash::hash(image, QCryptographicHash::Sha256).toHex() != dllSha256) {
        unavailable(u"the DLL SHA-256 does not match the official TAK 2.3.3 x64 build."_s);
    }
    const auto nativePath = QDir::toNativeSeparators(path).toStdWString();
    const auto module = LoadLibraryExW(nativePath.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) {
        const auto code = GetLastError();
        unavailable(u"Windows could not load the DLL (error %1)."_s.arg(code));
    }
    return module;
}

class TakApi {
    std::unique_ptr<std::remove_pointer_t<HMODULE>, decltype(&FreeLibrary)> module_{loadModule(), FreeLibrary};

    template<typename Function>
    Function resolve(const char* name) const
    {
        const auto address = GetProcAddress(module_.get(), name);
        if (!address) {
            unavailable(u"missing DLL export %1."_s.arg(QString::fromLatin1(name)));
        }
        return std::bit_cast<Function>(address);
    }

public:
    const decltype(&tak_SSD_Create_FromFileW) createFile = resolve<decltype(createFile)>("tak_SSD_Create_FromFileW");
    const decltype(&tak_SSD_Create_FromStream) createStream = resolve<decltype(createStream)>("tak_SSD_Create_FromStream");
    const decltype(&tak_SSD_Destroy) destroy = resolve<decltype(destroy)>("tak_SSD_Destroy");
    const decltype(&tak_SSD_Valid) valid = resolve<decltype(valid)>("tak_SSD_Valid");
    const decltype(&tak_SSD_State) state = resolve<decltype(state)>("tak_SSD_State");
    const decltype(&tak_SSD_GetStreamInfo_V22) streamInfo = resolve<decltype(streamInfo)>("tak_SSD_GetStreamInfo_V22");
    const decltype(&tak_SSD_GetMD5) md5 = resolve<decltype(md5)>("tak_SSD_GetMD5");
    const decltype(&tak_SSD_ReadAudio) readAudio = resolve<decltype(readAudio)>("tak_SSD_ReadAudio");
    const decltype(&tak_SSD_Seek) seek = resolve<decltype(seek)>("tak_SSD_Seek");
    const decltype(&tak_SSD_GetReadPos) readPos = resolve<decltype(readPos)>("tak_SSD_GetReadPos");
    const decltype(&tak_SSD_GetAPEv2Tag) apeTag = resolve<decltype(apeTag)>("tak_SSD_GetAPEv2Tag");
    const decltype(&tak_APE_Valid) apeValid = resolve<decltype(apeValid)>("tak_APE_Valid");
    const decltype(&tak_APE_State) apeState = resolve<decltype(apeState)>("tak_APE_State");
    const decltype(&tak_APE_GetDesc) apeDesc = resolve<decltype(apeDesc)>("tak_APE_GetDesc");
    const decltype(&tak_APE_GetItemNum) apeCount = resolve<decltype(apeCount)>("tak_APE_GetItemNum");
    const decltype(&tak_APE_GetItemDesc) apeItem = resolve<decltype(apeItem)>("tak_APE_GetItemDesc");
    const decltype(&tak_APE_GetItemKey) apeKey = resolve<decltype(apeKey)>("tak_APE_GetItemKey");
    const decltype(&tak_APE_GetItemValue) apeValue = resolve<decltype(apeValue)>("tak_APE_GetItemValue");

    TakApi()
    {
        const auto version = resolve<decltype(&tak_GetLibraryVersion)>("tak_GetLibraryVersion");
        TtakInt32 actual{}, compatible{};
        if (version(&actual, &compatible) != tak_res_Ok ||
            actual != 0x020303 || compatible > tak_InterfaceVersion || compatible <= 0) {
            unavailable(u"incompatible TAK library or interface version."_s);
        }
    }
};

constexpr TtakStreamIoInterface streamIo{
    [](void*) -> TtakBool { return 1; },
    [](void*) -> TtakBool { return 0; },
    [](void*) -> TtakBool { return 1; },
    [](void* user, void* buffer, TtakInt32 count, TtakInt32* actual) -> TtakBool {
        if (!actual || !buffer || count < 0) {
            return 0;
        }
        const auto read = static_cast<QFile*>(user)->read(static_cast<char*>(buffer), count);
        *actual = read < 0 ? 0 : TtakInt32(read);
        return read >= 0;
    },
    nullptr, nullptr, nullptr,
    [](void* user, TtakInt64 position) -> TtakBool {
        auto& file = *static_cast<QFile*>(user);
        return position >= 0 && position <= file.size() && file.seek(position);
    },
    [](void* user, TtakInt64* size) -> TtakBool {
        const auto length = static_cast<QFile*>(user)->size();
        if (!size || length < 0) {
            return 0;
        }
        *size = length;
        return 1;
    },
};

[[noreturn]] void invalidStream(TtakResult result)
{
    throw Error{u"TAK decoding failed (SDK status %1). The file may be damaged, truncated, or unsupported."_s
        .arg(result)};
}

std::uint32_t channelMask(const TtakAudioFormatEx& audio)
{
    if (!audio.HasExtension || !audio.HasSpeakerAssignment) {
        if (audio.ChannelNum <= 2) {
            return defaultMask(unsigned(audio.ChannelNum));
        }
        throw Error{Text(u"The TAK multichannel source does not declare its speaker assignment."_s)};
    }
    std::uint32_t mask = 0;
    int previous = 0;
    for (int channel = 0; channel < audio.ChannelNum; ++channel) {
        const auto speaker = int(audio.SpeakerAssignment[channel]);
        if (speaker <= previous || speaker > tak_Speaker_Max_Supported) {
            throw Error{Text(u"The TAK speaker order cannot be represented by the supported PCM channel mask."_s)};
        }
        mask |= std::uint32_t{1} << (speaker - 1);
        previous = speaker;
    }
    return mask;
}

bool readApeText(Tags& tags, QString key, const QByteArray& value, TtakInt32 values)
{
    if (values < 1 || values > maxTagFields || value.count('\0') + 1 != values ||
        !QByteArrayView(value).isValidUtf8()) {
        return false;
    }
    const auto upper = key.toUpper();
    if (upper == u"ALBUM ARTIST") key = u"ALBUMARTIST"_s;
    if (upper == u"TRACK" || upper == u"TRACKNUMBER") key = u"TRACKNUMBER"_s;
    if (upper == u"DISC" || upper == u"DISCNUMBER") key = u"DISCNUMBER"_s;
    if (upper == u"YEAR") key = u"DATE"_s;
    if (upper.startsWith(u"REPLAYGAIN_")) key = upper;
    const auto before = tags.text.size();
    for (const auto& item : value.split('\0')) {
        if (item.size() > maxTextBytes) {
            tags.omitted = true;
            break;
        }
        if (key == u"TRACKNUMBER" || key == u"DISCNUMBER") {
            addNumberTag(tags, key, QString::fromUtf8(item));
        } else {
            addTag(tags, key, QString::fromUtf8(item));
        }
    }
    if (tags.omitted) {
        tags.text.resize(before);
        tags.omitted = false;
        return false;
    }
    return true;
}

bool readApePicture(Tags& tags, const QString& key, QByteArrayView value)
{
    const auto front = key.compare(u"COVER ART (FRONT)", Qt::CaseInsensitive) == 0;
    if ((!front && key.compare(u"COVER ART (BACK)", Qt::CaseInsensitive) != 0) ||
        tags.pictures.size() >= maxPictures) {
        return false;
    }
    const auto endOfName = value.indexOf('\0');
    if (endOfName < 0 || endOfName > maxTextBytes || !value.first(endOfName).isValidUtf8()) {
        return false;
    }
    const auto image = value.sliced(endOfName + 1);
    const auto png = image.startsWith("\x89PNG\r\n\x1a\n") &&
        image.endsWith(QByteArrayView("\0\0\0\0IEND\xae\x42\x60\x82", 12));
    const auto mime = png ? QByteArray("image/png")
        : image.startsWith("\xff\xd8") && image.endsWith("\xff\xd9") ? QByteArray("image/jpeg") : QByteArray{};
    if (mime.isEmpty() || 32 + mime.size() + value.size() > 0xffffff) {
        return false;
    }
    Picture picture{front ? 3U : 4U, mime, QString::fromUtf8(value.first(endOfName)), image.toByteArray()};
    imageDimensions(picture);
    if (!picture.width || !picture.height ||
        std::uint64_t(picture.width) * picture.height > 16U * 1024 * 1024) {
        return false;
    }
    tags.pictures.push_back(std::move(picture));
    return true;
}

// 原廠 DLL 遇到部分損毀的 APEv2 項目長度時會丟出 Delphi 例外。只攔截該例外碼，存取違規等其他例外仍終止行程。
constexpr DWORD delphiException = 0x0EEDFADE;

TtakAPEv2Tag guardedApeTag(decltype(&tak_SSD_GetAPEv2Tag) get, TtakSeekableStreamDecoder decoder, bool& raised)
{
    __try {
        return get(decoder);
    } __except (GetExceptionCode() == delphiException ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        raised = true;
        return nullptr;
    }
}

bool apeTailReadable(QFile& file, const Control& control);

// 空值表示檔尾的 APEv2 結構無法確認，未交給 SDK 解析。
void readApe(const TakApi& api, std::optional<TtakAPEv2Tag> sdkTag, Reader& reader, const Control& control)
{
    control.check();
    const auto warn = [&] {
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "The TAK APEv2 tag could not be read completely.")));
    };
    if (!sdkTag) {
        warn();
        return;
    }
    const auto tag = *sdkTag;
    if (!tag || !api.apeValid(tag)) {
        if (!tag || api.apeState(tag) != tak_res_ape_None) {
            warn();
        }
        return;
    }
    const auto count = api.apeCount(tag);
    if (count < 0 || count > tak_apev2_ItemNumMax) {
        warn();
        return;
    }
    qsizetype remaining = tak_apev2_TagSizeMax;
    for (TtakInt32 index = 0; index < count; ++index) {
        control.check();
        TtakAPEv2ItemDesc item{};
        if (api.apeItem(tag, index, &item) != tak_res_Ok || item.KeySize < 2 || item.KeySize > 255 ||
            item.ValueSize > std::uint64_t(remaining)) {
            warn();
            return;
        }
        remaining -= item.ValueSize;
        std::array<char, 256> key{};
        TtakInt32 keyBytes{};
        if (api.apeKey(tag, index, key.data(), TtakInt32(key.size()), &keyBytes) != tak_res_Ok ||
            keyBytes != TtakInt32(item.KeySize + 1) || key[item.KeySize] != '\0') {
            warn();
            continue;
        }
        const auto name = QString::fromLatin1(key.data(), item.KeySize);
        QByteArray value(qsizetype(item.ValueSize) + 1, Qt::Uninitialized);
        TtakInt32 valueBytes{};
        const auto valid = validTagKey(name) &&
            api.apeValue(tag, index, value.data(), TtakInt32(value.size()), &valueBytes) == tak_res_Ok &&
            valueBytes == TtakInt32(item.ValueSize);
        value.chop(1);
        if (valid && ((item.ItemType == tak_apev2_ItemType_Text &&
                       readApeText(reader.tags, name, value, item.ValueNum)) ||
                      (item.ItemType == tak_apev2_ItemType_Binary &&
                       readApePicture(reader.tags, name, value)))) {
            continue;
        }
        reader.info.warnings.append(coreText(QT_TRANSLATE_NOOP("StudioCore", "TAK APEv2 field %1 could not be preserved."))
            .arg(name));
    }
}

class TakReader final : public Reader {
public:
    TakReader(QFile& file, const Control& control, bool sequential, bool retainTags)
        : control_(control), sequential_(sequential), decoder_(nullptr, api_.destroy)
    {
        detail::seek(file, 0);
        if (readExact(file, 4) != "tBaK") {
            throw Error{Text(u"The input is not a native TAK stream."_s)};
        }
        // 在 SDK 使用串流前完成，避免改動 SDK 依賴的讀取位置。
        apeReadable_ = apeTailReadable(file, control_);
        detail::seek(file, 0);
        const TtakSSDOptions options{tak_Cpu_Any, sequential ? tak_ssd_opt_SequentialRead : 0};
        decoder_.reset(api_.createStream(&streamIo, &file, &options, nullptr, nullptr));
        if (!decoder_ || !api_.valid(decoder_.get())) {
            invalidStream(decoder_ ? api_.state(decoder_.get()) : tak_res_ssd_Undecodable);
        }
        Ttak_str_StreamInfo_V22 stream{};
        check(api_.streamInfo(decoder_.get(), &stream));
        const auto& audio = stream.Audio;
        const auto bits = audio.HasExtension && audio.ValidBitsPerSample ?
            audio.ValidBitsPerSample : audio.SampleBits;
        if (audio.DataType != tak_AudioFormat_DataType_PCM ||
            (audio.SampleBits != 8 && audio.SampleBits != 16 && audio.SampleBits != 24) ||
            bits < 4 || bits > audio.SampleBits || audio.ChannelNum < 1 || audio.ChannelNum > 8 ||
            audio.SampleRate <= 0 || !FLAC__format_sample_rate_is_valid(unsigned(audio.SampleRate)) ||
            audio.BlockSize != audio.ChannelNum * (audio.SampleBits / 8) ||
            stream.Sizes.SampleNum <= 0 || std::uint64_t(stream.Sizes.SampleNum) > maxFrames) {
            throw Error{Text(u"The TAK PCM format or sample count is unsupported."_s)};
        }
        info.format = Format::tak;
        info.spec = {unsigned(audio.SampleRate), unsigned(bits), unsigned(audio.ChannelNum), channelMask(audio)};
        info.frames = std::uint64_t(stream.Sizes.SampleNum);
        info.fileBytes = file.size();
        width_ = unsigned(audio.SampleBits / 8);
        shift_ = unsigned(audio.SampleBits - bits);
        Ttak_str_MD5 md5{};
        if (const auto status = api_.md5(decoder_.get(), md5); status != tak_res_ssd_MetaDataMissing) {
            check(status);
            rawSourceMd5 = QByteArray(md5, sizeof md5);
        }
        if (retainTags) {
            readApe(api_, sdkApeTag(), *this, control_);
            info.comments = tags.text;
        }
        packed_.resize(chunkFrames * unsigned(audio.BlockSize));
        samples_.resize(chunkFrames * info.spec.channels);
        control_.check();
    }

    std::span<const std::int32_t> next() override
    {
        control_.check();
        if (finished_) {
            return {};
        }
        const auto request = TtakInt32(std::min<std::uint64_t>(chunkFrames, std::max<std::uint64_t>(1, info.frames - frames_)));
        TtakInt32 actual{};
        check(api_.readAudio(decoder_.get(), packed_.data(), request, &actual));
        check(api_.state(decoder_.get()));
        if (actual < 0 || actual > request || std::uint64_t(actual) > info.frames - frames_ ||
            (actual == 0 && frames_ != info.frames)) {
            invalidStream(tak_res_ssd_FrameDamaged);
        }
        if (actual == 0) {
            if (sequential_ && !rawSourceMd5.isEmpty() && rawHash_.result() != rawSourceMd5) {
                throw Error{Text(u"Decoded TAK PCM MD5 differs from the stored source MD5."_s)};
            }
            finished_ = true;
            return {};
        }
        const auto count = std::size_t(actual) * info.spec.channels;
        if (sequential_ && !rawSourceMd5.isEmpty()) {
            rawHash_.addData(QByteArrayView(packed_.data(), qsizetype(count * width_)));
        }
        const auto* data = reinterpret_cast<const unsigned char*>(packed_.data());
        const auto sign = std::uint32_t{1} << (width_ * 8 - 1);
        const auto padding = (std::uint32_t{1} << shift_) - 1;
        for (std::size_t index = 0; index < count; ++index) {
            std::uint32_t value = *data++;
            for (unsigned byte = 1; byte < width_; ++byte) {
                value |= std::uint32_t(*data++) << (8 * byte);
            }
            if ((value & padding) != 0) {
                throw Error{Text(u"The TAK PCM contains nonzero bits outside its declared valid bit depth."_s)};
            }
            const auto signedValue = width_ == 1 ? std::int32_t(value) - 128 :
                std::int32_t(value ^ sign) - std::int32_t(sign);
            samples_[index] = signedValue >> shift_;
        }
        frames_ += std::uint64_t(actual);
        control_.check();
        return {samples_.data(), count};
    }

    std::optional<TtakAPEv2TagDesc> apeDescriptor()
    {
        const auto unsafe = [] {
            return Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The TAK APEv2 tag layout cannot be edited safely."))};
        };
        const auto sdkTag = sdkApeTag();
        if (!sdkTag) {
            throw unsafe();
        }
        const auto tag = *sdkTag;
        if (tag && api_.apeState(tag) == tak_res_ape_None) {
            return {};
        }
        TtakAPEv2TagDesc result{};
        if (!tag || !api_.apeValid(tag) || api_.apeDesc(tag, &result) != tak_res_Ok) {
            throw unsafe();
        }
        return result;
    }

    bool seekFrame(std::uint64_t frame) override
    {
        control_.check();
        if (sequential_ || frame >= info.frames) {
            return false;
        }
        check(api_.seek(decoder_.get(), TtakInt64(frame)));
        if (api_.readPos(decoder_.get()) != TtakInt64(frame)) {
            invalidStream(tak_res_ssd_FrameDamaged);
        }
        frames_ = frame;
        finished_ = false;
        return true;
    }

private:
    static void check(TtakResult status)
    {
        if (status != tak_res_Ok) {
            invalidStream(status);
        }
    }

    // 空值表示未交給 SDK。SDK 丟出例外後，解碼器狀態不再可信，放棄而不呼叫銷毀函式。
    std::optional<TtakAPEv2Tag> sdkApeTag()
    {
        if (!apeReadable_) {
            return {};
        }
        bool raised = false;
        const auto tag = guardedApeTag(api_.apeTag, decoder_.get(), raised);
        if (raised) {
            static_cast<void>(decoder_.release());
            finished_ = true;
            throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The TAK APEv2 tag could not be read completely."))};
        }
        return tag;
    }

    const Control& control_;
    bool sequential_{};
    bool finished_{};
    bool apeReadable_{};
    TakApi api_;
    std::unique_ptr<void, decltype(&tak_SSD_Destroy)> decoder_;
    unsigned width_{};
    unsigned shift_{};
    std::uint64_t frames_{};
    QByteArray packed_;
    std::vector<std::int32_t> samples_;
    QCryptographicHash rawHash_{QCryptographicHash::Md5};
};

constexpr qsizetype descriptorBytes = 32;
constexpr quint32 hasHeader = 0x80000000;
constexpr quint32 isHeader = 0x20000000;

[[noreturn]] void apeEditError()
{
    throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The TAK APEv2 tag layout or requested edit is unsupported."))};
}

struct ApeItem {
    QByteArray key, value;
    quint32 flags{};
    bool operator==(const ApeItem&) const = default;
};

struct ApeLayout {
    qint64 start{};
    QByteArray suffix;
    QList<ApeItem> items;
    QByteArray revision;
    bool header{true};
};

quint32 apeInt(QByteArrayView bytes, qsizetype offset)
{
    return qFromLittleEndian<quint32>(bytes.data() + offset);
}

bool apeKeyValid(QByteArrayView key)
{
    return key.size() >= 2 && key.size() <= 255 && std::ranges::all_of(key, [](unsigned char c) {
        return c >= 0x20 && c <= 0x7e;
    });
}

ApeLayout apeLayout(QFile& file, const std::optional<TtakAPEv2TagDesc>& sdk, const Control& control)
{
    ApeLayout result;
    auto end = file.size();
    if (end >= 132) {
        detail::seek(file, end - 128);
        auto suffix = readExact(file, 128);
        if (suffix.startsWith("TAG")) {
            result.suffix = std::move(suffix);
            end -= 128;
        }
    }
    result.start = end;
    if (end < 4) {
        apeEditError();
    }
    QByteArray footer;
    if (end >= descriptorBytes + 4) {
        detail::seek(file, end - descriptorBytes);
        footer = readExact(file, descriptorBytes);
    }
    if (!footer.startsWith("APETAGEX")) {
        if (sdk || !result.suffix.isEmpty()) {
            apeEditError();
        }
        result.revision = QCryptographicHash::hash(result.suffix, QCryptographicHash::Sha256);
        return result;
    }
    const auto size = apeInt(footer, 12);
    const auto count = apeInt(footer, 16);
    const auto flags = apeInt(footer, 20);
    result.header = (flags & hasHeader) != 0;
    const auto length = qint64(size) + (result.header ? descriptorBytes : 0);
    if (!sdk || sdk->Version != 2000 || apeInt(footer, 8) != 2000 ||
        (flags & ~hasHeader) || QByteArrayView(footer).last(8) != QByteArrayView("\0\0\0\0\0\0\0\0", 8) ||
        size < descriptorBytes || length > tak_apev2_TagSizeMax || length > end - 4 ||
        count > tak_apev2_ItemNumMax) {
        apeEditError();
    }
    result.start = end - length;
    // SDK 回報有號 64 位元位置。標頭存在時，接受 SDK 以標頭或項目起點計算的範圍。
    if (!((sdk->StreamPos == result.start && sdk->TotSize == length) ||
          (result.header && sdk->StreamPos == result.start + descriptorBytes && sdk->TotSize == size))) {
        apeEditError();
    }
    detail::seek(file, result.start);
    const auto snapshot = readExact(file, length);
    if (QByteArrayView(snapshot).last(descriptorBytes) != footer) {
        apeEditError();
    }
    if (result.header) {
        auto header = footer.first(20);
        appendLe(header, flags | isHeader, 4);
        header.append(footer.last(8));
        if (!snapshot.startsWith(header)) {
            apeEditError();
        }
    }
    auto body = QByteArrayView(snapshot).sliced(result.header ? descriptorBytes : 0, size - descriptorBytes);
    QSet<QByteArray> keys;
    for (quint32 i = 0; i < count; ++i) {
        control.check();
        if (body.size() < 11) {
            apeEditError();
        }
        const auto valueBytes = apeInt(body, 0);
        const auto itemFlags = apeInt(body, 4);
        body = body.sliced(8);
        const auto keyBytes = body.first(std::min<qsizetype>(body.size(), 256)).indexOf('\0');
        if (keyBytes < 2 || !apeKeyValid(body.first(keyBytes)) ||
            valueBytes > quint64(body.size() - keyBytes - 1)) {
            apeEditError();
        }
        auto key = body.first(keyBytes).toByteArray();
        if (keys.contains(key.toUpper())) {
            apeEditError();
        }
        keys.insert(key.toUpper());
        body = body.sliced(keyBytes + 1);
        result.items.append({std::move(key), body.first(valueBytes).toByteArray(), itemFlags});
        body = body.sliced(valueBytes);
    }
    if (!body.isEmpty()) {
        apeEditError();
    }
    QCryptographicHash revision(QCryptographicHash::Sha256);
    revision.addData(snapshot);
    revision.addData(result.suffix);
    result.revision = revision.result();
    return result;
}

// SDK 只從檔尾尋找 APEv2 尾標，且遇到超出範圍的項目長度可能丟出例外。
// 交給 SDK 前只確認標籤範圍及其宣告的每個項目都位於標籤內，其餘內容仍由 SDK 判斷。
bool apeTailReadable(QFile& file, const Control& control)
{
    const auto end = file.size();
    if (end < descriptorBytes + 4) {
        return true;
    }
    detail::seek(file, end - descriptorBytes);
    const auto footer = readExact(file, descriptorBytes);
    if (!footer.startsWith("APETAGEX")) {
        return true;
    }
    const auto size = apeInt(footer, 12);
    const auto count = apeInt(footer, 16);
    const auto header = (apeInt(footer, 20) & hasHeader) != 0;
    const auto length = qint64(size) + (header ? descriptorBytes : 0);
    if (size < descriptorBytes || length > tak_apev2_TagSizeMax || length > end - 4 ||
        count > tak_apev2_ItemNumMax) {
        return false;
    }
    detail::seek(file, end - length);
    const auto tag = readExact(file, length - descriptorBytes);
    if (header && (!tag.startsWith("APETAGEX") || QByteArrayView(tag).sliced(8, 12) != QByteArrayView(footer).sliced(8, 12))) {
        return false;
    }
    auto body = QByteArrayView(tag).sliced(header ? descriptorBytes : 0);
    for (quint32 i = 0; i < count; ++i) {
        control.check();
        if (body.size() < 9) {
            return false;
        }
        const auto valueBytes = apeInt(body, 0);
        body = body.sliced(8);
        const auto keyBytes = body.indexOf('\0');
        if (keyBytes < 0 || valueBytes > quint64(body.size() - keyBytes - 1)) {
            return false;
        }
        body = body.sliced(keyBytes + 1 + qsizetype(valueBytes));
    }
    return true;
}

QByteArray renderApe(const QList<ApeItem>& items, bool header)
{
    if (items.isEmpty()) {
        return {};
    }
    if (items.size() > tak_apev2_ItemNumMax) {
        apeEditError();
    }
    QByteArray body;
    for (const auto& item : items) {
        const auto nextLength = body.size() + 9 + item.key.size() + item.value.size();
        if (nextLength > tak_apev2_TagSizeMax - (header ? 2 : 1) * descriptorBytes) {
            apeEditError();
        }
        appendLe(body, quint64(item.value.size()), 4);
        appendLe(body, item.flags, 4);
        body += item.key;
        body += '\0';
        body += item.value;
    }
    const auto descriptor = [&](quint32 flags) {
        QByteArray bytes("APETAGEX");
        appendLe(bytes, 2000, 4);
        appendLe(bytes, quint64(body.size() + descriptorBytes), 4);
        appendLe(bytes, quint64(items.size()), 4);
        appendLe(bytes, flags, 4);
        bytes.append(8, '\0');
        return bytes;
    };
    auto result = header ? descriptor(hasHeader | isHeader) : QByteArray{};
    result += body;
    result += descriptor(header ? hasHeader : 0);
    return result;
}

FlacMetadata apeMetadata(const QList<ApeItem>& items)
{
    FlacMetadata result;
    Tags pictures;
    for (const auto& item : items) {
        const auto key = QString::fromLatin1(item.key);
        const auto type = (item.flags >> 1) & 3;
        if (type == 1) {
            readApePicture(pictures, key, item.value);
        } else if (type == 0 && !key.contains(u'=') && QByteArrayView(item.value).isValidUtf8()) {
            const auto count = item.value.count('\0') + 1;
            if (count > maxTagFields - result.comments.size()) {
                apeEditError();
            }
            const auto values = item.value.split('\0');
            for (const auto& value : values) {
                if (value.size() > maxTextBytes) {
                    apeEditError();
                }
                result.comments.append(key + u'=' + QString::fromUtf8(value));
            }
        }
    }
    for (const auto& image : pictures.pictures) {
        result.covers.append({image.type, image.mime, image.description, image.bytes,
                              image.width, image.height, image.depth, image.colors});
    }
    return result;
}

QByteArray coverKey(unsigned type)
{
    if (type == 3) return "Cover Art (Front)";
    if (type == 4) return "Cover Art (Back)";
    apeEditError();
}

void applyApeEdits(ApeLayout& layout, const FlacEdit& edit, const Control& control)
{
    auto metadata = apeMetadata(layout.items);
    const auto findItem = [&](const QByteArray& key) {
        return std::ranges::find_if(layout.items, [&](const ApeItem& item) {
            return item.key.compare(key, Qt::CaseInsensitive) == 0;
        });
    };
    for (const auto& change : edit.tags) {
        control.check();
        const auto key = change.key.toLatin1();
        const auto upper = key.toUpper();
        if (!apeKeyValid(key) || upper == "ID3" || upper == "TAG" || upper == "OGGS" || upper == "MP+" ||
            upper == "COVER ART (FRONT)" || upper == "COVER ART (BACK)") {
            apeEditError();
        }
        const auto item = findItem(key);
        if (item != layout.items.end() && (item->flags || !QByteArrayView(item->value).isValidUtf8())) {
            apeEditError();
        }
        applyFlacTagChange(metadata.comments, change);
        QList<QByteArray> values;
        for (const auto& entry : metadata.comments) {
            const auto split = entry.indexOf(u'=');
            if (entry.first(split).compare(change.key, Qt::CaseInsensitive) == 0) {
                values.append(entry.sliced(split + 1).toUtf8());
            }
        }
        if (values.isEmpty()) {
            if (item != layout.items.end()) layout.items.erase(item);
        } else {
            auto bytes = values.join('\0');
            if (item == layout.items.end()) {
                layout.items.append({key, std::move(bytes), 0});
            } else {
                item->value = std::move(bytes);
            }
        }
    }
    for (const auto& change : edit.covers) {
        control.check();
        if (change.index && (*change.index < 0 || *change.index >= metadata.covers.size())) {
            apeEditError();
        }
        const auto previousKey = change.index ? coverKey(metadata.covers[*change.index].type) : QByteArray{};
        const auto previous = findItem(previousKey);
        if (change.index && (previous == layout.items.end() || previous->flags != 2)) {
            apeEditError();
        }
        if (change.image) {
            const auto& image = *change.image;
            const auto key = coverKey(image.type);
            const auto collision = findItem(key);
            if (collision != layout.items.end() && (!change.index || collision != previous)) {
                apeEditError();
            }
            auto data = image.description.toUtf8();
            if (!image.description.isValidUtf16() || data.contains('\0') || data.size() > maxTextBytes ||
                image.data.size() > tak_apev2_TagSizeMax) {
                apeEditError();
            }
            data += '\0';
            data += image.data;
            Tags checked;
            if (!readApePicture(checked, QString::fromLatin1(key), data) ||
                checked.pictures.front().mime != image.mime || previewFlacCover(image).isNull()) {
                apeEditError();
            }
            if (change.index) {
                *previous = {key, std::move(data), 2};
                metadata.covers[*change.index] = image;
            } else {
                layout.items.append({key, std::move(data), 2});
                metadata.covers.append(image);
            }
        } else if (change.index) {
            layout.items.erase(previous);
            metadata.covers.removeAt(*change.index);
        } else {
            apeEditError();
        }
    }
}

} // namespace

std::unique_ptr<Reader> openTak(QFile& file, const Control& control, bool sequential, bool retainTags)
{
    control.check();
    return std::make_unique<TakReader>(file, control, sequential, retainTags);
}

FlacMetadata readTakMetadata(QFile& input, const Control& control)
{
    TakReader reader(input, control, false, true);
    try {
        const auto layout = apeLayout(input, reader.apeDescriptor(), control);
        auto result = apeMetadata(layout.items);
        result.revision = layout.revision;
        return result;
    } catch (const Error&) {
        FlacMetadata result;
        result.readOnly = true;
        result.comments = reader.tags.text;
        for (const auto& image : reader.tags.pictures) {
            result.covers.append({image.type, image.mime, image.description, image.bytes,
                                  image.width, image.height, image.depth, image.colors});
        }
        return result;
    }
}

FlacEditResult writeTakEdit(QFile& input, const QString& output, const FlacEdit& edit, const Control& control)
{
    const QFileInfo destination(output);
    if (!isTakSuffix(destination.suffix()) || destination.exists() || destination.isSymLink()) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Choose a new .tak file for the edited copy."))};
    }
    auto layout = [&] {
        TakReader reader(input, control, false, false);
        return apeLayout(input, reader.apeDescriptor(), control);
    }();
    if (!edit.expectedRevision.isEmpty() && edit.expectedRevision != layout.revision) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The source TAK metadata changed. Open it again before saving."))};
    }
    applyApeEdits(layout, edit, control);
    const auto tag = renderApe(layout.items, layout.header);
    AtomicOutput staged(output);
    constexpr qint64 chunk = 1024 * 1024;
    detail::seek(input, 0);
    QCryptographicHash sourceHash(QCryptographicHash::Sha256);
    for (qint64 pos = 0; pos < layout.start;) {
        control.update(Phase::converting, quint64(pos), quint64(layout.start));
        auto bytes = readExact(input, std::min(chunk, layout.start - pos));
        write(staged.file, bytes);
        sourceHash.addData(bytes);
        pos += bytes.size();
    }
    write(staged.file, tag);
    write(staged.file, layout.suffix);
    if (!staged.file.flush()) {
        apeEditError();
    }
    {
        TakReader reader(staged.file, control, false, false);
        const auto edited = apeLayout(staged.file, reader.apeDescriptor(), control);
        if (edited.start != layout.start || edited.suffix != layout.suffix ||
            edited.items != layout.items) {
            apeEditError();
        }
    }
    detail::seek(staged.file, 0);
    QCryptographicHash stagedHash(QCryptographicHash::Sha256);
    for (qint64 pos = 0; pos < layout.start;) {
        control.check();
        auto bytes = readExact(staged.file, std::min(chunk, layout.start - pos));
        stagedHash.addData(bytes);
        pos += bytes.size();
    }
    const auto hash = sourceHash.result();
    if (hash != stagedHash.result()) {
        apeEditError();
    }
    auto pcm = comparePcmFiles(input, staged.file, control);
    control.update(Phase::committing, pcm.info.frames, pcm.info.frames);
    staged.commit(control);
    return {std::move(pcm), hash, true};
}

} // namespace studio::detail
